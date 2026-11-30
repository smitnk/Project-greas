#include <atomic>
#include <chrono>
#include "project_grease_gp_backend.h"
#include "project_grease_blender_lattice.h"
#include "project_grease_transform.h"
#if defined(__has_include)
#if __has_include(<android/log.h>)
#include <android/log.h>
#define PG_HAVE_ANDROID_LOG 1
#endif
#endif
#include "project_grease_blender_edit6.h"
#include "project_grease_blender_edit7.h"
#include "project_grease_annotations.h"
#include "project_grease_legacy_fill.h"
#include "project_grease_blender_fill.h"
#include <cstdlib>
#include "project_grease_legacy_eraser.h"
#include "project_grease_blender_edit.h"
#include "project_grease_document_state.h"
#include "project_grease_modifier_stack.h"
#include "project_grease_tool_brushes.h"
#include "project_grease_shader_fx.h"
#include "project_grease_armature.h"
#include "project_grease_depsgraph.h"
#include "project_grease_driver.h"
#include "project_grease_undo.h"
#include <unordered_map>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "MEM_guardedalloc.h"

#include "BLI_listbase.h"
#include "BLI_lasso_2d.h"
#include "BLI_math_geom.h"
#include "BLI_math_vector.h"

#include "BKE_deform.h"
#include "BKE_gpencil_legacy.h"
#include "BKE_gpencil_geom_legacy.h"
#include "BLI_string_utils.h"
#include "DNA_gpencil_modifier_types.h"
#ifndef __ANDROID__
#include "BKE_idtype.h"
#include "BKE_lib_id.h"
#include "BKE_main.h"
#include "BKE_object.h"
#endif

#include "DNA_gpencil_legacy_types.h"
#include "DNA_material_types.h"
#include "DNA_object_types.h"

#include "draw_cache.h"
#include "draw_cache_impl.h"
#include "ED_gpencil_legacy.h"

extern "C" bool project_grease_legacy_build_apply(bGPdata *gpd, bGPDframe *gpf, BuildGpencilModifierData *mmd, float factor);

#ifdef __ANDROID__
extern "C" int project_grease_android_present_gp_document(const bGPdata *gpd, int frame_number);
extern "C" void project_grease_android_present_set_data_revision(uint64_t revision);
extern "C" void project_grease_android_present_set_live_stroke(int active, float thickness, float hardness, float ax, float ay, int caps, int material);
extern "C" int project_grease_android_present_annotations(const bGPdata *annot, int frame_number);
extern "C" int project_grease_android_present_gp_fill_mask(const bGPdata *gpd, int frame_number);
typedef const bGPDframe *(*ProjectGreaseGPFrameEvaluator)(void *user, const bGPDlayer *layer,
                                                          const bGPDframe *current, int frame_number);
extern "C" void project_grease_android_set_frame_evaluator(ProjectGreaseGPFrameEvaluator fn, void *user);
typedef int (*ProjectGreaseGPFxProvider)(void *user, const bGPDlayer *layer, const PGFxEntry **entries);
extern "C" void project_grease_android_set_fx_provider(ProjectGreaseGPFxProvider fn, void *user);
extern "C" int project_grease_android_present_pending_stroke(
    const project_grease::gp::StrokePoint *points, int count, float thickness);
#endif

#ifndef __ANDROID__
#include "GPU_context.h"
#include "GPU_init_exit.h"
#include "GHOST_C-api.h"
#endif

namespace project_grease::gp {

/* Bumped by every document edit (all edits go through project_grease_gp_tag). The evaluated
 * modifier-stack frames are keyed by it, so any edit invalidates them. A process-wide counter can
 * only over-invalidate when several backends exist. */
/* One process-wide, atomic, never-reset source for every revision / generation value below: each
 * bump takes a fresh number, so a value can never repeat after a reset or in another backend. */
static std::atomic<uint64_t> g_revision_seed{1};
static uint64_t next_revision() { return g_revision_seed.fetch_add(1, std::memory_order_relaxed) + 1; }
static std::atomic<uint64_t> g_gp_data_revision{next_revision()};

/* Installed as BKE_gpencil_batch_cache_dirty_tag_cb: the Blender-side edit code (edit commands,
 * BKE_gpencil_tag) reports every stroke change through it, so those changes invalidate the
 * evaluated modifier frames too, then the draw cache is dirtied as before. */
static void project_grease_gp_dirty_tag_callback(bGPdata *gpd)
{
  g_gp_data_revision = next_revision();
  DRW_gpencil_batch_cache_dirty_tag(gpd);
}

static void project_grease_gp_tag(bGPdata *gpd)
{
  g_gp_data_revision = next_revision();
#ifdef __ANDROID__
  if (gpd) {
    gpd->flag |= GP_DATA_CACHE_IS_DIRTY;
  }
#else
  BKE_gpencil_tag(gpd);
#endif
}

static Material *gp_material_at(bGPdata *gpd, int index)
{
  if (!gpd || index < 0 || index >= gpd->totcol || !gpd->mat) {
    return nullptr;
  }
  return gpd->mat[index];
}

static bool gp_material_ensure_slot(bGPdata *gpd, int index)
{
  if (!gpd || index < 0 || index > 32766) {
    return false;
  }
  if (index >= gpd->totcol) {
    const int old_count = gpd->totcol;
    const int new_count = index + 1;
    gpd->mat = static_cast<Material **>(
        MEM_recallocN(gpd->mat, sizeof(Material *) * new_count));
    if (!gpd->mat) {
      gpd->totcol = 0;
      return false;
    }
    gpd->totcol = new_count;
    for (int i = old_count; i < new_count; ++i) {
      gpd->mat[i] = nullptr;
    }
  }
  if (!gpd->mat[index]) {
    Material *ma = static_cast<Material *>(
        MEM_callocN(sizeof(Material), "Project Grease Legacy GP Material"));
    MaterialGPencilStyle *style = static_cast<MaterialGPencilStyle *>(
        MEM_callocN(sizeof(MaterialGPencilStyle), "Project Grease Legacy GP Material Style"));
    if (!ma || !style) {
      MEM_SAFE_FREE(style);
      MEM_SAFE_FREE(ma);
      return false;
    }
    ma->gp_style = style;
    // Default outline is dark so it remains visible on the light canvas.
    style->stroke_rgba[0] = 0.05f;
    style->stroke_rgba[1] = 0.05f;
    style->stroke_rgba[2] = 0.05f;
    style->stroke_rgba[3] = 1.0f;
    style->fill_rgba[0] = 1.0f;
    style->fill_rgba[1] = 1.0f;
    style->fill_rgba[2] = 1.0f;
    style->fill_rgba[3] = 1.0f;
    style->texture_scale[0] = 1.0f;
    style->texture_scale[1] = 1.0f;
    style->texture_offset[0] = -0.5f;
    style->texture_offset[1] = -0.5f;
    style->texture_pixsize = 100.0f;
    style->mix_factor = 0.5f;
    style->stroke_style = GP_MATERIAL_STROKE_STYLE_SOLID;
    style->fill_style = GP_MATERIAL_FILL_STYLE_SOLID;
    style->flag = GP_MATERIAL_STROKE_SHOW;
    gpd->mat[index] = ma;
  }
  return true;
}

/* for the material operators of project_grease_wm_stroke.c */
extern "C" bool pg_gp_material_ensure_slot(bGPdata *gpd, int index)
{
  return gp_material_ensure_slot(gpd, index);
}

static void gp_materials_free(bGPdata *gpd)
{
  if (!gpd || !gpd->mat) {
    return;
  }
  for (int i = 0; i < gpd->totcol; ++i) {
    Material *ma = gpd->mat[i];
    if (!ma) {
      continue;
    }
    MEM_SAFE_FREE(ma->gp_style);
    MEM_freeN(ma);
  }
  MEM_freeN(gpd->mat);
  gpd->mat = nullptr;
  gpd->totcol = 0;
}

/* Deep copy of a material slot array: undo snapshots own their materials (Blender's memfile undo
 * restores Material datablocks too), so a colour/fill/line-type edit is undone and a slot freed by
 * Delete Material never leaves a snapshot pointing at freed memory. */
static Material **gp_materials_duplicate(Material *const *source, int count)
{
  if (!source || count <= 0) {
    return nullptr;
  }
  Material **out = static_cast<Material **>(MEM_callocN(sizeof(Material *) * count, "PG history materials"));
  if (!out) {
    return nullptr;
  }
  for (int i = 0; i < count; ++i) {
    if (!source[i]) {
      continue;
    }
    Material *ma = static_cast<Material *>(MEM_dupallocN(source[i]));
    if (!ma) {
      continue;
    }
    ma->gp_style = source[i]->gp_style ?
                       static_cast<MaterialGPencilStyle *>(MEM_dupallocN(source[i]->gp_style)) :
                       nullptr;
    out[i] = ma;
  }
  return out;
}

using ModifierStacks = std::vector<std::vector<PGModEntry>>;
using FxStacks = std::vector<std::vector<PGFxEntry>>;

/* Undo (project_grease_undo.h, Blender's undo_system.cc). The memfile of a step (memfile_undo.cc's
 * MemFileUndoStep) is the document as chunks: a skeleton (settings, materials, layers, frames) and
 * one chunk per stroke. A stroke chunk identical to the previous memfile's is shared by pointer
 * (BLO_memfile_chunk_add's is_identical), so a step costs only what changed. */
struct StrokeChunk {
  bGPDstroke *gps = nullptr; /* an unlinked copy */
  size_t size = 0;
  size_t hash = 0;
  ~StrokeChunk() { if (gps) BKE_gpencil_free_stroke(gps); }
};
using ChunkRef = std::shared_ptr<const StrokeChunk>;
struct MemFileUndoData {
  bGPdata *data = nullptr;        /* the skeleton: frames hold no strokes */
  std::vector<ChunkRef> chunks;   /* every stroke, in layer / frame / stroke order */
  std::vector<int> frame_strokes; /* strokes of each frame, same order */
  ModifierStacks stacks;          /* the live modifier stack of every layer, by layer index */
  FxStacks fx_stacks;             /* the shader effect list of every layer, by layer index */
  std::shared_ptr<PGArmature> armature; /* the rig (copy), or null */
  ~MemFileUndoData();
};
/* editarmature_undo.cc's UndoArmature: armature Edit mode steps hold the bones only. */
struct ArmatureUndoData {
  std::shared_ptr<PGArmature> armature;
};

/* One evaluated copy of a layer's current frame (see pg_mod_eval_frame). */
struct EvalCacheEntry {
  const bGPDlayer *layer = nullptr;
  const bGPDframe *source = nullptr;
  const bGPDframe *key = nullptr; /* the key asked for (source: the one Time Offset picked) */
  int cfra = 0;
  bool ghost = false; /* an onion-skin key (one entry per key), else the layer's shown frame */
  // The key is (layer, source) pointers AND these ids: a freed layer / frame whose address is reused
  // by a new one never matches, because every edit moves revision and every replacement doc_generation.
  uint64_t revision = 0;
  uint64_t stack_revision = 0;
  uint64_t doc_generation = 0;
  bGPDframe frame{};
};

struct Backend::Impl {
  std::string last_error;
#ifndef __ANDROID__
  Main *bmain = nullptr;
#endif
  bGPdata *gpd = nullptr;
  bGPDlayer *layer = nullptr;
  bGPDframe *frame = nullptr;
  // Scene frame (playhead): time-based modifiers and the other layers see it, not the held key's
  // number. Only select_frame / select_frame_or_hold set it from the caller; every other writer of
  // `frame` goes through set_frame(), which keeps it while `frame` is the key held there and
  // otherwise moves it to the frame's own number (no cached frame pointer to go stale).
  int cfra = 1;
  bGPDstroke *stroke = nullptr;
  StrokeStyle stroke_style{};
  LegacyPaintSettings paint_settings{};
  std::vector<StrokePoint> pending_points;

#ifndef __ANDROID__
  // Desktop proof path owns its temporary GHOST/GPU session.
  GHOST_SystemHandle ghost_system = nullptr;
  GHOST_ContextHandle ghost_context = nullptr;
  GPUContext *gpu_context = nullptr;
  bool gpu_frame_active = false;
#endif
  // Android uses the caller-owned EGL/GLES context directly. No Blender
  // GHOST or full GPU context is created for the legacy GP cache path.
  bool gpu_initialized = false;
  bool gpu_external_context = false;

  bool initialized = false;
  bool document_created = false;
  bool layer_created = false;
  bool frame_created = false;
  bool stroke_open = false;
  // Draw mode "Vertex Color" (GPPAINT_FLAG_USE_VERTEXCOLOR, vertex_mode Stroke & Fill): the brush
  // color (scene linear) and brush vertex_factor, written into new strokes.
  bool brush_vertex_color = false;
  float brush_rgb[3] = {0.0f, 0.0f, 0.0f};
  float brush_vertex_factor = 1.0f;
  int brush_vertex_mode = 2; /* GPPAINT_MODE_STROKE 0 / FILL 1 / BOTH 2 */

  pg_undo::UndoStack undo_stack;
  struct LatticePoint { bGPDstroke *gps; int index; float x, y; };
  std::vector<LatticePoint> lattice_points;
  float lattice_bounds[4] = {0, 0, 0, 0};
  PGTransInfo *xform = nullptr;  // open stroke transform (transform_begin)
  uint64_t xform_generation = 0; // doc_generation it was built on: strokes freed since = discard
  float fill_map_scale = 1.0f, fill_map_origin_x = 0.0f, fill_map_origin_y = 0.0f, fill_map_rotation = 0.0f;
  // Brush fill_factor ("Precision"), Blender default 1.
  float fill_factor = 1.0f;

  // Live modifier stacks: stacks[i] belongs to the i-th layer of gpd->layers. They are document
  // state (saved, in undo snapshots); strokes never carry modifiers.
  ModifierStacks stacks;
  // Shader effect lists (2D post-pass, see project_grease_shader_fx.h), same indexing and lifetime.
  FxStacks fx_stacks;
  // The rig (project_grease_armature.h), null until one is created. Registered for gpd so the
  // Armature modifier (PG_MOD_ARMATURE) finds it.
  std::shared_ptr<PGArmature> armature;
  // The scene's (active) depsgraph of the rig and the document; its evaluated rig deforms.
  Depsgraph *depsgraph = nullptr;
  bool arm_ext_changed = false; /* a driver changed a layer or modifier value: the document is tagged */
  std::atomic<uint64_t> stack_revision{next_revision()};
  // Bumped whenever the document's strokes/layers are replaced or freed (undo/redo restore, reset,
  // create, shutdown): sessions that hold stroke pointers compare it instead of the gpd pointer,
  // which stays the same across an in-place restore or a same-address realloc.
  std::atomic<uint64_t> doc_generation{next_revision()};
  uint64_t eval_count = 0;
  // Annotation data (project_grease_annotations.h): a second bGPdata drawn on top of the
  // drawing, not part of the drawing's layers, undo snapshots or modifier evaluation.
  bGPdata *annotations = nullptr;
  bool annotations_visible = true;
  std::vector<std::unique_ptr<EvalCacheEntry>> eval_cache;
};

/* The GP_LAYER_ACTIVE flag is the single source of truth for the active layer (it is document state:
 * undo / redo restore it, Blender reads it). Impl::layer is derived from it, never the other way round. */
static void sync_active_layer(Backend::Impl *impl)
{
  bGPDlayer *active = BKE_gpencil_layer_active_get(impl->gpd);
  if (!active) {
    active = static_cast<bGPDlayer *>(impl->gpd->layers.first); /* none flagged (deleted / restored without one) */
    if (active) BKE_gpencil_layer_active_set(impl->gpd, active);
  }
  impl->layer = active;
}
static void set_active_layer(Backend::Impl *impl, bGPDlayer *layer)
{
  BKE_gpencil_layer_active_set(impl->gpd, layer); /* clears the flag on every other layer */
  sync_active_layer(impl);
}

static void eval_cache_clear(Backend::Impl *impl)
{
  for (auto &entry : impl->eval_cache) {
    pg_mod_eval_free(&entry->frame);
  }
  impl->eval_cache.clear();
}

static int layer_index_of(const bGPdata *gpd, const bGPDlayer *layer)
{
  int i = 0;
  for (const bGPDlayer *l = static_cast<const bGPDlayer *>(gpd->layers.first); l; l = l->next, ++i) {
    if (l == layer) {
      return i;
    }
  }
  return -1;
}

static int layer_total(const bGPdata *gpd)
{
  return gpd ? BLI_listbase_count(&gpd->layers) : 0;
}

/* Keeps stacks[] the same length as the layer list (new layers start empty). */
static std::vector<PGModEntry> *layer_stack(Backend::Impl *impl, int layer_index)
{
  if (!impl->gpd || layer_index < 0 || layer_index >= layer_total(impl->gpd)) {
    return nullptr;
  }
  impl->stacks.resize(static_cast<size_t>(layer_total(impl->gpd)));
  return &impl->stacks[static_cast<size_t>(layer_index)];
}

static std::vector<PGFxEntry> *layer_fx(Backend::Impl *impl, int layer_index)
{
  if (!impl->gpd || layer_index < 0 || layer_index >= layer_total(impl->gpd)) {
    return nullptr;
  }
  impl->fx_stacks.resize(static_cast<size_t>(layer_total(impl->gpd)));
  return &impl->fx_stacks[static_cast<size_t>(layer_index)];
}

/* Presenter callback (see Backend::evaluated_frame). */
[[maybe_unused]] static const bGPDframe *eval_frame_trampoline(void *user, const bGPDlayer *layer,
                                                              const bGPDframe *current,
                                                              int frame_number)
{
  /* a negative frame number is an onion-skin key at its own frame (android_gp_presentation.cpp) */
  if (frame_number < 0) return static_cast<Backend *>(user)->evaluated_frame(layer, current, -frame_number, true);
  return static_cast<Backend *>(user)->evaluated_frame(layer, current, frame_number);
}

static void arm_refresh(Backend::Impl *impl);
struct GPEvalCopy;
static const GPEvalCopy *gp_copy_for_frame(Backend::Impl *impl, int frame);
static const std::vector<PGModEntry> *gp_copy_stack(const GPEvalCopy *c, int index, bool *r_hidden);

/* The evaluated copy of `current` for `layer`, or `current` itself when the layer has no enabled
 * modifier. The copy is cached until an edit, a frame change or a stack change. */
const bGPDframe *Backend::evaluated_frame(const bGPDlayer *layer, const bGPDframe *current,
                                          int frame_number, bool ghost)
{
  Impl *impl = impl_;
  if (!impl || !impl->gpd || !layer || !current) {
    return current;
  }
  arm_refresh(impl); /* deg_evaluate_on_refresh before drawing */
  const int index = layer_index_of(impl->gpd, layer);
  if (index < 0 || static_cast<size_t>(index) >= impl->stacks.size()) {
    return current;
  }
  /* Another frame (an onion key, an exported frame): its depsgraph's evaluated GP copy, with the
   * values its drivers set at that frame (a driven swap, opacity, hide). */
  const GPEvalCopy *cow = frame_number != impl->cfra ? gp_copy_for_frame(impl, frame_number) : nullptr;
  bool hidden = false;
  const std::vector<PGModEntry> *cow_stack = gp_copy_stack(cow, index, &hidden);
  const std::vector<PGModEntry> &stack = cow_stack ? *cow_stack : impl->stacks[static_cast<size_t>(index)];
  bool any_enabled = false;
  bool time_offset = false;
  for (const PGModEntry &e : stack) {
    any_enabled |= e.enabled != 0 && pg_mod_valid_type(e.type) != 0;
    time_offset |= e.enabled != 0 && e.type == PG_MOD_TIME;
  }
  if (!any_enabled) {
    return current;
  }
  // Time Offset (MOD_gpencil_legacy_time.c): the layer shows the keyframe at the remapped frame
  // number; before the first keyframe nothing is shown (an empty evaluated frame). An onion key is
  // drawn as itself (Blender draws ghosts unmodified), except that with a rig its frame's driven
  // swap picks the drawing, as its pose deforms it: the ghost shows what frame N shows.
  bool empty_source = hidden; /* hidden at that frame by a driver */
  const bGPDframe *key = current;
  if (time_offset && (!ghost || cow)) {
    const int f = pg_mod_time_frame(stack.data(), static_cast<int>(stack.size()), frame_number);
    const bGPDframe *found = nullptr;
    for (const bGPDframe *gpf = static_cast<const bGPDframe *>(layer->frames.first); gpf; gpf = gpf->next) {
      if (gpf->framenum <= f) found = gpf;
    }
    if (found) current = found;
    else empty_source = true;
  }
  EvalCacheEntry *target = nullptr;
  for (auto &entry : impl->eval_cache) {
    if (entry->layer == layer && entry->ghost == ghost && (!ghost || entry->key == key)) {
      target = entry.get();
      break;
    }
  }
  if (target != nullptr && target->source == current && target->cfra == frame_number &&
      target->revision == g_gp_data_revision && target->stack_revision == impl->stack_revision &&
      target->doc_generation == impl->doc_generation)
  {
    return &target->frame;
  }
  if (target == nullptr) {
    impl->eval_cache.push_back(std::make_unique<EvalCacheEntry>());
    target = impl->eval_cache.back().get();
    target->layer = layer;
    target->ghost = ghost;
    target->key = key;
  }
  else {
    pg_mod_eval_free(&target->frame);
  }
  target->source = current;
  target->cfra = frame_number;
  target->revision = g_gp_data_revision;
  target->doc_generation = impl->doc_generation;
  target->stack_revision = impl->stack_revision;
  if (empty_source) {
    std::memset(&target->frame, 0, sizeof(target->frame));
    target->source = nullptr;
  }
  else {
    pg_mod_eval_frame(impl->gpd, const_cast<bGPDlayer *>(layer), const_cast<bGPDframe *>(current),
                      stack.data(), static_cast<int>(stack.size()), frame_number, &target->frame);
  }
  impl->eval_count++;
  return &target->frame;
}

/* Presenter callback: the shader effect list of `layer` (see android_gp_presentation.cpp). Effects
 * never change stroke data. */
[[maybe_unused]] static int fx_provider_trampoline(void *user, const bGPDlayer *layer,
                                                    const PGFxEntry **entries)
{
  return static_cast<const Backend *>(user)->fx_for_layer(layer, entries);
}

static bGPdata *history_gp_duplicate(const bGPdata *source, bool dup_strokes = true)
{
  if (!source) {
    return nullptr;
  }

  // This mirrors Blender 3.6.23's internal_copy path in
  // BKE_gpencil_data_duplicate(), without entering BKE_id_copy(). The Android
  // document is not an ID database, so the ID-copy branch is intentionally
  // outside this focused closure.
  bGPdata *destination = static_cast<bGPdata *>(
      MEM_dupallocN(source));
  if (!destination) {
    return nullptr;
  }

  // Runtime/cache state belongs to the live owner, never to the snapshot.
  std::memset(&destination->runtime, 0, sizeof(destination->runtime));

  // Vertex group names are a list of nodes: copy them, do not alias the source's nodes.
  BLI_listbase_clear(&destination->vertex_group_names);
  BKE_defgroup_copy_list(&destination->vertex_group_names, &source->vertex_group_names);

  destination->mat = gp_materials_duplicate(source->mat, source->totcol);
  if (!destination->mat) {
    destination->totcol = 0;
  }

  // Do not shallow-copy the source list nodes.
  BLI_listbase_clear(&destination->layers);
  LISTBASE_FOREACH (bGPDlayer *, source_layer, &source->layers) {
    bGPDlayer *destination_layer =
        BKE_gpencil_layer_duplicate(source_layer, true, dup_strokes);
    if (!destination_layer) {
      BLI_freelistN(&destination->vertex_group_names);
      BKE_gpencil_free_layers(&destination->layers);
      gp_materials_free(destination);
      MEM_freeN(destination);
      return nullptr;
    }
    BLI_addtail(&destination->layers, destination_layer);
  }

  return destination;
}

MemFileUndoData::~MemFileUndoData()
{
  if (data) {
    BKE_gpencil_free_layers(&data->layers);
    BLI_freelistN(&data->vertex_group_names);
    gp_materials_free(data);
    MEM_freeN(data);
  }
}

/* The bytes of a stroke a memfile chunk compares (BLO_memfile_chunk_add's memcmp): DNA without its
 * list links, pointers and runtime, then the points, weights and edit curve. */
static void stroke_chunk_bytes(const bGPDstroke *gps, std::string &out)
{
  out.clear();
  alignas(bGPDstroke) char head[sizeof(bGPDstroke)];
  std::memcpy(head, gps, sizeof(head));
  bGPDstroke *h = reinterpret_cast<bGPDstroke *>(head);
  h->next = h->prev = nullptr;
  h->points = nullptr;
  h->triangles = nullptr;
  h->dvert = nullptr;
  h->editcurve = nullptr;
  h->_pad3 = h->_pad5 = nullptr;
  std::memset(&h->runtime, 0, sizeof(h->runtime));
  out.append(head, sizeof(head));
  for (int i = 0; i < gps->totpoints; i++) {
    out.append(reinterpret_cast<const char *>(&gps->points[i]), offsetof(bGPDspoint, runtime));
  }
  if (gps->dvert) {
    for (int i = 0; i < gps->totpoints; i++) {
      const MDeformVert &dv = gps->dvert[i];
      out.append(reinterpret_cast<const char *>(&dv.totweight), sizeof(dv.totweight));
      if (dv.dw) out.append(reinterpret_cast<const char *>(dv.dw), sizeof(MDeformWeight) * dv.totweight);
    }
  }
  if (gps->editcurve) {
    const bGPDcurve *c = gps->editcurve;
    out.append(reinterpret_cast<const char *>(&c->tot_curve_points), sizeof(c->tot_curve_points));
    out.append(reinterpret_cast<const char *>(&c->flag), sizeof(c->flag));
    out.append(reinterpret_cast<const char *>(c->curve_points), sizeof(bGPDcurve_point) * c->tot_curve_points);
  }
}

static size_t stroke_chunk_size(const bGPDstroke *gps)
{
  size_t n = sizeof(bGPDstroke) + sizeof(bGPDspoint) * gps->totpoints + sizeof(bGPDtriangle) * gps->tot_triangles;
  if (gps->dvert) {
    n += sizeof(MDeformVert) * gps->totpoints;
    for (int i = 0; i < gps->totpoints; i++) n += sizeof(MDeformWeight) * gps->dvert[i].totweight;
  }
  if (gps->editcurve) n += sizeof(bGPDcurve) + sizeof(bGPDcurve_point) * gps->editcurve->tot_curve_points;
  return n;
}

/* memfile_undosys_step_encode (BLO_memfile_write: the reference is the previous memfile step). */
static MemFileUndoData *memfile_write(const bGPdata *gpd, const MemFileUndoData *ref, size_t *r_size)
{
  MemFileUndoData *d = new MemFileUndoData();
  d->data = history_gp_duplicate(gpd, false);
  if (!d->data) {
    delete d;
    return nullptr;
  }
  d->data->flag |= GP_DATA_CACHE_IS_DIRTY;
  size_t size = sizeof(bGPdata) + sizeof(Material) * gpd->totcol;
  std::string bytes, ref_bytes;
  std::unordered_multimap<size_t, size_t> by_hash; /* ref chunks by content, built on the first miss */
  size_t index = 0;
  LISTBASE_FOREACH (const bGPDlayer *, gpl, &gpd->layers) {
    size += sizeof(bGPDlayer);
    LISTBASE_FOREACH (const bGPDframe *, gpf, &gpl->frames) {
      size += sizeof(bGPDframe);
      int n = 0;
      LISTBASE_FOREACH (bGPDstroke *, gps, &gpf->strokes) {
        stroke_chunk_bytes(gps, bytes);
        const size_t hash = std::hash<std::string>()(bytes);
        ChunkRef chunk;
        auto same = [&](const ChunkRef &c) {
          if (c->hash != hash) return false;
          stroke_chunk_bytes(c->gps, ref_bytes);
          return ref_bytes == bytes;
        };
        // The chunk in the same place first (the common case), else any identical one (reordered,
        // inserted or deleted strokes before it).
        if (ref && index < ref->chunks.size() && same(ref->chunks[index])) chunk = ref->chunks[index];
        if (!chunk && ref) {
          if (by_hash.empty()) for (size_t i = 0; i < ref->chunks.size(); i++) by_hash.emplace(ref->chunks[i]->hash, i);
          auto range = by_hash.equal_range(hash);
          for (auto it = range.first; it != range.second && !chunk; ++it) if (same(ref->chunks[it->second])) chunk = ref->chunks[it->second];
        }
        if (!chunk) {
          auto c = std::make_shared<StrokeChunk>();
          c->gps = BKE_gpencil_stroke_duplicate(gps, true, true);
          c->gps->next = c->gps->prev = nullptr;
          c->size = stroke_chunk_size(gps);
          c->hash = hash;
          size += c->size;
          chunk = c;
        }
        d->chunks.push_back(chunk);
        index++;
        n++;
      }
      d->frame_strokes.push_back(n);
    }
  }
  *r_size = size;
  return d;
}

/* BLO_memfile_main_get: the document of a memfile, strokes copied from its chunks. */
static bGPdata *memfile_read(const MemFileUndoData *d)
{
  bGPdata *out = history_gp_duplicate(d->data, false);
  if (!out) return nullptr;
  size_t index = 0, frame = 0;
  LISTBASE_FOREACH (bGPDlayer *, gpl, &out->layers) {
    LISTBASE_FOREACH (bGPDframe *, gpf, &gpl->frames) {
      const int n = frame < d->frame_strokes.size() ? d->frame_strokes[frame++] : 0;
      for (int i = 0; i < n && index < d->chunks.size(); i++) {
        BLI_addtail(&gpf->strokes, BKE_gpencil_stroke_duplicate(d->chunks[index++]->gps, true, true));
      }
    }
  }
  return out;
}

static void history_copy_settings(const bGPdata *source, bGPdata *destination)
{
  destination->flag = source->flag | GP_DATA_CACHE_IS_DIRTY;
  destination->pixfactor = source->pixfactor;
  std::memcpy(destination->line_color, source->line_color, sizeof(source->line_color));
  destination->onion_factor = source->onion_factor;
  destination->onion_mode = source->onion_mode;
  destination->onion_flag = source->onion_flag;
  destination->gstep = source->gstep;
  destination->gstep_next = source->gstep_next;
  std::memcpy(destination->gcolor_prev, source->gcolor_prev, sizeof(source->gcolor_prev));
  std::memcpy(destination->gcolor_next, source->gcolor_next, sizeof(source->gcolor_next));
  destination->zdepth_offset = source->zdepth_offset;
  destination->totcol = source->totcol;
  destination->draw_mode = source->draw_mode;
  destination->onion_keytype = source->onion_keytype;
  destination->select_last_index = source->select_last_index;
  destination->grid = source->grid;
}

// The key held at `cfra` on a layer (last key at or before it), without BKE_gpencil_layer_frame_get's
// actframe side effect.
static bGPDframe *held_key_at(const bGPDlayer *layer, int cfra)
{
  bGPDframe *held = nullptr;
  if (!layer) return nullptr;
  LISTBASE_FOREACH (bGPDframe *, f, &layer->frames) {
    if (f->framenum <= cfra && (!held || f->framenum >= held->framenum)) held = f;
  }
  return held;
}

/* One exit for an open stroke: clears Backend's flag, pending input and Blender's paint buffer
 * together, so no ghost (sbuffer_used > 0 with stroke_open == false) can be drawn or cached. */
static std::shared_ptr<PGArmature> arm_share(PGArmature *a)
{
  return std::shared_ptr<PGArmature>(a, pg_arm_free);
}

static bool arm_external_get(void *user, const char *path, int index, float *r_value);
static bool arm_external_set(void *user, const char *path, int index, float value);
static void *gp_copy_make(void *user);
static void gp_copy_free(void *c);
static bool gp_copy_get(void *c, const char *path, int index, float *r_value);
static bool gp_copy_set(void *c, const char *path, int index, float value);

/* The GP object's GEOMETRY_EVAL (BKE_gpencil_modifiers_calc): the evaluated frames are made again,
 * lazily (evaluated_frame); a value a driver wrote into the document tags it. */
static void arm_geometry_eval(void *user)
{
  Backend::Impl *impl = static_cast<Backend::Impl *>(user);
  impl->stack_revision = next_revision();
  if (impl->arm_ext_changed && impl->gpd) project_grease_gp_tag(impl->gpd);
  impl->arm_ext_changed = false;
}

/* The scene's depsgraph, hooked to the current document. */
static Depsgraph *arm_graph(Backend::Impl *impl)
{
  if (impl->gpd) pg_arm_register(impl->gpd, impl->armature.get());
  if (!impl->depsgraph) {
    impl->depsgraph = pg_deg_new(true);
    const PGDegGPencilCopy cow = {impl, gp_copy_make, gp_copy_free, gp_copy_get, gp_copy_set};
    pg_deg_set_gpencil_copy(impl->depsgraph, &cow);
  }
  const PGArmExternal ext = {impl, arm_external_get, arm_external_set};
  pg_deg_set_gpencil(impl->depsgraph, impl->gpd, &ext, arm_geometry_eval, impl);
  pg_deg_set_scene_frame(impl->depsgraph, impl->cfra);
  return impl->depsgraph;
}

/* The rig was replaced (created, undo, load, removed): a new ID for the depsgraph. defer: the
 * update waits for the next refresh (a document still being read). */
static void arm_sync(Backend::Impl *impl, bool defer = false)
{
  pg_deg_set_rig(arm_graph(impl), impl->armature.get(), defer);
  impl->stack_revision = next_revision();
}

static void arm_refresh(Backend::Impl *impl)
{
  if (!impl->depsgraph) return;
  pg_deg_set_scene_frame(impl->depsgraph, impl->cfra);
  pg_deg_evaluate_on_refresh(impl->depsgraph);
}

/* Where the driver paths outside the rig resolve: the document itself (the active graph) or the
 * evaluated GP copy of another frame (GPEvalCopy: per-layer flag / opacity and modifier stacks). */
struct ExtTarget {
  const bGPdata *gpd;
  ModifierStacks *stacks;
  short *flag;    /* per layer, or null: bGPDlayer.flag */
  float *opacity; /* per layer, or null: bGPDlayer.opacity */
  bool *changed;
};

/* The evaluated copy of the GP data in the depsgraph of another frame (onion skin, export): the
 * values drivers write (gpencil_copy_structure_for_eval copies the structure, not the strokes;
 * here the strokes, layers and frames stay the original's and only the driven values are copied).
 * The ids say which document state it was copied from. */
struct GPEvalCopy {
  std::vector<short> flag;
  std::vector<float> opacity;
  ModifierStacks stacks;
  uint64_t revision = 0, stack_revision = 0, doc_generation = 0;
  bool changed = false;
  const bGPdata *gpd = nullptr;
};

static ExtTarget ext_target(Backend::Impl *impl)
{
  if (impl->gpd) impl->stacks.resize(static_cast<size_t>(layer_total(impl->gpd)));
  return {impl->gpd, &impl->stacks, nullptr, nullptr, &impl->arm_ext_changed};
}
static ExtTarget ext_target(GPEvalCopy *c)
{
  return {c->gpd, &c->stacks, c->flag.data(), c->opacity.data(), &c->changed};
}

/* Driver paths outside the rig (project_grease_driver.h): layers["L"].opacity / hide and
 * layers["L"].modifiers[N].offset / frame_scale (the Time Offset modifier N of layer L). Values are
 * coerced as BKE_animsys_write_to_rna_path does with the RNA ranges of rna_gpencil_legacy.c and
 * rna_gpencil_legacy_modifier.c. r_flag: the layer's flag (hide). */
static float *arm_external_value(const ExtTarget &t, const char *path, bool *r_bool, float *r_min,
                                 float *r_max, bool *r_int, short **r_flag)
{
  *r_flag = nullptr;
  *r_bool = *r_int = false; // ext_get/ext_set read these even when an early return follows
  if (!t.gpd || std::strncmp(path, "layers[\"", 8) != 0) return nullptr;
  const char *p = path + 8;
  std::string name;
  while (*p && *p != '"') {
    if (*p == '\\' && p[1]) p++;
    name += *p++;
  }
  if (std::strncmp(p, "\"]", 2) != 0) return nullptr;
  p += 2;
  int index = 0;
  bGPDlayer *gpl = nullptr;
  LISTBASE_FOREACH_INDEX (bGPDlayer *, l, &t.gpd->layers, index) {
    if (name == l->info) { gpl = l; break; }
  }
  if (!gpl || index >= (int)t.stacks->size()) return nullptr;
  *r_bool = *r_int = false;
  if (std::strcmp(p, ".opacity") == 0) {
    *r_min = 0.0f; *r_max = 1.0f;
    return t.opacity ? &t.opacity[index] : &gpl->opacity;
  }
  if (std::strcmp(p, ".hide") == 0) {
    *r_bool = true;
    *r_flag = t.flag ? &t.flag[index] : &gpl->flag;
    return nullptr;
  }
  int mod = -1, used = 0;
  char prop[32] = "";
  if (std::sscanf(p, ".modifiers[%d].%31s%n", &mod, prop, &used) != 2 || p[used] != '\0') return nullptr;
  std::vector<PGModEntry> &stack = (*t.stacks)[(size_t)index];
  if (mod < 0 || mod >= (int)stack.size() || stack[(size_t)mod].type != PG_MOD_TIME) return nullptr;
  float *params = stack[(size_t)mod].params;
  if (std::strcmp(prop, "offset") == 0) { *r_int = true; *r_min = -32768.0f; *r_max = 32767.0f; return &params[PG_P_TIME_OFFSET]; }
  if (std::strcmp(prop, "frame_scale") == 0) { *r_min = 0.001f; *r_max = 100.0f; return &params[PG_P_TIME_SCALE]; }
  return nullptr;
}

static bool ext_get(const ExtTarget &t, const char *path, int index, float *r_value)
{
  bool is_bool, is_int;
  float lo, hi;
  short *flag;
  float *v = arm_external_value(t, path, &is_bool, &lo, &hi, &is_int, &flag);
  if (index > 0) return false;
  if (is_bool) {
    if (!flag) return false;
    *r_value = (*flag & GP_LAYER_HIDE) ? 1.0f : 0.0f;
    return true;
  }
  if (!v) return false;
  *r_value = *v;
  return true;
}

static bool ext_set(const ExtTarget &t, const char *path, int index, float value)
{
  bool is_bool, is_int;
  float lo, hi;
  short *flag;
  float *v = arm_external_value(t, path, &is_bool, &lo, &hi, &is_int, &flag);
  if (index > 0) return false;
  if (is_bool) {
    if (!flag) return false;
    /* ANIMSYS_FLOAT_AS_BOOL */
    const int f = value > (1.0f - FLT_EPSILON) ? (*flag | GP_LAYER_HIDE) : (*flag & ~GP_LAYER_HIDE);
    *t.changed |= f != *flag;
    *flag = (short)f;
    return true;
  }
  if (!v) return false;
  if (is_int) value = (float)(int)value; /* (int)value, then RNA_property_int_clamp */
  value = std::min(std::max(value, lo), hi);
  *t.changed |= *v != value;
  *v = value;
  return true;
}

static bool arm_external_get(void *user, const char *path, int index, float *r_value)
{
  return ext_get(ext_target(static_cast<Backend::Impl *>(user)), path, index, r_value);
}
static bool arm_external_set(void *user, const char *path, int index, float value)
{
  return ext_set(ext_target(static_cast<Backend::Impl *>(user)), path, index, value);
}

/* PGDegGPencilCopy: deg_update_copy_on_write_datablock of the document for another frame's graph. */
static void *gp_copy_make(void *user)
{
  Backend::Impl *impl = static_cast<Backend::Impl *>(user);
  GPEvalCopy *c = new GPEvalCopy();
  c->gpd = impl->gpd;
  if (impl->gpd) {
    impl->stacks.resize(static_cast<size_t>(layer_total(impl->gpd)));
    LISTBASE_FOREACH (const bGPDlayer *, l, &impl->gpd->layers) {
      c->flag.push_back(l->flag);
      c->opacity.push_back(l->opacity);
    }
  }
  c->stacks = impl->stacks;
  c->revision = g_gp_data_revision;
  c->stack_revision = impl->stack_revision;
  c->doc_generation = impl->doc_generation;
  return c;
}
static void gp_copy_free(void *c) { delete static_cast<GPEvalCopy *>(c); }
static bool gp_copy_get(void *c, const char *path, int index, float *r_value)
{
  return ext_get(ext_target(static_cast<GPEvalCopy *>(c)), path, index, r_value);
}
static bool gp_copy_set(void *c, const char *path, int index, float value)
{
  return ext_set(ext_target(static_cast<GPEvalCopy *>(c)), path, index, value);
}

/* The evaluated GP data at `frame` (another frame's depsgraph), or null (the scene frame, no rig).
 * A copy made before an edit the depsgraph was not tagged with (strokes, layers, a modifier) is
 * dropped with every other frame's graph. */
static const std::vector<PGModEntry> *gp_copy_stack(const GPEvalCopy *c, int index, bool *r_hidden)
{
  if (!c || index < 0 || (size_t)index >= c->stacks.size()) return nullptr;
  *r_hidden = (c->flag[(size_t)index] & GP_LAYER_HIDE) != 0;
  return &c->stacks[(size_t)index];
}

static const GPEvalCopy *gp_copy_for_frame(Backend::Impl *impl, int frame)
{
  if (!impl->depsgraph || !impl->gpd) return nullptr;
  for (int pass = 0; pass < 2; pass++) {
    const GPEvalCopy *c = static_cast<const GPEvalCopy *>(pg_deg_gpencil_for_frame(impl->gpd, frame));
    if (!c || (c->revision == g_gp_data_revision && c->stack_revision == impl->stack_revision &&
               c->doc_generation == impl->doc_generation && c->flag.size() == (size_t)layer_total(impl->gpd)))
    {
      return c;
    }
    pg_deg_free_frames(impl->depsgraph);
  }
  return nullptr;
}

/* Scene frame changed: deg_evaluate_on_framechange (the action drives the pose). */
static void arm_frame_changed(Backend::Impl *impl)
{
  if (!impl->depsgraph) return;
  pg_deg_set_scene_frame(impl->depsgraph, impl->cfra);
  pg_deg_evaluate_on_framechange(impl->depsgraph, static_cast<float>(impl->cfra));
}

static void stroke_discard(Backend::Impl *impl)
{
  impl->stroke_open = false;
  impl->pending_points.clear();
  if (impl->gpd && impl->gpd->runtime.sbuffer) {
    impl->gpd->runtime.sbuffer = ED_gpencil_sbuffer_ensure(
        static_cast<tGPspoint *>(impl->gpd->runtime.sbuffer),
        &impl->gpd->runtime.sbuffer_size,
        &impl->gpd->runtime.sbuffer_used,
        true);
  }
}

/* An open Lasso Warp holds raw bGPDstroke* of the editing frame: put the points back. */
static void lattice_revert(Backend::Impl *impl)
{
  if (impl->lattice_points.empty()) return;
  for (const auto &p : impl->lattice_points) {
    p.gps->points[p.index].x = p.x;
    p.gps->points[p.index].y = p.y;
    BKE_gpencil_stroke_geometry_update(impl->gpd, p.gps);
  }
  impl->lattice_points.clear();
  BKE_gpencil_batch_cache_dirty_tag(impl->gpd);
  project_grease_gp_tag(impl->gpd);
}

/* The editing frame / layer is about to change: end what is bound to the old one. */
static void editing_ctx_changing(Backend::Impl *impl)
{
  stroke_discard(impl);
  lattice_revert(impl);
}

static void set_frame(Backend::Impl *impl, bGPDframe *frame)
{
  if (frame != impl->frame) editing_ctx_changing(impl);
  impl->frame = frame;
  if (frame && held_key_at(impl->layer, impl->cfra) != frame) {
    impl->cfra = frame->framenum;
  }
}

static bool history_restore_snapshot(Backend::Impl *impl, const MemFileUndoData *snapshot)
{
  if (!impl || !impl->gpd || !snapshot || !snapshot->data) {
    return false;
  }

  if (impl->gpu_initialized) {
    DRW_gpencil_batch_cache_free(impl->gpd);
  }

  // Duplicate first so an allocation failure leaves the live document intact.
  bGPdata *restored = memfile_read(snapshot);
  if (!restored) {
    return false;
  }
  impl->lattice_points.clear(); // the strokes it points at are about to be freed (no revert)
  std::memset(&restored->runtime, 0, sizeof(restored->runtime));

  BKE_gpencil_free_layers(&impl->gpd->layers);
  gp_materials_free(impl->gpd);
  BLI_listbase_clear(&impl->gpd->layers);

  history_copy_settings(snapshot->data, impl->gpd);
  impl->gpd->totcol = restored->mat ? restored->totcol : 0;
  BLI_freelistN(&impl->gpd->vertex_group_names);
  impl->gpd->vertex_group_names = restored->vertex_group_names;
  BLI_listbase_clear(&restored->vertex_group_names);
  impl->gpd->vertex_group_active_index = snapshot->data->vertex_group_active_index;
  impl->gpd->layers = restored->layers;
  impl->gpd->mat = restored->mat;
  BLI_listbase_clear(&restored->layers);
  restored->mat = nullptr;
  MEM_freeN(restored);
  BKE_gpencil_stats_update(impl->gpd);

  sync_active_layer(impl);
  set_frame(impl, impl->layer ? impl->layer->actframe : nullptr);
  impl->stroke = nullptr;
  impl->layer_created = impl->layer != nullptr;
  impl->frame_created = impl->frame != nullptr;
  stroke_discard(impl);
  impl->lattice_points.clear(); // its strokes were just freed
  impl->doc_generation = next_revision();
  impl->stacks = snapshot->stacks;
  impl->fx_stacks = snapshot->fx_stacks;
  impl->armature = snapshot->armature ? arm_share(pg_arm_dup(snapshot->armature.get())) : nullptr;
  arm_sync(impl);
  impl->stack_revision = next_revision();
  eval_cache_clear(impl);
  project_grease_gp_tag(impl->gpd);
  return true;
}


Backend::Backend() : impl_(new Impl()) {}

Backend::~Backend()
{
  shutdown();
  pg_transform_discard(impl_->xform);
  delete impl_;
}

/* ---- Undo types (BKE_undosys_type_from_context order; memfile last, the fallback) ---- */

static const MemFileUndoData *memfile_reference(const Backend::Impl *impl);

/* editarmature_undo.cc: armature Edit mode (ED_armature_edit / obedit is the armature). */
static bool armature_undosys_poll(void *C)
{
  const Backend::Impl *impl = static_cast<const Backend::Impl *>(C);
  return impl->armature && pg_arm_mode(impl->armature.get()) == PG_ARM_MODE_EDIT;
}
static bool armature_undosys_step_encode(void *C, pg_undo::UndoStep *us)
{
  Backend::Impl *impl = static_cast<Backend::Impl *>(C);
  auto d = std::make_shared<ArmatureUndoData>();
  d->armature = arm_share(pg_arm_dup(impl->armature.get()));
  if (!d->armature) return false;
  us->data_size = sizeof(PGArmature *) + 512 * size_t(pg_arm_bone_count(d->armature.get())); /* ~EditBone */
  us->data = d;
  return true;
}
static void armature_undosys_step_decode(void *C, pg_undo::UndoStep *us, int, bool)
{
  Backend::Impl *impl = static_cast<Backend::Impl *>(C);
  const auto *d = static_cast<const ArmatureUndoData *>(us->data.get());
  // undoarm_to_editarm: only the bones; the strokes stay as they are.
  impl->armature = arm_share(pg_arm_dup(d->armature.get()));
  pg_arm_set_mode(impl->armature.get(), PG_ARM_MODE_EDIT); /* ED_undo_object_editmode_restore_helper */
  arm_sync(impl);
  eval_cache_clear(impl);
  if (impl->gpd) project_grease_gp_tag(impl->gpd);
}
static void undosys_step_free(pg_undo::UndoStep *us) { us->data.reset(); }

/* memfile_undo.cc: object / pose / Grease Pencil modes. */
static bool memfile_undosys_step_encode(void *C, pg_undo::UndoStep *us)
{
  Backend::Impl *impl = static_cast<Backend::Impl *>(C);
  size_t size = 0;
  MemFileUndoData *d = memfile_write(impl->gpd, memfile_reference(impl), &size);
  if (!d) return false;
  d->stacks = impl->stacks;
  d->fx_stacks = impl->fx_stacks;
  if (impl->armature) d->armature = arm_share(pg_arm_dup(impl->armature.get()));
  us->data_size = size;
  us->data = std::shared_ptr<MemFileUndoData>(d);
  return true;
}
static void memfile_undosys_step_decode(void *C, pg_undo::UndoStep *us, int, bool)
{
  Backend::Impl *impl = static_cast<Backend::Impl *>(C);
  if (!history_restore_snapshot(impl, static_cast<const MemFileUndoData *>(us->data.get()))) {
    impl->last_error = "Legacy GP undo restore failed";
  }
}

static const pg_undo::UndoType BKE_UNDOSYS_TYPE_ARMATURE = {
    "Edit Armature", armature_undosys_poll, armature_undosys_step_encode, armature_undosys_step_decode,
    undosys_step_free, nullptr};
static const pg_undo::UndoType BKE_UNDOSYS_TYPE_MEMFILE = {
    "Global Undo", nullptr, memfile_undosys_step_encode, memfile_undosys_step_decode, undosys_step_free, nullptr};
static const std::vector<const pg_undo::UndoType *> g_undo_types = {&BKE_UNDOSYS_TYPE_ARMATURE,
                                                                     &BKE_UNDOSYS_TYPE_MEMFILE};

/* The memfile of the newest memfile step (the reference BLO_memfile_write compares against). */
static const MemFileUndoData *memfile_reference(const Backend::Impl *impl)
{
  const auto &steps = impl->undo_stack.steps;
  for (auto it = steps.rbegin(); it != steps.rend(); ++it) {
    if ((*it)->type == &BKE_UNDOSYS_TYPE_MEMFILE) return static_cast<const MemFileUndoData *>((*it)->data.get());
  }
  return nullptr;
}

bool Backend::history_reset()
{
  if (!impl_->gpd) {
    impl_->last_error = "document is not created";
    return false;
  }
  impl_->undo_stack.types = &g_undo_types;
  impl_->undo_stack.clear();
  // BKE_undosys_stack_init_from_main: the first step is the memfile "Original".
  if (!impl_->undo_stack.push_with_type(impl_, "Original", &BKE_UNDOSYS_TYPE_MEMFILE)) {
    impl_->last_error = "Legacy GP history snapshot allocation failed";
    return false;
  }
  return true;
}

bool Backend::history_record(const char *name)
{
  if (!impl_->gpd) {
    impl_->last_error = "document is not created";
    return false;
  }
  impl_->undo_stack.types = &g_undo_types;
  // ED_undo_push with U.undosteps = 32; U.undomemory is 0 (no limit) in Blender, 256 MB here so a
  // phone keeps the budget the old 4M-point snapshot limit gave.
  if (!impl_->undo_stack.push(impl_, name && *name ? name : "Edit", PG_UNDO_STEPS, PG_UNDO_MEMORY_MB)) {
    impl_->last_error = "Legacy GP history snapshot allocation failed";
    return false;
  }
  impl_->last_error.clear();
  return true;
}

bool Backend::history_undo()
{
  impl_->last_error.clear();
  return impl_->undo_stack.undo(impl_) && impl_->last_error.empty();
}

bool Backend::history_redo()
{
  impl_->last_error.clear();
  return impl_->undo_stack.redo(impl_) && impl_->last_error.empty();
}

bool Backend::history_jump(int index)
{
  impl_->last_error.clear();
  return impl_->undo_stack.load_from_index(impl_, index) && impl_->last_error.empty();
}

int Backend::history_undo_count() const
{
  return static_cast<int>(impl_->undo_stack.steps.size());
}

int Backend::history_active_index() const
{
  return impl_->undo_stack.index_of(impl_->undo_stack.step_active);
}

std::string Backend::history_step_name(int index) const
{
  const auto &steps = impl_->undo_stack.steps;
  return index >= 0 && index < int(steps.size()) ? steps[index]->name : std::string();
}

bool Backend::history_step_skip(int index) const
{
  const auto &steps = impl_->undo_stack.steps;
  return index >= 0 && index < int(steps.size()) && steps[index]->skip;
}

size_t Backend::history_memory() const
{
  return impl_->undo_stack.data_size_all();
}

bool Backend::history_can_undo() const
{
  return impl_->undo_stack.can_undo();
}

bool Backend::history_can_redo() const
{
  return impl_->undo_stack.can_redo();
}

bool Backend::initialize()
{
  if (impl_->initialized) {
    return true;
  }

  // The full Blender draw module normally installs these callbacks during
  // startup. Project Grease embeds only the legacy GP closure, so install
  // the two callbacks directly and keep Android independent of Blender Main/ID
  // ownership.
  BKE_gpencil_batch_cache_dirty_tag_cb = project_grease_gp_dirty_tag_callback;
  BKE_gpencil_batch_cache_free_cb = DRW_gpencil_batch_cache_free;

  if (!BKE_gpencil_batch_cache_dirty_tag_cb ||
      !BKE_gpencil_batch_cache_free_cb) {
    impl_->last_error = "legacy GP draw callbacks were not installed";
    return false;
  }

#ifndef __ANDROID__
  BKE_idtype_init();
  impl_->bmain = BKE_main_new();
  if (!impl_->bmain) {
    impl_->last_error = "BKE_main_new() failed";
    return false;
  }
#endif

  impl_->initialized = true;
  return true;
}

void Backend::shutdown()
{
  if (!impl_) {
    return;
  }
  pg_annot_free(impl_->annotations);
  impl_->annotations = nullptr;

  eval_cache_clear(impl_);
  impl_->stacks.clear();
  impl_->fx_stacks.clear();
  if (impl_->gpd) pg_arm_register(impl_->gpd, nullptr);
  impl_->armature.reset();
  pg_deg_free(impl_->depsgraph);
  impl_->depsgraph = nullptr;

  // Android does not create a Blender Main/ID database. Free the minimal
  // legacy GP containers directly after releasing their GPU cache.
#ifdef __ANDROID__
  if (impl_->gpd) {
    if (impl_->gpu_initialized) {
      DRW_gpencil_batch_cache_free(impl_->gpd);
    }
    for (bGPDlayer *layer = static_cast<bGPDlayer *>(impl_->gpd->layers.first);
         layer != nullptr;) {
      bGPDlayer *next_layer = layer->next;
      for (bGPDframe *frame = static_cast<bGPDframe *>(layer->frames.first);
           frame != nullptr;) {
        bGPDframe *next_frame = frame->next;
        for (bGPDstroke *stroke = static_cast<bGPDstroke *>(frame->strokes.first);
             stroke != nullptr;) {
          bGPDstroke *next_stroke = stroke->next;
          BKE_gpencil_free_stroke(stroke); /* also frees dvert[].dw and editcurve->curve_points */
          stroke = next_stroke;
        }
        MEM_freeN(frame);
        frame = next_frame;
      }
      BKE_gpencil_free_layer_masks(layer);
      MEM_freeN(layer);
      layer = next_layer;
    }
    gp_materials_free(impl_->gpd);
    BLI_freelistN(&impl_->gpd->vertex_group_names);
    MEM_SAFE_FREE(impl_->gpd->runtime.sbuffer); /* paint buffer is not part of the layers */
    MEM_freeN(impl_->gpd);
    impl_->gpd = nullptr;
  }
#else
  // Legacy GP ID destruction can release GPU batches, so free Main while the
  // desktop proof context is still available.
  if (impl_->bmain) {
    BKE_main_free(impl_->bmain);
    impl_->bmain = nullptr;
  }
#endif

  impl_->stroke = nullptr;
  impl_->frame = nullptr;
  impl_->layer = nullptr;
  impl_->gpd = nullptr;
  impl_->doc_generation = next_revision();
  impl_->lattice_points.clear();
  impl_->stroke_open = false;
  impl_->frame_created = false;
  impl_->layer_created = false;
  impl_->document_created = false;
  impl_->pending_points.clear();
  impl_->undo_stack.clear();

#ifndef __ANDROID__
  if (impl_->gpu_initialized) {
    if (impl_->gpu_frame_active) {
      GPU_context_end_frame(impl_->gpu_context);
      impl_->gpu_frame_active = false;
    }

    GPU_exit();
    GPU_context_discard(impl_->gpu_context);
    impl_->gpu_context = nullptr;

    if (!impl_->gpu_external_context) {
      GHOST_ReleaseOpenGLContext(impl_->ghost_context);
      GHOST_DisposeOpenGLContext(impl_->ghost_system, impl_->ghost_context);
      GHOST_DisposeSystem(impl_->ghost_system);
    }

    impl_->ghost_context = nullptr;
    impl_->ghost_system = nullptr;
    impl_->gpu_external_context = false;
    impl_->gpu_initialized = false;
  }
#else
  impl_->gpu_initialized = false;
  impl_->gpu_external_context = false;
#endif

  impl_->initialized = false;
}

bool Backend::reset_document()
{
  if (!impl_->initialized) {
    impl_->last_error = "backend is not initialized";
    return false;
  }

  if (impl_->stroke_open) {
    cancel_stroke();
  }
  eval_cache_clear(impl_);
  impl_->stacks.clear();
  impl_->fx_stacks.clear();
  if (impl_->gpd) pg_arm_register(impl_->gpd, nullptr);
  impl_->armature.reset(); /* a new document starts without a rig */
  if (impl_->depsgraph) pg_deg_set_rig(impl_->depsgraph, nullptr, false);
  impl_->stack_revision = next_revision();
  pg_annot_free(impl_->annotations); /* a new document starts without annotations */
  impl_->annotations = nullptr;
  if (impl_->gpd) {
    if (impl_->gpu_initialized) {
      DRW_gpencil_batch_cache_free(impl_->gpd);
    }
#ifdef __ANDROID__
    for (bGPDlayer *layer = static_cast<bGPDlayer *>(impl_->gpd->layers.first);
         layer;) {
      bGPDlayer *next_layer = layer->next;
      for (bGPDframe *frame = static_cast<bGPDframe *>(layer->frames.first);
           frame;) {
        bGPDframe *next_frame = frame->next;
        for (bGPDstroke *stroke = static_cast<bGPDstroke *>(frame->strokes.first);
             stroke;) {
          bGPDstroke *next_stroke = stroke->next;
          BKE_gpencil_free_stroke(stroke); /* also frees dvert[].dw and editcurve->curve_points */
          stroke = next_stroke;
        }
        MEM_freeN(frame);
        frame = next_frame;
      }
      BKE_gpencil_free_layer_masks(layer);
      MEM_freeN(layer);
      layer = next_layer;
    }
    gp_materials_free(impl_->gpd);
    BLI_freelistN(&impl_->gpd->vertex_group_names);
    MEM_SAFE_FREE(impl_->gpd->runtime.sbuffer); /* paint buffer is not part of the layers */
    MEM_freeN(impl_->gpd);
#else
    if (impl_->bmain) {
      /* The desktop proof path owns the GP ID through Main. */
      BKE_gpencil_data_free(impl_->gpd);
    }
#endif
    impl_->gpd = nullptr;
  }

  impl_->doc_generation = next_revision();
  impl_->lattice_points.clear(); // the freed document's strokes
  impl_->layer = nullptr;
  impl_->frame = nullptr;
  impl_->stroke = nullptr;
  impl_->document_created = false;
  impl_->layer_created = false;
  impl_->frame_created = false;
  impl_->stroke_open = false;
  impl_->pending_points.clear();
  impl_->undo_stack.clear();

  if (!create_document() || !create_layer("Layer 1") || !create_frame(1)) {
    return false;
  }
  impl_->last_error.clear();
  return true;
}

bool Backend::create_document() {
  if (!impl_->initialized) {
    impl_->last_error = "backend is not initialized";
    return false;
  }
#ifdef __ANDROID__
  // Android deliberately avoids BKE_lib_id/BKE_main. This is still the real
  // Blender legacy bGPdata layout; only the ownership wrapper is minimal.
  impl_->gpd = static_cast<bGPdata *>(MEM_callocN(sizeof(bGPdata), "Project Grease Android GP"));
  if (!impl_->gpd) {
    impl_->last_error = "Android bGPdata allocation failed";
    return false;
  }
  // Onion skinning starts off (the editor's onion switch); GP_DATA_SHOW_ONIONSKINS is the overlay
  // toggle, GP_LAYER_ONIONSKIN (on for new layers, BKE_gpencil_layer_addnew) the per-layer one.
  impl_->gpd->flag = GP_DATA_DISPINFO | GP_DATA_EXPAND | GP_DATA_VIEWALIGN |
                     GP_DATA_CURVE_ADAPTIVE_RESOLUTION;
  impl_->gpd->line_color[0] = 0.6f;
  impl_->gpd->line_color[1] = 0.6f;
  impl_->gpd->line_color[2] = 0.6f;
  impl_->gpd->line_color[3] = 0.5f;
  impl_->gpd->pixfactor = GP_DEFAULT_PIX_FACTOR;
  impl_->gpd->onion_keytype = -1;
  impl_->gpd->onion_flag = GP_ONION_GHOST_PREVCOL | GP_ONION_GHOST_NEXTCOL |
                           GP_ONION_FADE;
  impl_->gpd->onion_mode = GP_ONION_MODE_RELATIVE;
  impl_->gpd->onion_factor = 0.5f;
  impl_->gpd->gstep = 1;
  impl_->gpd->gstep_next = 1;
#else
  if (!impl_->bmain) {
    impl_->last_error = "backend is not initialized";
    return false;
  }
  impl_->gpd = BKE_gpencil_data_addnew(impl_->bmain, "Project Grease");
#endif
  if (!impl_->gpd) {
    impl_->last_error = "BKE_gpencil_data_addnew() failed";
    return false;
  }
  if (!gp_material_ensure_slot(impl_->gpd, 0)) {
    impl_->last_error = "Legacy GP material slot allocation failed";
    return false;
  }
  if (!impl_->annotations) {
    impl_->annotations = pg_annot_create();
  }
  impl_->document_created = true;
  return true;
}

bool Backend::create_layer(const char *name) {
  if (!impl_->document_created || !impl_->gpd) {
    impl_->last_error = "document is not created"; return false;
  }
  const char *layer_name = (name && name[0]) ? name : "GP_Layer";
  /* Use Blender 3.6.23's actual Legacy GP layer constructor on Android too.
   * Android is only the host; it does not recreate layer semantics. */
  impl_->layer = BKE_gpencil_layer_addnew(impl_->gpd, layer_name, true, false);
  if (!impl_->layer) {
    impl_->last_error = "BKE_gpencil_layer_addnew() failed"; return false;
  }
  impl_->layer_created = true;
  impl_->stacks.resize(static_cast<size_t>(layer_total(impl_->gpd))); /* the new layer's stack is empty */
  impl_->fx_stacks.resize(static_cast<size_t>(layer_total(impl_->gpd)));
  return true;
}

bool Backend::create_frame(int frame_number) {
  if (!impl_->layer_created || !impl_->layer || frame_number < 1) {
    impl_->last_error = "invalid layer/frame";
    return false;
  }
  if (BKE_gpencil_layer_frame_find(impl_->layer, frame_number)) {
    impl_->last_error = "frame already exists";
    return false;
  }
  set_frame(impl_, BKE_gpencil_frame_addnew(impl_->layer, frame_number));
  if (!impl_->frame) {
    impl_->last_error = "BKE_gpencil_frame_addnew() failed";
    return false;
  }
  impl_->layer->actframe = impl_->frame;
  impl_->frame_created = true;
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}


bool Backend::select_layer(int index) {
  if (!impl_->document_created || !impl_->gpd || index < 0) {
    impl_->last_error = "invalid layer selection";
    return false;
  }

  int current = 0;
  for (bGPDlayer *layer = static_cast<bGPDlayer *>(impl_->gpd->layers.first);
       layer != nullptr;
       layer = layer->next, ++current) {
    if (current == index) {
      if (impl_->layer != layer) editing_ctx_changing(impl_); // open stroke / warp belong to the old layer
      set_active_layer(impl_, layer);
      // Keep the key held at the playhead (select_frame_or_hold) so drawing/render keep working
      // after a layer switch; none held (playhead before the first key) leaves no editing frame.
      set_frame(impl_, held_key_at(layer, impl_->cfra));
      if (impl_->frame) layer->actframe = impl_->frame;
      impl_->stroke = nullptr;
      impl_->layer_created = true;
      impl_->frame_created = impl_->frame != nullptr;
      impl_->last_error.clear();
      return true;
    }
  }

  impl_->last_error = "layer index out of range";
  return false;
}

// Selected points of the active frame through a 3x3 projective matrix (row major, canvas units):
// shear (TFM_SHEAR) is its affine case; the perspective (keystone) of the lasso is the general one.
bool Backend::transform_selected_points(const float m[9])
{
  if (!impl_->frame || !m) return false;
  for (int i = 0; i < 9; i++) if (!std::isfinite(m[i])) return false;
  bool any = false;
  LISTBASE_FOREACH (bGPDstroke *, gps, &impl_->frame->strokes) {
    bool changed = false;
    for (int i = 0; i < gps->totpoints; i++) {
      bGPDspoint &pt = gps->points[i];
      if (!(pt.flag & GP_SPOINT_SELECT)) continue;
      const float w = m[6] * pt.x + m[7] * pt.y + m[8];
      if (std::fabs(w) < 1e-6f) continue;
      const float x = (m[0] * pt.x + m[1] * pt.y + m[2]) / w;
      const float y = (m[3] * pt.x + m[4] * pt.y + m[5]) / w;
      pt.x = x;
      pt.y = y;
      changed = true;
    }
    if (changed) {
      BKE_gpencil_stroke_geometry_update(impl_->gpd, gps);
      any = true;
    }
  }
  if (any) {
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
  }
  return any;
}

bool Backend::lattice_begin(float r_bounds[4])
{
  impl_->lattice_points.clear();
  if (!r_bounds || !selected_points_bounds(impl_->lattice_bounds)) return false;
  LISTBASE_FOREACH (bGPDstroke *, gps, &impl_->frame->strokes) {
    for (int i = 0; i < gps->totpoints; i++) {
      const bGPDspoint &pt = gps->points[i];
      if (pt.flag & GP_SPOINT_SELECT) impl_->lattice_points.push_back({gps, i, pt.x, pt.y});
    }
  }
  std::memcpy(r_bounds, impl_->lattice_bounds, sizeof(impl_->lattice_bounds));
  return !impl_->lattice_points.empty();
}

void Backend::lattice_tag()
{
  bGPDstroke *last = nullptr;
  for (const auto &p : impl_->lattice_points) {
    if (p.gps != last) BKE_gpencil_stroke_geometry_update(impl_->gpd, p.gps);
    last = p.gps;
  }
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
}

bool Backend::lattice_update(int nu, int nv, const float *ctrl, int interp)
{
  auto &pts = impl_->lattice_points;
  if (pts.empty() || !ctrl) return false;
  for (int k = 0; k < 2 * nu * nv && nu > 0 && nv > 0; k++) if (!std::isfinite(ctrl[k])) return false;
  std::vector<float> xy(pts.size() * 2);
  for (size_t k = 0; k < pts.size(); k++) { xy[2 * k] = pts[k].x; xy[2 * k + 1] = pts[k].y; }
  if (!pg_lattice_deform_points(xy.data(), int(pts.size()), impl_->lattice_bounds, nu, nv, ctrl, interp))
    return false;
  for (size_t k = 0; k < pts.size(); k++) {
    bGPDspoint &pt = pts[k].gps->points[pts[k].index];
    pt.x = xy[2 * k];
    pt.y = xy[2 * k + 1];
  }
  lattice_tag();
  return true;
}

bool Backend::lattice_active() const { return !impl_->lattice_points.empty(); }

bool Backend::modal_confirm()
{
  if (transform_active()) {
    transform_end(false);
    return true;
  }
  if (impl_->lattice_points.empty()) return false;
  lattice_end(true);
  return true;
}

void Backend::lattice_end(bool keep)
{
  if (!keep && !impl_->lattice_points.empty()) {
    for (const auto &p : impl_->lattice_points) {
      p.gps->points[p.index].x = p.x;
      p.gps->points[p.index].y = p.y;
    }
    lattice_tag();
  }
  impl_->lattice_points.clear();
}

// ---- stroke transform (project_grease_transform.c) ----
static bool xform_stale(Backend::Impl *impl)
{
  if (impl->xform && impl->xform_generation != impl->doc_generation) {
    pg_transform_discard(impl->xform); // its strokes were freed (undo / new document)
    impl->xform = nullptr;
  }
  return impl->xform == nullptr;
}

bool Backend::transform_begin(int mode, const void *opts)
{
  transform_end(false);
  if (!impl_->gpd || !opts) return false;
  impl_->xform = pg_transform_begin(impl_->gpd, mode, static_cast<const PGTransformOptions *>(opts));
  impl_->xform_generation = impl_->doc_generation;
  return impl_->xform != nullptr;
}

bool Backend::transform_update(const float values[2])
{
  if (xform_stale(impl_) || !pg_transform_apply(impl_->xform, values)) return false;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::transform_update_ex(const float values[3], int input)
{
  if (xform_stale(impl_) || !pg_transform_apply_ex(impl_->xform, values, input)) return false;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::transform_constraint(int axes, int orient)
{
  if (xform_stale(impl_) || !pg_transform_set_constraint(impl_->xform, axes, orient)) return false;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::transform_numinput(int key, char *text, int text_len)
{
  if (xform_stale(impl_)) return false;
  const bool used = pg_transform_numinput(impl_->xform, key, text, text_len) != 0;
  project_grease_gp_tag(impl_->gpd);
  return used;
}

void Backend::transform_end(bool cancel)
{
  if (xform_stale(impl_)) return;
  pg_transform_end(impl_->xform, cancel ? 1 : 0);
  impl_->xform = nullptr;
  project_grease_gp_tag(impl_->gpd);
}

bool Backend::transform_active() const { return !xform_stale(impl_); }

bool Backend::selected_points_bounds(float r_bounds[4]) const
{
  if (!impl_->frame || !r_bounds) return false;
  bool any = false;
  LISTBASE_FOREACH (const bGPDstroke *, gps, &impl_->frame->strokes) {
    for (int i = 0; i < gps->totpoints; i++) {
      const bGPDspoint &pt = gps->points[i];
      if (!(pt.flag & GP_SPOINT_SELECT)) continue;
      if (!any) { r_bounds[0] = r_bounds[2] = pt.x; r_bounds[1] = r_bounds[3] = pt.y; any = true; }
      r_bounds[0] = std::min(r_bounds[0], pt.x); r_bounds[1] = std::min(r_bounds[1], pt.y);
      r_bounds[2] = std::max(r_bounds[2], pt.x); r_bounds[3] = std::max(r_bounds[3], pt.y);
    }
  }
  return any;
}

int Backend::active_layer_index() const
{
  if (!impl_->gpd || !impl_->layer) return -1;
  int i = 0;
  for (bGPDlayer *layer = static_cast<bGPDlayer *>(impl_->gpd->layers.first); layer; layer = layer->next, ++i) {
    if (layer == impl_->layer) return i;
  }
  return -1;
}

int Backend::layer_count() const {
  if (!impl_->gpd) {
    return 0;
  }

  int count = 0;
  for (bGPDlayer *layer = static_cast<bGPDlayer *>(impl_->gpd->layers.first);
       layer != nullptr;
       layer = layer->next) {
    ++count;
  }
  return count;
}

static bGPDlayer *layer_at(bGPdata *gpd, int index)
{
  if (!gpd || index < 0) return nullptr;
  int i = 0;
  for (bGPDlayer *layer = static_cast<bGPDlayer *>(gpd->layers.first);
       layer; layer = layer->next, ++i) {
    if (i == index) return layer;
  }
  return nullptr;
}

bool Backend::set_layer_visibility(int index, bool visible)
{
  bGPDlayer *layer = layer_at(impl_->gpd, index);
  if (!layer) { impl_->last_error = "layer index out of range"; return false; }
  if (visible) layer->flag &= ~GP_LAYER_HIDE;
  else layer->flag |= GP_LAYER_HIDE;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::set_layer_locked(int index, bool locked)
{
  bGPDlayer *layer = layer_at(impl_->gpd, index);
  if (!layer) { impl_->last_error = "layer index out of range"; return false; }
  if (locked) layer->flag |= GP_LAYER_LOCKED;
  else layer->flag &= ~GP_LAYER_LOCKED;
  return true;
}

bool Backend::move_layer(int from_index, int to_index)
{
  if (!impl_->gpd || from_index < 0 || to_index < 0 ||
      from_index >= layer_count() || to_index >= layer_count()) {
    impl_->last_error = "layer move index out of range"; return false;
  }
  if (!BLI_listbase_move_index(&impl_->gpd->layers, from_index, to_index)) return false;
  if (layer_stack(impl_, from_index) != nullptr) {
    std::vector<PGModEntry> moved = std::move(impl_->stacks[static_cast<size_t>(from_index)]);
    impl_->stacks.erase(impl_->stacks.begin() + from_index);
    impl_->stacks.insert(impl_->stacks.begin() + to_index, std::move(moved));
  }
  if (layer_fx(impl_, from_index) != nullptr) {
    std::vector<PGFxEntry> moved = std::move(impl_->fx_stacks[static_cast<size_t>(from_index)]);
    impl_->fx_stacks.erase(impl_->fx_stacks.begin() + from_index);
    impl_->fx_stacks.insert(impl_->fx_stacks.begin() + to_index, std::move(moved));
  }
  impl_->stack_revision = next_revision();
  set_active_layer(impl_, layer_at(impl_->gpd, to_index));
  set_frame(impl_, impl_->layer ? impl_->layer->actframe : nullptr);
  impl_->frame_created = impl_->frame != nullptr;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::duplicate_layer(int index)
{
  bGPDlayer *source = layer_at(impl_->gpd, index);
  if (!source) { impl_->last_error = "layer index out of range"; return false; }
  bGPDlayer *copy = BKE_gpencil_layer_duplicate(source, true, true);
  if (!copy) { impl_->last_error = "BKE_gpencil_layer_duplicate() failed"; return false; }
  const std::vector<PGModEntry> source_stack =
      layer_stack(impl_, index) ? impl_->stacks[static_cast<size_t>(index)] : std::vector<PGModEntry>();
  const std::vector<PGFxEntry> source_fx =
      layer_fx(impl_, index) ? impl_->fx_stacks[static_cast<size_t>(index)] : std::vector<PGFxEntry>();
  BLI_addtail(&impl_->gpd->layers, copy);
  impl_->stacks.resize(static_cast<size_t>(layer_total(impl_->gpd)) - 1);
  impl_->stacks.push_back(source_stack); /* a duplicated layer keeps its modifiers */
  impl_->fx_stacks.resize(static_cast<size_t>(layer_total(impl_->gpd)) - 1);
  impl_->fx_stacks.push_back(source_fx);  /* ... and its effects */
  impl_->stack_revision = next_revision();
  set_active_layer(impl_, copy);
  set_frame(impl_, copy->actframe);
  impl_->layer_created = true;
  impl_->frame_created = impl_->frame != nullptr;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

// Effects are the drawing's (Blender's object stack, kept on the bottom layer's slot): a removed
// layer's effects stay, on the slot that is the bottom one afterwards.
void Backend::keep_drawing_fx(int index)
{
  std::vector<PGFxEntry> removed = std::move(impl_->fx_stacks[static_cast<size_t>(index)]);
  impl_->fx_stacks.erase(impl_->fx_stacks.begin() + index);
  if (removed.empty() || impl_->fx_stacks.empty()) return;
  std::vector<PGFxEntry> &bottom = impl_->fx_stacks.front();
  if (index == 0) bottom.insert(bottom.begin(), removed.begin(), removed.end());
  else bottom.insert(bottom.end(), removed.begin(), removed.end());
}

bool Backend::delete_layer(int index)
{
  bGPDlayer *layer = layer_at(impl_->gpd, index);
  if (!layer) { impl_->last_error = "layer index out of range"; return false; }
  if (layer_count() <= 1) { impl_->last_error = "cannot delete final layer"; return false; }
  if (layer_stack(impl_, index) != nullptr) {
    impl_->stacks.erase(impl_->stacks.begin() + index);
  }
  if (layer_fx(impl_, index) != nullptr) {
    keep_drawing_fx(index);
  }
  impl_->stack_revision = next_revision();
  editing_ctx_changing(impl_); // revert warp points / discard open stroke before the layer is freed
  BKE_gpencil_layer_delete(impl_->gpd, layer);
  sync_active_layer(impl_); /* the flag, not "the first layer": the active layer stays when another one is deleted */
  set_frame(impl_, impl_->layer ? impl_->layer->actframe : nullptr);
  impl_->layer_created = impl_->layer != nullptr;
  impl_->frame_created = impl_->frame != nullptr;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::merge_layer_down()
{
  if (!impl_->gpd || !impl_->layer) { impl_->last_error = "no active layer"; return false; }
  int index = 0;
  for (bGPDlayer *l = static_cast<bGPDlayer *>(impl_->gpd->layers.first); l && l != impl_->layer; l = l->next) index++;
  if (index == 0) { impl_->last_error = "no layer below"; return false; }
  bGPDlayer *below = nullptr;
  if (!pg_gp_layer_merge_down(impl_->gpd, impl_->layer, &below) || below == nullptr) {
    impl_->last_error = "layer merge failed";
    return false;
  }
  /* the merged layer is gone: drop its modifier / effect lists (Blender merges the strokes only) */
  if (layer_stack(impl_, index) != nullptr) impl_->stacks.erase(impl_->stacks.begin() + index);
  if (layer_fx(impl_, index) != nullptr) keep_drawing_fx(index);
  impl_->stack_revision = next_revision();
  eval_cache_clear(impl_);
  set_active_layer(impl_, below);
  set_frame(impl_, below->actframe);
  impl_->stroke = nullptr;
  impl_->layer_created = true;
  impl_->frame_created = impl_->frame != nullptr;
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::rename_layer(int index, const char* name)
{
  bGPDlayer *layer = layer_at(impl_->gpd, index);
  if (!layer || !name || !name[0]) { impl_->last_error = "invalid layer rename"; return false; }
  char old_name[sizeof(layer->info)];
  std::memcpy(old_name, layer->info, sizeof(old_name));
  std::strncpy(layer->info, name, sizeof(layer->info) - 1);
  layer->info[sizeof(layer->info) - 1] = '\0';
  /* Masks refer to layers by name: follow the rename. */
  LISTBASE_FOREACH (bGPDlayer *, other, &impl_->gpd->layers) {
    LISTBASE_FOREACH (bGPDlayer_Mask *, mask, &other->mask_layers) {
      if (std::strncmp(mask->name, old_name, sizeof(mask->name)) == 0) {
        std::strncpy(mask->name, layer->info, sizeof(mask->name) - 1);
        mask->name[sizeof(mask->name) - 1] = '\0';
      }
    }
  }
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::select_frame(int frame_number) {
  if (!impl_->layer) {
    impl_->last_error = "layer is not selected";
    return false;
  }

  for (bGPDframe *frame =
           static_cast<bGPDframe *>(impl_->layer->frames.first);
       frame != nullptr;
       frame = frame->next) {
    if (frame->framenum == frame_number) {
      if (frame != impl_->frame) editing_ctx_changing(impl_);
      impl_->frame = frame;
      impl_->cfra = frame_number;
      impl_->layer->actframe = frame;
      arm_frame_changed(impl_);
      impl_->stroke = nullptr;
      impl_->frame_created = true;
      impl_->last_error.clear();
      return true;
    }
  }

  impl_->last_error = "frame number not found on selected layer";
  return false;
}

bool Backend::select_frame_or_hold(int frame_number)
{
  if (!impl_->layer || frame_number < 1) {
    impl_->last_error = "invalid playback frame";
    return false;
  }
  bGPDframe *frame = BKE_gpencil_layer_frame_get(
      impl_->layer, frame_number, GP_GETFRAME_USE_PREV);
  if (!frame) {
    impl_->last_error = "no preceding frame";
    return false;
  }
  if (frame != impl_->frame) editing_ctx_changing(impl_);
  impl_->frame = frame;
  impl_->cfra = frame_number;
  arm_frame_changed(impl_);
  impl_->layer->actframe = frame;
  impl_->stroke = nullptr;
  impl_->frame_created = true;
  impl_->last_error.clear();
  return true;
}

int Backend::frame_count() const {
  if (!impl_->layer) {
    return 0;
  }

  int count = 0;
  for (bGPDframe *frame =
           static_cast<bGPDframe *>(impl_->layer->frames.first);
       frame != nullptr;
       frame = frame->next) {
    ++count;
  }
  return count;
}

int Backend::frame_numbers(int *out_frames, int capacity) const
{
  if (!impl_->layer || !out_frames || capacity <= 0) return 0;
  int count = 0;
  for (bGPDframe *frame = static_cast<bGPDframe *>(impl_->layer->frames.first);
       frame != nullptr && count < capacity;
       frame = frame->next) {
    out_frames[count++] = frame->framenum;
  }
  return count;
}

bool Backend::interpolate_frame(int source_frame, int target_frame, int result_frame, float factor,
                                int easing_type, int easing_mode)
{
  if (!impl_->layer || source_frame < 1 || target_frame < 1 || result_frame < 1 ||
      result_frame == source_frame || result_frame == target_frame) {
    impl_->last_error = "invalid interpolation frame parameters";
    return false;
  }
  bGPDframe *source = BKE_gpencil_layer_frame_find(impl_->layer, source_frame);
  bGPDframe *target = BKE_gpencil_layer_frame_find(impl_->layer, target_frame);
  if (!source || !target) {
    impl_->last_error = "interpolation source/target frame not found";
    return false;
  }
  if (BKE_gpencil_layer_frame_find(impl_->layer, result_frame)) {
    impl_->last_error = "interpolation result frame already exists";
    return false;
  }
  if (factor < 0.0f || factor > 1.0f) {
    impl_->last_error = "interpolation factor must be in range 0..1";
    return false;
  }

  /* Blender's default "back" overshoot (BLI_easing_back_ease_*: 1.70158). */
  factor = pg_gp_interpolate_easing(easing_type, easing_mode, factor, 1.70158f);

  bGPDframe *result = BKE_gpencil_frame_duplicate(source, true);
  if (!result) {
    impl_->last_error = "BKE_gpencil_frame_duplicate() failed for interpolation";
    return false;
  }
  result->framenum = result_frame;

  /* Strokes are paired by index (gpencil_interpolate.c pairs gps_from/gps_to the same way); a pair
   * with different point counts is resampled to the larger count (pg_gp_interpolate_strokes, which
   * uses BKE_gpencil_stroke_uniform_subdivide) instead of failing the whole frame. Strokes without a
   * partner are not interpolated (dropped from the in-between, as Blender skips them). */
  bGPDstroke *rs = static_cast<bGPDstroke *>(result->strokes.first);
  bGPDstroke *ts = static_cast<bGPDstroke *>(target->strokes.first);
  for (; rs && ts; ts = ts->next) {
    if (rs->totpoints != ts->totpoints) {
      bGPDstroke *mixed = pg_gp_interpolate_strokes(impl_->gpd, rs, ts, factor);
      if (!mixed) {
        BKE_gpencil_free_strokes(result);
        MEM_freeN(result);
        impl_->last_error = "interpolation of strokes with different point counts failed";
        return false;
      }
      BLI_insertlinkafter(&result->strokes, rs, mixed);
      BLI_remlink(&result->strokes, rs);
      BKE_gpencil_free_stroke(rs);
      rs = mixed->next;
      continue;
    }
    for (int i = 0; i < rs->totpoints; ++i) {
      const bGPDspoint &a = rs->points[i];
      const bGPDspoint &b = ts->points[i];
      bGPDspoint &p = rs->points[i];
      p.x = a.x + (b.x - a.x) * factor;
      p.y = a.y + (b.y - a.y) * factor;
      p.z = a.z + (b.z - a.z) * factor;
      p.pressure = a.pressure + (b.pressure - a.pressure) * factor;
      p.strength = a.strength + (b.strength - a.strength) * factor;
      p.time = a.time + (b.time - a.time) * factor;
      p.uv_fac = a.uv_fac + (b.uv_fac - a.uv_fac) * factor;
      p.uv_rot = a.uv_rot + (b.uv_rot - a.uv_rot) * factor;
    }
    rs = rs->next;
  }
  while (rs) { /* source strokes without a partner in the target frame */
    bGPDstroke *next = rs->next;
    BLI_remlink(&result->strokes, rs);
    BKE_gpencil_free_stroke(rs);
    rs = next;
  }
  BLI_addtail(&impl_->layer->frames, result);
  BKE_gpencil_layer_frames_sort(impl_->layer, nullptr);
  impl_->layer->actframe = result;
  set_frame(impl_, result);
  impl_->frame_created = true;
  impl_->stroke = nullptr;
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::set_multiframe_editing(bool enabled)
{
  if (!impl_->gpd) {
    impl_->last_error = "document is not created";
    return false;
  }
  /* Only a real change of the switch selects / deselects the frames: the editor re-pushes its value
   * after every undo / redo / load, and doing the frame loop then wiped the timeline selection
   * (GP_FRAME_SELECT, restored by the snapshot) every time. */
  const bool was = (impl_->gpd->flag & GP_DATA_STROKE_MULTIEDIT) != 0;
  if (was == enabled) {
    return true;
  }
  if (enabled) {
    impl_->gpd->flag |= GP_DATA_STROKE_MULTIEDIT;
    if (impl_->layer) {
      for (bGPDframe *frame = static_cast<bGPDframe *>(impl_->layer->frames.first); frame; frame = frame->next) {
        frame->flag |= GP_FRAME_SELECT;
      }
    }
  }
  else {
    impl_->gpd->flag &= ~GP_DATA_STROKE_MULTIEDIT;
    if (impl_->layer) {
      for (bGPDframe *frame = static_cast<bGPDframe *>(impl_->layer->frames.first); frame; frame = frame->next) {
        frame->flag &= ~GP_FRAME_SELECT;
      }
    }
  }
  project_grease_gp_tag(impl_->gpd);
  return true;
}

int Backend::frame_end() const
{
  if (!impl_->layer) return 1;
  int end_frame = 1;
  for (bGPDframe *frame = static_cast<bGPDframe *>(impl_->layer->frames.first);
       frame; frame = frame->next) {
    end_frame = std::max(end_frame, frame->framenum);
  }
  return end_frame;
}

bool Backend::duplicate_frame(int source_frame, int target_frame)
{
  if (!impl_->layer || source_frame < 1 || target_frame < 1) {
    impl_->last_error = "invalid frame duplication";
    return false;
  }
  bGPDframe *source = BKE_gpencil_layer_frame_find(impl_->layer, source_frame);
  if (!source) {
    impl_->last_error = "source frame not found";
    return false;
  }
  if (BKE_gpencil_layer_frame_find(impl_->layer, target_frame)) {
    impl_->last_error = "target frame already exists";
    return false;
  }
  bGPDframe *copy = BKE_gpencil_frame_duplicate(source, true);
  if (!copy) {
    impl_->last_error = "BKE_gpencil_frame_duplicate() failed";
    return false;
  }
  copy->framenum = target_frame;
  BLI_addtail(&impl_->layer->frames, copy);
  BKE_gpencil_layer_frames_sort(impl_->layer, nullptr);
  impl_->layer->actframe = copy;
  set_frame(impl_, copy);
  impl_->frame_created = true;
  impl_->stroke = nullptr;
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}


bool Backend::delete_frame(int frame_number)
{
  if (!impl_->layer) {
    impl_->last_error = "layer is not selected";
    return false;
  }
  bGPDframe *target = BKE_gpencil_layer_frame_find(impl_->layer, frame_number);
  if (!target) {
    impl_->last_error = "frame number not found";
    return false;
  }
  // BKE_gpencil_layer_frame_delete() returns whether strokes were freed, not whether the frame
  // went away: an empty keyframe is deleted too, so its result is not a failure.
  editing_ctx_changing(impl_); // before the frame (and its strokes) can be freed
  BKE_gpencil_layer_frame_delete(impl_->layer, target);
  set_frame(impl_, static_cast<bGPDframe *>(impl_->layer->frames.first));
  impl_->layer->actframe = impl_->frame;
  impl_->frame_created = impl_->frame != nullptr;
  impl_->stroke = nullptr;
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}


int Backend::stroke_count() const {
  if (!impl_->frame) {
    return 0;
  }

  int count = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    ++count;
  }
  return count;
}

int Backend::point_count() const {
  if (!impl_->frame) {
    return 0;
  }

  int count = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    count += stroke->totpoints;
  }
  return count;
}

int Backend::frame_selected_point_count() const {
  if (!impl_->frame) {
    return 0;
  }
  int count = 0;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first); stroke != nullptr;
       stroke = stroke->next) {
    for (int i = 0; i < stroke->totpoints; i++) {
      if (stroke->points[i].flag & GP_SPOINT_SELECT) count++;
    }
  }
  return count;
}

/* Moves the stroke at [from] so it sits at index [to] of the active frame (draw order). */
bool Backend::move_stroke(int from, int to)
{
  if (!impl_->frame) return false;
  ListBase *lb = &impl_->frame->strokes;
  bGPDstroke *s = static_cast<bGPDstroke *>(BLI_findlink(lb, from));
  if (!s || to < 0) return false;
  if (from == to) return true;
  BLI_remlink(lb, s);
  bGPDstroke *at = static_cast<bGPDstroke *>(BLI_findlink(lb, to));
  if (at) BLI_insertlinkbefore(lb, at, s); else BLI_addtail(lb, s);
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::stroke_selected(int index) const
{
  if (!impl_->frame || index < 0) return false;
  int i = 0;
  for (const bGPDstroke *s = static_cast<const bGPDstroke *>(impl_->frame->strokes.first); s; s = s->next, ++i)
    if (i == index) return (s->flag & GP_STROKE_SELECT) != 0;
  return false;
}

bool Backend::select_stroke(int index) {
  if (!impl_->frame || index < 0) {
    impl_->last_error = "invalid stroke selection";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current == index) {
      clear_selection();
      stroke->flag |= GP_STROKE_SELECT;
      if (stroke->points) {
        for (int i = 0; i < stroke->totpoints; ++i) {
          stroke->points[i].flag |= GP_SPOINT_SELECT;
        }
      }
      impl_->stroke = stroke;
      impl_->last_error.clear();
      return true;
    }
  }

  impl_->last_error = "stroke index out of range";
  return false;
}

int Backend::hit_test_stroke(float x, float y, float radius) const
{
  if (!impl_->frame || radius < 0.0f) {
    return -1;
  }

  const float radius_sq = radius * radius;
  float best_distance_sq = radius_sq;
  int best_index = -1;
  int current = 0;

  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (!stroke->points || stroke->totpoints <= 0) {
      continue;
    }

    for (int i = 0; i < stroke->totpoints; ++i) {
      const float px = stroke->points[i].x;
      const float py = stroke->points[i].y;
      const float dx = x - px;
      const float dy = y - py;
      const float point_distance_sq = dx * dx + dy * dy;
      if (point_distance_sq <= best_distance_sq) {
        best_distance_sq = point_distance_sq;
        best_index = current;
      }
    }

    if (stroke->totpoints >= 2) {
      const bool cyclic = (stroke->flag & GP_STROKE_CYCLIC) != 0;
      const int segment_count = cyclic ? stroke->totpoints : stroke->totpoints - 1;
      for (int i = 0; i < segment_count; ++i) {
        const bGPDspoint &a = stroke->points[i];
        const bGPDspoint &b = stroke->points[(i + 1) % stroke->totpoints];
        const float vx = b.x - a.x;
        const float vy = b.y - a.y;
        const float len_sq = vx * vx + vy * vy;

        float t = 0.0f;
        if (len_sq > 1.0e-12f) {
          t = ((x - a.x) * vx + (y - a.y) * vy) / len_sq;
          t = std::fmax(0.0f, std::fmin(1.0f, t));
        }

        const float cx = a.x + t * vx;
        const float cy = a.y + t * vy;
        const float dx = x - cx;
        const float dy = y - cy;
        const float distance_sq = dx * dx + dy * dy;
        if (distance_sq <= best_distance_sq) {
          best_distance_sq = distance_sq;
          best_index = current;
        }
      }
    }
  }

  return best_index;
}


void Backend::set_brush_vertex_color(bool enabled, const float rgb_linear[3], float factor, int mode)
{
  impl_->brush_vertex_mode = std::clamp(mode, 0, 2);
  impl_->brush_vertex_color = enabled;
  if (rgb_linear) std::memcpy(impl_->brush_rgb, rgb_linear, sizeof(impl_->brush_rgb));
  impl_->brush_vertex_factor = std::clamp(factor, 0.0f, 1.0f);
}

// ED_gpencil_point_vertex_color_set / ED_gpencil_fill_vertex_color_set with the brush in Vertex
// Color mode (else the zero "no vertex color" the strokes already have).
void Backend::apply_brush_vertex_color(bGPDstroke *gps)
{
  if (!gps || !impl_->brush_vertex_color) return;
  // GPENCIL_USE_VERTEX_COLOR_STROKE / _FILL (paint->mode != FILL / != STROKE)
  if (impl_->brush_vertex_mode != 1) {
    for (int i = 0; i < gps->totpoints; i++) {
      copy_v3_v3(gps->points[i].vert_color, impl_->brush_rgb);
      gps->points[i].vert_color[3] = impl_->brush_vertex_factor;
    }
  }
  if (impl_->brush_vertex_mode != 0) {
    copy_v3_v3(gps->vert_color_fill, impl_->brush_rgb);
    gps->vert_color_fill[3] = impl_->brush_vertex_factor;
  }
}

bool Backend::create_polyline(const StrokePoint *points,
                              int count,
                              const StrokeStyle &style,
                              bool cyclic)
{
  if (!impl_->frame || !impl_->frame_created) {
    impl_->last_error = "frame is not created";
    return false;
  }
  if (!points || count < 2) {
    impl_->last_error = "polyline needs at least two points";
    return false;
  }

  const short thickness = static_cast<short>(
      std::max(1.0f, std::min(style.thickness, 32767.0f)));
  bGPDstroke *stroke = BKE_gpencil_stroke_add(
      impl_->frame, style.material_index, count, thickness, false);
  if (!stroke) {
    impl_->last_error = "BKE_gpencil_stroke_add() failed";
    return false;
  }

  for (int i = 0; i < count; ++i) {
    const StrokePoint &src = points[i];
    bGPDspoint &dst = stroke->points[i];
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
    dst.pressure = std::max(0.0f, src.pressure);
    dst.strength = std::max(0.0f, std::min(src.strength, 1.0f));
    dst.time = src.time;
    // Zero vert_color (alpha 0) means "no vertex color": the renderer mixes it with the
    // material color by alpha, as Blender does, so the material color stays authoritative.
    dst.vert_color[0] = 0.0f;
    dst.vert_color[1] = 0.0f;
    dst.vert_color[2] = 0.0f;
    dst.vert_color[3] = 0.0f;
  }

  if (cyclic) {
    stroke->flag |= GP_STROKE_CYCLIC;
    BKE_gpencil_stroke_fill_triangulate(stroke);
  }

  // New primitive strokes behave like Blender Edit Mode stroke selection:
  // select the whole generated stroke so it can immediately be transformed.
  clear_selection();
  stroke->flag |= GP_STROKE_SELECT;
  for (int i = 0; i < stroke->totpoints; ++i) {
    stroke->points[i].flag |= GP_SPOINT_SELECT;
  }
  impl_->stroke = stroke;
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::erase_at(float x, float y, float radius)
{
  return erase(x, y, radius, 0, 1.0f, 1.0f, 1.0f, 1.0f);
}

bool Backend::soft_erase_at(float x, float y, float radius, float strength)
{
  const float s = std::isfinite(strength) ? std::clamp(strength, 0.0f, 1.0f) : strength;
  return erase(x, y, radius, 1, 1.0f, 1.0f, s, s);
}

// gpencil_stroke_doeraser() on the active frame: mode 0 = GP_BRUSH_ERASER_HARD (Point),
// 1 = GP_BRUSH_ERASER_SOFT, 2 = GP_BRUSH_ERASER_STROKE. radius is the eraser size in canvas units
// (the caller converts Blender's screen-pixel size and applies the pressure scale); pressure is the
// influence pressure (1 when the brush does not use pressure); era_* are era_strength_f / 100 and
// era_thickness_f / 100.
int pg_erase_fills_holdout = 0;
int pg_erase_fill_hits = 0;

/* A stroke that shows a fill (Fill tool output, or a closed line with a fill): erasing its points
 * reshapes the fill with straight cuts, so the eraser leaves it to the holdout stroke instead. */
static bool pg_stroke_fill_only(const bGPdata *gpd, const bGPDstroke *gps)
{
  if (!gpd || !gps || gps->mat_nr < 0 || gps->mat_nr >= gpd->totcol || !gpd->mat || !gpd->mat[gps->mat_nr]) return false;
  const MaterialGPencilStyle *st = gpd->mat[gps->mat_nr]->gp_style;
  return st && (st->flag & GP_MATERIAL_FILL_SHOW) && gps->totpoints >= 3;
}

/* Strokes the eraser leaves alone: Blender skips locked / hidden materials
 * (ED_gpencil_stroke_material_editable); the app's eraser marks and lasso holes are holdout strokes,
 * and erasing them brought back what had been erased. */
static bool pg_stroke_not_erasable(const bGPdata *gpd, const bGPDstroke *gps)
{
  if (!gpd || !gps || gps->mat_nr < 0 || gps->mat_nr >= gpd->totcol || !gpd->mat || !gpd->mat[gps->mat_nr]) return false;
  const MaterialGPencilStyle *st = gpd->mat[gps->mat_nr]->gp_style;
  return st && (st->flag & (GP_MATERIAL_LOCKED | GP_MATERIAL_HIDE | GP_MATERIAL_IS_STROKE_HOLDOUT | GP_MATERIAL_IS_FILL_HOLDOUT));
}

/* The eraser circle touches the fill: its centre inside the outline, or an outline point within reach. */
static bool pg_circle_hits_fill(const bGPDstroke *gps, float x, float y, float r)
{
  bool inside = false;
  const int n = gps->totpoints;
  for (int i = 0, j = n - 1; i < n; j = i++) {
    const bGPDspoint &a = gps->points[i], &b = gps->points[j];
    if ((a.x - x) * (a.x - x) + (a.y - y) * (a.y - y) <= r * r) return true;
    if (((a.y > y) != (b.y > y)) && (x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)) inside = !inside;
  }
  return inside;
}

bool Backend::erase(float x, float y, float radius, int mode, float draw_strength, float pressure,
                    float era_strength, float era_thickness)
{
  // mode | 8: the pixel eraser for fills (also settable with pg_erase_fills_holdout)
  const bool fills_holdout = (mode & 8) != 0 || pg_erase_fills_holdout;
  mode &= 7;
  if (!impl_->frame || radius <= 0.0f || mode < 0 || mode > 2 || !std::isfinite(x) ||
      !std::isfinite(y) || !std::isfinite(radius) || !std::isfinite(draw_strength) ||
      !std::isfinite(pressure) || !std::isfinite(era_strength) || !std::isfinite(era_thickness)) {
    impl_->last_error = "invalid eraser";
    return false;
  }

  legacy_gp_eraser::Settings settings{};
  settings.draw_strength = draw_strength;
  settings.pointer_pressure = pressure;
  settings.soft = mode == 1;
  settings.soft_strength = era_strength;
  settings.soft_thickness = era_thickness;
  settings.stroke_eraser = mode == 2;

  bool changed = false;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;) {
    bGPDstroke *next = stroke->next;
    if (pg_stroke_not_erasable(impl_->gpd, stroke)) { stroke = next; continue; }
    // ADAPTED (pixel eraser): a fill-only stroke (Fill tool) keeps its outline points (deleting them
    // closed the fill with straight cuts); the app erases it with a holdout stroke along the path.
    if (fills_holdout && pg_stroke_fill_only(impl_->gpd, stroke)) {
      if (pg_circle_hits_fill(stroke, x, y, radius)) { pg_erase_fill_hits++; changed = true; }
      stroke = next;
      continue;
    }
    changed |= legacy_gp_eraser::process_stroke(
        impl_->gpd, impl_->frame, stroke, x, y, radius, settings);
    stroke = next;
  }

  if (!changed) {
    impl_->last_error = "eraser did not hit a stroke";
    return false;
  }

  impl_->stroke = nullptr;
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}


void Backend::clear_selection()
{
  if (!impl_->frame) {
    return;
  }
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    stroke->flag &= ~GP_STROKE_SELECT;
    if (stroke->points) {
      for (int i = 0; i < stroke->totpoints; ++i) {
        stroke->points[i].flag &= ~GP_SPOINT_SELECT;
      }
    }
  }
  impl_->stroke = nullptr;
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
}

int Backend::lasso_select(const float *xy, int count, bool additive, float px_per_unit)
{
  if (!impl_->frame || !xy || count < 3) {
    impl_->last_error = "invalid lasso";
    return 0;
  }

  /*
   * Blender 3.6.23 GPENCIL_OT_select_lasso defaults to SET selection.
   * Keep that behavior for the Project Grease lasso tool; additive is the
   * Android-side equivalent of extending the selection.
   */
  if (!additive) {
    clear_selection();
  }

  /*
   * Blender 3.6.23 Legacy GP lasso selection (gpencil_generic_select_lasso) builds the integer lasso
   * and its BLI_lasso_boundbox once, then tests the box before BLI_lasso_is_point_inside.
   * The Android lasso and GP points share the canvas space here.
   */
  // Round in view pixels, not canvas units, so points under 1 unit apart at high zoom stay distinct
  // (as the eraser's px_per_unit).
  const float px = px_per_unit > 0.0f ? px_per_unit : 1.0f;
  std::vector<int> lasso_coords(static_cast<size_t>(count) * 2u);
  for (int i = 0; i < count * 2; ++i) {
    lasso_coords[static_cast<size_t>(i)] = static_cast<int>(std::lround(xy[i] * px));
  }
  const int(*mcoords)[2] = reinterpret_cast<const int(*)[2]>(lasso_coords.data());
  rcti rect;
  BLI_lasso_boundbox(&rect, mcoords, count);

  int selected = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    if (!stroke->points || stroke->totpoints <= 0 || pg_stroke_not_erasable(impl_->gpd, stroke)) {
      continue;
    }

    bool stroke_hit = false;
    int inside_points = 0;
    const int original_points = stroke->totpoints;

    for (int i = 0; i < original_points; ++i) {
      bGPDspoint &point = stroke->points[i];
      const int x0 = static_cast<int>(std::lround(point.x * px));
      const int y0 = static_cast<int>(std::lround(point.y * px));
      // BLI_rcti_isect_pt inline: rct.c is not in the Android blenlib build.
      if (x0 >= rect.xmin && x0 <= rect.xmax && y0 >= rect.ymin && y0 <= rect.ymax &&
          BLI_lasso_is_point_inside(mcoords, count, x0, y0, INT_MAX)) {
        point.flag |= GP_SPOINT_SELECT;
        stroke_hit = true;
        ++inside_points;
      }
    }

    if (stroke_hit) {
      /*
       * Point-selection mode is the Legacy GP default used by this adapter:
       * points inside the lasso are selected and the containing stroke becomes
       * selected/synchronized. If the lasso contains every point, the result
       * is therefore a fully selected stroke, matching Legacy GP's point-mode
       * behavior.
       */
      stroke->flag |= GP_STROKE_SELECT;
      BKE_gpencil_stroke_select_index_set(impl_->gpd, stroke);
      ++selected;
      (void)inside_points;
    }
    else if (!additive) {
      BKE_gpencil_stroke_sync_selection(impl_->gpd, stroke);
    }
  }

  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return selected;
}



bool Backend::select_all(int mode)
{
  if (!impl_->frame || mode < 0 || mode > 3) {
    impl_->last_error = "invalid selection mode";
    return false;
  }

  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    const bool select = (mode == 0 || mode == 1);
    if (mode == 2) {
      stroke->flag ^= GP_STROKE_SELECT;
    }
    else if (mode == 3) {
      stroke->flag &= ~GP_STROKE_SELECT;
    }
    else if (select) {
      stroke->flag |= GP_STROKE_SELECT;
    }

    for (int i = 0; i < stroke->totpoints; ++i) {
      if (mode == 2) {
        stroke->points[i].flag ^= GP_SPOINT_SELECT;
      }
      else if (mode == 3) {
        stroke->points[i].flag &= ~GP_SPOINT_SELECT;
      }
      else {
        stroke->points[i].flag |= GP_SPOINT_SELECT;
      }
    }
    if (mode == 2 && stroke->totpoints > 0) {
      // inverting the stroke flag and the point flags independently desyncs partly selected strokes
      BKE_gpencil_stroke_sync_selection(impl_->gpd, stroke);
    }
  }

  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

int Backend::select_circle(float x, float y, float radius, int mode)
{
  if (!impl_->frame || radius <= 0.0f || mode < 0 || mode > 2) {
    impl_->last_error = "invalid circle selection";
    return 0;
  }

  if (mode == 0) {
    clear_selection();
  }

  const float radius_sq = radius * radius;
  int selected = 0;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    bool hit = false;
    for (int i = 0; i < stroke->totpoints; ++i) {
      const float dx = stroke->points[i].x - x;
      const float dy = stroke->points[i].y - y;
      if ((dx * dx + dy * dy) <= radius_sq) {
        hit = true;
        if (mode == 2) {
          stroke->points[i].flag &= ~GP_SPOINT_SELECT;
        }
        else {
          stroke->points[i].flag |= GP_SPOINT_SELECT;
        }
      }
    }

    bool any_point_selected = false;
    for (int i = 0; i < stroke->totpoints; ++i) {
      if (stroke->points[i].flag & GP_SPOINT_SELECT) {
        any_point_selected = true;
        break;
      }
    }

    if (hit) {
      if (mode == 2) {
        if (!any_point_selected) {
          stroke->flag &= ~GP_STROKE_SELECT;
        }
      }
      else {
        stroke->flag |= GP_STROKE_SELECT;
      }
      ++selected;
    }
  }

  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return selected;
}

bool Backend::reverse_selected_strokes()
{
  if (!impl_->frame) {
    impl_->last_error = "no active frame";
    return false;
  }

  bool changed = false;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    if (!(stroke->flag & GP_STROKE_SELECT) || stroke->totpoints < 2 || !stroke->points) {
      continue;
    }

    for (int left = 0, right = stroke->totpoints - 1; left < right; ++left, --right) {
      char temporary[sizeof(bGPDspoint)];
      std::memcpy(temporary, &stroke->points[left], sizeof(bGPDspoint));
      std::memcpy(&stroke->points[left], &stroke->points[right], sizeof(bGPDspoint));
      std::memcpy(&stroke->points[right], temporary, sizeof(bGPDspoint));
      if (stroke->dvert) { // weights follow their points (BKE_gpencil_stroke_flip)
        std::swap(stroke->dvert[left], stroke->dvert[right]);
      }
    }
    changed = true;
  }

  if (!changed) {
    impl_->last_error = "no selected stroke to reverse";
    return false;
  }

  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::dissolve_selected_points()
{
  if (!impl_->frame || !impl_->gpd) {
    impl_->last_error = "no active frame";
    return false;
  }
  // GPENCIL_OT_dissolve(type=POINTS): the port in project_grease_blender_edit.c (weights kept
  // aligned, emptied strokes freed, selection cleared as in Blender).
  if (!pg_gp_dissolve(impl_->gpd, impl_->layer, PG_DISSOLVE_POINTS)) {
    impl_->last_error = "no selected strokes to dissolve";
    return false;
  }
  impl_->stroke = nullptr;
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::merge_selected_points(float threshold)
{
  if (!impl_->frame || !impl_->gpd || !std::isfinite(threshold) || threshold <= 0.0f) {
    impl_->last_error = "invalid merge threshold";
    return false;
  }

  bool changed = false;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    if (!(stroke->flag & GP_STROKE_SELECT) || stroke->totpoints < 2) {
      continue;
    }
    // Match the Legacy GP merge-distance rule used by the 3.6 API:
    // keep the first and last point and collapse selected interior points
    // whose distance from the previous kept point is below the threshold.
    const float threshold_sq = threshold * threshold;
    int write_index = 0;
    for (int read_index = 0; read_index < stroke->totpoints; ++read_index) {
      const bGPDspoint &point = stroke->points[read_index];
      const bool keep_endpoint =
          (read_index == 0 || read_index == stroke->totpoints - 1);
      bool merge = false;
      if (!keep_endpoint && write_index > 0) {
        const bGPDspoint &previous = stroke->points[write_index - 1];
        const float dx = point.x - previous.x;
        const float dy = point.y - previous.y;
        const float dz = point.z - previous.z;
        merge = (dx * dx + dy * dy + dz * dz) < threshold_sq &&
                (point.flag & GP_SPOINT_SELECT);
      }
      if (!merge) {
        if (write_index != read_index) {
          std::memcpy(&stroke->points[write_index], &point, sizeof(bGPDspoint));
          if (stroke->dvert) {
            // move the weights with the point; the source slot must not keep (and later free) them
            stroke->dvert[write_index] = stroke->dvert[read_index];
            stroke->dvert[read_index].dw = nullptr;
            stroke->dvert[read_index].totweight = 0;
          }
        }
        ++write_index;
      }
      else if (stroke->dvert) {
        MEM_SAFE_FREE(stroke->dvert[read_index].dw);
        stroke->dvert[read_index].totweight = 0;
      }
    }
    if (write_index != stroke->totpoints) {
      bGPDspoint *points = static_cast<bGPDspoint *>(
          MEM_mallocN(sizeof(bGPDspoint) * static_cast<size_t>(write_index),
                       "Project Grease merge points"));
      if (!points) {
        impl_->last_error = "merge point allocation failed";
        return false;
      }
      std::memcpy(points,
                  stroke->points,
                  sizeof(bGPDspoint) * static_cast<size_t>(write_index));
      MEM_freeN(stroke->points);
      stroke->points = points;
      stroke->totpoints = write_index;
      MEM_SAFE_FREE(stroke->triangles);
      stroke->tot_triangles = 0;
      changed = true;
    }
  }

  if (!changed) {
    impl_->last_error = "no selected stroke to merge";
    return false;
  }

  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::join_selected_strokes()
{
  if (!impl_->frame || !impl_->gpd) {
    impl_->last_error = "no active frame";
    return false;
  }

  std::vector<bGPDstroke *> selected;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    if ((stroke->flag & GP_STROKE_SELECT) && stroke->totpoints > 0 && stroke->points) {
      selected.push_back(stroke);
    }
  }
  if (selected.size() < 2) {
    impl_->last_error = "at least two selected strokes are required";
    return false;
  }

  bGPDstroke *destination = selected.front();
  for (size_t i = 1; i < selected.size(); ++i) {
    bGPDstroke *source = selected[i];
    const int destination_points = destination->totpoints;
    const int source_points = source->totpoints;
    bGPDspoint *joined_points = static_cast<bGPDspoint *>(
        MEM_mallocN(sizeof(bGPDspoint) *
                        static_cast<size_t>(destination_points + source_points),
                    "Project Grease joined stroke points"));
    if (!joined_points) {
      impl_->last_error = "joined stroke point allocation failed";
      return false;
    }

    std::memcpy(joined_points,
                destination->points,
                sizeof(bGPDspoint) * static_cast<size_t>(destination_points));
    std::memcpy(joined_points + destination_points,
                source->points,
                sizeof(bGPDspoint) * static_cast<size_t>(source_points));

    MEM_freeN(destination->points);
    destination->points = joined_points;
    destination->totpoints = destination_points + source_points;
    destination->flag &= ~GP_STROKE_CYCLIC;
    MEM_SAFE_FREE(destination->triangles);
    destination->tot_triangles = 0;
    if (destination->dvert) {
      for (int w = 0; w < destination_points; ++w) {
        MEM_SAFE_FREE(destination->dvert[w].dw);
      }
      MEM_SAFE_FREE(destination->dvert);
    }
    if (destination->editcurve) {
      MEM_SAFE_FREE(destination->editcurve->curve_points);
      MEM_SAFE_FREE(destination->editcurve);
    }

    BLI_remlink(&impl_->frame->strokes, source);
    BKE_gpencil_free_stroke(source);
  }

  destination->flag |= GP_STROKE_SELECT;
  for (int i = 0; i < destination->totpoints; ++i) {
    destination->points[i].flag |= GP_SPOINT_SELECT;
  }
  impl_->stroke = destination;
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::select_first_points(bool only_selected_strokes, bool extend)
{
  if (!impl_->frame || !impl_->gpd) {
    impl_->last_error = "no active frame";
    return false;
  }

  std::vector<bGPDstroke *> eligible;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    if (!stroke->points || stroke->totpoints <= 0) continue;
    bool has_selected_point = false;
    for (int i = 0; i < stroke->totpoints; ++i) {
      if (stroke->points[i].flag & GP_SPOINT_SELECT) {
        has_selected_point = true;
        break;
      }
    }
    if (!only_selected_strokes ||
        (stroke->flag & GP_STROKE_SELECT) || has_selected_point) {
      eligible.push_back(stroke);
    }
  }

  if (!extend) clear_selection();

  bool changed = false;
  for (bGPDstroke *stroke : eligible) {
    stroke->points[0].flag |= GP_SPOINT_SELECT;
    stroke->flag |= GP_STROKE_SELECT;
    changed = true;
  }
  if (!changed) {
    impl_->last_error = "no eligible stroke for first-point selection";
    return false;
  }

  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::select_grouped(int type)
{
  if (!impl_->frame || !impl_->gpd || (type != 0 && type != 1)) {
    impl_->last_error = "invalid grouped selection";
    return false;
  }

  int target_material = -1;
  if (type == 1) {
    for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
         stroke != nullptr;
         stroke = stroke->next) {
      if (stroke->flag & GP_STROKE_SELECT) {
        target_material = stroke->mat_nr;
        break;
      }
    }
    if (target_material < 0) {
      impl_->last_error = "select a stroke before material grouping";
      return false;
    }
  }

  bool changed = false;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next) {
    if (type == 1 && stroke->mat_nr != target_material) continue;
    stroke->flag |= GP_STROKE_SELECT;
    for (int i = 0; i < stroke->totpoints; ++i) {
      stroke->points[i].flag |= GP_SPOINT_SELECT;
    }
    changed = true;
  }
  if (!changed) {
    impl_->last_error = "no matching strokes for grouped selection";
    return false;
  }

  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::reorder_selected_strokes(int direction)
{
  if (!impl_->frame || direction < 0 || direction > 3) {
    impl_->last_error = "invalid stroke reorder direction";
    return false;
  }

  bool changed = false;
  if (direction == 0 || direction == 3) {
    std::vector<bGPDstroke *> selected;
    for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
         stroke != nullptr;
         stroke = stroke->next) {
      if (stroke->flag & GP_STROKE_SELECT) {
        selected.push_back(stroke);
      }
    }
    for (bGPDstroke *stroke : selected) {
      BLI_remlink(&impl_->frame->strokes, stroke);
      if (direction == 0) {
        BLI_addhead(&impl_->frame->strokes, stroke);
      }
      else {
        BLI_addtail(&impl_->frame->strokes, stroke);
      }
      changed = true;
    }
  }
  else {
    for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
         stroke != nullptr;) {
      bGPDstroke *next = stroke->next;
      if (!(stroke->flag & GP_STROKE_SELECT)) {
        stroke = next;
        continue;
      }

      if (direction == 1) {
        bGPDstroke *prev = stroke->prev;
        if (prev && !(prev->flag & GP_STROKE_SELECT)) {
          BLI_remlink(&impl_->frame->strokes, stroke);
          stroke->prev = prev->prev;
          stroke->next = prev;
          if (prev->prev) prev->prev->next = stroke;
          else impl_->frame->strokes.first = stroke;
          prev->prev = stroke;
          changed = true;
        }
      }
      else {
        bGPDstroke *next_unselected = next;
        while (next_unselected && (next_unselected->flag & GP_STROKE_SELECT)) {
          next_unselected = next_unselected->next;
        }
        if (next_unselected) {
          bGPDstroke *after = next_unselected->next;
          BLI_remlink(&impl_->frame->strokes, stroke);
          stroke->prev = next_unselected;
          stroke->next = after;
          next_unselected->next = stroke;
          if (after) after->prev = stroke;
          else impl_->frame->strokes.last = stroke;
          changed = true;
        }
      }
      stroke = next;
    }
  }

  if (!changed) {
    impl_->last_error = "no selected stroke to reorder";
    return false;
  }

  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}


bool Backend::get_point(int stroke_index, int point_index, StrokePoint *out) const {
  if (!out || !impl_->frame || stroke_index < 0 || point_index < 0) {
    return false;
  }

  std::fprintf(stderr, "[GET] frame=%p first=%p selected=%p index=%d point=%d\\n",
               static_cast<void *>(impl_->frame),
               impl_->frame ? impl_->frame->strokes.first : nullptr,
               static_cast<void *>(impl_->stroke), stroke_index, point_index);
  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    std::fprintf(stderr, "[GET] stroke=%p current=%d\\n", static_cast<void *>(stroke), current);
    if (current != stroke_index) {
      continue;
    }
    std::fprintf(stderr, "[GET] totpoints=%d points=%p\\n", stroke->totpoints, static_cast<void *>(stroke->points));
    if (point_index >= stroke->totpoints || !stroke->points) {
      return false;
    }

    std::fprintf(stderr, "[GET] reading point\\n");
    const bGPDspoint &src = stroke->points[point_index];
    std::fprintf(stderr, "[GET] point read ok\\n");
    out->x = src.x;
    out->y = src.y;
    out->z = src.z;
    out->pressure = src.pressure;
    out->strength = src.strength;
    out->time = src.time;
    out->r = src.vert_color[0];
    out->g = src.vert_color[1];
    out->b = src.vert_color[2];
    out->a = src.vert_color[3];
    out->uv_fac = src.uv_fac;
    out->uv_rot = src.uv_rot;
    return true;
  }
  return false;
}

bool Backend::get_point_group_weight(int index, int point_index, int group_index, float *out) const
{
  if (!out || !impl_->frame || index < 0 || point_index < 0 || group_index < 0) {
    return false;
  }

  bGPDstroke *stroke = nullptr;
  int current = 0;
  for (bGPDstroke *candidate = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       candidate; candidate = candidate->next, ++current) {
    if (current == index) {
      stroke = candidate;
      break;
    }
  }
  if (!stroke || point_index >= stroke->totpoints || !stroke->dvert) {
    return false;
  }

  const MDeformVert &dv = stroke->dvert[point_index];
  for (int i = 0; i < dv.totweight; ++i) {
    if (dv.dw[i].def_nr == group_index) {
      *out = dv.dw[i].weight;
      return true;
    }
  }
  return false;
}

bool Backend::set_point(int stroke_index,
                        int point_index,
                        const StrokePoint &point) {
  if (!impl_->frame || stroke_index < 0 || point_index < 0) {
    impl_->last_error = "invalid stroke point";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != stroke_index) {
      continue;
    }
    if (point_index >= stroke->totpoints || !stroke->points) {
      impl_->last_error = "point index out of range";
      return false;
    }

    bGPDspoint &dst = stroke->points[point_index];
    dst.x = point.x;
    dst.y = point.y;
    dst.z = point.z;
    dst.pressure = point.pressure;
    dst.strength = point.strength;
    dst.time = point.time;
    // Sculpt point writes intentionally preserve Blender-owned vertex-color
    // and UV state. Kotlin only owns the sculpt attributes it can read/write
    // through the focused Android contract: position, pressure, strength, time.
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->stroke = stroke;
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}

bool Backend::delete_stroke(int index) {
  if (!impl_->frame || index < 0) {
    impl_->last_error = "invalid stroke deletion";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }

    BLI_remlink(&impl_->frame->strokes, stroke);
    BKE_gpencil_free_stroke(stroke);
    impl_->stroke = nullptr;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
#ifndef __ANDROID__
    project_grease_gp_tag(impl_->gpd);
#endif
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}

bool Backend::duplicate_stroke(int index) {
  if (!impl_->frame || index < 0) {
    impl_->last_error = "invalid stroke duplication";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }

    bGPDstroke *duplicate = BKE_gpencil_stroke_duplicate(stroke, true, true);
    if (!duplicate) {
      impl_->last_error = "BKE_gpencil_stroke_duplicate() failed";
      return false;
    }

    BLI_addtail(&impl_->frame->strokes, duplicate);
    impl_->stroke = duplicate;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
#ifndef __ANDROID__
    project_grease_gp_tag(impl_->gpd);
#endif
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}


static int selected_point_count(const bGPDstroke *stroke)
{
  if (!stroke || !stroke->points || stroke->totpoints <= 0) {
    return 0;
  }
  int count = 0;
  for (int i = 0; i < stroke->totpoints; ++i) {
    if (stroke->points[i].flag & GP_SPOINT_SELECT) {
      ++count;
    }
  }
  return count;
}

bool Backend::stroke_center(int index, float *x, float *y) const
{
  // Reserved index -1: median of every selected point (pivot of selection-wide edits).
  if (index == -1 && x && y && impl_->gpd) {
    return pg_gp_edit_selection_pivot(impl_->gpd, impl_->layer, x, y) != 0;
  }
  if (!impl_->frame || index < 0 || !x || !y) {
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }
    if (stroke->totpoints <= 0 || !stroke->points) {
      return false;
    }

    /*
     * Match Blender 3.6.23 Legacy GP transform conversion:
     * the transform pivot is the median of selected points. This matters
     * for lasso/point selection; falling back to the whole stroke would
     * move the pivot away from the actual Blender selection.
     */
    double sum_x = 0.0;
    double sum_y = 0.0;
    int selected = 0;
    for (int i = 0; i < stroke->totpoints; ++i) {
      const bGPDspoint &point = stroke->points[i];
      if (point.flag & GP_SPOINT_SELECT) {
        sum_x += point.x;
        sum_y += point.y;
        ++selected;
      }
    }

    if (selected == 0) {
      return false;
    }

    *x = static_cast<float>(sum_x / selected);
    *y = static_cast<float>(sum_y / selected);
    return true;
  }
  return false;
}


bool Backend::translate_stroke(int index, float dx, float dy, float dz) {
  if (impl_->gpd && (impl_->gpd->flag & GP_DATA_STROKE_MULTIEDIT) && impl_->layer) {
    bool changed = false;
    for (bGPDframe *edit_frame = static_cast<bGPDframe *>(impl_->layer->frames.first);
         edit_frame; edit_frame = edit_frame->next) {
      if (!(edit_frame->flag & GP_FRAME_SELECT)) continue;
      int edit_index = 0;
      for (bGPDstroke *edit_stroke = static_cast<bGPDstroke *>(edit_frame->strokes.first);
           edit_stroke; edit_stroke = edit_stroke->next, ++edit_index) {
        if (edit_index != index || edit_stroke->totpoints <= 0) continue;
        changed = true;
        for (int point_index=0; point_index<edit_stroke->totpoints; ++point_index) {
          bGPDspoint &point=edit_stroke->points[point_index];
          if (point.flag & GP_SPOINT_SELECT) { point.x+=dx; point.y+=dy; point.z+=dz; }
        }
      }
    }
    if (!changed) { impl_->last_error = "no selected stroke in multiframe edit set"; return false; }
    impl_->stroke = impl_->frame ? static_cast<bGPDstroke *>(impl_->frame->strokes.first) : nullptr;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }

  if (!impl_->frame || index < 0) {
    impl_->last_error = "invalid stroke translation";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }

    if (stroke->totpoints <= 0 || !stroke->points) {
      impl_->last_error = "stroke has no points";
      return false;
    }

    if (selected_point_count(stroke) == 0) {
      impl_->last_error = "stroke has no selected points";
      return false;
    }

    /* Blender's Legacy GP transform path operates on selected points. */
    for (int point_index = 0; point_index < stroke->totpoints; ++point_index) {
      bGPDspoint &point = stroke->points[point_index];
      if (!(point.flag & GP_SPOINT_SELECT)) {
        continue;
      }
      point.x += dx;
      point.y += dy;
      point.z += dz;
    }

    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}


bool Backend::flip_stroke(int index)
{
  if (!impl_->frame || index < 0) {
    impl_->last_error = "invalid stroke flip";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }

    if (stroke->totpoints <= 0 || !stroke->points) {
      impl_->last_error = "stroke has no points";
      return false;
    }

        BKE_gpencil_stroke_flip(stroke);
    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
#ifndef __ANDROID__
    project_grease_gp_tag(impl_->gpd);
#endif
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}



bool Backend::rotate_stroke(int index, float radians)
{
  float cx = 0.0f, cy = 0.0f;
  if (!stroke_center(index, &cx, &cy)) {
    impl_->last_error = "invalid stroke rotation";
    return false;
  }
  return rotate_stroke_about(index, radians, cx, cy);
}

bool Backend::rotate_stroke_about(int index, float radians, float center_x, float center_y)
{
  // validate before the multiframe branch, which returns early
  if (!std::isfinite(radians) || !std::isfinite(center_x) || !std::isfinite(center_y)) {
    impl_->last_error = "invalid stroke rotation";
    return false;
  }
  if (impl_->gpd && (impl_->gpd->flag & GP_DATA_STROKE_MULTIEDIT) && impl_->layer) {
    bool changed = false;
    for (bGPDframe *edit_frame = static_cast<bGPDframe *>(impl_->layer->frames.first);
         edit_frame; edit_frame = edit_frame->next) {
      if (!(edit_frame->flag & GP_FRAME_SELECT)) continue;
      int edit_index = 0;
      for (bGPDstroke *edit_stroke = static_cast<bGPDstroke *>(edit_frame->strokes.first);
           edit_stroke; edit_stroke = edit_stroke->next, ++edit_index) {
        if (edit_index != index || selected_point_count(edit_stroke) == 0) continue;
        changed = true;
        const float c=std::cos(radians), s=std::sin(radians);
        for (int point_index=0; point_index<edit_stroke->totpoints; ++point_index) {
          bGPDspoint &p=edit_stroke->points[point_index];
          if (!(p.flag & GP_SPOINT_SELECT)) continue;
          const float x=p.x-center_x, y=p.y-center_y;
          p.x=center_x+x*c-y*s; p.y=center_y+x*s+y*c;
        }
      }
    }
    if (!changed) { impl_->last_error = "no selected stroke in multiframe edit set"; return false; }
    impl_->stroke = impl_->frame ? static_cast<bGPDstroke *>(impl_->frame->strokes.first) : nullptr;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }

  if (!impl_->frame || index < 0 || !std::isfinite(radians) ||
      !std::isfinite(center_x) || !std::isfinite(center_y)) {
    impl_->last_error = "invalid stroke rotation";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }
    if (stroke->totpoints <= 0 || !stroke->points) {
      impl_->last_error = "stroke has no points";
      return false;
    }
    if (selected_point_count(stroke) == 0) {
      impl_->last_error = "stroke has no selected points";
      return false;
    }

    const float c = std::cos(radians);
    const float ss = std::sin(radians);
    for (int i = 0; i < stroke->totpoints; ++i) {
      bGPDspoint &p = stroke->points[i];
      if (!(p.flag & GP_SPOINT_SELECT)) {
        continue;
      }
      const float x = p.x - center_x;
      const float y = p.y - center_y;
      p.x = center_x + x * c - y * ss;
      p.y = center_y + x * ss + y * c;
    }

    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}


bool Backend::scale_stroke(int index, float scale_x, float scale_y)
{
  float cx = 0.0f, cy = 0.0f;
  if (!stroke_center(index, &cx, &cy)) {
    impl_->last_error = "invalid stroke scale";
    return false;
  }
  return scale_stroke_about(index, scale_x, scale_y, cx, cy);
}

bool Backend::scale_stroke_about(
    int index, float scale_x, float scale_y, float center_x, float center_y)
{
  // validate before the multiframe branch, which returns early
  if (!std::isfinite(scale_x) || !std::isfinite(scale_y) || scale_x == 0.0f || scale_y == 0.0f ||
      !std::isfinite(center_x) || !std::isfinite(center_y)) {
    impl_->last_error = "invalid stroke scale";
    return false;
  }
  if (impl_->gpd && (impl_->gpd->flag & GP_DATA_STROKE_MULTIEDIT) && impl_->layer) {
    bool changed = false;
    for (bGPDframe *edit_frame = static_cast<bGPDframe *>(impl_->layer->frames.first);
         edit_frame; edit_frame = edit_frame->next) {
      if (!(edit_frame->flag & GP_FRAME_SELECT)) continue;
      int edit_index = 0;
      for (bGPDstroke *edit_stroke = static_cast<bGPDstroke *>(edit_frame->strokes.first);
           edit_stroke; edit_stroke = edit_stroke->next, ++edit_index) {
        if (edit_index != index || selected_point_count(edit_stroke) == 0) continue;
        changed = true;
        for (int point_index=0; point_index<edit_stroke->totpoints; ++point_index) {
          bGPDspoint &p=edit_stroke->points[point_index];
          if (!(p.flag & GP_SPOINT_SELECT)) continue;
          p.x=center_x+(p.x-center_x)*scale_x; p.y=center_y+(p.y-center_y)*scale_y;
        }
      }
    }
    if (!changed) { impl_->last_error = "no selected stroke in multiframe edit set"; return false; }
    impl_->stroke = impl_->frame ? static_cast<bGPDstroke *>(impl_->frame->strokes.first) : nullptr;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }

  if (!impl_->frame || index < 0 || !std::isfinite(scale_x) || !std::isfinite(scale_y) ||
      scale_x == 0.0f || scale_y == 0.0f ||
      !std::isfinite(center_x) || !std::isfinite(center_y)) {
    impl_->last_error = "invalid stroke scale";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }
    if (stroke->totpoints <= 0 || !stroke->points) {
      impl_->last_error = "stroke has no points";
      return false;
    }
    if (selected_point_count(stroke) == 0) {
      impl_->last_error = "stroke has no selected points";
      return false;
    }

    for (int i = 0; i < stroke->totpoints; ++i) {
      bGPDspoint &p = stroke->points[i];
      if (!(p.flag & GP_SPOINT_SELECT)) {
        continue;
      }
      p.x = center_x + (p.x - center_x) * scale_x;
      p.y = center_y + (p.y - center_y) * scale_y;
    }

    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}


bool Backend::mirror_stroke(int index, bool mirror_x, bool mirror_y)
{
  float cx = 0.0f, cy = 0.0f;
  if (!stroke_center(index, &cx, &cy)) {
    impl_->last_error = "invalid stroke mirror";
    return false;
  }
  return mirror_stroke_about(index, mirror_x, mirror_y, cx, cy);
}

bool Backend::mirror_stroke_about(
    int index, bool mirror_x, bool mirror_y, float center_x, float center_y)
{
  // validate before the multiframe branch, which returns early
  if (!std::isfinite(center_x) || !std::isfinite(center_y)) {
    impl_->last_error = "invalid stroke mirror";
    return false;
  }
  if (impl_->gpd && (impl_->gpd->flag & GP_DATA_STROKE_MULTIEDIT) && impl_->layer) {
    bool changed = false;
    for (bGPDframe *edit_frame = static_cast<bGPDframe *>(impl_->layer->frames.first);
         edit_frame; edit_frame = edit_frame->next) {
      if (!(edit_frame->flag & GP_FRAME_SELECT)) continue;
      int edit_index = 0;
      for (bGPDstroke *edit_stroke = static_cast<bGPDstroke *>(edit_frame->strokes.first);
           edit_stroke; edit_stroke = edit_stroke->next, ++edit_index) {
        if (edit_index != index || selected_point_count(edit_stroke) == 0) continue;
        changed = true;
        for (int point_index=0; point_index<edit_stroke->totpoints; ++point_index) {
          bGPDspoint &p=edit_stroke->points[point_index];
          if (!(p.flag & GP_SPOINT_SELECT)) continue;
          if (mirror_x) p.x=2.0f*center_x-p.x;
          if (mirror_y) p.y=2.0f*center_y-p.y;
        }
      }
    }
    if (!changed) { impl_->last_error = "no selected stroke in multiframe edit set"; return false; }
    impl_->stroke = impl_->frame ? static_cast<bGPDstroke *>(impl_->frame->strokes.first) : nullptr;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }

  if (!impl_->frame || index < 0 || (!mirror_x && !mirror_y) ||
      !std::isfinite(center_x) || !std::isfinite(center_y)) {
    impl_->last_error = "invalid stroke mirror";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }
    if (stroke->totpoints <= 0 || !stroke->points) {
      impl_->last_error = "stroke has no points";
      return false;
    }
    if (selected_point_count(stroke) == 0) {
      impl_->last_error = "stroke has no selected points";
      return false;
    }

    for (int i = 0; i < stroke->totpoints; ++i) {
      bGPDspoint &p = stroke->points[i];
      if (!(p.flag & GP_SPOINT_SELECT)) {
        continue;
      }
      if (mirror_x) {
        p.x = 2.0f * center_x - p.x;
      }
      if (mirror_y) {
        p.y = 2.0f * center_y - p.y;
      }
    }

    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}


bool Backend::subdivide_stroke(int index, int level)
{
  if (!impl_->frame || index < 0 || level <= 0) {
    impl_->last_error = "invalid stroke subdivision";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }

    if (stroke->totpoints < 2 || !stroke->points) {
      impl_->last_error = "stroke needs at least two points";
      return false;
    }

        BKE_gpencil_stroke_subdivide(impl_->gpd, stroke, level, 0);
    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
#ifndef __ANDROID__
    project_grease_gp_tag(impl_->gpd);
#endif
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}

bool Backend::close_stroke(int index)
{
  if (!impl_->frame || index < 0) {
    impl_->last_error = "invalid stroke close";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }

    if (stroke->totpoints < 3 || !stroke->points) {
      impl_->last_error = "stroke needs at least three points";
      return false;
    }

    const int points_before_close = stroke->totpoints;
    const unsigned int flags_before_close = static_cast<unsigned int>(stroke->flag);
    std::fprintf(stderr,
                 "[CLOSE] before call stroke=%p points=%d flags=0x%x\\n",
                 static_cast<void *>(stroke),
                 points_before_close,
                 flags_before_close);

        const bool close_result = BKE_gpencil_stroke_close(stroke);

    std::fprintf(stderr,
                 "[CLOSE] after call result=%d stroke=%p points=%d flags=0x%x cyclic=%d\\n",
                 close_result ? 1 : 0,
                 static_cast<void *>(stroke),
                 stroke->totpoints,
                 static_cast<unsigned int>(stroke->flag),
                 (stroke->flag & GP_STROKE_CYCLIC) != 0);

    if (!close_result) {
      impl_->last_error = "BKE_gpencil_stroke_close() failed";
      return false;
    }

    impl_->stroke = stroke;
    BKE_gpencil_stroke_fill_triangulate(stroke);
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
#ifndef __ANDROID__
    project_grease_gp_tag(impl_->gpd);
#endif
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}

bool Backend::trim_stroke(int index) {
  if (!impl_->frame || !impl_->gpd || index < 0) {
    impl_->last_error = "invalid stroke trim";
    return false;
  }
  int current = 0;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr; stroke = stroke->next, ++current) {
    if (current != index) continue;
    if (stroke->totpoints < 4 || !stroke->points) {
      impl_->last_error = "stroke needs at least four points for Legacy GP trim";
      return false;
    }
    if (!BKE_gpencil_stroke_trim(impl_->gpd, stroke)) {
      impl_->last_error = "BKE_gpencil_stroke_trim() found no intersection";
      return false;
    }
    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
#ifndef __ANDROID__
    project_grease_gp_tag(impl_->gpd);
#endif
    impl_->last_error.clear();
    return true;
  }
  impl_->last_error = "stroke index out of range";
  return false;
}

bool Backend::trim_stroke_points(int index,
                                 int index_from,
                                 int index_to,
                                 bool keep_single_point) {
  if (!impl_->frame || index < 0) {
    impl_->last_error = "invalid stroke point trim";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }

    if (index_from < 0 || index_to < index_from ||
        index_to >= stroke->totpoints) {
      impl_->last_error = "invalid stroke point trim range";
      return false;
    }

        if (!BKE_gpencil_stroke_trim_points(
            stroke, index_from, index_to, keep_single_point)) {
      impl_->last_error = "BKE_gpencil_stroke_trim_points() failed";
      return false;
    }

    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
#ifndef __ANDROID__
    project_grease_gp_tag(impl_->gpd);
#endif
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}

bool Backend::split_stroke(int index, int before_index)
{
  if (!impl_->frame || !impl_->gpd || index < 0 || before_index <= 0) {
    impl_->last_error = "invalid stroke split";
    return false;
  }

  int current = 0;
  for (bGPDstroke *stroke =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }

    if (before_index >= stroke->totpoints) {
      impl_->last_error = "stroke split index out of range";
      return false;
    }

    bGPDstroke *remaining = nullptr;
        const bool split_result = BKE_gpencil_stroke_split(
        impl_->gpd, impl_->frame, stroke, before_index, &remaining);
    if (!split_result || !remaining) {
      impl_->last_error = "BKE_gpencil_stroke_split() failed";
      return false;
    }

    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
#ifndef __ANDROID__
    project_grease_gp_tag(impl_->gpd);
#endif
    impl_->last_error.clear();
    return true;
  }

  impl_->last_error = "stroke index out of range";
  return false;
}

bool Backend::delete_last_stroke() {
  if (!impl_->frame || !impl_->frame->strokes.last) {
    impl_->last_error = "frame has no strokes";
    return false;
  }

  BKE_gpencil_frame_delete_laststroke(impl_->layer, impl_->frame);
  impl_->stroke = nullptr;
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}


// gpencil_intern.h; Blender's body is in project_grease_legacy_sbuffer.c (VERBATIM).
extern "C" void gpencil_subdivide_stroke(bGPdata *gpd, bGPDstroke *gps, int subdivide);

bool Backend::set_legacy_paint_settings(const LegacyPaintSettings &settings)
{
  // RNA ranges of BrushGpencilSettings (rna_brush.c:1503-1536): pen_smooth_steps 0..100,
  // pen_smooth_factor 0..2, pen_subdivision_steps 0..3, simplify_factor 0..100.
  if (!(settings.draw_smooth_level >= 0 && settings.draw_smooth_level <= 100) ||
      !(settings.draw_smooth_factor >= 0.0f && settings.draw_smooth_factor <= 2.0f) ||
      !(settings.draw_subdivide >= 0 && settings.draw_subdivide <= 3) ||
      !(settings.simplify_f >= 0.0f && settings.simplify_f <= 100.0f)) {
    impl_->last_error = "invalid Legacy GP paint settings";
    return false;
  }

  impl_->paint_settings = settings;
  impl_->last_error.clear();
  return true;
}

bool Backend::begin_stroke(const StrokeStyle &style) {
  if (!impl_->frame_created || !impl_->frame) {
    impl_->last_error = "frame is not created"; return false;
  }
  if (impl_->stroke_open) {
    impl_->last_error = "a stroke is already open"; return false;
  }
  if (!gp_material_ensure_slot(impl_->gpd, style.material_index)) {
    impl_->last_error = "Legacy GP material index is unavailable";
    return false;
  }

  /*
   * Enter Blender 3.6.23's actual editor stroke-cache representation.
   * tGPspoint/sbuffer is the transient point format used by the upstream
   * Legacy GP paint operator. Android remains only the input host; it does
   * not introduce a second stroke-buffer format.
   */
  impl_->gpd->runtime.sbuffer = ED_gpencil_sbuffer_ensure(
      static_cast<tGPspoint *>(impl_->gpd->runtime.sbuffer),
      &impl_->gpd->runtime.sbuffer_size,
      &impl_->gpd->runtime.sbuffer_used,
      true);
  if (!impl_->gpd->runtime.sbuffer) {
    impl_->last_error = "Blender Legacy GP stroke buffer allocation failed";
    return false;
  }

  impl_->gpd->runtime.sbuffer_sflag = 0;
  impl_->stroke_style = style;
  impl_->pending_points.clear();
  impl_->stroke = nullptr;
  impl_->stroke_open = true;
  return true;
}

bool Backend::add_point(const StrokePoint &point) {
  if (!impl_->stroke_open) {
    impl_->last_error = "stroke is not open";
    return false;
  }

  impl_->gpd->runtime.sbuffer = ED_gpencil_sbuffer_ensure(
      static_cast<tGPspoint *>(impl_->gpd->runtime.sbuffer),
      &impl_->gpd->runtime.sbuffer_size,
      &impl_->gpd->runtime.sbuffer_used,
      false);
  if (!impl_->gpd->runtime.sbuffer) {
    impl_->last_error = "Blender Legacy GP stroke buffer allocation failed";
    return false;
  }

  tGPspoint *buffer = static_cast<tGPspoint *>(impl_->gpd->runtime.sbuffer);
  tGPspoint &dst = buffer[impl_->gpd->runtime.sbuffer_used++];
  dst.m_xy[0] = point.x;
  dst.m_xy[1] = point.y;
  dst.pressure = point.pressure;
  dst.strength = point.strength;
  dst.time = point.time;
  dst.uv_fac = 0.0f;
  dst.uv_rot = 0.0f;
  dst.rnd[0] = dst.rnd[1] = dst.rnd[2] = 0.0f;
  dst.rnd_dirty = false;
  // Zero alpha = no vertex color (Blender's default); see create_polyline().
  dst.vert_color[0] = 0.0f;
  dst.vert_color[1] = 0.0f;
  dst.vert_color[2] = 0.0f;
  dst.vert_color[3] = 0.0f;

  // Kept only for the existing Android preview adapter. The authoritative
  // input representation is now Blender's sbuffer above.
  impl_->pending_points.push_back(point);
  return true;
}

int Backend::stroke_buffer_count() const
{
  if (!impl_->gpd) {
    return 0;
  }
  return impl_->gpd->runtime.sbuffer_used;
}

bool Backend::end_stroke() {
  if (!impl_->stroke_open) {
    impl_->last_error = "stroke is not open";
    return false;
  }
  if (!impl_->gpd) {
    stroke_discard(impl_);
    impl_->last_error = "no document";
    return false;
  }
  if (impl_->gpd->runtime.sbuffer_used <= 0 ||
      impl_->gpd->runtime.sbuffer == nullptr) {
    impl_->last_error = "stroke has no points";
    stroke_discard(impl_);
    return false;
  }

  if (!impl_->frame) {
    impl_->last_error = "no editing frame";
    stroke_discard(impl_);
    return false;
  }

  const int point_count = impl_->gpd->runtime.sbuffer_used;
  const int material_index = impl_->stroke_style.material_index;
  const float thickness_f = impl_->stroke_style.thickness;
  // !(>= 1) also catches NaN; the field is a short, so cap before the cast
  const short thickness = static_cast<short>(!(thickness_f >= 1.0f) ? 1.0f : std::min(thickness_f, 32767.0f));

  /*
   * Commit the real Blender Legacy GP paint buffer into the real
   * bGPDstroke data structure. The temporary sbuffer is not retained as the
   * document; Blender's frame stroke remains the authoritative drawing.
   */
  impl_->stroke = BKE_gpencil_stroke_add(
      impl_->frame, material_index, point_count, thickness, false);
  if (!impl_->stroke) {
    impl_->last_error = "BKE_gpencil_stroke_add() failed";
    stroke_discard(impl_);
    return false;
  }

  // gps->inittime = p->inittime (PIL_check_seconds_timer at the stroke start): Build's drawing speed
  // uses the gap between strokes
  {
    static const auto t0 = std::chrono::steady_clock::now();
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() + 1.0;
    const float last = point_count > 0 ? static_cast<const tGPspoint *>(impl_->gpd->runtime.sbuffer)[point_count - 1].time : 0.0f;
    impl_->stroke->inittime = now - (last > 0.0f ? last : 0.0f);
  }
  // gpencil_stroke_newfrombuffer(): hardeness, aspect_ratio and caps from the brush
  impl_->stroke->hardeness = std::clamp(impl_->stroke_style.hardness, 0.0f, 1.0f);
  impl_->stroke->aspect_ratio[0] = std::clamp(impl_->stroke_style.aspect_x, 0.01f, 1.0f);
  impl_->stroke->aspect_ratio[1] = std::clamp(impl_->stroke_style.aspect_y, 0.01f, 1.0f);
  impl_->stroke->caps[0] = impl_->stroke->caps[1] = static_cast<short>(impl_->stroke_style.caps == 1 ? GP_STROKE_CAP_FLAT : GP_STROKE_CAP_ROUND);

  const tGPspoint *buffer = static_cast<const tGPspoint *>(impl_->gpd->runtime.sbuffer);
  for (int i = 0; i < point_count; ++i) {
    const tGPspoint &src = buffer[i];
    bGPDspoint &dst = impl_->stroke->points[i];
    dst.x = src.m_xy[0];
    dst.y = src.m_xy[1];
    dst.z = 0.0f;
    dst.pressure = src.pressure;
    dst.strength = src.strength;
    dst.time = src.time;
    dst.uv_fac = src.uv_fac;
    dst.uv_rot = src.uv_rot;
    std::memcpy(dst.vert_color, src.vert_color, sizeof(dst.vert_color));
  }

  /* gpencil_stroke_newfrombuffer() post-process (gpencil_paint.c:1260-1289, 1349-1353), in Blender's
   * order: subdivide, smooth, adaptive simplify, then trim once the stroke is in the frame. The
   * GP_PROJECT_DEPTH_STROKE input-sample smoothing is left out: a 2D canvas has no depth projection.
   * Not done: Outline (needs the view), auto-merge (GP_TOOL_FLAG_AUTOMERGE_STROKE). */
  const LegacyPaintSettings &pp = impl_->paint_settings;
  if (pp.group_settings && pp.draw_subdivide > 0) {
    gpencil_subdivide_stroke(impl_->gpd, impl_->stroke, pp.draw_subdivide);
  }
  if (pp.group_settings) {
    BKE_gpencil_stroke_smooth(impl_->stroke, pp.draw_smooth_factor, pp.draw_smooth_level, true, true,
                              false, false, true, nullptr);
  }
  if (pp.group_settings && pp.simplify_f > 0.0f) {
    // simplify_f is a distance in object units; the canvas has PG_MOD_PIXELS_PER_UNIT px per unit
    // (as the Simplify modifier runs, project_grease_modifier_stack.c).
    BKE_gpencil_stroke_simplify_adaptive(impl_->gpd, impl_->stroke, pp.simplify_f * PG_MOD_PIXELS_PER_UNIT);
  }
  if (pp.group_settings && pp.trim) {
    BKE_gpencil_stroke_trim(impl_->gpd, impl_->stroke);
  }

  apply_brush_vertex_color(impl_->stroke);
  BKE_gpencil_stroke_geometry_update(impl_->gpd, impl_->stroke);

  impl_->stroke_open = false;
  impl_->pending_points.clear();

  // Clear Blender's temporary paint buffer through the same public editor
  // utility used by the Legacy GP paint session.
  impl_->gpd->runtime.sbuffer = ED_gpencil_sbuffer_ensure(
      static_cast<tGPspoint *>(impl_->gpd->runtime.sbuffer),
      &impl_->gpd->runtime.sbuffer_size,
      &impl_->gpd->runtime.sbuffer_used,
      true);

  if (impl_->stroke->flag & GP_STROKE_CYCLIC) {
    BKE_gpencil_stroke_fill_triangulate(impl_->stroke);
  }
  impl_->gpd->flag |= GP_DATA_CACHE_IS_DIRTY;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::cancel_stroke()
{
  // The stroke is only allocated in end_stroke(); cancelling discards the pending input and
  // empties the paint buffer (a cancelled stroke left it filled and the presenter kept drawing
  // its open-stroke snapshot, hiding later sculpt / edit changes). Also runs when stroke_open is
  // already false but a ghost sbuffer remains.
  impl_->stroke = nullptr;
  stroke_discard(impl_);
  impl_->last_error.clear();
  return true;
}

void Backend::gpu_context_reset()
{
  if (!impl_->gpd || !impl_->gpu_initialized) return;
  DRW_gpencil_batch_cache_free(impl_->gpd);
  eval_cache_clear(impl_);
  impl_->gpd->flag |= GP_DATA_CACHE_IS_DIRTY;
  project_grease_gp_tag(impl_->gpd);
}

bool Backend::initialize_external_gpu_context()
{
  if (!impl_->initialized) {
    impl_->last_error = "backend is not initialized";
    return false;
  }

  if (impl_->gpu_initialized) {
    if (impl_->gpu_external_context) {
      return true;
    }
    impl_->last_error = "backend already owns a desktop GPU context";
    return false;
  }

#ifdef __ANDROID__
  // Android owns the EGL/GLES context. The legacy GP cache producer only
  // needs our Android GPU backend to be installed; creating Blender's generic
  // GPUContext would pull in the desktop backend/context dependency graph.
  impl_->gpu_external_context = true;
  impl_->gpu_initialized = true;
  impl_->last_error.clear();
  return true;
#else
  GPU_backend_type_selection_set(GPU_BACKEND_OPENGL);
  impl_->gpu_context = GPU_context_create(nullptr, nullptr);
  if (!impl_->gpu_context) {
    impl_->last_error = "GPU_context_create() failed for external GL context";
    return false;
  }

  GPU_init();
  impl_->gpu_external_context = true;
  impl_->gpu_initialized = true;
  impl_->last_error.clear();
  return true;
#endif
}

bool Backend::render_with_gpu_context()
{
  if (!impl_->gpu_initialized) {
    impl_->last_error = "Blender GP GPU backend is not initialized";
    return false;
  }

  Object *ob = nullptr;
#ifdef __ANDROID__
  Object android_ob = {};
  android_ob.type = OB_GPENCIL_LEGACY;
  android_ob.data = impl_->gpd;
  ob = &android_ob;
#else
  ob = BKE_object_add_only_object(
      impl_->bmain, OB_GPENCIL_LEGACY, "Project Grease Render");
  if (!ob) {
    impl_->last_error = "BKE_object_add_only_object() failed";
    return false;
  }
  ob->data = impl_->gpd;
#endif

#ifdef __ANDROID__
  // While a stroke is open (sbuffer in use) nothing committed changes, and the Android presenter
  // never draws from this batch: rebuilding and freeing Blender's whole-frame batch cache on every
  // input sample made drawing over a full frame cost ~150 ms per sample on the emulator.
  // Neither the presenter nor the engine (it keeps its own cache on a copy) reads this batch, and
  // building then freeing it every frame cost ~150 ms per frame at 4400 points on a Mali phone.
  (void)ob;
  GPUBatch *batch = nullptr;
#else
  GPUBatch *batch = DRW_cache_gpencil_get(ob, scene_frame());
#endif
  const bool cache_ready = batch != nullptr;
#ifdef __ANDROID__
  // Android presentation is the focused Project Grease renderer. It must not
  // depend on DRW cache availability while a Legacy GP stroke is still open:
  // Blender's sbuffer is the authoritative live input and there may be no
  // committed bGPDstroke/batch yet. The previous cache_ready gate caused
  // live drawing to remain invisible until ACTION_UP committed the stroke.
  //
  // Keep building the real Blender GP cache when possible, but never make
  // Android's live presentation depend on that cache.
  // The presenter draws the evaluated copies of layers with live modifiers; the originals stay
  // untouched. Dropping copies the last render left behind keeps the cache to what is drawn.
  for (size_t i = impl_->eval_cache.size(); i-- > 0;) {
    EvalCacheEntry &entry = *impl_->eval_cache[i];
    if (entry.revision != g_gp_data_revision || entry.stack_revision != impl_->stack_revision ||
        entry.doc_generation != impl_->doc_generation) {
      pg_mod_eval_free(&entry.frame);
      impl_->eval_cache.erase(impl_->eval_cache.begin() + static_cast<std::ptrdiff_t>(i));
    }
  }
  arm_refresh(impl_); /* the overlay draws the rig as evaluated */
  project_grease_android_set_frame_evaluator(eval_frame_trampoline, this);
  project_grease_android_set_fx_provider(fx_provider_trampoline, this);
  // The engine's batch cache is rebuilt when either revision moves (edits, undo / redo, stacks).
  project_grease_android_present_set_data_revision(g_gp_data_revision * 0x9E3779B97F4A7C15ull ^ impl_->stack_revision);
  // The open stroke is drawn with the style it will be committed with (A9, commit_stroke above).
  {
    const StrokeStyle &st = impl_->stroke_style;
    project_grease_android_present_set_live_stroke(impl_->stroke_open ? 1 : 0, std::max(1.0f, st.thickness),
                                                   st.hardness, st.aspect_x, st.aspect_y, st.caps, st.material_index);
  }
  bool presented =
      project_grease_android_present_gp_document(impl_->gpd, scene_frame()) != 0;
  // Annotations are drawn over every layer, in screen-space thickness.
  if (impl_->annotations && impl_->annotations_visible) {
    if (!presented) {
#ifdef PG_HAVE_ANDROID_LOG
      __android_log_print(ANDROID_LOG_WARN, "ProjectGrease", "annotpass skipped: document pass failed");
#endif
    }
    else {
      presented = project_grease_android_present_annotations(impl_->annotations, scene_frame()) != 0;
    }
  }
  project_grease_android_set_frame_evaluator(nullptr, nullptr);
  project_grease_android_set_fx_provider(nullptr, nullptr);
#else
  const bool presented = cache_ready;
#endif

  DRW_gpencil_batch_cache_free(impl_->gpd);
#ifndef __ANDROID__
  ob->data = nullptr;
  BKE_id_free(impl_->bmain, &ob->id);
#endif

#ifdef __ANDROID__
  impl_->last_error = !presented
      ? "Blender Legacy GP Android presentation failed"
      : (cache_ready
          ? "Blender Legacy GP data/cache accepted and presented through Android GLES"
          : "Blender Legacy GP data presented through focused Android GLES while DRW cache was unavailable");
#else
  impl_->last_error = !cache_ready
      ? "DRW_cache_gpencil_get() returned null"
      : !presented
          ? "Blender Legacy GP cache built, but Android presentation failed"
          : "Blender Legacy GP data/cache accepted and presented through Android GLES";
#endif
  return presented;
}

bool Backend::render_external_context()
{
  if (!impl_->frame_created || !impl_->gpd || !impl_->frame) {
    impl_->last_error = "no native GP frame is ready to render";
    return false;
  }

  if (!impl_->gpu_initialized) {
    impl_->last_error = "external Blender GPU context is not initialized";
    return false;
  }

  if (!impl_->gpu_external_context) {
    impl_->last_error = "GPU context is not externally owned";
    return false;
  }

  return render_with_gpu_context();
}


bool Backend::render_fill_mask()
{
#ifdef __ANDROID__
  if (!impl_->gpd || !impl_->frame_created || !impl_->frame) {
    impl_->last_error = "no native GP frame is ready for fill mask";
    return false;
  }
  if (!impl_->gpu_initialized || !impl_->gpu_external_context) {
    impl_->last_error = "external Android GPU context is not ready for fill mask";
    return false;
  }
  if (!project_grease_android_present_gp_fill_mask(
          impl_->gpd, scene_frame())) {
    impl_->last_error = "Legacy GP fill mask presentation failed";
    return false;
  }
  impl_->last_error.clear();
  return true;
#else
  impl_->last_error = "Legacy GP fill mask is an Android integration operation";
  return false;
#endif
}

bool Backend::render() {
#ifdef __ANDROID__
  // Android production owns the EGL/GLES context and never enters Blender's
  // desktop GHOST rendering path.
  return render_external_context();
#else
  if (!impl_->frame_created || !impl_->gpd || !impl_->frame) {
    impl_->last_error = "no native GP frame is ready to render";
    return false;
  }

  // Desktop/native proof path. This creates a temporary GHOST context so the
  // existing CI can continue to validate Blender's GP cache independently of
  // Android. Android will use initialize_external_gpu_context() instead.
  if (!impl_->gpu_initialized) {
    impl_->ghost_system = GHOST_CreateSystemBackground();
    if (!impl_->ghost_system) {
      impl_->last_error = "GHOST_CreateSystemBackground() failed";
      return false;
    }

    GPU_backend_type_selection_set(GPU_BACKEND_OPENGL);

    GHOST_GLSettings gl_settings = {};
    gl_settings.context_type = GHOST_kDrawingContextTypeOpenGL;
    impl_->ghost_context =
        GHOST_CreateOpenGLContext(impl_->ghost_system, gl_settings);
    if (!impl_->ghost_context) {
      GHOST_DisposeSystem(impl_->ghost_system);
      impl_->ghost_system = nullptr;
      impl_->last_error = "GHOST_CreateOpenGLContext() failed";
      return false;
    }

    if (GHOST_ActivateOpenGLContext(impl_->ghost_context) != GHOST_kSuccess) {
      GHOST_DisposeOpenGLContext(impl_->ghost_system, impl_->ghost_context);
      GHOST_DisposeSystem(impl_->ghost_system);
      impl_->ghost_context = nullptr;
      impl_->ghost_system = nullptr;
      impl_->last_error = "GHOST_ActivateOpenGLContext() failed";
      return false;
    }

    impl_->gpu_context = GPU_context_create(nullptr, impl_->ghost_context);
    if (!impl_->gpu_context) {
      GHOST_ReleaseOpenGLContext(impl_->ghost_context);
      GHOST_DisposeOpenGLContext(impl_->ghost_system, impl_->ghost_context);
      GHOST_DisposeSystem(impl_->ghost_system);
      impl_->ghost_context = nullptr;
      impl_->ghost_system = nullptr;
      impl_->last_error = "GPU_context_create() failed";
      return false;
    }

    GPU_init();
    impl_->gpu_external_context = false;
    impl_->gpu_initialized = true;
  }

  return render_with_gpu_context();
#endif
}


int Backend::material_count() const
{
  return impl_->gpd ? impl_->gpd->totcol : 0;
}

bool Backend::create_material()
{
  if (!impl_->gpd || !gp_material_ensure_slot(impl_->gpd, impl_->gpd->totcol)) {
    impl_->last_error = "Legacy GP material creation failed";
    return false;
  }
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::set_material_colors(int index, const float stroke_rgba[4], const float fill_rgba[4])
{
  Material *ma = gp_material_at(impl_->gpd, index);
  if (!ma || !ma->gp_style || !stroke_rgba || !fill_rgba) {
    impl_->last_error = "invalid Legacy GP material";
    return false;
  }
  std::memcpy(ma->gp_style->stroke_rgba, stroke_rgba, sizeof(float) * 4);
  std::memcpy(ma->gp_style->fill_rgba, fill_rgba, sizeof(float) * 4);
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::set_material_visibility(int index, bool visible)
{
  Material *ma = gp_material_at(impl_->gpd, index);
  if (!ma || !ma->gp_style) {
    impl_->last_error = "invalid Legacy GP material";
    return false;
  }
  if (visible) {
    ma->gp_style->flag &= ~GP_MATERIAL_HIDE;
  }
  else {
    ma->gp_style->flag |= GP_MATERIAL_HIDE;
  }
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::set_material_stroke_enabled(int index, bool enabled)
{
  Material *ma = gp_material_at(impl_->gpd, index);
  if (!ma || !ma->gp_style) {
    impl_->last_error = "invalid Legacy GP material";
    return false;
  }
  if (enabled) ma->gp_style->flag |= GP_MATERIAL_STROKE_SHOW;
  else ma->gp_style->flag &= ~GP_MATERIAL_STROKE_SHOW;
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::set_material_fill_enabled(int index, bool enabled)
{
  Material *ma = gp_material_at(impl_->gpd, index);
  if (!ma || !ma->gp_style) {
    impl_->last_error = "invalid Legacy GP material";
    return false;
  }
  if (enabled) {
    ma->gp_style->flag |= GP_MATERIAL_FILL_SHOW;
  }
  else {
    ma->gp_style->flag &= ~GP_MATERIAL_FILL_SHOW;
  }
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::material_fill_enabled(int index) const
{
  const Material *ma = gp_material_at(impl_->gpd, index);
  return ma && ma->gp_style && (ma->gp_style->flag & GP_MATERIAL_FILL_SHOW) != 0;
}

bool Backend::get_stroke_info(int stroke_index, PGStrokeInfo *out) const
{
  if (!out || !impl_->frame || stroke_index < 0) {
    return false;
  }
  int current = 0;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke != nullptr;
       stroke = stroke->next, ++current) {
    if (current == stroke_index) {
      return pg_doc_stroke_info_get(stroke, out) != 0;
    }
  }
  return false;
}

bool Backend::add_stroke(const StrokePoint *points, int count, const PGStrokeInfo &info)
{
  if (!impl_->frame || !impl_->frame_created) {
    impl_->last_error = "frame is not created";
    return false;
  }
  if (!points || count < 1) {
    impl_->last_error = "stroke needs at least one point";
    return false;
  }
  const int material_index = info.material_index < 0 ? 0 : info.material_index;
  if (!gp_material_ensure_slot(impl_->gpd, material_index)) {
    impl_->last_error = "Legacy GP material index is unavailable";
    return false;
  }

  const short thickness = static_cast<short>(
      std::max(1.0f, std::min(info.thickness, 32767.0f)));
  bGPDstroke *stroke = BKE_gpencil_stroke_add(
      impl_->frame, material_index, count, thickness, false);
  if (!stroke) {
    impl_->last_error = "BKE_gpencil_stroke_add() failed";
    return false;
  }

  for (int i = 0; i < count; ++i) {
    const StrokePoint &src = points[i];
    bGPDspoint &dst = stroke->points[i];
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
    dst.pressure = std::max(0.0f, src.pressure);
    dst.strength = std::max(0.0f, std::min(src.strength, 1.0f));
    dst.time = src.time;
    // Restore the saved vertex color; a zero default is "no vertex color" (see create_polyline()).
    const float rgba[4] = {src.r, src.g, src.b, src.a};
    pg_doc_point_color_apply(&dst, rgba);
  }

  pg_doc_stroke_info_apply(stroke, &info);
  if (stroke->flag & GP_STROKE_CYCLIC) {
    BKE_gpencil_stroke_fill_triangulate(stroke);
  }
  impl_->stroke = stroke;
  impl_->gpd->flag |= GP_DATA_CACHE_IS_DIRTY;
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::get_layer_info(int index, PGLayerInfo *out) const
{
  const bGPDlayer *layer = layer_at(impl_->gpd, index);
  if (!layer || !out) {
    return false;
  }
  return pg_doc_layer_info_get(layer, out) != 0;
}

uint64_t Backend::modifier_eval_count() const { return impl_->eval_count; }

int Backend::fx_for_layer(const bGPDlayer *layer, const PGFxEntry **entries) const
{
  *entries = nullptr;
  if (!impl_->gpd || !layer) {
    return 0;
  }
  const int index = layer_index_of(impl_->gpd, layer);
  if (index < 0 || static_cast<size_t>(index) >= impl_->fx_stacks.size()) {
    return 0;
  }
  const std::vector<PGFxEntry> &list = impl_->fx_stacks[static_cast<size_t>(index)];
  *entries = list.data();
  return static_cast<int>(list.size());
}

int Backend::fx_count(int layer_index) const
{
  if (!impl_->gpd || layer_index < 0 || layer_index >= layer_total(impl_->gpd)) {
    return 0;
  }
  return static_cast<size_t>(layer_index) < impl_->fx_stacks.size()
             ? static_cast<int>(impl_->fx_stacks[static_cast<size_t>(layer_index)].size())
             : 0;
}

int Backend::fx_add(int layer_index, int type)
{
  std::vector<PGFxEntry> *list = layer_fx(impl_, layer_index);
  if (!list) {
    impl_->last_error = "layer index out of range";
    return -1;
  }
  if (!pg_fx_valid_type(type)) {
    impl_->last_error = "unknown effect type";
    return -1;
  }
  if (list->size() >= static_cast<size_t>(PG_FX_MAX_STACK)) {
    impl_->last_error = "effect list is full";
    return -1;
  }
  PGFxEntry entry;
  pg_fx_entry_init(&entry, type);
  list->push_back(entry);
  impl_->stack_revision = next_revision(); // the cached effect output is keyed on this
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return static_cast<int>(list->size()) - 1;
}

bool Backend::fx_remove(int layer_index, int fx_index)
{
  std::vector<PGFxEntry> *list = layer_fx(impl_, layer_index);
  if (!list || fx_index < 0 || static_cast<size_t>(fx_index) >= list->size()) {
    impl_->last_error = "effect index out of range";
    return false;
  }
  list->erase(list->begin() + fx_index);
  impl_->stack_revision = next_revision(); // the cached effect output is keyed on this
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::fx_move(int layer_index, int from_index, int to_index)
{
  std::vector<PGFxEntry> *list = layer_fx(impl_, layer_index);
  const int n = list ? static_cast<int>(list->size()) : 0;
  if (!list || from_index < 0 || to_index < 0 || from_index >= n || to_index >= n) {
    impl_->last_error = "effect index out of range";
    return false;
  }
  if (from_index != to_index) {
    PGFxEntry moved = (*list)[static_cast<size_t>(from_index)];
    list->erase(list->begin() + from_index);
    list->insert(list->begin() + to_index, moved);
  }
  impl_->stack_revision = next_revision(); // the cached effect output is keyed on this
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::fx_set_enabled(int layer_index, int fx_index, bool enabled)
{
  std::vector<PGFxEntry> *list = layer_fx(impl_, layer_index);
  if (!list || fx_index < 0 || static_cast<size_t>(fx_index) >= list->size()) {
    impl_->last_error = "effect index out of range";
    return false;
  }
  (*list)[static_cast<size_t>(fx_index)].enabled = enabled ? 1 : 0;
  impl_->stack_revision = next_revision(); // the cached effect output is keyed on this
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::fx_set_target(int layer_index, int fx_index, int target)
{
  std::vector<PGFxEntry> *list = layer_fx(impl_, layer_index);
  if (!list || fx_index < 0 || static_cast<size_t>(fx_index) >= list->size() ||
      target < PG_FX_TARGET_LAYER || target > PG_FX_TARGET_FILLS) {
    impl_->last_error = "invalid effect target";
    return false;
  }
  (*list)[static_cast<size_t>(fx_index)].target = target;
  impl_->stack_revision = next_revision(); // the cached effect output is keyed on this
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

int Backend::fx_target(int layer_index, int fx_index) const
{
  std::vector<PGFxEntry> *list = layer_fx(impl_, layer_index);
  if (!list || fx_index < 0 || static_cast<size_t>(fx_index) >= list->size()) return -1;
  return (*list)[static_cast<size_t>(fx_index)].target;
}

bool Backend::fx_set_params(int layer_index, int fx_index, const float *params, int count)
{
  std::vector<PGFxEntry> *list = layer_fx(impl_, layer_index);
  if (!list || fx_index < 0 || static_cast<size_t>(fx_index) >= list->size() || !params ||
      count < 0)
  {
    impl_->last_error = "invalid effect parameters";
    return false;
  }
  PGFxEntry &entry = (*list)[static_cast<size_t>(fx_index)];
  const int n = std::min(count, pg_fx_param_count(entry.type));
  for (int i = 0; i < n; ++i) {
    entry.params[i] = params[i];
  }
  pg_fx_sanitize(entry.type, entry.params);
  impl_->stack_revision = next_revision(); // the cached effect output is keyed on this
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

int Backend::fx_get(int layer_index, int fx_index, int *type, int *enabled, float *params,
                    int capacity) const
{
  if (!impl_->gpd || layer_index < 0 || layer_index >= layer_total(impl_->gpd) ||
      static_cast<size_t>(layer_index) >= impl_->fx_stacks.size())
  {
    return -1;
  }
  const std::vector<PGFxEntry> &list = impl_->fx_stacks[static_cast<size_t>(layer_index)];
  if (fx_index < 0 || static_cast<size_t>(fx_index) >= list.size()) {
    return -1;
  }
  const PGFxEntry &entry = list[static_cast<size_t>(fx_index)];
  const int n = pg_fx_param_count(entry.type);
  if (type) *type = entry.type;
  if (enabled) *enabled = entry.enabled;
  if (params) {
    for (int i = 0; i < n && i < capacity; ++i) {
      params[i] = entry.params[i];
    }
  }
  return n;
}

int Backend::modifier_count(int layer_index) const
{
  if (!impl_->gpd || layer_index < 0 || layer_index >= layer_total(impl_->gpd)) {
    return 0;
  }
  return static_cast<size_t>(layer_index) < impl_->stacks.size()
             ? static_cast<int>(impl_->stacks[static_cast<size_t>(layer_index)].size())
             : 0;
}

int Backend::modifier_add(int layer_index, int type)
{
  std::vector<PGModEntry> *stack = layer_stack(impl_, layer_index);
  if (!stack) {
    impl_->last_error = "layer index out of range";
    return -1;
  }
  if (!pg_mod_valid_type(type)) {
    impl_->last_error = "unknown modifier type";
    return -1;
  }
  if (stack->size() >= static_cast<size_t>(PG_MOD_MAX_STACK)) {
    impl_->last_error = "modifier stack is full";
    return -1;
  }
  PGModEntry entry;
  pg_mod_entry_init(&entry, type);
  stack->push_back(entry);
  impl_->stack_revision = next_revision();
  impl_->last_error.clear();
  return static_cast<int>(stack->size()) - 1;
}

bool Backend::modifier_remove(int layer_index, int modifier_index)
{
  std::vector<PGModEntry> *stack = layer_stack(impl_, layer_index);
  if (!stack || modifier_index < 0 || static_cast<size_t>(modifier_index) >= stack->size()) {
    impl_->last_error = "modifier index out of range";
    return false;
  }
  stack->erase(stack->begin() + modifier_index);
  impl_->stack_revision = next_revision();
  impl_->last_error.clear();
  return true;
}

bool Backend::modifier_move(int layer_index, int from_index, int to_index)
{
  std::vector<PGModEntry> *stack = layer_stack(impl_, layer_index);
  const int n = stack ? static_cast<int>(stack->size()) : 0;
  if (!stack || from_index < 0 || to_index < 0 || from_index >= n || to_index >= n) {
    impl_->last_error = "modifier index out of range";
    return false;
  }
  if (from_index != to_index) {
    PGModEntry moved = (*stack)[static_cast<size_t>(from_index)];
    stack->erase(stack->begin() + from_index);
    stack->insert(stack->begin() + to_index, moved);
    impl_->stack_revision = next_revision();
  }
  impl_->last_error.clear();
  return true;
}

bool Backend::modifier_set_enabled(int layer_index, int modifier_index, bool enabled)
{
  std::vector<PGModEntry> *stack = layer_stack(impl_, layer_index);
  if (!stack || modifier_index < 0 || static_cast<size_t>(modifier_index) >= stack->size()) {
    impl_->last_error = "modifier index out of range";
    return false;
  }
  (*stack)[static_cast<size_t>(modifier_index)].enabled = enabled ? 1 : 0;
  impl_->stack_revision = next_revision();
  impl_->last_error.clear();
  return true;
}

bool Backend::modifier_set_params(int layer_index, int modifier_index, const float *params, int count)
{
  std::vector<PGModEntry> *stack = layer_stack(impl_, layer_index);
  if (!stack || modifier_index < 0 || static_cast<size_t>(modifier_index) >= stack->size() ||
      !params || count < 0)
  {
    impl_->last_error = "invalid modifier parameters";
    return false;
  }
  PGModEntry &entry = (*stack)[static_cast<size_t>(modifier_index)];
  const int n = std::min(count, pg_mod_param_count(entry.type));
  for (int i = 0; i < n; ++i) {
    entry.params[i] = params[i];
  }
  pg_mod_sanitize(entry.type, entry.params);
  impl_->stack_revision = next_revision();
  impl_->last_error.clear();
  return true;
}

int Backend::modifier_get(int layer_index, int modifier_index, int *type, int *enabled,
                          float *params, int capacity) const
{
  if (!impl_->gpd || layer_index < 0 || layer_index >= layer_total(impl_->gpd) ||
      static_cast<size_t>(layer_index) >= impl_->stacks.size())
  {
    return -1;
  }
  const std::vector<PGModEntry> &stack = impl_->stacks[static_cast<size_t>(layer_index)];
  if (modifier_index < 0 || static_cast<size_t>(modifier_index) >= stack.size()) {
    return -1;
  }
  const PGModEntry &entry = stack[static_cast<size_t>(modifier_index)];
  const int n = pg_mod_param_count(entry.type);
  if (type) *type = entry.type;
  if (enabled) *enabled = entry.enabled;
  if (params) {
    for (int i = 0; i < n && i < capacity; ++i) {
      params[i] = entry.params[i];
    }
  }
  return n;
}

bool Backend::modifier_apply(int layer_index, int modifier_index)
{
  std::vector<PGModEntry> *stack = layer_stack(impl_, layer_index);
  if (!stack || modifier_index < 0 || static_cast<size_t>(modifier_index) >= stack->size()) {
    impl_->last_error = "modifier index out of range";
    return false;
  }
  bGPDlayer *layer = layer_at(impl_->gpd, layer_index);
  if (!layer) {
    impl_->last_error = "layer index out of range";
    return false;
  }
  const PGModEntry entry = (*stack)[static_cast<size_t>(modifier_index)];
  const int cfra = scene_frame();
  /* Bake into the originals. Simplify/Merge may free strokes, so drop the open-stroke pointer. */
  impl_->stroke = nullptr;
  pg_mod_apply(impl_->gpd, layer, &entry, cfra);
  stack->erase(stack->begin() + modifier_index);
  impl_->stack_revision = next_revision();
  BKE_gpencil_stats_update(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::layer_use_mask(int layer_index) const
{
  const bGPDlayer *layer = layer_at(impl_->gpd, layer_index);
  return layer != nullptr && (layer->flag & GP_LAYER_USE_MASK) != 0;
}

bool Backend::set_layer_use_mask(int layer_index, bool enabled)
{
  bGPDlayer *layer = layer_at(impl_->gpd, layer_index);
  if (!layer) { impl_->last_error = "layer index out of range"; return false; }
  if (enabled) layer->flag |= GP_LAYER_USE_MASK;
  else layer->flag &= ~GP_LAYER_USE_MASK;
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

int Backend::mask_count(int layer_index) const
{
  const bGPDlayer *layer = layer_at(impl_->gpd, layer_index);
  return layer ? BLI_listbase_count(&layer->mask_layers) : 0;
}

bool Backend::mask_add(int layer_index, int mask_layer_index)
{
  bGPDlayer *layer = layer_at(impl_->gpd, layer_index);
  bGPDlayer *mask_layer = layer_at(impl_->gpd, mask_layer_index);
  if (!layer || !mask_layer || layer == mask_layer) {
    impl_->last_error = "invalid mask layer";
    return false;
  }
  if (BKE_gpencil_layer_mask_named_get(layer, mask_layer->info) != nullptr) {
    impl_->last_error = "layer is already a mask";
    return false;
  }
  BKE_gpencil_layer_mask_add(layer, mask_layer->info);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

static bGPDlayer_Mask *mask_at(bGPDlayer *layer, int index)
{
  return layer && index >= 0
             ? static_cast<bGPDlayer_Mask *>(BLI_findlink(&layer->mask_layers, index))
             : nullptr;
}

bool Backend::mask_remove(int layer_index, int mask_index)
{
  bGPDlayer *layer = layer_at(impl_->gpd, layer_index);
  bGPDlayer_Mask *mask = mask_at(layer, mask_index);
  if (!mask) { impl_->last_error = "mask index out of range"; return false; }
  BKE_gpencil_layer_mask_remove(layer, mask);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::mask_get(int layer_index, int mask_index, char *name, int name_capacity, int *flags) const
{
  bGPDlayer *layer = layer_at(impl_->gpd, layer_index);
  const bGPDlayer_Mask *mask = mask_at(layer, mask_index);
  if (!mask) return false;
  if (name && name_capacity > 0) {
    std::strncpy(name, mask->name, static_cast<size_t>(name_capacity) - 1);
    name[name_capacity - 1] = '\0';
  }
  if (flags) *flags = ((mask->flag & GP_MASK_HIDE) ? 1 : 0) | ((mask->flag & GP_MASK_INVERT) ? 2 : 0);
  return true;
}

bool Backend::mask_set_flags(int layer_index, int mask_index, int flags)
{
  bGPDlayer *layer = layer_at(impl_->gpd, layer_index);
  bGPDlayer_Mask *mask = mask_at(layer, mask_index);
  if (!mask) { impl_->last_error = "mask index out of range"; return false; }
  mask->flag = static_cast<short>(((flags & 1) ? GP_MASK_HIDE : 0) | ((flags & 2) ? GP_MASK_INVERT : 0));
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

int Backend::vertex_group_count() const
{
  return impl_->gpd ? BLI_listbase_count(&impl_->gpd->vertex_group_names) : 0;
}

static bDeformGroup *vgroup_at(const bGPdata *gpd, int group)
{
  return gpd && group >= 0 ? static_cast<bDeformGroup *>(BLI_findlink(&gpd->vertex_group_names, group))
                           : nullptr;
}

bool Backend::vertex_group_name(int group, char *name, int name_capacity) const
{
  const bDeformGroup *dg = vgroup_at(impl_->gpd, group);
  if (!dg || !name || name_capacity <= 0) return false;
  std::strncpy(name, dg->name, static_cast<size_t>(name_capacity) - 1);
  name[name_capacity - 1] = '\0';
  return true;
}

int Backend::vertex_group_add(const char *name)
{
  if (!impl_->gpd) { impl_->last_error = "document is not created"; return -1; }
  if (vertex_group_count() >= 255) { impl_->last_error = "too many vertex groups"; return -1; }
  bDeformGroup *dg = static_cast<bDeformGroup *>(MEM_callocN(sizeof(bDeformGroup), "Project Grease vertex group"));
  if (!dg) return -1;
  std::strncpy(dg->name, (name && name[0]) ? name : "Group", sizeof(dg->name) - 1);
  BLI_addtail(&impl_->gpd->vertex_group_names, dg);
  BLI_uniquename(&impl_->gpd->vertex_group_names, dg, "Group", '.', offsetof(bDeformGroup, name), sizeof(dg->name));
  const int index = vertex_group_count() - 1;
  if (impl_->gpd->vertex_group_active_index <= 0) impl_->gpd->vertex_group_active_index = index + 1;
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return index;
}

bool Backend::vertex_group_remove(int group)
{
  bDeformGroup *dg = vgroup_at(impl_->gpd, group);
  if (!dg) { impl_->last_error = "vertex group index out of range"; return false; }
  /* Drop the weights of this group and shift the higher group numbers down, in every frame. */
  LISTBASE_FOREACH (bGPDlayer *, layer, &impl_->gpd->layers) {
    LISTBASE_FOREACH (bGPDframe *, frame, &layer->frames) {
      LISTBASE_FOREACH (bGPDstroke *, stroke, &frame->strokes) {
        if (!stroke->dvert) continue;
        for (int i = 0; i < stroke->totpoints; ++i) {
          MDeformVert *dv = &stroke->dvert[i];
          if (MDeformWeight *dw = BKE_defvert_find_index(dv, group)) {
            BKE_defvert_remove_group(dv, dw);
          }
          for (int k = 0; k < dv->totweight; ++k) {
            if (static_cast<int>(dv->dw[k].def_nr) > group) dv->dw[k].def_nr--;
          }
        }
      }
    }
  }
  BLI_freelinkN(&impl_->gpd->vertex_group_names, dg);
  const int count = vertex_group_count();
  int &active = impl_->gpd->vertex_group_active_index; /* 1-based, 0 = none */
  if (active > group + 1) active--;
  else if (active == group + 1) active = count > 0 ? std::min(group + 1, count) : 0;
  if (active > count) active = count;
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::vertex_group_rename(int group, const char *name)
{
  bDeformGroup *dg = vgroup_at(impl_->gpd, group);
  if (!dg || !name || !name[0]) { impl_->last_error = "invalid vertex group rename"; return false; }
  std::strncpy(dg->name, name, sizeof(dg->name) - 1);
  dg->name[sizeof(dg->name) - 1] = '\0';
  BLI_uniquename(&impl_->gpd->vertex_group_names, dg, "Group", '.', offsetof(bDeformGroup, name), sizeof(dg->name));
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

int Backend::vertex_group_active() const
{
  if (!impl_->gpd) return -1;
  const int active = impl_->gpd->vertex_group_active_index - 1;
  return active >= 0 && active < vertex_group_count() ? active : -1;
}

bool Backend::set_vertex_group_active(int group)
{
  if (!vgroup_at(impl_->gpd, group)) { impl_->last_error = "vertex group index out of range"; return false; }
  impl_->gpd->vertex_group_active_index = group + 1;
  impl_->last_error.clear();
  return true;
}

static bGPDstroke *frame_stroke_at(bGPDframe *frame, int index)
{
  return frame && index >= 0 ? static_cast<bGPDstroke *>(BLI_findlink(&frame->strokes, index)) : nullptr;
}

int Backend::point_weight_count(int stroke_index, int point_index) const
{
  const bGPDstroke *stroke = frame_stroke_at(impl_->frame, stroke_index);
  if (!stroke || !stroke->dvert || point_index < 0 || point_index >= stroke->totpoints) return 0;
  return stroke->dvert[point_index].totweight;
}

bool Backend::point_weight_at(int stroke_index, int point_index, int k, int *group, float *weight) const
{
  const bGPDstroke *stroke = frame_stroke_at(impl_->frame, stroke_index);
  if (!stroke || !stroke->dvert || point_index < 0 || point_index >= stroke->totpoints) return false;
  const MDeformVert &dv = stroke->dvert[point_index];
  if (k < 0 || k >= dv.totweight) return false;
  if (group) *group = static_cast<int>(dv.dw[k].def_nr);
  if (weight) *weight = dv.dw[k].weight;
  return true;
}

bool Backend::set_point_weight(int stroke_index, int point_index, int group, float weight)
{
  bGPDstroke *stroke = frame_stroke_at(impl_->frame, stroke_index);
  if (!stroke || point_index < 0 || point_index >= stroke->totpoints || group < 0 ||
      !std::isfinite(weight))
  {
    impl_->last_error = "invalid point weight target";
    return false;
  }
  if (!stroke->dvert) {
    stroke->dvert = static_cast<MDeformVert *>(
        MEM_callocN(sizeof(MDeformVert) * static_cast<size_t>(stroke->totpoints), "gp_stroke_weights"));
    if (!stroke->dvert) return false;
  }
  MDeformWeight *dw = BKE_defvert_ensure_index(&stroke->dvert[point_index], group);
  if (!dw) return false;
  dw->weight = std::min(1.0f, std::max(0.0f, weight));
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::set_layer_opacity(int index, float opacity)
{
  bGPDlayer *layer = layer_at(impl_->gpd, index);
  if (!layer || !std::isfinite(opacity)) {
    impl_->last_error = "invalid layer opacity";
    return false;
  }
  layer->opacity = std::max(0.0f, std::min(opacity, 1.0f));
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::get_material_info(int index, PGMaterialInfo *out) const
{
  const Material *ma = gp_material_at(impl_->gpd, index);
  if (!ma || !out) {
    return false;
  }
  return pg_doc_material_info_get(ma, out) != 0;
}



bool Backend::apply_legacy_geometry_batch(int stroke_index,
                                          const LegacyGeometryOp *operations,
                                          int operation_count)
{
  if (!impl_->gpd || !impl_->frame || !operations || operation_count <= 0) {
    impl_->last_error = "invalid Legacy GP geometry batch";
    return false;
  }

  bGPDstroke *stroke = nullptr;
  int current = 0;
  for (bGPDstroke *candidate =
           static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       candidate != nullptr;
       candidate = candidate->next, ++current) {
    if (current == stroke_index) {
      stroke = candidate;
      break;
    }
  }

  if (!stroke) {
    impl_->last_error = "Legacy GP geometry batch stroke index out of range";
    return false;
  }

  for (int i = 0; i < operation_count; ++i) {
    const LegacyGeometryOp &op = operations[i];

    switch (op.type) {
      case LegacyGeometryOpType::SimplifyAdaptive:
        BKE_gpencil_stroke_simplify_adaptive(impl_->gpd, stroke, op.value0);
        break;

      case LegacyGeometryOpType::SimplifyFixed:
        BKE_gpencil_stroke_simplify_fixed(impl_->gpd, stroke);
        break;

      case LegacyGeometryOpType::Subdivide:
        BKE_gpencil_stroke_subdivide(
            impl_->gpd, stroke, std::max(1, op.int0), op.int1);
        break;

      case LegacyGeometryOpType::TrimIntersection:
        if (!BKE_gpencil_stroke_trim(impl_->gpd, stroke)) {
          impl_->last_error = "Blender Legacy GP trim found no intersection";
          return false;
        }
        break;

      case LegacyGeometryOpType::TrimPoints:
        if (!BKE_gpencil_stroke_trim_points(
                stroke, op.int0, op.int1, op.flag0)) {
          impl_->last_error = "Blender Legacy GP point trim failed";
          return false;
        }
        break;

      case LegacyGeometryOpType::MergeDistance:
        BKE_gpencil_stroke_merge_distance(
            impl_->gpd, impl_->frame, stroke, op.value0, op.flag0);
        // merge/dissolve may free the stroke: stop touching it if it left the frame
        if (BLI_findindex(&impl_->frame->strokes, stroke) < 0) {
          stroke = nullptr;
        }
        break;

      case LegacyGeometryOpType::Sample:
        if (!BKE_gpencil_stroke_sample(
                impl_->gpd, stroke, op.value0, op.flag0, op.value1)) {
          impl_->last_error = "Blender Legacy GP resample failed";
          return false;
        }
        break;

      case LegacyGeometryOpType::SmoothStrength:
        for (int point = 0; point < stroke->totpoints; ++point) {
          BKE_gpencil_stroke_smooth_strength(stroke, point, op.value0, 1, stroke);
        }
        break;

      case LegacyGeometryOpType::SmoothThickness:
        for (int point = 0; point < stroke->totpoints; ++point) {
          BKE_gpencil_stroke_smooth_thickness(stroke, point, op.value0, 1, stroke);
        }
        break;

      case LegacyGeometryOpType::SmoothUV:
        for (int point = 0; point < stroke->totpoints; ++point) {
          BKE_gpencil_stroke_smooth_uv(stroke, point, op.value0, 1, stroke);
        }
        break;

      case LegacyGeometryOpType::Stretch:
        if (!BKE_gpencil_stroke_stretch(stroke,
                                        op.value0,
                                        op.value1,
                                        static_cast<short>(op.int0),
                                        op.flag0,
                                        std::max(0, op.int1),
                                        op.value2,
                                        op.value1,
                                        op.flag1)) {
          impl_->last_error = "Blender Legacy GP stroke stretch failed";
          return false;
        }
        break;

      case LegacyGeometryOpType::Close:
        if (!BKE_gpencil_stroke_close(stroke)) {
          impl_->last_error = "Blender Legacy GP stroke close failed";
          return false;
        }
        break;

      case LegacyGeometryOpType::Dissolve:
        BKE_gpencil_dissolve_points(
            impl_->gpd, impl_->frame, stroke, static_cast<short>(op.int0));
        if (BLI_findindex(&impl_->frame->strokes, stroke) < 0) {
          stroke = nullptr;
        }
        break;

      case LegacyGeometryOpType::FillTriangulate:
        BKE_gpencil_stroke_fill_triangulate(stroke);
        break;
      
      case LegacyGeometryOpType::Reverse:
        BKE_gpencil_stroke_flip(stroke);
        break;

      case LegacyGeometryOpType::UniformSubdivide:
        BKE_gpencil_stroke_uniform_subdivide(
            impl_->gpd, stroke, std::max<uint32_t>(2u, static_cast<uint32_t>(op.int0)), op.flag0);
        break;

      case LegacyGeometryOpType::Shrink:
        if (!BKE_gpencil_stroke_shrink(
                stroke, std::max(0.0f, op.value0), static_cast<short>(op.int0))) {
          impl_->last_error = "Blender Legacy GP stroke shrink failed";
          return false;
        }
        break;

      case LegacyGeometryOpType::RandomColor:
        BKE_gpencil_stroke_set_random_color(stroke);
        break;
    }
    if (!stroke) break;
  }

  impl_->stroke = stroke;
  BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}

bool Backend::apply_blender_modifier(int index, int modifier_type, float factor, int iterations)
{
  if (!impl_->frame || !impl_->gpd || index < 0) {
    impl_->last_error = "invalid Legacy GP geometry target";
    return false;
  }

  /*
   * This one-shot path does not evaluate Blender's object modifier stack: only operations with a
   * direct Blender 3.6.23 Legacy GP BKE implementation are exposed here. The live, non-destructive
   * per-layer stack is a separate Project Grease structure (project_grease_modifier_stack.c,
   * Backend::modifier_*) that calls the same BKE functions and the verbatim deformStroke() bodies;
   * it needs no Depsgraph or Object.
   */
  const float amount = std::max(0.0f, factor);
  switch (modifier_type) {
    case eGpencilModifierType_Smooth:
      return smooth_stroke(index, std::min(amount, 1.0f), std::max(1, iterations));

    case eGpencilModifierType_Simplify: {
      LegacyGeometryOp op{};
      op.type = LegacyGeometryOpType::SimplifyAdaptive;
      op.value0 = amount;
      return apply_legacy_geometry_batch(index, &op, 1);
    }

    case eGpencilModifierType_Subdiv: {
      LegacyGeometryOp op{};
      op.type = LegacyGeometryOpType::Subdivide;
      op.int0 = std::max(1, iterations);
      return apply_legacy_geometry_batch(index, &op, 1);
    }

    default:
      impl_->last_error =
          "This Legacy GP modifier requires Blender's real object-level modifier stack";
      return false;
  }
}

bool Backend::apply_blender_generator(int modifier_type, float factor, int iterations)
{
  (void)modifier_type;
  (void)factor;
  (void)iterations;
  impl_->last_error = "Legacy GP generator is outside the focused Android closure";
  return false;
}

bool Backend::apply_blender_modifier_stack(int index,
                                           const int *modifier_types,
                                           int modifier_count,
                                           float factor,
                                           int iterations)
{
  if (!modifier_types || modifier_count <= 0) {
    impl_->last_error = "invalid Legacy GP modifier stack target";
    return false;
  }

  for (int i = 0; i < modifier_count; ++i) {
    if (!apply_blender_modifier(index, modifier_types[i], factor, iterations)) {
      return false;
    }
  }

  impl_->last_error.clear();
  return true;
}

bool Backend::smooth_stroke(int index, float influence, int iterations)
{
  if (!impl_->frame || index < 0 || influence <= 0.0f || iterations <= 0) {
    impl_->last_error = "invalid Legacy GP smooth parameters";
    return false;
  }
  int current = 0;
  for (bGPDstroke *stroke = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       stroke; stroke = stroke->next, ++current) {
    if (current != index) {
      continue;
    }
    BKE_gpencil_stroke_smooth(stroke,
                              std::min(influence, 1.0f),
                              iterations,
                              true,
                              false,
                              false,
                              false,
                              true,
                              nullptr);
    impl_->stroke = stroke;
    BKE_gpencil_batch_cache_dirty_tag(impl_->gpd);
    project_grease_gp_tag(impl_->gpd);
    impl_->last_error.clear();
    return true;
  }
  impl_->last_error = "stroke index out of range";
  return false;
}

bool Backend::set_onion_skin(bool enabled, int before, int after, float opacity)
{
  if (!impl_->layer) {
    impl_->last_error = "layer is not selected";
    return false;
  }
  // Overlay switch and keyframe counts of the data (Blender: overlay "Onion Skins",
  // bGPdata.gstep / gstep_next); each layer keeps its own GP_LAYER_ONIONSKIN.
  if (enabled) impl_->gpd->flag |= GP_DATA_SHOW_ONIONSKINS;
  else impl_->gpd->flag &= ~GP_DATA_SHOW_ONIONSKINS;
  impl_->gpd->gstep = static_cast<short>(std::max(0, std::min(before, 100)));
  impl_->gpd->gstep_next = static_cast<short>(std::max(0, std::min(after, 100)));
  impl_->gpd->onion_factor = std::max(0.0f, std::min(opacity, 1.0f));
  project_grease_gp_tag(impl_->gpd);
  return true;
}

bool Backend::fill_stroke(int index)
{
  if (!impl_->frame || index < 0) {
    impl_->last_error = "invalid fill stroke";
    return false;
  }

  int current = 0;
  bGPDstroke *stroke = nullptr;
  for (bGPDstroke *candidate = static_cast<bGPDstroke *>(impl_->frame->strokes.first);
       candidate != nullptr;
       candidate = candidate->next, ++current) {
    if (current == index) {
      stroke = candidate;
      break;
    }
  }

  if (!stroke || !stroke->points || stroke->totpoints < 3) {
    impl_->last_error = "fill requires a stroke with at least three points";
    return false;
  }

  if ((stroke->flag & GP_STROKE_CYCLIC) == 0) {
    impl_->last_error = "fill requires a closed Legacy GP stroke";
    return false;
  }

  // This is Blender 3.6.23 Legacy GP's real fill-geometry operation.
  // Do not replace this with a Project Grease triangulation algorithm.
  BKE_gpencil_stroke_fill_triangulate(stroke);
  if (!stroke->triangles || stroke->tot_triangles <= 0) {
    impl_->last_error = "Legacy GP fill triangulation produced no triangles";
    return false;
  }
  // Fill selected shows the fill: turn on the material's Fill, as Blender's material panel does
  set_material_fill_enabled(stroke->mat_nr, true);

  project_grease_gp_tag(impl_->gpd);
  impl_->last_error.clear();
  return true;
}


void Backend::set_fill_screen_map(float scale, float origin_x, float origin_y, float rotation)
{
  impl_->fill_map_scale = scale;
  impl_->fill_map_origin_x = origin_x;
  impl_->fill_map_origin_y = origin_y;
  impl_->fill_map_rotation = std::isfinite(rotation) ? rotation : 0.0f;
}

void Backend::set_fill_factor(float factor)
{
  impl_->fill_factor = pg_fill_factor_clamp(factor);
}
float Backend::fill_factor() const { return impl_->fill_factor; }

Backend::FillSnapshot Backend::fill_snapshot() const
{
  FillSnapshot snap;
  snap.factor = impl_->fill_factor;
  snap.map_scale = impl_->fill_map_scale;
  snap.map_origin_x = impl_->fill_map_origin_x;
  snap.map_origin_y = impl_->fill_map_origin_y;
  snap.map_rotation = impl_->fill_map_rotation;
  snap.has_frame = impl_->frame && impl_->frame_created;
  snap.token = fill_token();
  return snap;
}

uint64_t Backend::fill_token() const
{
  // FNV-style mix of the generation and the two raw pointers (a pointer alone is reusable).
  uint64_t h = 1469598103934665603ull;
  const uint64_t parts[3] = {impl_->doc_generation,
                             static_cast<uint64_t>(reinterpret_cast<uintptr_t>(impl_->layer)),
                             static_cast<uint64_t>(reinterpret_cast<uintptr_t>(impl_->frame))};
  for (const uint64_t v : parts) {
    h ^= v;
    h *= 1099511628211ull;
  }
  return h ? h : 1;
}

bool Backend::fill_outline(const float* rgba,
                           int width,
                           int height,
                           int seed_x,
                           int seed_y,
                           int fill_leak,
                           int dilate_pixels,
                           int mask_width,
                           int mask_height,
                           std::vector<StrokePoint>& points) const
{
  return fill_outline_snapshot(fill_snapshot(), rgba, width, height, seed_x, seed_y, fill_leak,
                               dilate_pixels, mask_width, mask_height, points, &impl_->last_error);
}

bool Backend::fill_outline_snapshot(const FillSnapshot& snap,
                                    const float* rgba,
                                    int width,
                                    int height,
                                    int seed_x,
                                    int seed_y,
                                    int fill_leak,
                                    int dilate_pixels,
                                    int mask_width,
                                    int mask_height,
                                    std::vector<StrokePoint>& points,
                                    std::string* error)
{
  std::string scratch;
  std::string& last_error = error ? *error : scratch;
  if (!snap.has_frame || !rgba ||
      width < 3 || height < 3 ||
      seed_x < 0 || seed_x >= width ||
      seed_y < 0 || seed_y >= height) {
    last_error = "invalid Legacy GP fill raster or seed";
    return false;
  }

  // gpencil_render_offscreen() renders at region size * fill_factor (min 128 px). The presenter
  // renders at view size, so the mask is resampled on the CPU to that size
  // (project_grease_blender_fill.c documents the adaptation).
  const float factor = snap.factor;
  const bool prescaled = mask_width > 0 && mask_height > 0;
  const int sx = prescaled ? mask_width : pg_fill_render_size(width, factor);
  const int sy = prescaled ? mask_height : pg_fill_render_size(height, factor);
  // Blender's fill operator works on a stroke-only render mask (red = boundary, lower-left
  // origin). The resample keeps each cell's most opaque pixel, so thresholding after it equals
  // thresholding before: only the (smaller) fill-size image is copied and normalized, not the
  // whole screen (the full-screen copy + pass made each fill tap take about a second).
  legacy_gp_fill::Image image(sx, sy);
  float *mask = image.rgba().data();
  if (prescaled) {
    std::copy(rgba, rgba + static_cast<size_t>(sx) * static_cast<size_t>(sy) * 4u, mask);
  }
  else if (sx != width || sy != height) {
    pg_fill_resample_mask(rgba, width, height, mask, sx, sy);
  }
  else {
    std::copy(rgba, rgba + static_cast<size_t>(width) * static_cast<size_t>(height) * 4u, mask);
  }
  legacy_gp_fill::normalize_to_legacy_mask(image, 0.5f);
  // GLES readback has its origin at the lower-left; Android touch coordinates are top-left based.
  const int raster_seed_y = height - 1 - seed_y;
  const int img_seed_x = std::min(sx - 1, static_cast<int>(static_cast<float>(seed_x) * sx / width));
  const int img_seed_y =
      std::min(sy - 1, static_cast<int>(static_cast<float>(raster_seed_y) * sy / height));
  // tgpf->fill_leak = ceil(FILL_LEAK * fill_factor); a positive fill_leak overrides it.
  const int leak = fill_leak > 0 ? fill_leak : pg_fill_leak_from_factor(factor);
  // draw_mouse_position(): point of 4 * fill_factor * sqrt(2) px.
  const float point_size = 4.0f * factor * 1.41421356f;
  float *xy = nullptr;
  int border_contact = 0;
  const int total = pg_fill_raster(mask, sx, sy, img_seed_x, img_seed_y, point_size, leak,
                                   dilate_pixels, &xy, &border_contact);
  if (total < 3) {
    std::free(xy);
    last_error = border_contact
        ? "Legacy GP fill reached the render boundary"
        : "Legacy GP fill found no closed area";
    return false;
  }

  // The outline is in pixels of the fill image: back to view pixels and canvas units, as Blender's
  // fill unprojects its 2D boundary (gpencil_stroke_from_buffer -> gpencil_stroke_convertcoords_tpoint).
  const float map_scale = snap.map_scale > 1e-6f ? snap.map_scale : 1.0f;
  const float kx = static_cast<float>(width) / static_cast<float>(sx);
  const float ky = static_cast<float>(height) / static_cast<float>(sy);
  points.clear();
  points.reserve(static_cast<size_t>(total));
  // the mask was drawn turned by the view rotation about the view centre: turn the outline back
  const float rc = std::cos(snap.map_rotation), rs = std::sin(snap.map_rotation);
  const float hw = 0.5f * static_cast<float>(width), hh = 0.5f * static_cast<float>(height);
  for (int i = 0; i < total; i++) {
    const float dx = xy[i * 2] * kx - hw;
    const float dy = (static_cast<float>(height) - xy[i * 2 + 1] * ky) - hh; /* top-left origin */
    const float sx = hw + rc * dx + rs * dy;
    const float sy = hh - rs * dx + rc * dy;
    points.push_back({(sx - snap.map_origin_x) / map_scale,
                      (sy - snap.map_origin_y) / map_scale,
                      0.0f,
                      1.0f,
                      1.0f,
                      0.0f});
  }
  std::free(xy);
  return true;
}

bool Backend::fill_commit_checked(const std::vector<StrokePoint>& points, const StrokeStyle& style, uint64_t token)
{
  if (token != 0 && token != fill_token()) {
    impl_->last_error = "the frame, layer or document changed since the fill was captured";
    return false;
  }
  return fill_commit(points, style);
}

bool Backend::fill_commit(const std::vector<StrokePoint>& points, const StrokeStyle& style)
{
  if (!impl_->frame || !impl_->frame_created) {
    impl_->last_error = "frame is not created";
    return false;
  }
  if (!create_polyline(points.data(),
                       static_cast<int>(points.size()),
                       style,
                       true)) {
    return false;
  }
  apply_brush_vertex_color(impl_->stroke);

  // gpencil_stroke_from_buffer(): per-point smooth in place, fill_simplylvl (brush default 1)
  // passes of BKE_gpencil_stroke_simplify_fixed, then the geometry update.
  if (impl_->stroke) {
    bGPDstroke *gps = impl_->stroke;
    for (int i = 0; i < gps->totpoints; i++) {
      BKE_gpencil_stroke_smooth_point(gps, i, 1.0f, 2, false, true, gps);
    }
    BKE_gpencil_stroke_simplify_fixed(impl_->gpd, gps);
    BKE_gpencil_stroke_geometry_update(impl_->gpd, gps);
  }

  impl_->last_error.clear();
  return true;
}

bool Backend::fill_at_screen(const float* rgba,
                             int width,
                             int height,
                             int seed_x,
                             int seed_y,
                             int fill_leak,
                             int dilate_pixels,
                             const StrokeStyle& style,
                             int mask_width,
                             int mask_height)
{
  std::vector<StrokePoint> points;
  return fill_outline(rgba, width, height, seed_x, seed_y, fill_leak, dilate_pixels, mask_width, mask_height,
                      points) &&
         fill_commit(points, style);
}

const char *Backend::last_error() const { return impl_->last_error.c_str(); }

bGPdata *Backend::document_data() const { return impl_->gpd; }

bGPDlayer *Backend::active_layer_data() const { return impl_->layer; }

bGPdata *Backend::annotation_data() const { return impl_->annotations; }
void Backend::set_annotations_visible(bool visible) { impl_->annotations_visible = visible; }
bool Backend::annotations_visible() const { return impl_->annotations_visible; }
uint64_t Backend::document_generation() const { return impl_->doc_generation; }
int Backend::scene_frame() const {
  return impl_->cfra; // the playhead
}
int Backend::current_frame_number() const { return impl_->frame ? impl_->frame->framenum : 1; }

std::vector<bGPDlayer *> Backend::layer_list() const
{
  std::vector<bGPDlayer *> out;
  if (impl_->gpd) LISTBASE_FOREACH (bGPDlayer *, l, &impl_->gpd->layers) out.push_back(l);
  return out;
}

void Backend::remap_layers(const std::vector<bGPDlayer *> &before, const bGPDlayer *copy_from)
{
  if (!impl_->gpd) return;
  impl_->stacks.resize(before.size());
  impl_->fx_stacks.resize(before.size());
  auto old_index = [&](const bGPDlayer *l) -> int {
    for (size_t i = 0; i < before.size(); i++) if (before[i] == l) return static_cast<int>(i);
    return -1;
  };
  const std::vector<bGPDlayer *> after = layer_list();
  ModifierStacks stacks(after.size());
  FxStacks fx(after.size());
  for (size_t i = 0; i < after.size(); i++) {
    const int o = old_index(after[i]);
    const int src = o >= 0 ? o : old_index(copy_from); /* a new layer: a duplicate's source, or empty */
    if (src < 0) continue;
    stacks[i] = impl_->stacks[static_cast<size_t>(src)];
    fx[i] = impl_->fx_stacks[static_cast<size_t>(src)];
  }
  /* effects are the drawing's: a removed layer's effects stay, on the bottom layer (keep_drawing_fx) */
  for (size_t o = 0; o < before.size(); o++) {
    bool kept = false;
    for (bGPDlayer *l : after) kept |= l == before[o];
    if (!kept && !fx.empty()) fx.front().insert(fx.front().end(), impl_->fx_stacks[o].begin(), impl_->fx_stacks[o].end());
  }
  impl_->stacks = std::move(stacks);
  impl_->fx_stacks = std::move(fx);
  impl_->stack_revision = next_revision();
  eval_cache_clear(impl_);
  sync_active_layer(impl_);
  impl_->stroke = nullptr;
  impl_->layer_created = impl_->layer != nullptr;
  sync_active_frame();
}

void Backend::sync_active_frame()
{
  set_frame(impl_, impl_->layer ? impl_->layer->actframe : nullptr);
  impl_->frame_created = impl_->frame != nullptr;
  project_grease_gp_tag(impl_->gpd);
}

// ---- Rig (project_grease_armature.h) ----

PGArmature *Backend::armature(bool create)
{
  if (!impl_->armature && create && impl_->gpd) {
    impl_->armature = arm_share(pg_arm_new());
    arm_sync(impl_);
  }
  return impl_->armature.get();
}

void Backend::armature_evaluate(float frame)
{
  if (!impl_->armature) return;
  Depsgraph *graph = arm_graph(impl_);
  pg_deg_evaluate_on_framechange(graph, frame < 0.0f ? static_cast<float>(impl_->cfra) : frame);
}

void Backend::armature_refresh() { arm_refresh(impl_); }

/* An edit of the rig: DEG_relations_tag_update (bones, constraints, drivers may be new) and
 * DEG_id_tag_update(ID_RECALC_GEOMETRY), as the pose / armature operators do; the action is not
 * evaluated again (an edit is not undone until the next frame change). */
void Backend::armature_changed()
{
  Depsgraph *graph = arm_graph(impl_);
  pg_deg_relations_tag_update(graph);
  pg_deg_id_tag_update(graph, PG_DEG_ID_RIG, ID_RECALC_GEOMETRY);
  arm_refresh(impl_);
  impl_->stack_revision = next_revision();
  if (impl_->gpd) project_grease_gp_tag(impl_->gpd);
}

void Backend::armature_remove()
{
  if (impl_->gpd) pg_arm_register(impl_->gpd, nullptr);
  impl_->armature.reset();
  arm_sync(impl_);
  if (impl_->gpd) project_grease_gp_tag(impl_->gpd);
}

int Backend::armature_bind(int mode)
{
  PGArmature *a = impl_->armature.get();
  if (!a || !impl_->gpd || mode < 0 || mode > 3) {
    impl_->last_error = "no armature to bind";
    return -1;
  }
  int added = 0;
  int index = 0;
  LISTBASE_FOREACH_INDEX (bGPDlayer *, gpl, &impl_->gpd->layers, index) {
    /* ED_gpencil_add_armature: an Armature modifier when there is none (per layer here) */
    std::vector<PGModEntry> *stack = layer_stack(impl_, index);
    bool has = false;
    for (const PGModEntry &e : *stack) has |= e.type == PG_MOD_ARMATURE;
    if (!has && modifier_add(index, PG_MOD_ARMATURE) < 0) return -1;
    if (mode > 0) {
      bGPDframe *gpf = held_key_at(gpl, impl_->cfra);
      /* the shown frame, plus the selected frames in multi-frame editing; groups are created once */
      const int n = pg_arm_bind_layer(a, impl_->gpd, gpl, gpf, mode);
      if (n < 0) return -1;
      added += n;
      LISTBASE_FOREACH (bGPDframe *, f, &gpl->frames) {
        LISTBASE_FOREACH (bGPDstroke *, gps, &f->strokes) BKE_gpencil_stroke_geometry_update(impl_->gpd, gps);
      }
    }
  }
  armature_changed();
  impl_->last_error.clear();
  return added;
}

void Backend::armature_bone_renamed(const char *old_name, const char *new_name)
{
  if (!impl_->gpd || !old_name || !new_name) return;
  bDeformGroup *dg = static_cast<bDeformGroup *>(
      BLI_findstring(&impl_->gpd->vertex_group_names, old_name, offsetof(bDeformGroup, name)));
  if (dg && !BLI_findstring(&impl_->gpd->vertex_group_names, new_name, offsetof(bDeformGroup, name))) {
    BLI_strncpy(dg->name, new_name, sizeof(dg->name));
  }
  armature_changed();
}

std::string Backend::armature_json() const
{
  if (!impl_->armature) return std::string();
  char *json = pg_arm_to_json(impl_->armature.get());
  std::string out = json ? json : "";
  std::free(json);
  return out;
}

bool Backend::armature_load_json(const char *json)
{
  if (!json || !json[0]) {
    armature_remove();
    return true;
  }
  PGArmature *a = pg_arm_from_json(json);
  if (!a) {
    impl_->last_error = "invalid armature";
    return false;
  }
  impl_->armature = arm_share(a);
  /* a new ID: evaluated at the next refresh (drawing, a rig command or query), once the whole
   * document is read, so a driver on a layer restored after the rig resolves */
  arm_sync(impl_, true);
  if (impl_->gpd) project_grease_gp_tag(impl_->gpd);
  return true;
}

}  // namespace project_grease::gp
