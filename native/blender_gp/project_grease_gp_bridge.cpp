#include <algorithm>
#if defined(__has_include)
#if __has_include(<android/log.h>)
#include <android/log.h>
#endif
#endif
#include "project_grease_gp_bridge.h"

#include <string>
#include <vector>

#include "project_grease_gp_backend.h"
#include "DNA_gpencil_modifier_types.h"
#include "project_grease_blender_select.h"
#include "project_grease_blender_edit.h"
#include "project_grease_blender_edit3.h"
#include "project_grease_blender_edit5.h"
#include "project_grease_blender_edit8.h"
#include "project_grease_blender_edit9.h"
#include "project_grease_transform.h"
#include <cmath>
#include "project_grease_blender_interp.h"
#include "project_grease_blender_edit10.h"
#include "project_grease_blender_edit7.h"
#include "project_grease_tool_session.h"
#include "project_grease_annotations.h"
#include "project_grease_armature.h"
#include <cstring>
#include <cstdio>
#include "DNA_gpencil_legacy_types.h"
#include "project_grease_wm.h"
#include "project_grease_blender_fill.h"
#include "BKE_gpencil_legacy.h"
#include <cstring>
#include "DNA_material_types.h"

struct ProjectGreaseGPHandle {
  project_grease::gp::Backend backend;
  bool ready = false;
  // Native tool session (project_grease_tool_session.h) and the document its gesture runs on.
  PGToolSession *tool_session = nullptr;
  bGPdata *tool_gpd = nullptr;
  // Backend::document_generation() at the gesture's BEGIN: the gpd pointer alone cannot tell a
  // replaced document (undo restores in place, reset reallocates at the same address).
  uint64_t tool_generation = 0;
  // Brush stroke settings for the next Draw stroke (PGToolDrawSink.style -> begin), per handle.
  project_grease::gp::StrokeStyle tool_style;
};

static int ensure_ready(ProjectGreaseGPHandle *handle)
{
  if (!handle || !handle->ready) {
    return 0;
  }
  return 1;
}

/* WM_operator_call rule (wm_event_system.c): an operator that edits the drawing first confirms the
 * running modal operator (Lasso Warp), so the modal never outlives strokes it holds pointers to. */
static int ensure_operator(ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(handle)) return 0;
  handle->backend.modal_confirm();
  return 1;
}

/* Ends the open gesture (not the warp). doc_valid: the document the gesture started on is still the
 * live one, so it is closed normally (brush edits stay); otherwise it is dropped without touching
 * the old strokes. Returns the PG_TOOL_RESULT_* bits of the cancel (0 = nothing was open). */
static int tool_abort(ProjectGreaseGPHandle *handle, bool doc_valid)
{
  int result = 0;
  if (handle->tool_session && pg_tool_session_is_open(handle->tool_session)) {
    result = pg_tool_session_abort(handle->tool_session, doc_valid ? 1 : 0);
  }
  if (pg_wm_modal_reset_session) pg_wm_modal_reset_session(handle->tool_session);
  handle->tool_gpd = nullptr;
  return result;
}

/* A gesture opened on a document that has since been replaced is dropped, never continued. */
static bool tool_session_stale(const ProjectGreaseGPHandle *handle)
{
  return handle->tool_session && pg_tool_session_is_open(handle->tool_session) &&
         (handle->tool_gpd != handle->backend.document_data() ||
          handle->tool_generation != handle->backend.document_generation());
}

/* Before undo / redo / reset swap the strokes: end the gesture on the live document and revert an open
 * warp (a confirm would keep a half-made deformation the user is undoing away). */
static int ensure_replace(ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(handle)) return 0;
  tool_abort(handle, true);
  handle->backend.lattice_end(false);
  return 1;
}

ProjectGreaseGPHandle *project_grease_gp_create(void)
{
  ProjectGreaseGPHandle *handle = new ProjectGreaseGPHandle();
  if (!handle->backend.initialize() ||
      !handle->backend.create_document() ||
      !handle->backend.create_layer("Layer 1") ||
      !handle->backend.create_frame(1)) {
    delete handle;
    return nullptr;
  }

  handle->ready = true;
  return handle;
}

void project_grease_gp_destroy(ProjectGreaseGPHandle *handle)
{
  if (handle) {
    pg_tool_session_free(handle->tool_session);
  }
  delete handle;
}


int project_grease_gp_set_legacy_paint_settings(
    ProjectGreaseGPHandle *handle,
    ProjectGreaseGPLegacyPaintSettings settings)
{
  if (!ensure_ready(handle)) {
    return 0;
  }

  project_grease::gp::Backend::LegacyPaintSettings native_settings{};
  native_settings.group_settings = settings.group_settings != 0;
  native_settings.draw_smooth_level = settings.draw_smooth_level;
  native_settings.draw_smooth_factor = settings.draw_smooth_factor;
  native_settings.draw_subdivide = settings.draw_subdivide;
  native_settings.simplify_f = settings.simplify_f;
  native_settings.trim = settings.trim != 0;
  return handle->backend.set_legacy_paint_settings(native_settings) ? 1 : 0;
}

int project_grease_gp_begin_stroke(
    ProjectGreaseGPHandle *handle,
    int material_index,
    float thickness)
{
  if (!ensure_operator(handle)) {
    return 0;
  }
  return handle->backend.begin_stroke({material_index, thickness}) ? 1 : 0;
}

int project_grease_gp_add_point(
    ProjectGreaseGPHandle *handle,
    ProjectGreaseGPPoint point)
{
  if (!ensure_ready(handle)) {
    return 0;
  }

  project_grease::gp::StrokePoint native_point{
      point.x,
      point.y,
      point.z,
      point.pressure,
      point.strength,
      point.time,
  };

  return handle->backend.add_point(native_point) ? 1 : 0;
}

int project_grease_gp_end_stroke(ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(handle)) {
    return 0;
  }
  return handle->backend.end_stroke() ? 1 : 0;
}

int project_grease_gp_cancel_stroke(ProjectGreaseGPHandle *handle)
{
  return handle && handle->backend.cancel_stroke() ? 1 : 0;
}

int project_grease_gp_initialize_external_gpu(ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(handle)) {
    return 0;
  }
  return handle->backend.initialize_external_gpu_context() ? 1 : 0;
}

int project_grease_gp_render_external_context(ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(handle)) {
    return 0;
  }
  return handle->backend.render_external_context() ? 1 : 0;
}

int project_grease_gp_render_fill_mask(ProjectGreaseGPHandle *handle)
{
  return ensure_ready(handle) && handle->backend.render_fill_mask() ? 1 : 0;
}

int project_grease_gp_render(ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(handle)) {
    return 0;
  }
  return handle->backend.render() ? 1 : 0;
}

int project_grease_gp_stroke_count(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) {
    return 0;
  }
  return handle->backend.stroke_count();
}

int project_grease_gp_point_count(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) {
    return 0;
  }
  return handle->backend.point_count();
}

int project_grease_gp_selected_point_count(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) {
    return 0;
  }
  return handle->backend.frame_selected_point_count();
}

const char *project_grease_gp_last_error(
    const ProjectGreaseGPHandle *handle)
{
  if (!handle) {
    return "null Project Grease GP handle";
  }
  return handle->backend.last_error();
}


int project_grease_gp_create_layer(ProjectGreaseGPHandle *handle, const char *name)
{
  return ensure_operator(handle) && handle->backend.create_layer(name) ? 1 : 0;
}
int project_grease_gp_select_layer(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_ready(handle) && handle->backend.select_layer(index) ? 1 : 0;
}
int project_grease_gp_layer_count(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return 0;
  return handle->backend.layer_count();
}
int project_grease_gp_set_layer_visibility(ProjectGreaseGPHandle *handle, int index, int visible)
{ return ensure_ready(handle) && handle->backend.set_layer_visibility(index, visible != 0) ? 1 : 0; }
int project_grease_gp_set_layer_locked(ProjectGreaseGPHandle *handle, int index, int locked)
{ return ensure_ready(handle) && handle->backend.set_layer_locked(index, locked != 0) ? 1 : 0; }
int project_grease_gp_move_layer(ProjectGreaseGPHandle *handle, int from_index, int to_index)
{ return ensure_operator(handle) && handle->backend.move_layer(from_index, to_index) ? 1 : 0; }
int project_grease_gp_duplicate_layer(ProjectGreaseGPHandle *handle, int index)
{ return ensure_operator(handle) && handle->backend.duplicate_layer(index) ? 1 : 0; }
int project_grease_gp_delete_layer(ProjectGreaseGPHandle *handle, int index)
{ return ensure_operator(handle) && handle->backend.delete_layer(index) ? 1 : 0; }
int project_grease_gp_rename_layer(ProjectGreaseGPHandle *handle, int index, const char *name)
{ return ensure_ready(handle) && handle->backend.rename_layer(index, name) ? 1 : 0; }

int project_grease_gp_doc_query(const ProjectGreaseGPHandle *handle, int what, const float *args, int arg_count,
                                float *out, int capacity)
{
  if (!handle || !handle->backend.document_data()) return -1;
  return pg_gp_doc_query(handle->backend.document_data(), handle->backend.active_layer_data(), what, args,
                         arg_count, out, capacity);
}

static Material *bridge_material(const ProjectGreaseGPHandle *handle, int slot)
{
  bGPdata *gpd = handle ? handle->backend.document_data() : nullptr;
  if (!gpd || !gpd->mat || slot < 0 || slot >= gpd->totcol) return nullptr;
  return gpd->mat[slot];
}

int project_grease_gp_material_name(const ProjectGreaseGPHandle *handle, int slot, char *out, int capacity)
{
  Material *ma = bridge_material(handle, slot);
  if (!ma || !out || capacity <= 0) return 0;
  std::snprintf(out, static_cast<size_t>(capacity), "%s", ma->id.name + 2);
  return 1;
}

int project_grease_gp_set_material_name(ProjectGreaseGPHandle *handle, int slot, const char *name)
{
  Material *ma = bridge_material(handle, slot);
  if (!ma || !name) return 0;
  std::snprintf(ma->id.name + 2, sizeof(ma->id.name) - 2, "%s", name);
  ma->id.name[0] = 'M';
  ma->id.name[1] = 'A';
  return 1;
}
int project_grease_gp_reset_document(ProjectGreaseGPHandle *handle)
{
  return ensure_replace(handle) && handle->backend.reset_document() ? 1 : 0;
}

int project_grease_gp_create_frame(ProjectGreaseGPHandle *handle, int frame_number)
{
  return ensure_operator(handle) && handle->backend.create_frame(frame_number) ? 1 : 0;
}
int project_grease_gp_select_frame(ProjectGreaseGPHandle *handle, int frame_number)
{
  return ensure_ready(handle) && handle->backend.select_frame(frame_number) ? 1 : 0;
}
int project_grease_gp_select_frame_or_hold(ProjectGreaseGPHandle *handle, int frame_number)
{
  return ensure_ready(handle) && handle->backend.select_frame_or_hold(frame_number) ? 1 : 0;
}

int project_grease_gp_frame_count(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return 0;
  return handle->backend.frame_count();
}
int project_grease_gp_duplicate_frame(ProjectGreaseGPHandle *handle, int source_frame, int target_frame)
{
  return ensure_operator(handle) && handle->backend.duplicate_frame(source_frame, target_frame) ? 1 : 0;
}
int project_grease_gp_delete_frame(ProjectGreaseGPHandle *handle, int frame_number)
{
  return ensure_operator(handle) && handle->backend.delete_frame(frame_number) ? 1 : 0;
}
int project_grease_gp_move_stroke(ProjectGreaseGPHandle *handle, int from, int to)
{
  return ensure_operator(handle) && handle->backend.move_stroke(from, to) ? 1 : 0;
}

int project_grease_gp_stroke_selected(ProjectGreaseGPHandle *handle, int index)
{
  return handle && handle->backend.stroke_selected(index) ? 1 : 0;
}

int project_grease_gp_select_stroke(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_ready(handle) && handle->backend.select_stroke(index) ? 1 : 0;
}

int project_grease_gp_stroke_center(const ProjectGreaseGPHandle *handle, int index, float *x, float *y)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) || !x || !y) {
    return 0;
  }
  return handle->backend.stroke_center(index, x, y) ? 1 : 0;
}
int project_grease_gp_hit_test_stroke(
    const ProjectGreaseGPHandle *handle,
    float x,
    float y,
    float radius)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) {
    return -1;
  }
  return handle->backend.hit_test_stroke(x, y, radius);
}
int project_grease_gp_delete_stroke(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_operator(handle) && handle->backend.delete_stroke(index) ? 1 : 0;
}
int project_grease_gp_delete_last_stroke(ProjectGreaseGPHandle *handle)
{
  return ensure_operator(handle) && handle->backend.delete_last_stroke() ? 1 : 0;
}
int project_grease_gp_duplicate_stroke(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_operator(handle) && handle->backend.duplicate_stroke(index) ? 1 : 0;
}
int project_grease_gp_translate_stroke(ProjectGreaseGPHandle *handle, int index, float dx, float dy, float dz)
{
  return ensure_operator(handle) && handle->backend.translate_stroke(index, dx, dy, dz) ? 1 : 0;
}
int project_grease_gp_flip_stroke(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_operator(handle) && handle->backend.flip_stroke(index) ? 1 : 0;
}
int project_grease_gp_rotate_stroke(ProjectGreaseGPHandle *handle, int index, float radians)
{ return ensure_operator(handle) && handle->backend.rotate_stroke(index, radians) ? 1 : 0; }
int project_grease_gp_rotate_stroke_about(ProjectGreaseGPHandle *handle, int index, float radians, float center_x, float center_y)
{ return ensure_operator(handle) && handle->backend.rotate_stroke_about(index, radians, center_x, center_y) ? 1 : 0; }
int project_grease_gp_scale_stroke(ProjectGreaseGPHandle *handle, int index, float scale_x, float scale_y)
{ return ensure_operator(handle) && handle->backend.scale_stroke(index, scale_x, scale_y) ? 1 : 0; }
int project_grease_gp_scale_stroke_about(ProjectGreaseGPHandle *handle, int index, float scale_x, float scale_y, float center_x, float center_y)
{ return ensure_operator(handle) && handle->backend.scale_stroke_about(index, scale_x, scale_y, center_x, center_y) ? 1 : 0; }
int project_grease_gp_mirror_stroke(ProjectGreaseGPHandle *handle, int index, int mirror_x, int mirror_y)
{ return ensure_operator(handle) && handle->backend.mirror_stroke(index, mirror_x != 0, mirror_y != 0) ? 1 : 0; }
int project_grease_gp_mirror_stroke_about(ProjectGreaseGPHandle *handle, int index, int mirror_x, int mirror_y, float center_x, float center_y)
{ return ensure_operator(handle) && handle->backend.mirror_stroke_about(index, mirror_x != 0, mirror_y != 0, center_x, center_y) ? 1 : 0; }

int project_grease_gp_subdivide_stroke(ProjectGreaseGPHandle *handle, int index, int level)
{
  return ensure_operator(handle) && handle->backend.subdivide_stroke(index, level) ? 1 : 0;
}
int project_grease_gp_close_stroke(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_operator(handle) && handle->backend.close_stroke(index) ? 1 : 0;
}
int project_grease_gp_trim_stroke(ProjectGreaseGPHandle *handle, int index, int from, int to, int keep_single_point)
{
  return ensure_operator(handle) && handle->backend.trim_stroke_points(index, from, to, keep_single_point != 0) ? 1 : 0;
}
int project_grease_gp_trim_stroke_to_intersection(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_operator(handle) && handle->backend.trim_stroke(index) ? 1 : 0;
}
int project_grease_gp_split_stroke(ProjectGreaseGPHandle *handle, int index, int before_index)
{
  return ensure_operator(handle) && handle->backend.split_stroke(index, before_index) ? 1 : 0;
}

int project_grease_gp_history_reset(ProjectGreaseGPHandle *handle)
{
  return ensure_operator(handle) && handle->backend.history_reset() ? 1 : 0;
}
int project_grease_gp_history_record(ProjectGreaseGPHandle *handle)
{
  return ensure_ready(handle) && handle->backend.history_record() ? 1 : 0;
}
int project_grease_gp_history_undo(ProjectGreaseGPHandle *handle)
{
  return ensure_replace(handle) && handle->backend.history_undo() ? 1 : 0;
}
int project_grease_gp_history_redo(ProjectGreaseGPHandle *handle)
{
  return ensure_replace(handle) && handle->backend.history_redo() ? 1 : 0;
}
int project_grease_gp_history_can_undo(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return 0;
  return handle->backend.history_can_undo() ? 1 : 0;
}
int project_grease_gp_history_undo_count(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return 0;
  return handle->backend.history_undo_count();
}
int project_grease_gp_history_can_redo(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return 0;
  return handle->backend.history_can_redo() ? 1 : 0;
}
int project_grease_gp_history_push(ProjectGreaseGPHandle *handle, const char *name)
{
  return ensure_ready(handle) && handle->backend.history_record(name) ? 1 : 0;
}
int project_grease_gp_history_active_index(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return -1;
  return handle->backend.history_active_index();
}
const char *project_grease_gp_history_step_name(const ProjectGreaseGPHandle *handle, int index)
{
  static thread_local std::string name;
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return "";
  name = handle->backend.history_step_name(index);
  return name.c_str();
}
int project_grease_gp_history_jump(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_replace(handle) && handle->backend.history_jump(index) ? 1 : 0;
}
int project_grease_gp_create_polyline(ProjectGreaseGPHandle *handle, const ProjectGreaseGPPoint *points, int count, int material_index, float thickness, int cyclic)
{
  if (!ensure_operator(handle) || !points || count < 2) return 0;
  std::vector<project_grease::gp::StrokePoint> native_points;
  native_points.reserve(count);
  for (int i = 0; i < count; ++i) {
    native_points.push_back({points[i].x, points[i].y, points[i].z, points[i].pressure, points[i].strength, points[i].time});
  }
  return handle->backend.create_polyline(native_points.data(), count, {material_index, thickness}, cyclic != 0) ? 1 : 0;
}

int project_grease_gp_erase_at(ProjectGreaseGPHandle *handle, float x, float y, float radius)
{
  return ensure_operator(handle) && handle->backend.erase_at(x, y, radius) ? 1 : 0;
}

int project_grease_gp_soft_erase_at(ProjectGreaseGPHandle *handle, float x, float y, float radius, float strength)
{
  return ensure_operator(handle) &&
                 handle->backend.soft_erase_at(x, y, radius, strength) ? 1 : 0;
}

void project_grease_gp_set_brush_vertex_color(ProjectGreaseGPHandle *handle, int enabled, const float rgb_linear[3], float factor, int mode)
{
  if (ensure_ready(handle)) handle->backend.set_brush_vertex_color(enabled != 0, rgb_linear, factor, mode);
}

int project_grease_gp_active_layer(const ProjectGreaseGPHandle *handle)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) ? handle->backend.active_layer_index() : -1;
}

int project_grease_gp_transform_selected(ProjectGreaseGPHandle *handle, const float m[9])
{
  return ensure_operator(handle) && handle->backend.transform_selected_points(m) ? 1 : 0;
}

int project_grease_gp_selected_bounds(const ProjectGreaseGPHandle *handle, float r_bounds[4])
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) && handle->backend.selected_points_bounds(r_bounds) ? 1 : 0;
}

int project_grease_gp_lattice_begin(ProjectGreaseGPHandle *handle, float r_bounds[4])
{
  return ensure_operator(handle) && handle->backend.lattice_begin(r_bounds) ? 1 : 0;
}

int project_grease_gp_lattice_update(ProjectGreaseGPHandle *handle, int nu, int nv, const float *ctrl, int interp)
{
  return ensure_ready(handle) && handle->backend.lattice_update(nu, nv, ctrl, interp) ? 1 : 0;
}

void project_grease_gp_context_reset(ProjectGreaseGPHandle *handle)
{
  if (ensure_ready(handle)) handle->backend.gpu_context_reset();
}

int project_grease_gp_transform_modal(ProjectGreaseGPHandle *handle, int phase, const float *args, int n)
{
  if (phase == 0) {
    if (!args || n < 11 || !ensure_operator(handle)) return 0;
    for (int i = 0; i < 11; i++) if (!std::isfinite(args[i])) return 0;
    PGTransformOptions o{};
    o.pivot = int(args[1]); o.cursor[0] = args[2]; o.cursor[1] = args[3];
    o.prop_edit = args[4] != 0; o.prop_connected = args[5] != 0; o.prop_mode = int(args[6]); o.prop_size = args[7];
    o.multiframe_falloff = args[8] != 0; o.snap = args[9] != 0; o.snap_translate = args[10];
    return handle->backend.transform_begin(int(args[0]), &o) ? 1 : 0;
  }
  if (!ensure_ready(handle)) return 0;
  if (phase == 1) return args && n >= 2 && handle->backend.transform_update(args) ? 1 : 0;
  if (phase == 4) return args && n >= 2 && handle->backend.transform_constraint(int(args[0]), int(args[1])) ? 1 : 0;
  if (phase != 2 && phase != 3) return 0;
  const bool open = handle->backend.transform_active();
  handle->backend.transform_end(phase == 3);
  return open ? 1 : 0;
}

int project_grease_gp_transform_numinput(ProjectGreaseGPHandle *handle, int key, char *text, int text_len)
{
  if (text && text_len > 0) text[0] = '\0';
  return ensure_ready(handle) && handle->backend.transform_numinput(key, text, text_len) ? 1 : 0;
}

int project_grease_gp_lattice_active(const ProjectGreaseGPHandle *handle)
{
  return handle && handle->ready && handle->backend.lattice_active() ? 1 : 0;
}

void project_grease_gp_lattice_end(ProjectGreaseGPHandle *handle, int keep)
{
  if (ensure_ready(handle)) handle->backend.lattice_end(keep != 0);
}

int project_grease_gp_erase(ProjectGreaseGPHandle *handle, float x, float y, float radius, int mode,
                            float draw_strength, float pressure, float era_strength, float era_thickness)
{
  return ensure_operator(handle) && handle->backend.erase(x, y, radius, mode, draw_strength, pressure,
                                                       era_strength, era_thickness) ? 1 : 0;
}

int project_grease_gp_erase_modal(ProjectGreaseGPHandle *handle, int phase, int changed)
{
  if (!ensure_operator(handle) || !pg_wm_modal_erase) return PG_OPERATOR_CANCELLED;
  if (!handle->tool_session) {
    handle->tool_session = pg_tool_session_new(); // the eraser's modal state lives in the session
    if (!handle->tool_session) return PG_OPERATOR_CANCELLED;
  }
  if (tool_session_stale(handle)) tool_abort(handle, false);
  PGOpContext C = {handle->backend.document_data(), handle->backend.active_layer_data(), 0, true, 0,
                   handle->tool_session, nullptr};
  const int status = pg_wm_modal_erase(&C, phase, changed != 0);
  // An eraser BEGIN that cut off a brush gesture with edits: bit 0x100 on the status tells Kotlin to
  // record an undo step for them (low byte stays the PG_OPERATOR_* status).
  const int cut_off = handle->tool_session ? pg_tool_session_take_unrecorded(handle->tool_session) : 0;
  return status | (cut_off ? 0x100 : 0);
}

int project_grease_gp_fill_help_lines(ProjectGreaseGPHandle *handle, float extend_fac, int extend_mode, int collide,
                                      int layer_mode, float px_per_unit, float canvas_w, float canvas_h,
                                      float *out_seg, int max_seg, float *out_circ, int max_circ, int *r_circles)
{
  if (r_circles) *r_circles = 0;
  if (!ensure_ready(handle)) return 0;
  return pg_fill_help_lines(handle->backend.document_data(), handle->backend.current_frame_number(), extend_fac,
                            extend_mode, collide, layer_mode, px_per_unit, 0.0f, 0.0f, 0.5f * canvas_w,
                            0.5f * canvas_h, out_seg, max_seg, out_circ, max_circ, r_circles);
}

int project_grease_gp_curve_edit_set(ProjectGreaseGPHandle *handle, int on)
{
  return ensure_operator(handle) && pg_curve_edit_set && pg_curve_edit_set(handle->backend.document_data(), on != 0) ? 1 : 0;
}
int project_grease_gp_curve_edit_on(const ProjectGreaseGPHandle *handle)
{
  if (!handle) return 0;
  const bGPdata *gpd = const_cast<ProjectGreaseGPHandle *>(handle)->backend.document_data();
  return gpd && GPENCIL_CURVE_EDIT_SESSIONS_ON(gpd) ? 1 : 0;
}
int project_grease_gp_curve_points(const ProjectGreaseGPHandle *handle, float *out, int capacity)
{
  if (!handle || !pg_curve_points) return 0;
  return pg_curve_points(const_cast<ProjectGreaseGPHandle *>(handle)->backend.document_data(), out, capacity);
}
int project_grease_gp_curve_select(ProjectGreaseGPHandle *handle, int layer, int stroke, int point, int part, int extend)
{
  return ensure_operator(handle) && pg_curve_select && pg_curve_select(handle->backend.document_data(), layer, stroke, point, part, extend != 0) ? 1 : 0;
}
int project_grease_gp_curve_translate(ProjectGreaseGPHandle *handle, float dx, float dy)
{
  return ensure_operator(handle) && pg_curve_translate ? pg_curve_translate(handle->backend.document_data(), dx, dy) : 0;
}

int project_grease_gp_autokey_held(ProjectGreaseGPHandle *handle, int cfra)
{
  if (!ensure_operator(handle)) return 0;
  bGPdata *gpd = handle->backend.document_data();
  if (!gpd) return 0;
  int added = 0;
  for (bGPDlayer *gpl = (bGPDlayer *)gpd->layers.first; gpl; gpl = gpl->next) {
    if (!BKE_gpencil_layer_is_editable(gpl)) continue;
    bGPDframe *held = BKE_gpencil_layer_frame_get(gpl, cfra, GP_GETFRAME_USE_PREV);
    if (held == nullptr || held->framenum == cfra || held->strokes.first == nullptr) continue;
    gpl->actframe = held;
    if (bGPDframe *copy = BKE_gpencil_frame_addcopy(gpl, cfra)) { gpl->actframe = copy; added++; }
  }
  if (added) BKE_gpencil_batch_cache_dirty_tag(gpd);
  return added;
}

int project_grease_gp_last_palette(int *out, int capacity)
{
  const unsigned int *cols = nullptr;
  const int n = pg_wm_last_palette ? pg_wm_last_palette(&cols) : 0;
  for (int i = 0; i < n && i < capacity && out; i++) out[i] = static_cast<int>(cols[i]);
  return n;
}

void project_grease_gp_clear_selection(ProjectGreaseGPHandle *handle)
{
  if (ensure_ready(handle)) handle->backend.clear_selection();
}

int project_grease_gp_lasso_select(ProjectGreaseGPHandle *handle, const float *xy, int count, int additive,
                                  float px_per_unit)
{
  if (!ensure_ready(handle) || !xy) return 0;
  return handle->backend.lasso_select(xy, count, additive != 0, px_per_unit);
}


int project_grease_gp_operator_call(ProjectGreaseGPHandle *handle, const char *idname, int cfra,
                                    int actcol, const float *props, int prop_count)
{
  if (!ensure_operator(handle)) return PG_OPERATOR_CANCELLED;
  /* shortcut: auto-keying is always on (the app keys new drawing on the current frame); read it
   * from the project settings once the app has an auto-key toggle */
  PGOpContext C = {handle->backend.document_data(), handle->backend.active_layer_data(), cfra, true, actcol};
  int flag = 0;
  const bool layers = pg_wm_operator_changes_layers(idname);
  std::vector<bGPDlayer *> before;
  if (layers && C.gpd) {
    before = handle->backend.layer_list();
    if (C.active_layer) BKE_gpencil_layer_active_set(C.gpd, C.active_layer); /* Blender reads the flag */
  }
  const int status = pg_wm_operator_call(&C, idname, props, prop_count, &flag);
  if ((status & PG_OPERATOR_FINISHED) && layers) {
    const bool dup = std::strcmp(idname, "GPENCIL_OT_layer_duplicate") == 0;
    handle->backend.remap_layers(before, dup ? C.active_layer : nullptr);
  }
  else if (status & PG_OPERATOR_FINISHED) handle->backend.sync_active_frame(); /* paste / delete frame move actframe */
  return (status & 0xff) | (flag << 8) | ((C.actcol & 0xffff) << 16);
}

int project_grease_gp_apply_edit_command(ProjectGreaseGPHandle *handle,
                                         int command,
                                         const float *args,
                                         int arg_count)
{
  if (!ensure_operator(handle)) return 0;

  switch (command) {
    case 1: // select all: args[0] = mode
      return handle->backend.select_all(
                 arg_count > 0 ? static_cast<int>(args[0]) : 0)
             ? 1
             : 0;
    case 2: // circle select: x, y, radius, mode
      if (!args || arg_count < 4) return 0;
      return handle->backend.select_circle(args[0], args[1], args[2],
                                           static_cast<int>(args[3]));
    case 3: // reverse selected strokes
      return handle->backend.reverse_selected_strokes() ? 1 : 0;
    case 4: // dissolve selected points
      return handle->backend.dissolve_selected_points() ? 1 : 0;
    case 5: // merge selected points: threshold
      if (!args || arg_count < 1) return 0;
      return handle->backend.merge_selected_points(args[0]) ? 1 : 0;
    case 6: // reorder selected strokes: direction
      return handle->backend.reorder_selected_strokes(
                 arg_count > 0 ? static_cast<int>(args[0]) : 1)
             ? 1
             : 0;
    case 7: // join selected strokes
      return handle->backend.join_selected_strokes() ? 1 : 0;
    case 8: // select first points: only_selected_strokes, extend
      return handle->backend.select_first_points(
                 arg_count > 0 && args[0] != 0.0f,
                 arg_count > 1 && args[1] != 0.0f)
             ? 1
             : 0;
    case 9: // select grouped: 0=layer, 1=material
      return handle->backend.select_grouped(
                 arg_count > 0 ? static_cast<int>(args[0]) : 0)
             ? 1
             : 0;
    default:
      // Selection-aware editing (ids 31..37), then the selection operators (20..30).
      if (command == PG_EDIT7_CMD_LAYER_MERGE) {
        return handle->backend.merge_layer_down() ? 1 : 0;
      }
      if (command == PG_INTERP_CMD) {
        const int changed = pg_gp_interp_dispatch(handle->backend.document_data(), handle->backend.active_layer_data(), args, arg_count);
        if (changed) handle->backend.sync_active_frame();
        return changed;
      }
      if (command >= PG_EDIT10_CMD_FIRST && command <= PG_EDIT10_CMD_LAST) {
        return pg_gp_edit10_dispatch(handle->backend.document_data(),
                                     handle->backend.active_layer_data(),
                                     command,
                                     args,
                                     arg_count);
      }
      if (command >= PG_EDIT9_CMD_FIRST && command <= PG_EDIT9_CMD_LAST) {
        const int changed = pg_gp_edit9_dispatch(handle->backend.document_data(),
                                                 handle->backend.active_layer_data(),
                                                 command,
                                                 args,
                                                 arg_count);
        /* moving, scaling and pasting frames can renumber or free the layer's actframe */
        if (changed && command >= PG_EDIT9_CMD_FRAMES_MOVE && command <= PG_EDIT9_CMD_FRAMES_PASTE) {
          handle->backend.sync_active_frame();
        }
        return changed;
      }
      if (command >= PG_EDIT5_CMD_FIRST && command <= PG_EDIT5_CMD_LAST) {
        return pg_gp_edit5_dispatch(handle->backend.document_data(),
                                    handle->backend.active_layer_data(),
                                    command,
                                    args,
                                    arg_count);
      }
      if (command >= PG_EDIT_CMD_FIRST && command <= PG_EDIT_CMD_LAST) {
        const int changed = pg_gp_edit_dispatch(handle->backend.document_data(),
                                                handle->backend.active_layer_data(),
                                                command,
                                                args,
                                                arg_count);
        if (changed && (command == PG_EDIT3_CMD_BLANK_FRAME || command == PG_EDIT3_CMD_CLEAN_DUP_FRAMES)) {
          /* these move the layer's actframe (and clean may free the cached one) */
          handle->backend.sync_active_frame();
        }
        return changed;
      }
      return pg_gp_select_dispatch(handle->backend.document_data(),
                                   handle->backend.active_layer_data(),
                                   command,
                                   args,
                                   arg_count);
  }
}


int project_grease_gp_annotation_command(ProjectGreaseGPHandle *handle, int command, const float *args, int arg_count)
{
  if (!ensure_ready(handle)) return 0;
  bGPdata *annot = handle->backend.annotation_data();
  if (!annot) return 0;
  const int frame = handle->backend.current_frame_number();
#if defined(__ANDROID__) && defined(__has_include)
#if __has_include(<android/log.h>)
  // Sweep evidence (annotations test): the commands the touch path sends.
  if (command != PG_ANNOT_CMD_ADD_POINT && command != PG_ANNOT_CMD_COUNT) {
    __android_log_print(ANDROID_LOG_INFO, "ProjectGrease", "annotcmd %d frame=%d strokes=%d", command, frame, pg_annot_stroke_count(annot));
  }
#endif
#endif
  switch (command) {
    case PG_ANNOT_CMD_BEGIN:
      return pg_annot_begin(annot, frame);
    case PG_ANNOT_CMD_ADD_POINT:
      return args && arg_count >= 2 ? pg_annot_add_point(annot, args[0], args[1]) : 0;
    case PG_ANNOT_CMD_END:
      return pg_annot_end(annot);
    case PG_ANNOT_CMD_CANCEL:
      pg_annot_cancel(annot);
      return 1;
    case PG_ANNOT_CMD_ERASE:
      return args && arg_count >= 3 ? pg_annot_erase(annot, frame, args[0], args[1], args[2]) : 0;
    case PG_ANNOT_CMD_CLEAR:
      return pg_annot_clear(annot);
    case PG_ANNOT_CMD_SET_STYLE:
      if (!args || arg_count < 5) return 0;
      pg_annot_set_style(annot, args, args[4]);
      return 1;
    case PG_ANNOT_CMD_SET_VISIBLE:
      if (!args || arg_count < 1) return 0;
      handle->backend.set_annotations_visible(args[0] != 0.0f);
      return 1;
    case PG_ANNOT_CMD_COUNT:
      return pg_annot_stroke_count(annot);
    default:
      return 0;
  }
}

int project_grease_gp_annotation_style(const ProjectGreaseGPHandle *handle, float out[6])
{
  if (!handle || !out) return 0;
  float th = 0.0f;
  if (!pg_annot_get_style(handle->backend.annotation_data(), out, &th)) return 0;
  out[4] = th;
  out[5] = handle->backend.annotations_visible() ? 1.0f : 0.0f;
  return 1;
}

int project_grease_gp_annotation_dump(const ProjectGreaseGPHandle *handle, float *out, int capacity)
{
  return handle ? pg_annot_dump(handle->backend.annotation_data(), out, capacity) : 0;
}

int project_grease_gp_annotation_load(ProjectGreaseGPHandle *handle, const float *data, int count)
{
  if (!ensure_ready(handle)) return 0;
  return pg_annot_load(handle->backend.annotation_data(), data, count);
}

int project_grease_gp_get_point(const ProjectGreaseGPHandle *handle,
                                  int stroke_index,
                                  int point_index,
                                  ProjectGreaseGPPoint *out)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) || !out) {
    return 0;
  }

  project_grease::gp::StrokePoint native_point{};
  if (!handle->backend.get_point(stroke_index, point_index, &native_point)) {
    return 0;
  }

  out->x = native_point.x;
  out->y = native_point.y;
  out->z = native_point.z;
  out->pressure = native_point.pressure;
  out->strength = native_point.strength;
  out->time = native_point.time;
  return 1;
}

int project_grease_gp_get_stroke_info(const ProjectGreaseGPHandle *handle, int stroke_index, PGStrokeInfo *out)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) || !out) {
    return 0;
  }
  return handle->backend.get_stroke_info(stroke_index, out) ? 1 : 0;
}

int project_grease_gp_get_point_color(const ProjectGreaseGPHandle *handle,
                                      int stroke_index,
                                      int point_index,
                                      float out_rgba[4])
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) || !out_rgba) {
    return 0;
  }
  project_grease::gp::StrokePoint native_point{};
  if (!handle->backend.get_point(stroke_index, point_index, &native_point)) {
    return 0;
  }
  out_rgba[0] = native_point.r;
  out_rgba[1] = native_point.g;
  out_rgba[2] = native_point.b;
  out_rgba[3] = native_point.a;
  return 1;
}

int project_grease_gp_add_stroke(ProjectGreaseGPHandle *handle,
                                 const ProjectGreaseGPPoint *points,
                                 const float *colors,
                                 int count,
                                 const PGStrokeInfo *info)
{
  if (!ensure_operator(handle) || !points || count < 1 || !info) {
    return 0;
  }
  std::vector<project_grease::gp::StrokePoint> native_points(static_cast<size_t>(count));
  for (int i = 0; i < count; ++i) {
    project_grease::gp::StrokePoint &dst = native_points[static_cast<size_t>(i)];
    dst.x = points[i].x;
    dst.y = points[i].y;
    dst.z = points[i].z;
    dst.pressure = points[i].pressure;
    dst.strength = points[i].strength;
    dst.time = points[i].time;
    if (colors) {
      dst.r = colors[i * 4];
      dst.g = colors[i * 4 + 1];
      dst.b = colors[i * 4 + 2];
      dst.a = colors[i * 4 + 3];
    }
  }
  return handle->backend.add_stroke(native_points.data(), count, *info) ? 1 : 0;
}

int project_grease_gp_get_layer_info(const ProjectGreaseGPHandle *handle, int index, PGLayerInfo *out)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) || !out) {
    return 0;
  }
  return handle->backend.get_layer_info(index, out) ? 1 : 0;
}

int project_grease_gp_set_layer_opacity(ProjectGreaseGPHandle *handle, int index, float opacity)
{
  return ensure_ready(handle) && handle->backend.set_layer_opacity(index, opacity) ? 1 : 0;
}

int project_grease_gp_vertex_group_count(const ProjectGreaseGPHandle *handle)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) ? handle->backend.vertex_group_count() : 0;
}

int project_grease_gp_vertex_group_name(const ProjectGreaseGPHandle *handle, int group, char *name, int name_capacity)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) &&
                 handle->backend.vertex_group_name(group, name, name_capacity)
             ? 1
             : 0;
}

int project_grease_gp_vertex_group_add(ProjectGreaseGPHandle *handle, const char *name)
{
  return ensure_ready(handle) ? handle->backend.vertex_group_add(name) : -1;
}

int project_grease_gp_vertex_group_remove(ProjectGreaseGPHandle *handle, int group)
{
  return ensure_ready(handle) && handle->backend.vertex_group_remove(group) ? 1 : 0;
}

int project_grease_gp_vertex_group_rename(ProjectGreaseGPHandle *handle, int group, const char *name)
{
  return ensure_ready(handle) && handle->backend.vertex_group_rename(group, name) ? 1 : 0;
}

int project_grease_gp_vertex_group_active(const ProjectGreaseGPHandle *handle)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) ? handle->backend.vertex_group_active() : -1;
}

int project_grease_gp_set_vertex_group_active(ProjectGreaseGPHandle *handle, int group)
{
  return ensure_ready(handle) && handle->backend.set_vertex_group_active(group) ? 1 : 0;
}

int project_grease_gp_point_weight_count(const ProjectGreaseGPHandle *handle, int stroke_index, int point_index)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) ? handle->backend.point_weight_count(stroke_index, point_index) : 0;
}

int project_grease_gp_point_weight_at(const ProjectGreaseGPHandle *handle, int stroke_index, int point_index, int k, int *group, float *weight)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) &&
                 handle->backend.point_weight_at(stroke_index, point_index, k, group, weight)
             ? 1
             : 0;
}

int project_grease_gp_set_point_weight(ProjectGreaseGPHandle *handle, int stroke_index, int point_index, int group, float weight)
{
  return ensure_ready(handle) && handle->backend.set_point_weight(stroke_index, point_index, group, weight) ? 1 : 0;
}

int project_grease_gp_layer_use_mask(const ProjectGreaseGPHandle *handle, int layer_index)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) && handle->backend.layer_use_mask(layer_index) ? 1 : 0;
}

int project_grease_gp_set_layer_use_mask(ProjectGreaseGPHandle *handle, int layer_index, int enabled)
{
  return ensure_ready(handle) && handle->backend.set_layer_use_mask(layer_index, enabled != 0) ? 1 : 0;
}

int project_grease_gp_mask_count(const ProjectGreaseGPHandle *handle, int layer_index)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) ? handle->backend.mask_count(layer_index) : 0;
}

int project_grease_gp_mask_add(ProjectGreaseGPHandle *handle, int layer_index, int mask_layer_index)
{
  return ensure_ready(handle) && handle->backend.mask_add(layer_index, mask_layer_index) ? 1 : 0;
}

int project_grease_gp_mask_remove(ProjectGreaseGPHandle *handle, int layer_index, int mask_index)
{
  return ensure_ready(handle) && handle->backend.mask_remove(layer_index, mask_index) ? 1 : 0;
}

int project_grease_gp_mask_get(const ProjectGreaseGPHandle *handle, int layer_index, int mask_index, char *name, int name_capacity, int *flags)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) &&
                 handle->backend.mask_get(layer_index, mask_index, name, name_capacity, flags)
             ? 1
             : 0;
}

int project_grease_gp_mask_set_flags(ProjectGreaseGPHandle *handle, int layer_index, int mask_index, int flags)
{
  return ensure_ready(handle) && handle->backend.mask_set_flags(layer_index, mask_index, flags) ? 1 : 0;
}

int project_grease_gp_modifier_count(const ProjectGreaseGPHandle *handle, int layer_index)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) {
    return 0;
  }
  return handle->backend.modifier_count(layer_index);
}

int project_grease_gp_modifier_add(ProjectGreaseGPHandle *handle, int layer_index, int type)
{
  return ensure_ready(handle) ? handle->backend.modifier_add(layer_index, type) : -1;
}

int project_grease_gp_modifier_remove(ProjectGreaseGPHandle *handle, int layer_index, int modifier_index)
{
  return ensure_ready(handle) && handle->backend.modifier_remove(layer_index, modifier_index) ? 1 : 0;
}

int project_grease_gp_modifier_move(ProjectGreaseGPHandle *handle, int layer_index, int from_index, int to_index)
{
  return ensure_ready(handle) && handle->backend.modifier_move(layer_index, from_index, to_index) ? 1 : 0;
}

int project_grease_gp_modifier_set_enabled(ProjectGreaseGPHandle *handle, int layer_index, int modifier_index, int enabled)
{
  return ensure_ready(handle) &&
                 handle->backend.modifier_set_enabled(layer_index, modifier_index, enabled != 0)
             ? 1
             : 0;
}

int project_grease_gp_modifier_set_params(ProjectGreaseGPHandle *handle, int layer_index, int modifier_index, const float *params, int count)
{
  return ensure_ready(handle) &&
                 handle->backend.modifier_set_params(layer_index, modifier_index, params, count)
             ? 1
             : 0;
}

int project_grease_gp_modifier_get(const ProjectGreaseGPHandle *handle, int layer_index, int modifier_index, int *type, int *enabled, float *params, int capacity)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) {
    return -1;
  }
  return handle->backend.modifier_get(layer_index, modifier_index, type, enabled, params, capacity);
}

int project_grease_gp_modifier_apply(ProjectGreaseGPHandle *handle, int layer_index, int modifier_index)
{
  return ensure_operator(handle) && handle->backend.modifier_apply(layer_index, modifier_index) ? 1 : 0;
}

int project_grease_gp_fx_count(const ProjectGreaseGPHandle *handle, int layer_index)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) {
    return 0;
  }
  return handle->backend.fx_count(layer_index);
}

int project_grease_gp_fx_add(ProjectGreaseGPHandle *handle, int layer_index, int type)
{
  return ensure_ready(handle) ? handle->backend.fx_add(layer_index, type) : -1;
}

int project_grease_gp_fx_remove(ProjectGreaseGPHandle *handle, int layer_index, int fx_index)
{
  return ensure_ready(handle) && handle->backend.fx_remove(layer_index, fx_index) ? 1 : 0;
}

int project_grease_gp_fx_move(ProjectGreaseGPHandle *handle, int layer_index, int from_index, int to_index)
{
  return ensure_ready(handle) && handle->backend.fx_move(layer_index, from_index, to_index) ? 1 : 0;
}

int project_grease_gp_fx_set_enabled(ProjectGreaseGPHandle *handle, int layer_index, int fx_index, int enabled)
{
  return ensure_ready(handle) && handle->backend.fx_set_enabled(layer_index, fx_index, enabled != 0) ? 1 : 0;
}

int project_grease_gp_fx_set_target(ProjectGreaseGPHandle *handle, int layer_index, int fx_index, int target)
{
  return ensure_ready(handle) && handle->backend.fx_set_target(layer_index, fx_index, target) ? 1 : 0;
}

int project_grease_gp_fx_target(const ProjectGreaseGPHandle *handle, int layer_index, int fx_index)
{
  return ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) ? handle->backend.fx_target(layer_index, fx_index) : -1;
}

int project_grease_gp_fx_set_params(ProjectGreaseGPHandle *handle, int layer_index, int fx_index, const float *params, int count)
{
  return ensure_ready(handle) && handle->backend.fx_set_params(layer_index, fx_index, params, count) ? 1 : 0;
}

int project_grease_gp_fx_get(const ProjectGreaseGPHandle *handle, int layer_index, int fx_index, int *type, int *enabled, float *params, int capacity)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) {
    return -1;
  }
  return handle->backend.fx_get(layer_index, fx_index, type, enabled, params, capacity);
}

int project_grease_gp_get_material_info(const ProjectGreaseGPHandle *handle, int index, PGMaterialInfo *out)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle)) || !out) {
    return 0;
  }
  return handle->backend.get_material_info(index, out) ? 1 : 0;
}

int project_grease_gp_set_point(ProjectGreaseGPHandle *handle,
                                int stroke_index,
                                int point_index,
                                ProjectGreaseGPPoint point)
{
  if (!ensure_operator(handle)) {
    return 0;
  }
  project_grease::gp::StrokePoint native_point{};
  native_point.x = point.x;
  native_point.y = point.y;
  native_point.z = point.z;
  native_point.pressure = point.pressure;
  native_point.strength = point.strength;
  native_point.time = point.time;
  return handle->backend.set_point(stroke_index, point_index, native_point) ? 1 : 0;
}

int project_grease_gp_material_count(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return 0;
  return handle->backend.material_count();
}
int project_grease_gp_create_material(ProjectGreaseGPHandle *handle)
{
  return ensure_ready(handle) && handle->backend.create_material() ? 1 : 0;
}
int project_grease_gp_set_material_colors(ProjectGreaseGPHandle *handle, int index, const float stroke_rgba[4], const float fill_rgba[4])
{
  return ensure_ready(handle) && handle->backend.set_material_colors(index, stroke_rgba, fill_rgba) ? 1 : 0;
}
int project_grease_gp_set_material_visibility(ProjectGreaseGPHandle *handle, int index, int visible)
{
  return ensure_ready(handle) && handle->backend.set_material_visibility(index, visible != 0) ? 1 : 0;
}
int project_grease_gp_set_material_stroke_enabled(ProjectGreaseGPHandle *handle, int index, int enabled)
{
  return ensure_ready(handle) && handle->backend.set_material_stroke_enabled(index, enabled != 0) ? 1 : 0;
}

int project_grease_gp_set_material_fill_enabled(ProjectGreaseGPHandle *handle, int index, int enabled)
{
  return ensure_ready(handle) && handle->backend.set_material_fill_enabled(index, enabled != 0) ? 1 : 0;
}
int project_grease_gp_smooth_stroke(ProjectGreaseGPHandle *handle, int index, float influence, int iterations)
{
  return ensure_operator(handle) && handle->backend.smooth_stroke(index, influence, iterations) ? 1 : 0;
}

int project_grease_gp_apply_legacy_geometry_batch(
    ProjectGreaseGPHandle *handle,
    int stroke_index,
    const ProjectGreaseGPLegacyGeometryOp *operations,
    int operation_count)
{
  if (!ensure_operator(handle) || !operations || operation_count <= 0) {
    return 0;
  }

  std::vector<project_grease::gp::Backend::LegacyGeometryOp> native_operations;
  native_operations.reserve(static_cast<size_t>(operation_count));

  for (int i = 0; i < operation_count; ++i) {
    const ProjectGreaseGPLegacyGeometryOp &src = operations[i];
    project_grease::gp::Backend::LegacyGeometryOp dst{};
    if (src.type < 0 ||
        src.type > static_cast<int>(
                       project_grease::gp::Backend::LegacyGeometryOpType::RandomColor)) {
      return 0;
    }
    dst.type = static_cast<project_grease::gp::Backend::LegacyGeometryOpType>(src.type);
    dst.value0 = src.value0;
    dst.value1 = src.value1;
    dst.value2 = src.value2;
    dst.int0 = src.int0;
    dst.int1 = src.int1;
    dst.flag0 = src.flag0 != 0;
    dst.flag1 = src.flag1 != 0;
    native_operations.push_back(dst);
  }

  return handle->backend.apply_legacy_geometry_batch(
             stroke_index, native_operations.data(), operation_count)
             ? 1
             : 0;
}

int project_grease_gp_apply_blender_modifier(ProjectGreaseGPHandle *handle,
                                              int index,
                                              int modifier_type,
                                              float factor,
                                              int iterations)
{
  return ensure_operator(handle) &&
                 handle->backend.apply_blender_modifier(index, modifier_type, factor, iterations)
             ? 1
             : 0;
}

int project_grease_gp_apply_blender_modifier_named(ProjectGreaseGPHandle *handle,
                                                    int index,
                                                    const char *name,
                                                    float factor,
                                                    int iterations)
{
  if (!ensure_operator(handle) || !name) return 0;
  const std::string key(name);
  int type = -1;
  if (key == "SMOOTH") type = eGpencilModifierType_Smooth;
  else if (key == "SIMPLIFY") type = eGpencilModifierType_Simplify;
  else if (key == "SUBDIVIDE") type = eGpencilModifierType_Subdiv;
  else return 0;
  return handle->backend.apply_blender_modifier(index, type, factor, iterations) ? 1 : 0;
}

int project_grease_gp_apply_blender_modifier_stack(ProjectGreaseGPHandle *handle,
                                                   int index,
                                                   const int *modifier_types,
                                                   int modifier_count,
                                                   float factor,
                                                   int iterations)
{
  if (!ensure_operator(handle) || !modifier_types || modifier_count <= 0) {
    return 0;
  }
  return handle->backend.apply_blender_modifier_stack(
             index, modifier_types, modifier_count, factor, iterations)
             ? 1
             : 0;
}

int project_grease_gp_set_onion_skin(ProjectGreaseGPHandle *handle, int enabled, int before, int after, float opacity)
{
  return ensure_ready(handle) && handle->backend.set_onion_skin(enabled != 0, before, after, opacity) ? 1 : 0;
}
int project_grease_gp_set_multiframe_editing(ProjectGreaseGPHandle *handle, int enabled)
{
  return ensure_ready(handle) && handle->backend.set_multiframe_editing(enabled != 0) ? 1 : 0;
}

int project_grease_gp_fill_stroke(ProjectGreaseGPHandle *handle, int index)
{
  return ensure_operator(handle) && handle->backend.fill_stroke(index) ? 1 : 0;
}


void project_grease_gp_set_fill_screen_map(ProjectGreaseGPHandle *handle, float scale, float origin_x, float origin_y, float rotation)
{
  if (handle) handle->backend.set_fill_screen_map(scale, origin_x, origin_y, rotation);
}

void project_grease_gp_set_fill_factor(ProjectGreaseGPHandle *handle, float factor)
{
  if (handle) handle->backend.set_fill_factor(factor);
}

int project_grease_gp_fill_at_screen(ProjectGreaseGPHandle *handle,
                                     const float *rgba,
                                     int width,
                                     int height,
                                     int seed_x,
                                     int seed_y,
                                     int fill_leak,
                                     int dilate_pixels,
                                     int material_index,
                                     float thickness)
{
  if (!ensure_operator(handle)) return 0;
  return handle->backend.fill_at_screen(
      rgba,
      width,
      height,
      seed_x,
      seed_y,
      fill_leak,
      dilate_pixels,
      {material_index, thickness}) ? 1 : 0;
}

int project_grease_gp_fill_at_mask(ProjectGreaseGPHandle *handle, const float *rgba, int mask_w, int mask_h,
                                   int width, int height, int seed_x, int seed_y, int fill_leak,
                                   int dilate_pixels, int material_index, float thickness)
{
  if (!ensure_operator(handle)) return 0;
  return handle->backend.fill_at_screen(rgba, width, height, seed_x, seed_y, fill_leak, dilate_pixels,
                                        {material_index, thickness}, mask_w, mask_h) ? 1 : 0;
}

struct PGFillJob {
  std::vector<project_grease::gp::StrokePoint> points;
  uint64_t token = 0; // Backend::fill_token() at capture; 0 = unchecked
};
struct PGFillSnapshot {
  project_grease::gp::Backend::FillSnapshot snap;
};
PGFillSnapshot *project_grease_gp_fill_snapshot(ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(handle)) return nullptr;
  auto *s = new PGFillSnapshot();
  s->snap = handle->backend.fill_snapshot();
  return s;
}
void project_grease_gp_fill_snapshot_free(PGFillSnapshot *snap) { delete snap; }
PGFillJob *project_grease_gp_fill_outline_snapshot(const PGFillSnapshot *snap, const float *rgba, int mask_w,
                                                   int mask_h, int width, int height, int seed_x, int seed_y,
                                                   int fill_leak, int dilate_pixels)
{
  if (!snap) return nullptr;
  auto *job = new PGFillJob();
  if (!project_grease::gp::Backend::fill_outline_snapshot(snap->snap, rgba, width, height, seed_x, seed_y,
                                                          fill_leak, dilate_pixels, mask_w, mask_h, job->points,
                                                          nullptr)) {
    delete job;
    return nullptr;
  }
  job->token = snap->snap.token;
  return job;
}
PGFillJob *project_grease_gp_fill_outline(ProjectGreaseGPHandle *handle, const float *rgba, int mask_w, int mask_h,
                                          int width, int height, int seed_x, int seed_y, int fill_leak,
                                          int dilate_pixels)
{
  if (!handle) return nullptr;
  auto *job = new PGFillJob();
  if (!handle->backend.fill_outline(rgba, width, height, seed_x, seed_y, fill_leak, dilate_pixels, mask_w, mask_h,
                                    job->points)) {
    delete job;
    return nullptr;
  }
  job->token = handle->backend.fill_token();
  return job;
}
int project_grease_gp_fill_commit(ProjectGreaseGPHandle *handle, PGFillJob *job, int material_index, float thickness)
{
  if (!job) return 0;
  // fill_commit_checked: refuses when the frame / layer / document is not the captured one.
  const bool ok = ensure_operator(handle) &&
                  handle->backend.fill_commit_checked(job->points, {material_index, thickness}, job->token);
  delete job;
  return ok ? 1 : 0;
}
void project_grease_gp_fill_job_free(PGFillJob *job) { delete job; }

int project_grease_gp_fill_render_size(const ProjectGreaseGPHandle *handle, int view_size)
{
  return handle ? pg_fill_render_size(view_size, handle->backend.fill_factor()) : view_size;
}

int project_grease_gp_frame_end(const ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return 1;
  return handle->backend.frame_end();
}
int project_grease_gp_frame_numbers(const ProjectGreaseGPHandle *handle, int *out_frames, int capacity)
{
  if (!ensure_ready(const_cast<ProjectGreaseGPHandle *>(handle))) return 0;
  return handle->backend.frame_numbers(out_frames, capacity);
}
int project_grease_gp_interpolate_frame_eased(ProjectGreaseGPHandle *handle, int source_frame, int target_frame, int result_frame, float factor, int easing_type, int easing_mode)
{
  return ensure_operator(handle) &&
                 handle->backend.interpolate_frame(source_frame, target_frame, result_frame, factor,
                                                   easing_type, easing_mode)
             ? 1
             : 0;
}

int project_grease_gp_interpolate_frame(ProjectGreaseGPHandle *handle, int source_frame, int target_frame, int result_frame, float factor)
{
  return ensure_operator(handle) && handle->backend.interpolate_frame(source_frame, target_frame, result_frame, factor) ? 1 : 0;
}


// ---- Native tool session --------------------------------------------------------------------
// Draw sink: the backend's stroke buffer, as the former per-point JNI calls used it.
// the brush's stroke settings for the next stroke (PGToolDrawSink.style, called before begin)
static void tool_sink_style(void *user, float hardness, int caps, float aspect_x, float aspect_y)
{
  auto *handle = static_cast<ProjectGreaseGPHandle *>(user);
  handle->tool_style.hardness = hardness; handle->tool_style.caps = caps;
  handle->tool_style.aspect_x = aspect_x; handle->tool_style.aspect_y = aspect_y;
}
static int tool_sink_begin(void *user, int material, float thickness)
{
  auto *handle = static_cast<ProjectGreaseGPHandle *>(user);
  project_grease::gp::StrokeStyle style = handle->tool_style;
  style.material_index = material; style.thickness = thickness;
  handle->tool_style = project_grease::gp::StrokeStyle{};
  return handle->backend.begin_stroke(style) ? 1 : 0;
}
static int tool_sink_add(void *user, float x, float y, float pressure, float strength, float time)
{
  auto *handle = static_cast<ProjectGreaseGPHandle *>(user);
  // Floors as the former Kotlin sender: pressure at GPENCIL_ALPHA_OPACITY_THRESH, strength >= 0.
  return handle->backend.add_point(project_grease::gp::StrokePoint{
             x, y, 0.0f, std::max(pressure, 0.001f), std::max(strength, 0.0f), time})
             ? 1
             : 0;
}
static int tool_sink_end(void *user)
{
  return static_cast<ProjectGreaseGPHandle *>(user)->backend.end_stroke() ? 1 : 0;
}
static void tool_sink_cancel(void *user)
{
  static_cast<ProjectGreaseGPHandle *>(user)->backend.cancel_stroke();
}

extern "C" __attribute__((weak)) void project_grease_view3d_stroke_done(bGPdata *gpd, bGPDstroke *gps);
int project_grease_gp_tool_samples(ProjectGreaseGPHandle *handle,
                                   int tool,
                                   const float *samples,
                                   int count,
                                   int phase,
                                   const float *params,
                                   int param_count)
{
  if (!ensure_operator(handle)) return 0;
  if (!handle->tool_session) {
    handle->tool_session = pg_tool_session_new();
    if (!handle->tool_session) return 0;
  }
  bGPdata *gpd = handle->backend.document_data();
  const PGToolDrawSink sink = {handle, tool_sink_begin, tool_sink_add, tool_sink_end, tool_sink_cancel, tool_sink_style};
  // The paint tools run as Blender's modal operators (GPENCIL_OT_draw / sculpt_paint / ...).
  PGOpContext C = {gpd, handle->backend.active_layer_data(), 0, true, 0, handle->tool_session, &sink};
  int status = 0;
  // A gesture never survives a document replacement (reset / load / undo): drop it without touching
  // the old strokes (pointer + generation, see tool_generation). This also guards BEGIN, whose implicit
  // cancel of an open gesture would otherwise walk freed strokes.
  if (tool_session_stale(handle)) {
    tool_abort(handle, false);
    if (phase != PG_TOOL_PHASE_BEGIN) return 0;
  }
  if (phase == PG_TOOL_PHASE_BEGIN) {
    handle->tool_gpd = gpd;
    handle->tool_generation = handle->backend.document_generation();
  }
  bGPDlayer *draw_layer = (tool == PG_TOOL_DRAW && phase == PG_TOOL_PHASE_END) ? handle->backend.active_layer_data() : nullptr;
  void *last_before = (draw_layer && draw_layer->actframe) ? draw_layer->actframe->strokes.last : nullptr;
  int result = pg_wm_modal_tool(&C, tool, phase, samples, count, params, param_count, &status);
  // 3D viewport: the new stroke is placed on the drawing plane (android_gp_view3d.inc)
  if (draw_layer && project_grease_view3d_stroke_done && draw_layer->actframe &&
      draw_layer->actframe->strokes.last != last_before && draw_layer->actframe->strokes.last)
    project_grease_view3d_stroke_done(gpd, static_cast<bGPDstroke *>(draw_layer->actframe->strokes.last));
  if (phase == PG_TOOL_PHASE_BEGIN) {
    // The gesture that BEGIN cut off left edits nobody recorded: report them as ENDED so the caller
    // records an undo step for them (it must not call history_record itself twice for them).
    if (pg_tool_session_take_unrecorded(handle->tool_session) && result != 0) result |= PG_TOOL_RESULT_ENDED;
  }
  if (!pg_tool_session_is_open(handle->tool_session)) handle->tool_gpd = nullptr; // refused / ended / cancelled
  return result;
}

int project_grease_gp_cancel_tool_session(ProjectGreaseGPHandle *handle)
{
  if (!ensure_ready(handle)) return 0;
  const bool stale = tool_session_stale(handle);
  const int result = tool_abort(handle, !stale);
  handle->backend.lattice_end(false); // an open Lasso Warp is a modal too: revert it
  handle->backend.transform_end(true); // so is an open stroke transform
  return (result & PG_TOOL_RESULT_ENDED) != 0 ? 1 : 0;
}

/* Rig (project_grease_armature_bridge.cpp) */
int pg_arm_bridge_command(project_grease::gp::Backend &backend, int cmd, int bone, const float *args, int n,
                          const char *name);
int pg_arm_bridge_query(project_grease::gp::Backend &backend, int what, int bone, float x, float *out, int cap);

int project_grease_gp_armature_command(ProjectGreaseGPHandle *handle, int command, int bone,
                                       const float *args, int arg_count, const char *name)
{
  return ensure_operator(handle) ? pg_arm_bridge_command(handle->backend, command, bone, args, arg_count, name) : -1;
}

int project_grease_gp_armature_query(const ProjectGreaseGPHandle *handle, int what, int bone, float x,
                                     float *out, int capacity)
{
  ProjectGreaseGPHandle *h = const_cast<ProjectGreaseGPHandle *>(handle);
  return ensure_ready(h) ? pg_arm_bridge_query(h->backend, what, bone, x, out, capacity) : 0;
}

int project_grease_gp_armature_bone_name(const ProjectGreaseGPHandle *handle, int bone, char *name, int capacity)
{
  ProjectGreaseGPHandle *h = const_cast<ProjectGreaseGPHandle *>(handle);
  const PGArmature *a = ensure_ready(h) ? h->backend.armature(false) : nullptr;
  const char *n = a ? pg_arm_bone_name(a, bone) : nullptr;
  if (!n || !name || capacity <= 0) return 0;
  std::snprintf(name, static_cast<size_t>(capacity), "%s", n);
  return 1;
}

int project_grease_gp_armature_json(const ProjectGreaseGPHandle *handle, char *out, int capacity)
{
  ProjectGreaseGPHandle *h = const_cast<ProjectGreaseGPHandle *>(handle);
  if (!ensure_ready(h)) return 0;
  const std::string json = h->backend.armature_json();
  if (out && capacity > static_cast<int>(json.size())) std::memcpy(out, json.c_str(), json.size() + 1);
  return static_cast<int>(json.size());
}

int project_grease_gp_armature_load_json(ProjectGreaseGPHandle *handle, const char *json)
{
  return ensure_operator(handle) && handle->backend.armature_load_json(json) ? 1 : 0;
}
