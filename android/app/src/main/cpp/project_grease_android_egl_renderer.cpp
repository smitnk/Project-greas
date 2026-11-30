#include <algorithm>
#include <cmath>
#include <iterator>
#include <jni.h>

#include <android/log.h>
#include <android/native_window_jni.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES3/gl3.h>

#include <chrono>
#include <cstdint>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <set>
#include <memory>

#include "project_grease_gp_backend.h"
#include "project_grease_gp_bridge.h"
#include "project_grease_handle_registry.h"

namespace {

using GPHandle = ProjectGreaseGPHandle *;

extern "C" void project_grease_android_present_reset(void);
extern "C" int project_grease_android_present_trim(int all);
extern "C" void *project_grease_android_present_config_new();
extern "C" void project_grease_android_present_config_free(void *cfg);
extern "C" void project_grease_android_present_config_bind(void *cfg);
extern "C" void project_grease_android_present_context_lost(void);
extern "C" void project_grease_android_present_set_color(float r, float g, float b, float a);
extern "C" void project_grease_android_present_set_canvas_size(int width, int height);
extern "C" void project_grease_android_present_set_view_transform(float zoom, float pan_x, float pan_y);
extern "C" void project_grease_android_present_set_view_rotation(float radians);
extern "C" int project_grease_android_present_set_reference(const unsigned char *rgba, int w, int h);
extern "C" void project_grease_android_present_set_reference_style(int visible, float opacity);
extern "C" void project_grease_android_present_set_reference_exported(int exported);
extern "C" void project_grease_android_present_select_reference(int slot, int count);
extern "C" void project_grease_android_present_set_reference_transform(float dx, float dy, float scale, float rot, float sx, float sy);
extern "C" void project_grease_android_present_set_selection_overlay(int enabled);
extern "C" void project_grease_android_present_set_overlay_unselected(int show);
extern "C" const char *project_grease_android_present_renderer_info();
extern "C" void project_grease_android_present_set_engine(int enabled);
extern "C" void project_grease_android_present_set_weight_view(int group);
extern "C" void project_grease_android_present_set_vertex_opacity(float opacity);
extern "C" void project_grease_android_present_set_guide(int type, float cx, float cy, float angle, float spacing);
extern "C" void project_grease_android_present_set_fill_draw_mode(int mode);
extern "C" void project_grease_android_present_set_fill_extend(float factor);
extern "C" void project_grease_android_present_set_fill_collide(int collide);
extern "C" void project_grease_android_present_set_fill_modes(int extend_mode, int layer_mode);
extern "C" int project_grease_android_present_set_material_texture(int slot, int fill, const unsigned char *rgba, int w, int h);
extern "C" void project_grease_android_present_set_export_mode(int mode);
extern "C" void project_grease_android_present_get_canvas_map(int w, int h, float *scale, float *ox, float *oy, float *rotation);
extern "C" void pg_gp_select_set_region_view(float scale, float origin_x, float origin_y, float rotation, int width, int height);
extern "C" void project_grease_android_present_set_export_background(float r, float g, float b);
extern "C" void project_grease_android_present_cache_stats(long *stores, long *reuses);
extern "C" void project_grease_android_present_get_view_transform(float *zoom, float *pan_x, float *pan_y);
extern "C" void project_grease_android_present_set_view_transform(float zoom, float pan_x, float pan_y);
extern "C" int project_grease_android_present_pending_stroke(
    const project_grease::gp::StrokePoint *points, int count, float thickness);

// Fill, step 1 (GL thread): the stroke mask rendered and read back, downsampled to the fill size.
struct FillCapture {
  std::vector<GLubyte> pixels;  // raw screen readback; shrunk to rgba off the UI thread
  std::vector<float> rgba;
  int mw = 0, mh = 0, width = 0, height = 0, seed_x = 0, seed_y = 0;
  PGFillSnapshot *snap = nullptr; // taken at capture (document thread); owned here
  FillCapture() = default;
  FillCapture(const FillCapture &) = delete;
  FillCapture &operator=(const FillCapture &) = delete;
  ~FillCapture() { project_grease_gp_fill_snapshot_free(snap); }
};
// Fill workers: a renderer may be destroyed only when no nativeFillCompute is running on it, and a
// compute is refused for a renderer that is gone (its registry token is dead), so the worker never touches a
// freed Renderer.
static std::mutex g_fill_mutex;
static std::condition_variable g_fill_cv;
struct Renderer {
  EGLDisplay display = EGL_NO_DISPLAY;
  EGLContext context = EGL_NO_CONTEXT;
  EGLSurface surface = EGL_NO_SURFACE;
  ANativeWindow *window = nullptr;
  int width = 0;
  int height = 0;
  int gles_version = 0;
  GPHandle gp_handle = nullptr;
  jlong gp_token = 0; // registry token Kotlin holds for gp_handle (see project_grease_handle_registry.h)
  bool gp_connected = false;
  std::vector<ProjectGreaseGPPoint> preview_points;
  float preview_thickness = 1.0f;
  // Fill tool options (Blender brush defaults: dilate 1, fill_draw_mode BOTH, fill_factor 1).
  // fill_leak 0 = Blender's ceil(3 * fill_factor); a positive value overrides it.
  int fill_leak = 0;
  float fill_factor = 1.0f;  // brush fill_factor ("Precision")
  int fill_collide = 0;      // GP_BRUSH_FILL_STROKE_COLLIDE
  int fill_dilate = 1;
  int fill_draw_mode = 0;
  float fill_extend = 0.0f; // brush fill_extend_fac
  int fill_extend_mode = 0;  // GP_FILL_EMODE_EXTEND / RADIUS
  int fill_layer_mode = 0;   // GP_FILL_GPLMODE_*
  std::unique_ptr<FillCapture> fill_capture; // background fill: captured mask
  PGFillJob *fill_job = nullptr;                    // background fill: computed outline
  int fill_computing = 0;                           // nativeFillCompute calls in flight (g_fill_mutex)
  // EGL context recovery: every recovery bumps the epoch (Kotlin re-uploads textures when it changes);
  // gl_stale = the new context has not yet had its stale GL names dropped (no current surface).
  int context_epoch = 0;
  bool gl_stale = false;
  // Presenter settings of this renderer (export mode, view, canvas, overlays): bound for the calling
  // thread by from_handle(), so an export or a second renderer never changes another one's drawing.
  void *present_cfg = project_grease_android_present_config_new();
  ~Renderer() { project_grease_android_present_config_free(present_cfg); }
};

/* Handles are registry tokens, never pointers: a freed, reused or foreign token resolves to nullptr. */
pg_handles::Ref<Renderer> from_handle(jlong value)
{
  // the lease keeps the Renderer alive while the call runs (a concurrent destroy waits for it)
  pg_handles::Ref<Renderer> renderer = pg_handles::Registry<Renderer>::get(value);
  if (renderer.get()) project_grease_android_present_config_bind(renderer->present_cfg);
  return renderer;
}

jlong to_handle(Renderer *renderer)
{
  return pg_handles::Registry<Renderer>::add(renderer);
}

bool choose_config(Renderer &renderer, EGLConfig &config, bool es3)
{
  const EGLint renderable = es3 ? EGL_OPENGL_ES3_BIT_KHR : EGL_OPENGL_ES2_BIT;
  const EGLint config_attributes[] = {
      EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
      EGL_RENDERABLE_TYPE, renderable,
      EGL_RED_SIZE, 8,
      EGL_GREEN_SIZE, 8,
      EGL_BLUE_SIZE, 8,
      EGL_ALPHA_SIZE, 8,
      // Per-stroke single coverage in the presenter (a self-overlapping stroke is blended once).
      EGL_STENCIL_SIZE, 8,
      EGL_NONE,
  };

  EGLint config_count = 0;
  if (eglChooseConfig(renderer.display, config_attributes, &config, 1, &config_count) == EGL_TRUE &&
      config_count == 1) {
    return true;
  }
  // No stencil config: render without per-stroke coverage rather than not at all.
  EGLint no_stencil[sizeof(config_attributes) / sizeof(config_attributes[0])];
  std::copy(std::begin(config_attributes), std::end(config_attributes), no_stencil);
  for (size_t i = 0; no_stencil[i] != EGL_NONE; i += 2) {
    if (no_stencil[i] == EGL_STENCIL_SIZE) no_stencil[i + 1] = 0;
  }
  config_count = 0;
  return eglChooseConfig(renderer.display, no_stencil, &config, 1, &config_count) == EGL_TRUE &&
         config_count == 1;
}

bool create_context(Renderer &renderer, EGLConfig config, int version)
{
  const EGLint context_attributes[] = {
      EGL_CONTEXT_CLIENT_VERSION, version,
      EGL_NONE,
  };

  renderer.context = eglCreateContext(
      renderer.display, config, EGL_NO_CONTEXT, context_attributes);
  if (renderer.context == EGL_NO_CONTEXT) {
    return false;
  }

  renderer.gles_version = version;
  return true;
}

bool initialize_egl(Renderer &renderer)
{
  renderer.display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (renderer.display == EGL_NO_DISPLAY) {
    return false;
  }

  EGLint major = 0;
  EGLint minor = 0;
  if (eglInitialize(renderer.display, &major, &minor) != EGL_TRUE) {
    renderer.display = EGL_NO_DISPLAY;
    return false;
  }

  // EGL_DEFAULT_DISPLAY is process-wide: it stays initialized (never eglTerminate'd per renderer), since
  // terminating it would destroy every other renderer's / export's context and surface.
  if (eglBindAPI(EGL_OPENGL_ES_API) != EGL_TRUE) {
    renderer.display = EGL_NO_DISPLAY;
    return false;
  }

  EGLConfig config = nullptr;
  if (choose_config(renderer, config, true) && create_context(renderer, config, 3)) {
    return true;
  }

  if (renderer.context != EGL_NO_CONTEXT) {
    eglDestroyContext(renderer.display, renderer.context);
    renderer.context = EGL_NO_CONTEXT;
  }

  if (!choose_config(renderer, config, false) || !create_context(renderer, config, 2)) {
    renderer.display = EGL_NO_DISPLAY;
    return false;
  }

  return true;
}

void disconnect_blender_gp(Renderer &renderer)
{
  if (!renderer.gp_handle) {
    renderer.gp_connected = false;
    return;
  }

  // JNI calls still holding a lease on the token finish before the handle is freed
  pg_handles::Registry<ProjectGreaseGPHandle>::remove_and_wait(renderer.gp_token);
  project_grease_gp_destroy(renderer.gp_handle);

  renderer.gp_handle = nullptr;
  renderer.gp_token = 0;
  renderer.gp_connected = false;
}

bool connect_blender_gp(Renderer &renderer)
{
  disconnect_blender_gp(renderer);

  GPHandle handle = project_grease_gp_create();
  if (!handle) {
    return false;
  }

  if (!project_grease_gp_initialize_external_gpu(handle)) {
    project_grease_gp_destroy(handle);
    return false;
  }

  renderer.gp_handle = handle;
  renderer.gp_token = pg_handles::Registry<ProjectGreaseGPHandle>::add(handle);
  renderer.gp_connected = true;
  return true;
}

bool attach_window(Renderer &renderer, ANativeWindow *window)
{
  if (!window || renderer.display == EGL_NO_DISPLAY ||
      renderer.context == EGL_NO_CONTEXT) {
    return false;
  }

  const bool es3 = renderer.gles_version >= 3;
  EGLConfig config = nullptr;
  if (!choose_config(renderer, config, es3)) {
    return false;
  }

  renderer.surface = eglCreateWindowSurface(
      renderer.display, config, window, nullptr);
  if (renderer.surface == EGL_NO_SURFACE) {
    return false;
  }

  if (eglMakeCurrent(
          renderer.display, renderer.surface, renderer.surface, renderer.context) != EGL_TRUE) {
    eglDestroySurface(renderer.display, renderer.surface);
    renderer.surface = EGL_NO_SURFACE;
    return false;
  }

  if (renderer.gl_stale) {
    // the context was replaced while there was no surface: drop the document's stale GPU caches now
    if (renderer.gp_connected) project_grease_gp_context_reset(renderer.gp_handle);
    renderer.gl_stale = false;
  }
  renderer.window = window;
  renderer.width = 0;
  renderer.height = 0;
  eglQuerySurface(renderer.display, renderer.surface, EGL_WIDTH, &renderer.width);
  eglQuerySurface(renderer.display, renderer.surface, EGL_HEIGHT, &renderer.height);

  glViewport(0, 0, renderer.width, renderer.height);

  // Connect only after Android's EGL/GLES context is current on this thread.
  // The Blender GP backend does not create or own the Android EGL objects. A surface coming back
  // keeps the document it had (detach_surface_keep_document).
  if (!renderer.gp_connected) connect_blender_gp(renderer);
  return true;
}

void detach_window(Renderer &renderer)
{
  if (renderer.display == EGL_NO_DISPLAY) {
    return;
  }

  // Destroy GP and presentation resources while the external GL context is still current. After
  // detach_surface_keep_document nothing is current: try a surfaceless make-current (or the surface)
  // so the deletes hit the right context; when that is impossible the context is destroyed right
  // after, which frees every object it owns, so the GL names are only forgotten (no GL call).
  bool gl_alive = renderer.context != EGL_NO_CONTEXT &&
                  (eglGetCurrentContext() == renderer.context ||
                   eglMakeCurrent(renderer.display, renderer.surface, renderer.surface, renderer.context) == EGL_TRUE ||
                   eglMakeCurrent(renderer.display, EGL_NO_SURFACE, EGL_NO_SURFACE, renderer.context) == EGL_TRUE);
  disconnect_blender_gp(renderer);
  if (gl_alive) project_grease_android_present_reset();
  else project_grease_android_present_context_lost();

  eglMakeCurrent(
      renderer.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

  if (renderer.surface != EGL_NO_SURFACE) {
    eglDestroySurface(renderer.display, renderer.surface);
    renderer.surface = EGL_NO_SURFACE;
  }

  if (renderer.window) {
    ANativeWindow_release(renderer.window);
    renderer.window = nullptr;
  }

  renderer.width = 0;
  renderer.height = 0;
}

/* The surface went away (app in the background, a file picker on top): only the window surface is
 * released. The GL context, the Blender GP document and the presenter's GL objects stay, so the
 * drawing, its undo history and the shown frame survive; before, the whole document was destroyed
 * here and rebuilt from a JSON snapshot (strokes on another frame looked lost, exports found no
 * document, undo history was gone). */
void detach_surface_keep_document(Renderer &renderer)
{
  if (renderer.display == EGL_NO_DISPLAY) return;
  eglMakeCurrent(renderer.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  if (renderer.surface != EGL_NO_SURFACE) {
    eglDestroySurface(renderer.display, renderer.surface);
    renderer.surface = EGL_NO_SURFACE;
  }
  if (renderer.window) {
    ANativeWindow_release(renderer.window);
    renderer.window = nullptr;
  }
  renderer.width = 0;
  renderer.height = 0;
}

/* EGL_CONTEXT_LOST / GPU reset: every GL object of the old context is gone. Forget the presenter's
 * names WITHOUT calling GL (they belong to a dead context), replace the context (and the window
 * surface, whose config must match), and let everything rebuild lazily. The document (CPU side) is
 * untouched; its GPU caches are dropped once the new context is current (gl_stale). Reference-image
 * and material textures are wiped with the presenter state: the caller re-uploads them when
 * context_epoch changes. */
bool recover_context(Renderer &r)
{
  if (r.display == EGL_NO_DISPLAY) return false;
  eglMakeCurrent(r.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  project_grease_android_present_context_lost();
  if (r.context != EGL_NO_CONTEXT) {
    eglDestroyContext(r.display, r.context);
    r.context = EGL_NO_CONTEXT;
  }
  const bool es3 = r.gles_version >= 3;
  EGLConfig config = nullptr;
  bool ok = choose_config(r, config, es3) && create_context(r, config, es3 ? 3 : 2);
  if (!ok && es3) ok = choose_config(r, config, false) && create_context(r, config, 2);
  if (!ok) return false;
  r.gl_stale = true;
  r.context_epoch++;
  if (r.window) {
    if (r.surface != EGL_NO_SURFACE) {
      eglDestroySurface(r.display, r.surface);
      r.surface = EGL_NO_SURFACE;
    }
    r.surface = eglCreateWindowSurface(r.display, config, r.window, nullptr);
    if (r.surface == EGL_NO_SURFACE) return false; // attach again (nativeAttachSurface) later
    if (eglMakeCurrent(r.display, r.surface, r.surface, r.context) != EGL_TRUE) {
      eglDestroySurface(r.display, r.surface);  // not current and unusable: do not keep a stale surface
      r.surface = EGL_NO_SURFACE;
      return false;
    }
    if (r.gp_connected) project_grease_gp_context_reset(r.gp_handle);
    r.gl_stale = false;
    eglQuerySurface(r.display, r.surface, EGL_WIDTH, &r.width);
    eglQuerySurface(r.display, r.surface, EGL_HEIGHT, &r.height);
    glViewport(0, 0, r.width, r.height);
  }
  return true;
}

void destroy_renderer(Renderer &renderer)
{
  detach_window(renderer);

  if (renderer.display != EGL_NO_DISPLAY) {
    if (renderer.context != EGL_NO_CONTEXT) {
      eglDestroyContext(renderer.display, renderer.context);
      renderer.context = EGL_NO_CONTEXT;
    }

    // the shared default display is intentionally left initialized (see initialize_egl)
    renderer.display = EGL_NO_DISPLAY;
  }
}

}  // namespace

extern "C" JNIEXPORT jlong JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCreateEglRenderer(
    JNIEnv *, jobject)
{
  auto *renderer = new Renderer();
  if (!initialize_egl(*renderer)) {
    delete renderer;
    return 0;
  }
  return to_handle(renderer);
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDestroyEglRenderer(
    JNIEnv *, jobject, jlong handle)
{
  Renderer *renderer = nullptr;
  pg_handles::Ref<Renderer> owned;
  {
    // no new fill compute from now on; wait for the one in flight (it stores into this Renderer)
    std::unique_lock<std::mutex> lock(g_fill_mutex);
    owned = pg_handles::Registry<Renderer>::remove(handle);
    renderer = owned;
    if (!renderer) return; // unknown / already destroyed handle
    g_fill_cv.wait(lock, [&] { return renderer->fill_computing == 0; });
  }
  // JNI calls that fetched the Renderer before the token was removed finish first (outside the fill lock)
  pg_handles::Registry<Renderer>::wait_unused(owned);
  project_grease_android_present_config_bind(renderer->present_cfg);
  destroy_renderer(*renderer);
  project_grease_gp_fill_job_free(renderer->fill_job); // an uncommitted job was leaked here
  renderer->fill_job = nullptr;
  delete renderer; // fill_capture (unique_ptr) frees itself
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeResetDocumentEgl(
    JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !renderer->gp_connected ||
      renderer->display == EGL_NO_DISPLAY || renderer->surface == EGL_NO_SURFACE ||
      renderer->context == EGL_NO_CONTEXT) return JNI_FALSE;
  if (eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE) {
    return JNI_FALSE;
  }
  return project_grease_gp_reset_document(renderer->gp_handle) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGetGpHandle(
    JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !renderer->gp_connected) return 0;
  return renderer->gp_token;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeAttachSurface(
    JNIEnv *env, jobject, jlong handle, jobject surface)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !surface) {
    return JNI_FALSE;
  }

  detach_surface_keep_document(*renderer);

  ANativeWindow *window = ANativeWindow_fromSurface(env, surface);
  if (!window) {
    return JNI_FALSE;
  }

  if (!attach_window(*renderer, window)) {
    ANativeWindow_release(window);
    return JNI_FALSE;
  }

  return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDetachSurface(
    JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (renderer) {
    detach_surface_keep_document(*renderer);
  }
}

/* Renders the document (and the shape preview) and presents it. */
static double g_last_swap_ms = 0.0, g_last_frame_ms = 0.0, g_last_tool_ms = 0.0, g_last_tool_render_ms = 0.0;
static bool render_now(Renderer *renderer)
{
  const auto t_frame = std::chrono::steady_clock::now();
  struct FrameTimer { std::chrono::steady_clock::time_point t; ~FrameTimer() { g_last_frame_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); } } frame_timer{t_frame};
  if (!renderer || renderer->display == EGL_NO_DISPLAY ||
      renderer->surface == EGL_NO_SURFACE ||
      renderer->context == EGL_NO_CONTEXT) {
    return false;
  }

  if (eglMakeCurrent(
          renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE) {
    // a lost context / surface cannot be made current again: build a new one (frame dropped)
    const EGLint err = eglGetError();
    if (err == EGL_CONTEXT_LOST || err == EGL_BAD_CONTEXT) recover_context(*renderer);
    return false;
  }

  eglQuerySurface(renderer->display, renderer->surface, EGL_WIDTH, &renderer->width);
  eglQuerySurface(renderer->display, renderer->surface, EGL_HEIGHT, &renderer->height);
  glViewport(0, 0, renderer->width, renderer->height);

  if (renderer->gp_connected) {
    if (!project_grease_gp_render_external_context(renderer->gp_handle)) {
      return false;
    }
    // the lasso selects in the region pixels of the view on screen (Blender's gpencil_point_to_xy)
    float map_s = 1.0f, map_x = 0.0f, map_y = 0.0f, map_r = 0.0f;
    project_grease_android_present_get_canvas_map(renderer->width, renderer->height, &map_s, &map_x, &map_y, &map_r);
    pg_gp_select_set_region_view(map_s, map_x, map_y, map_r, renderer->width, renderer->height);
    if (!renderer->preview_points.empty()) {
      std::vector<project_grease::gp::StrokePoint> preview_points;
      preview_points.reserve(renderer->preview_points.size());
      for (const ProjectGreaseGPPoint &point : renderer->preview_points) {
        preview_points.push_back(
            project_grease::gp::StrokePoint{
                point.x, point.y, point.z, point.pressure, point.strength, point.time});
      }
      if (!project_grease_android_present_pending_stroke(
              preview_points.data(),
              static_cast<int>(preview_points.size()),
              renderer->preview_thickness)) {
        return false;
      }
    }
  }
  else {
    // Transport fallback until the Android-compatible Blender GP library is
    // linked into this JNI target.
    glClearColor(0.08f, 0.08f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
  }

  const auto t_swap = std::chrono::steady_clock::now();
  const bool swapped = eglSwapBuffers(renderer->display, renderer->surface) == EGL_TRUE;
  if (!swapped && eglGetError() == EGL_CONTEXT_LOST) recover_context(*renderer);
  g_last_swap_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t_swap).count();
  return swapped;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeRenderEgl(
    JNIEnv *, jobject, jlong handle)
{
  return render_now(from_handle(handle)) ? JNI_TRUE : JNI_FALSE;
}

/* EGL context recovery (see recover_context). render_now already does this when EGL reports the loss;
 * this entry is for the app's own detection (e.g. repeated render failures). True = a usable context
 * (and surface, when a window is attached) exists again; the frame was NOT redrawn. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeRecoverContext(JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  return recover_context(*renderer) ? JNI_TRUE : JNI_FALSE;
}

/* Counts context replacements of this renderer: when it changes, re-upload reference images and
 * material textures (they were dropped with the lost context). */
extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeContextEpoch(JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  return renderer ? renderer->context_epoch : 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetPreviewStrokeEglRenderer(
    JNIEnv *env, jobject, jlong handle, jfloatArray packed, jfloat thickness)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !packed) return JNI_FALSE;
  const jsize length = env->GetArrayLength(packed);
  if (length <= 0 || (length % 3) != 0) {
    renderer->preview_points.clear();
    return JNI_TRUE;
  }
  std::vector<jfloat> values(static_cast<size_t>(length));
  env->GetFloatArrayRegion(packed, 0, length, values.data());
  renderer->preview_points.clear();
  renderer->preview_points.reserve(static_cast<size_t>(length / 3));
  for (jsize n = 0; n < length; n += 3) {
    renderer->preview_points.push_back(
        ProjectGreaseGPPoint{values[n], values[n + 1], 0.0f, values[n + 2], 1.0f, 0.0f});
  }
  renderer->preview_thickness = thickness;
  return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetCanvasSize(
    JNIEnv *, jobject, jlong handle, jint width, jint height)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || width <= 0 || height <= 0) return JNI_FALSE;
  project_grease_android_present_set_canvas_size(width, height);
  return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetViewTransform(
    JNIEnv *, jobject, jlong handle, jfloat zoom, jfloat pan_x, jfloat pan_y)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  if (renderer->display == EGL_NO_DISPLAY || renderer->surface == EGL_NO_SURFACE) {
    return JNI_FALSE;
  }
  if (eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE) {
    return JNI_FALSE;
  }
  project_grease_android_present_set_view_transform(
      std::max(0.1f, std::min(8.0f, zoom)), pan_x, pan_y);
  return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetViewRotation(
    JNIEnv *, jobject, jlong handle, jfloat radians)
{
  if (from_handle(handle)) project_grease_android_present_set_view_rotation(radians);
}

/* group >= 0 tints the strokes by that vertex group's weights (Weight Paint mode), -1 is the normal view. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetWeightView(
    JNIEnv *, jobject, jlong handle, jint group)
{
  if (!from_handle(handle)) return JNI_FALSE;
  project_grease_android_present_set_weight_view(group);
  return JNI_TRUE;
}

/* Drawing guide overlay: type GP_GUIDE_* (0 circular .. 4 isometric), -1 hides it. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetGuide(
    JNIEnv *, jobject, jlong handle, jint type, jfloat cx, jfloat cy, jfloat angle, jfloat spacing)
{
  if (!from_handle(handle)) return JNI_FALSE;
  project_grease_android_present_set_guide(type, cx, cy, angle, spacing);
  return JNI_TRUE;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativePickColorEglRenderer(
    JNIEnv *, jobject, jlong handle, jint x, jint y)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !renderer->gp_connected ||
      renderer->display == EGL_NO_DISPLAY ||
      renderer->surface == EGL_NO_SURFACE ||
      renderer->context == EGL_NO_CONTEXT) {
    return 0;
  }
  if (eglMakeCurrent(
          renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE) {
    return 0;
  }
  eglQuerySurface(renderer->display, renderer->surface, EGL_WIDTH, &renderer->width);
  eglQuerySurface(renderer->display, renderer->surface, EGL_HEIGHT, &renderer->height);
  if (x < 0 || y < 0 || x >= renderer->width || y >= renderer->height) {
    return 0;
  }
  // Render the current Legacy GP document before sampling it.
  if (!project_grease_gp_render_external_context(renderer->gp_handle)) {
    return 0;
  }
  const GLint read_y = renderer->height - 1 - y;
  GLubyte rgba[4] = {0, 0, 0, 0};
  glReadPixels(x, read_y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  if (glGetError() != GL_NO_ERROR) {
    return 0;
  }
  return (static_cast<jint>(rgba[3]) << 24) |
         (static_cast<jint>(rgba[0]) << 16) |
         (static_cast<jint>(rgba[1]) << 8) |
         static_cast<jint>(rgba[2]);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetStrokeColorEglRenderer(
    JNIEnv *, jobject, jlong handle, jfloat r, jfloat g, jfloat b, jfloat a)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  if (renderer->display == EGL_NO_DISPLAY || renderer->surface == EGL_NO_SURFACE) {
    return JNI_FALSE;
  }
  if (eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE) {
    return JNI_FALSE;
  }
  project_grease_android_present_set_color(r, g, b, a);
  return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeClearPreviewStrokeEglRenderer(
    JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  renderer->preview_points.clear();
  return JNI_TRUE;
}


// Fill, step 1 (GL thread): the stroke mask rendered and read back, downsampled to the fill size.
static void fill_downsample(FillCapture &c)
{
  const int width = c.width, height = c.height, mw = c.mw, mh = c.mh;
  const std::vector<GLubyte> &pixels = c.pixels;
  // Down to the fill image size on the bytes: each cell keeps its block's most opaque pixel (only
  // alpha decides the boundary), as pg_fill_resample_mask does on floats. Converting the whole
  // screen to floats first (50 MB at 1220x2590) made every fill tap take most of a second.
  std::vector<float> rgba(static_cast<size_t>(mw) * static_cast<size_t>(mh) * 4u, 0.0f);
  for (int y = 0; y < mh; ++y) {
    const int y0 = static_cast<int>(static_cast<long long>(y) * height / mh);
    const int y1 = std::max(y0 + 1, static_cast<int>(static_cast<long long>(y + 1) * height / mh));
    for (int x = 0; x < mw; ++x) {
      const int x0 = static_cast<int>(static_cast<long long>(x) * width / mw);
      const int x1 = std::max(x0 + 1, static_cast<int>(static_cast<long long>(x + 1) * width / mw));
      const GLubyte *best = &pixels[(static_cast<size_t>(y0) * width + x0) * 4];
      for (int sy = y0; sy < y1 && sy < height; ++sy)
        for (int sx = x0; sx < x1 && sx < width; ++sx) {
          const GLubyte *p = &pixels[(static_cast<size_t>(sy) * width + sx) * 4];
          if (p[3] > best[3]) best = p;
        }
      float *d = &rgba[(static_cast<size_t>(y) * mw + x) * 4];
      for (int c = 0; c < 4; ++c) d[c] = static_cast<float>(best[c]) / 255.0f;
    }
  }

  c.rgba = std::move(rgba);
  c.pixels = std::vector<GLubyte>();
}

static bool fill_capture(Renderer *renderer, int seed_x, int seed_y, FillCapture &out)
{
  if (!renderer || !renderer->gp_connected ||
      renderer->display == EGL_NO_DISPLAY ||
      renderer->surface == EGL_NO_SURFACE ||
      renderer->context == EGL_NO_CONTEXT) {
    return false;
  }
  if (eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE) {
    return false;
  }
  project_grease_android_present_set_fill_draw_mode(renderer->fill_draw_mode);
  project_grease_android_present_set_fill_extend(renderer->fill_extend);
  project_grease_android_present_set_fill_collide(renderer->fill_collide);
  project_grease_android_present_set_fill_modes(renderer->fill_extend_mode, renderer->fill_layer_mode);
  project_grease_gp_set_fill_factor(renderer->gp_handle, renderer->fill_factor);
  if (!project_grease_gp_render_fill_mask(renderer->gp_handle)) {
    return false;
  }

  const int width = renderer->width;
  const int height = renderer->height;
  if (width < 3 || height < 3) return false;

  std::vector<GLubyte> pixels(
      static_cast<size_t>(width) * static_cast<size_t>(height) * 4u);
  glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
  if (glGetError() != GL_NO_ERROR) {
    return false;
  }

  const int mw = project_grease_gp_fill_render_size(renderer->gp_handle, width);
  const int mh = project_grease_gp_fill_render_size(renderer->gp_handle, height);

  float map_scale = 1.0f, map_ox = 0.0f, map_oy = 0.0f, map_rot = 0.0f;
  project_grease_android_present_get_canvas_map(width, height, &map_scale, &map_ox, &map_oy, &map_rot);
  project_grease_gp_set_fill_screen_map(renderer->gp_handle, map_scale, map_ox, map_oy, map_rot);
  out.pixels = std::move(pixels);
  project_grease_gp_fill_snapshot_free(out.snap);
  out.snap = project_grease_gp_fill_snapshot(renderer->gp_handle); // after the screen map / factor are set
  out.mw = mw; out.mh = mh; out.width = width; out.height = height; out.seed_x = seed_x; out.seed_y = seed_y;
  project_grease_gp_render_external_context(renderer->gp_handle);
  return true;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFillAtEglRenderer(
    JNIEnv *, jobject, jlong handle, jint seed_x, jint seed_y, jint material_index, jfloat thickness)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  FillCapture cap;
  if (!fill_capture(renderer, seed_x, seed_y, cap)) return JNI_FALSE;
  fill_downsample(cap);
  PGFillJob *job = project_grease_gp_fill_outline(renderer->gp_handle, cap.rgba.data(), cap.mw, cap.mh, cap.width,
                                                  cap.height, cap.seed_x, cap.seed_y, renderer->fill_leak,
                                                  renderer->fill_dilate);
  return project_grease_gp_fill_commit(renderer->gp_handle, job, material_index, thickness) ? JNI_TRUE : JNI_FALSE;
}

/* Fill in the background (the tap no longer blocks the screen):
 * nativeFillCapture (GL thread) -> nativeFillCompute (any thread; the document must not change
 * meanwhile) -> nativeFillCommit (GL thread). A capture replaces a pending one. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFillCaptureEglRenderer(
    JNIEnv *, jobject, jlong handle, jint seed_x, jint seed_y)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  auto cap = std::make_unique<FillCapture>();
  if (!fill_capture(renderer, seed_x, seed_y, *cap)) return JNI_FALSE;
  std::lock_guard<std::mutex> lock(g_fill_mutex);
  project_grease_gp_fill_job_free(renderer->fill_job);
  renderer->fill_job = nullptr;
  renderer->fill_capture = std::move(cap);
  return JNI_TRUE;
}
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFillComputeEglRenderer(JNIEnv *, jobject, jlong handle)
{
  Renderer *renderer = nullptr;
  pg_handles::Ref<Renderer> lease;  // keeps the Renderer alive; the worker must not bind present_cfg
  std::unique_ptr<FillCapture> cap;
  int leak = 0, dilate = 0;
  {
    std::lock_guard<std::mutex> lock(g_fill_mutex);
    // a destroyed (or never created) renderer is not dereferenced; looked up under the lock destroy holds
    lease = pg_handles::Registry<Renderer>::get(handle);
    renderer = lease;
    if (!renderer) return JNI_FALSE;
    cap = std::move(renderer->fill_capture);
    leak = renderer->fill_leak; dilate = renderer->fill_dilate;
    if (!cap) return JNI_FALSE;
    renderer->fill_computing++;
  }
  // RAII: fill_computing is released and destroy notified even if the compute throws (bad_alloc)
  struct ComputingGuard {
    Renderer *r;
    ~ComputingGuard()
    {
      {
        std::lock_guard<std::mutex> lock(g_fill_mutex);
        r->fill_computing--;
      }
      g_fill_cv.notify_all();
    }
  } computing_guard{renderer};
  // Runs on the worker WITHOUT reading the document or the gp handle: everything comes from the
  // capture's snapshot, so UI-thread edits / undo meanwhile cannot race with it.
  fill_downsample(*cap);
  PGFillJob *job = project_grease_gp_fill_outline_snapshot(cap->snap, cap->rgba.data(), cap->mw, cap->mh, cap->width,
                                                           cap->height, cap->seed_x, cap->seed_y, leak, dilate);
  {
    std::lock_guard<std::mutex> lock(g_fill_mutex);
    project_grease_gp_fill_job_free(renderer->fill_job);
    renderer->fill_job = job;
  }
  return job ? JNI_TRUE : JNI_FALSE;
}
/* Drops a pending capture and an uncommitted job (a fill the app decided not to commit). Capture is also
 * idempotent: the next capture frees whatever is pending. Safe while a compute runs (it then stores its
 * job, which the next discard / capture / destroy frees). */
extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFillDiscardEglRenderer(JNIEnv *, jobject, jlong handle)
{
  std::lock_guard<std::mutex> lock(g_fill_mutex);
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return;
  renderer->fill_capture.reset();
  project_grease_gp_fill_job_free(renderer->fill_job);
  renderer->fill_job = nullptr;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFillCommitEglRenderer(
    JNIEnv *, jobject, jlong handle, jint material_index, jfloat thickness)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !renderer->gp_connected) return JNI_FALSE;
  PGFillJob *job;
  {
    std::lock_guard<std::mutex> lock(g_fill_mutex);
    job = renderer->fill_job;
    renderer->fill_job = nullptr;
  }
  return project_grease_gp_fill_commit(renderer->gp_handle, job, material_index, thickness) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCancelStrokeEglRenderer(
    JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !renderer->gp_connected) return JNI_FALSE;
  return project_grease_gp_cancel_stroke(renderer->gp_handle) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeEglReady(
    JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  return renderer &&
                 renderer->display != EGL_NO_DISPLAY &&
                 renderer->context != EGL_NO_CONTEXT
             ? JNI_TRUE
             : JNI_FALSE;
}

/* A6: frees pooled GL render targets nothing is using (after an export; all = app in the background /
 * onTrimMemory). Makes the context current for the call when the window surface is gone. */
extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeTrimMemoryEglRenderer(
    JNIEnv *, jobject, jlong handle, jboolean all)
{
  auto r_lease = from_handle(handle);
  Renderer *r = r_lease;
  if (!r || r->display == EGL_NO_DISPLAY || r->context == EGL_NO_CONTEXT) return 0;
  const bool was_current = eglGetCurrentContext() == r->context;
  if (!was_current && eglMakeCurrent(r->display, r->surface, r->surface, r->context) != EGL_TRUE &&
      eglMakeCurrent(r->display, EGL_NO_SURFACE, EGL_NO_SURFACE, r->context) != EGL_TRUE) {
    return 0;
  }
  const int freed = project_grease_android_present_trim(all ? 1 : 0);
  if (!was_current && r->surface == EGL_NO_SURFACE) {
    eglMakeCurrent(r->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  }
  return freed;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGlesVersion(
    JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  return renderer ? renderer->gles_version : 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeBlenderGpConnected(
    JNIEnv *, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  return renderer && renderer->gp_connected ? JNI_TRUE : JNI_FALSE;
}

/* Fill tool options: leak size (px, >= 1), dilate (px, negative contracts) and the boundary source
 * (fill_draw_mode: 0 All, 1 Strokes, 2 Edit Lines). */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetFillOptionsEglRenderer(
    JNIEnv *, jobject, jlong handle, jint leak, jint dilate, jint draw_mode)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  std::lock_guard<std::mutex> fill_lock(g_fill_mutex);  // the fill worker reads leak / dilate under this lock
  renderer->fill_leak = std::max(0, std::min(100, static_cast<int>(leak)));
  renderer->fill_dilate = std::max(-40, std::min(40, static_cast<int>(dilate)));
  renderer->fill_draw_mode = std::max(0, std::min(2, static_cast<int>(draw_mode)));
  return JNI_TRUE;
}

/* Fill precision (brush fill_factor, clamped to [0.05, 8]) and the Extend Lines stroke collision
 * check (GP_BRUSH_FILL_STROKE_COLLIDE). */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetFillPrecisionEglRenderer(
    JNIEnv *, jobject, jlong handle, jfloat factor, jboolean collide)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  const float f = std::isfinite(factor) ? static_cast<float>(factor) : 1.0f;
  renderer->fill_factor = std::max(0.05f, std::min(8.0f, f));
  renderer->fill_collide = collide ? 1 : 0;
  return JNI_TRUE;
}

/* Material texture image (stroke: fill = false, fill: true) of slot `slot` as ARGB pixels, top row
 * first; null pixels remove it. Needs the GL context: textures live with the presenter. */
/* Rotoscope reference image (ARGB, null clears) and its visibility / opacity. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetReferenceImageEglRenderer(
    JNIEnv *env, jobject, jlong handle, jintArray argb, jint width, jint height)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || renderer->display == EGL_NO_DISPLAY || renderer->surface == EGL_NO_SURFACE ||
      renderer->context == EGL_NO_CONTEXT) return JNI_FALSE;
  if (eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE)
    return JNI_FALSE;
  if (!argb || width <= 0 || height <= 0) return project_grease_android_present_set_reference(nullptr, 0, 0) ? JNI_TRUE : JNI_FALSE;
  const jsize n = env->GetArrayLength(argb);
  if (static_cast<int64_t>(n) < static_cast<int64_t>(width) * static_cast<int64_t>(height)) return JNI_FALSE;
  std::vector<jint> px(static_cast<size_t>(n));
  env->GetIntArrayRegion(argb, 0, n, px.data());
  std::vector<unsigned char> rgba(static_cast<size_t>(width) * static_cast<size_t>(height) * 4u);
  for (size_t i = 0; i < static_cast<size_t>(width) * static_cast<size_t>(height); ++i) {
    const uint32_t c = static_cast<uint32_t>(px[i]);
    rgba[i * 4] = (c >> 16) & 255; rgba[i * 4 + 1] = (c >> 8) & 255; rgba[i * 4 + 2] = c & 255; rgba[i * 4 + 3] = (c >> 24) & 255;
  }
  return project_grease_android_present_set_reference(rgba.data(), width, height) ? JNI_TRUE : JNI_FALSE;
}

/* Reference slot for the following reference calls; slots past [count] are freed. */
extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSelectReferenceSlot(
    JNIEnv *, jobject, jlong handle, jint slot, jint count)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return;
  // The presenter deletes the textures of dropped slots: that needs this renderer's context current,
  // otherwise the deletes silently do nothing and the textures leak. Without one, leave the slots alone.
  if (renderer->display == EGL_NO_DISPLAY || renderer->context == EGL_NO_CONTEXT) return;
  bool current = eglGetCurrentContext() == renderer->context;
  if (!current && renderer->surface != EGL_NO_SURFACE)
    current = eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context) == EGL_TRUE;
  if (!current)
    current = eglMakeCurrent(renderer->display, EGL_NO_SURFACE, EGL_NO_SURFACE, renderer->context) == EGL_TRUE;
  if (!current) return;
  project_grease_android_present_select_reference(slot, count);
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetReferenceStyleEglRenderer(
    JNIEnv *, jobject, jlong handle, jboolean visible, jfloat opacity)
{
  if (from_handle(handle)) project_grease_android_present_set_reference_style(visible ? 1 : 0, opacity);
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetReferenceExportedEglRenderer(
    JNIEnv *, jobject, jlong handle, jboolean exported)
{
  if (from_handle(handle)) project_grease_android_present_set_reference_exported(exported ? 1 : 0);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetMaterialTextureEglRenderer(
    JNIEnv *env, jobject, jlong handle, jint slot, jboolean fill, jintArray argb, jint width, jint height)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || renderer->display == EGL_NO_DISPLAY || renderer->surface == EGL_NO_SURFACE ||
      renderer->context == EGL_NO_CONTEXT) return JNI_FALSE;
  if (eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE)
    return JNI_FALSE;
  if (!argb || width <= 0 || height <= 0) {
    return project_grease_android_present_set_material_texture(slot, fill ? 1 : 0, nullptr, 0, 0) ? JNI_TRUE : JNI_FALSE;
  }
  const jsize n = env->GetArrayLength(argb);
  if (static_cast<int64_t>(n) < static_cast<int64_t>(width) * static_cast<int64_t>(height)) return JNI_FALSE;
  std::vector<jint> px(static_cast<size_t>(n));
  env->GetIntArrayRegion(argb, 0, n, px.data());
  std::vector<unsigned char> rgba(static_cast<size_t>(width) * static_cast<size_t>(height) * 4u);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const uint32_t c = static_cast<uint32_t>(px[static_cast<size_t>(y) * width + x]);
      unsigned char *o = &rgba[(static_cast<size_t>(y) * width + x) * 4u];
      o[0] = (c >> 16) & 255; o[1] = (c >> 8) & 255; o[2] = c & 255; o[3] = (c >> 24) & 255;
    }
  }
  return project_grease_android_present_set_material_texture(slot, fill ? 1 : 0, rgba.data(), width, height) ? JNI_TRUE : JNI_FALSE;
}

/* Fill "Extend Lines" factor (brush fill_extend_fac): open strokes are prolonged in the fill boundary. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetFillExtendEglRenderer(
    JNIEnv *, jobject, jlong handle, jfloat factor)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  renderer->fill_extend = std::isfinite(factor) ? std::max(0.0f, std::min(10.0f, static_cast<float>(factor))) : 0.0f;
  return JNI_TRUE;
}

/* Fill brush fill_extend_mode (0 Lines, 1 Radius) and fill_layer_mode (GP_FILL_GPLMODE_*). */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetFillModesEglRenderer(
    JNIEnv *, jobject, jlong handle, jint extend_mode, jint layer_mode)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer) return JNI_FALSE;
  renderer->fill_extend_mode = extend_mode == 1 ? 1 : 0;
  renderer->fill_layer_mode = std::max(0, std::min(5, static_cast<int>(layer_mode)));
  return JNI_TRUE;
}

/* Background colour (ARGB, alpha ignored) of the next opaque exports. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetExportBackgroundEglRenderer(
    JNIEnv *, jobject, jlong handle, jint argb)
{
  if (!from_handle(handle)) return JNI_FALSE;
  project_grease_android_present_set_export_background(((argb >> 16) & 255) / 255.0f,
                                                       ((argb >> 8) & 255) / 255.0f,
                                                       (argb & 255) / 255.0f);
  return JNI_TRUE;
}

/* Renders the current frame (modifiers, masks and effects as on screen; no annotations, no open
 * stroke) offscreen at canvas size and returns ARGB pixels, top row first, or null. */
extern "C" JNIEXPORT jintArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeRenderCanvasPixelsEglRenderer(
    JNIEnv *env, jobject, jlong handle, jint width, jint height, jboolean transparent)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !renderer->gp_connected || width <= 0 || height <= 0 ||
      renderer->display == EGL_NO_DISPLAY || renderer->surface == EGL_NO_SURFACE ||
      renderer->context == EGL_NO_CONTEXT) {
    return nullptr;
  }
  if (eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context) != EGL_TRUE) {
    return nullptr;
  }
  GLint max_size = 0, max_rb = 0;
  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_size);
  glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &max_rb);
  if (width > max_size || height > max_size || width > max_rb || height > max_rb) return nullptr;
  GLint prev_fbo = 0, vp[4] = {0, 0, 0, 0};
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev_fbo);
  glGetIntegerv(GL_VIEWPORT, vp);
  GLuint tex = 0, fbo = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glBindTexture(GL_TEXTURE_2D, 0);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  // Stencil for the presenter's per-stroke coverage; dropped if the driver rejects it.
  GLuint stencil = 0;
  glGenRenderbuffers(1, &stencil);
  glBindRenderbuffer(GL_RENDERBUFFER, stencil);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX8, width, height);
  glBindRenderbuffer(GL_RENDERBUFFER, 0);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, stencil);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, 0);
    glDeleteRenderbuffers(1, &stencil);
    stencil = 0;
  }
  jintArray result = nullptr;
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
    float zoom = 1.0f, pan_x = 0.0f, pan_y = 0.0f;
    project_grease_android_present_get_view_transform(&zoom, &pan_x, &pan_y);
    // The presenter fits the canvas at 92% x zoom; 1 / 0.92 maps one canvas unit to one pixel.
    project_grease_android_present_set_view_transform(1.0f / 0.92f, 0.0f, 0.0f);
    project_grease_android_present_set_export_mode(transparent ? 2 : 1);
    glViewport(0, 0, width, height);
    const bool ok = project_grease_gp_render_external_context(renderer->gp_handle) != 0;
    std::vector<GLubyte> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 4u);
    if (ok) glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    project_grease_android_present_set_export_mode(0);
    project_grease_android_present_set_view_transform(zoom, pan_x, pan_y);
    if (ok && glGetError() == GL_NO_ERROR) {
      std::vector<jint> argb(static_cast<size_t>(width) * static_cast<size_t>(height));
      for (int y = 0; y < height; ++y) {
        const GLubyte *row = &pixels[static_cast<size_t>(height - 1 - y) * static_cast<size_t>(width) * 4u];
        for (int x = 0; x < width; ++x) {
          const GLubyte *p = row + static_cast<size_t>(x) * 4u;
          unsigned a = p[3], r = p[0], g = p[1], b = p[2];
          if (!transparent) {
            a = 255;
          }
          else if (a > 0 && a < 255) {
            // Blending accumulates premultiplied color over the cleared (0,0,0,0) target.
            r = std::min(255u, (r * 255u + a / 2u) / a);
            g = std::min(255u, (g * 255u + a / 2u) / a);
            b = std::min(255u, (b * 255u + a / 2u) / a);
          }
          else if (a == 0) {
            r = g = b = 0;
          }
          argb[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)] =
              static_cast<jint>((a << 24) | (r << 16) | (g << 8) | b);
        }
      }
      result = env->NewIntArray(width * height);
      if (result) env->SetIntArrayRegion(result, 0, width * height, argb.data());
    }
  }
  glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prev_fbo));
  glDeleteFramebuffers(1, &fbo);
  if (stencil) glDeleteRenderbuffers(1, &stencil);
  glDeleteTextures(1, &tex);
  glViewport(vp[0], vp[1], vp[2], vp[3]);
  return result;
}

/* Native tool session (project_grease_tool_session.h): one input batch. `samples` holds `count`
 * samples of (x, y, pressure, time) in canvas units; on phase BEGIN the floats after them are the
 * tool parameters. The tool runs on the Legacy GP data, the cache is tagged, and the view is
 * rendered once for the whole batch. Returns the PG_TOOL_RESULT_* bits (0 = refused). */
extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeToolSamples(
    JNIEnv *env, jobject, jlong handle, jint tool, jfloatArray samples, jint count, jint phase)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || !renderer->gp_connected || count < 0) return 0;
  const jsize length = samples ? env->GetArrayLength(samples) : 0;
  if (static_cast<int64_t>(count) * 4 > static_cast<int64_t>(length)) return 0;
  const jsize sample_floats = static_cast<jsize>(count) * 4;
  std::vector<float> data(static_cast<size_t>(length));
  if (length > 0) env->GetFloatArrayRegion(samples, 0, length, data.data());
  const float *params = length > sample_floats ? data.data() + sample_floats : nullptr;
  const int param_count = static_cast<int>(length - sample_floats);
  using clock = std::chrono::steady_clock;
  const auto t0 = clock::now();
  const int result = project_grease_gp_tool_samples(
      renderer->gp_handle, tool, data.data(), count, phase, params, param_count);
  const auto t1 = clock::now();
  const bool rendered = result != 0 && (result & 2 /* PG_TOOL_RESULT_CHANGED */) != 0;
  if (rendered) {
    render_now(renderer);
  }
  // Per-gesture timing of the input path (tool vs. redraw) and the open-stroke cache hits, for
  // the frame-time evidence of the emulator sweep.
  static double tool_ms = 0, render_ms = 0;
  static int batches = 0, renders = 0;
  tool_ms += std::chrono::duration<double, std::milli>(t1 - t0).count();
  g_last_tool_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
  g_last_tool_render_ms = rendered ? std::chrono::duration<double, std::milli>(clock::now() - t1).count() : 0.0;
  if (rendered) { render_ms += std::chrono::duration<double, std::milli>(clock::now() - t1).count(); renders++; }
  batches++;
  if (phase == 2 /* END */ || phase == 3 /* CANCEL */) {
    long stores = 0, reuses = 0;
    project_grease_android_present_cache_stats(&stores, &reuses);
    if (batches >= 50) {
      __android_log_print(ANDROID_LOG_INFO, "ProjectGrease",
          "toolstats tool=%d batches=%d tool_ms_avg=%.2f renders=%d render_ms_avg=%.2f cache_stores=%ld cache_reuses=%ld",
          tool, batches, tool_ms / batches, renders, renders ? render_ms / renders : 0.0, stores, reuses);
    }
    tool_ms = render_ms = 0; batches = renders = 0;
  }
  return result;
}

/* Edit-mode selection overlay: points of the editable strokes, selected ones highlighted. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetSelectionOverlay(
    JNIEnv *, jobject, jlong handle, jboolean enabled)
{
  if (!from_handle(handle)) return JNI_FALSE;
  project_grease_android_present_set_selection_overlay(enabled ? 1 : 0);
  return JNI_TRUE;
}

/* Viewport Overlay "Vertex Paint Opacity": how strongly vertex colours show over the material colour. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetVertexOpacity(
    JNIEnv *, jobject, jlong handle, jfloat opacity)
{
  if (!from_handle(handle)) return JNI_FALSE;
  project_grease_android_present_set_vertex_opacity(opacity);
  return JNI_TRUE;
}

/* Reference image placement (Image Empty offset / size / rotation), canvas px and radians. */
extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetReferenceTransform(
    JNIEnv *, jobject, jlong handle, jfloat dx, jfloat dy, jfloat scale, jfloat rot, jfloat sx, jfloat sy)
{
  if (from_handle(handle)) project_grease_android_present_set_reference_transform(dx, dy, scale, rot, sx, sy);
}

/* The selection overlay shows unselected points too (Edit mode) or only the selected ones. */
extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetOverlayUnselected(JNIEnv *, jobject, jlong handle, jboolean show)
{
  if (from_handle(handle)) project_grease_android_present_set_overlay_unselected(show ? 1 : 0);
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeRendererInfo(JNIEnv *env, jobject, jlong handle)
{
  auto renderer_lease = from_handle(handle);
  Renderer *renderer = renderer_lease;
  if (!renderer || renderer->display == EGL_NO_DISPLAY || renderer->context == EGL_NO_CONTEXT) return env->NewStringUTF("no renderer");
  if (renderer->surface != EGL_NO_SURFACE) eglMakeCurrent(renderer->display, renderer->surface, renderer->surface, renderer->context);
  return env->NewStringUTF(project_grease_android_present_renderer_info());
}

extern "C" const char *project_grease_android_present_last_frame();
extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLastFrameInfo(JNIEnv *env, jobject, jlong)
{
  char buf[320];
  std::snprintf(buf, sizeof buf, "native frame %.0f ms: %s, swap %.0f ms; last tool call: Blender tool %.0f ms + redraw %.0f ms",
                g_last_frame_ms, project_grease_android_present_last_frame(), g_last_swap_ms, g_last_tool_ms, g_last_tool_render_ms);
  return env->NewStringUTF(buf);
}

/* Settings > Use Blender's renderer: off draws with the Android presenter only. */
extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetEngine(JNIEnv *, jobject, jlong handle, jboolean enabled)
{
  if (from_handle(handle)) project_grease_android_present_set_engine(enabled ? 1 : 0);
}
