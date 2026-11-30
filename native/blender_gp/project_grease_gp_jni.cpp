#include <jni.h>
#include <cmath>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "project_grease_gp_bridge.h"
#include "project_grease_handle_registry.h"
#include "project_grease_wm.h"
static void pg_rgb_s2l(float *rgb);
#include "project_grease_modifier_stack.h"
#include "project_grease_shader_fx.h"

namespace {

/* A handle is a registry token, not a pointer: a freed / reused / foreign one resolves to nullptr,
 * which every project_grease_gp_* entry point refuses. */
pg_handles::Ref<ProjectGreaseGPHandle> from_handle(jlong value)
{
  return pg_handles::Registry<ProjectGreaseGPHandle>::get(value);
}

jlong to_handle(ProjectGreaseGPHandle *handle)
{
  return pg_handles::Registry<ProjectGreaseGPHandle>::add(handle);
}

}  // namespace

// GPNative is a Kotlin object, so these external functions are instance
// methods and receive a jobject receiver (not a jclass receiver).
extern "C" JNIEXPORT jlong JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCreate(
    JNIEnv *, jobject)
{
  return to_handle(project_grease_gp_create());
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDestroy(
    JNIEnv *, jobject, jlong handle)
{
  // remove() first: a second destroy of the same token finds nothing and frees nothing
  // (waits for in-flight calls that still hold a lease before freeing)
  auto owned = pg_handles::Registry<ProjectGreaseGPHandle>::remove_and_wait(handle);
  project_grease_gp_destroy(owned.get());
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeRender(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_render(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeStrokeCount(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_stroke_count(from_handle(handle));
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativePointCount(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_point_count(from_handle(handle));
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSelectedPointCount(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_selected_point_count(from_handle(handle));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCreateLayer(
    JNIEnv *env, jobject, jlong handle, jstring name)
{
  if (!name) return JNI_FALSE;
  const char *chars = env->GetStringUTFChars(name, nullptr);
  if (!chars) return JNI_FALSE;
  const int result = project_grease_gp_create_layer(from_handle(handle), chars);
  env->ReleaseStringUTFChars(name, chars);
  return result != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSelectLayer(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_select_layer(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLayerCount(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_layer_count(from_handle(handle));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetLayerVisibility(
    JNIEnv *, jobject, jlong handle, jint index, jboolean visible)
{
  return project_grease_gp_set_layer_visibility(
             from_handle(handle), index, visible ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetLayerLocked(
    JNIEnv *, jobject, jlong handle, jint index, jboolean locked)
{
  return project_grease_gp_set_layer_locked(
             from_handle(handle), index, locked ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMoveLayer(
    JNIEnv *, jobject, jlong handle, jint from_index, jint to_index)
{
  return project_grease_gp_move_layer(
             from_handle(handle), from_index, to_index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDuplicateLayer(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_duplicate_layer(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDeleteLayer(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_delete_layer(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeRenameLayer(
    JNIEnv *env, jobject, jlong handle, jint index, jstring name)
{
  if (!name) return JNI_FALSE;
  const char *chars = env->GetStringUTFChars(name, nullptr);
  if (!chars) return JNI_FALSE;
  const int result = project_grease_gp_rename_layer(from_handle(handle), index, chars);
  env->ReleaseStringUTFChars(name, chars);
  return result != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCreateFrame(
    JNIEnv *, jobject, jlong handle, jint frame_number)
{
  return project_grease_gp_create_frame(from_handle(handle), frame_number) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSelectFrame(
    JNIEnv *, jobject, jlong handle, jint frame_number)
{
  return project_grease_gp_select_frame(from_handle(handle), frame_number) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSelectFrameOrHold(
    JNIEnv *, jobject, jlong handle, jint frame_number)
{
  return project_grease_gp_select_frame_or_hold(from_handle(handle), frame_number) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFrameCount(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_frame_count(from_handle(handle));
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFrameNumbers(JNIEnv *env, jobject, jlong handle)
{
  const int capacity = 512;
  int frames[capacity];
  const int count = project_grease_gp_frame_numbers(from_handle(handle), frames, capacity);
  if (count <= 0) return env->NewIntArray(0);
  jintArray result = env->NewIntArray(count);
  if (!result) return nullptr;
  env->SetIntArrayRegion(result, 0, count, frames);
  return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeInterpolateFrameEased(JNIEnv *, jobject, jlong handle, jint source_frame, jint target_frame, jint result_frame, jfloat factor, jint easing_type, jint easing_mode)
{
  return project_grease_gp_interpolate_frame_eased(from_handle(handle), source_frame, target_frame, result_frame, factor, easing_type, easing_mode) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeInterpolateFrame(JNIEnv *, jobject, jlong handle, jint source_frame, jint target_frame, jint result_frame, jfloat factor)
{
  return project_grease_gp_interpolate_frame(from_handle(handle), source_frame, target_frame, result_frame, factor) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFrameEnd(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_frame_end(from_handle(handle));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDuplicateFrame(
    JNIEnv *, jobject, jlong handle, jint source_frame, jint target_frame)
{
  return project_grease_gp_duplicate_frame(
             from_handle(handle), source_frame, target_frame) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDeleteFrame(
    JNIEnv *, jobject, jlong handle, jint frame_number)
{
  return project_grease_gp_delete_frame(from_handle(handle), frame_number) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSelectStroke(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_select_stroke(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHitTestStroke(
    JNIEnv *, jobject, jlong handle, jfloat x, jfloat y, jfloat radius)
{
  return project_grease_gp_hit_test_stroke(from_handle(handle), x, y, radius);
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeStrokeCenter(
    JNIEnv *env, jobject, jlong handle, jint index)
{
  float x = 0.0f, y = 0.0f;
  if (!project_grease_gp_stroke_center(from_handle(handle), index, &x, &y)) {
    return nullptr;
  }
  const jfloat values[] = {x, y};
  jfloatArray result = env->NewFloatArray(2);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, 2, values);
  return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDeleteStroke(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_delete_stroke(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDeleteLastStroke(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_delete_last_stroke(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDuplicateStroke(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_duplicate_stroke(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeTranslateStroke(
    JNIEnv *, jobject, jlong handle, jint index, jfloat dx, jfloat dy, jfloat dz)
{
  return project_grease_gp_translate_stroke(
             from_handle(handle), index, dx, dy, dz) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFlipStroke(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_flip_stroke(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeRotateStroke(
    JNIEnv *, jobject, jlong handle, jint index, jfloat radians)
{
  return project_grease_gp_rotate_stroke(from_handle(handle), index, radians) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeRotateStrokeAbout(
    JNIEnv *, jobject, jlong handle, jint index, jfloat radians,
    jfloat center_x, jfloat center_y)
{
  return project_grease_gp_rotate_stroke_about(
      from_handle(handle), index, radians, center_x, center_y) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeScaleStroke(
    JNIEnv *, jobject, jlong handle, jint index, jfloat scale_x, jfloat scale_y)
{
  return project_grease_gp_scale_stroke(
             from_handle(handle), index, scale_x, scale_y) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeScaleStrokeAbout(
    JNIEnv *, jobject, jlong handle, jint index, jfloat scale_x, jfloat scale_y,
    jfloat center_x, jfloat center_y)
{
  return project_grease_gp_scale_stroke_about(
      from_handle(handle), index, scale_x, scale_y, center_x, center_y) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMirrorStroke(
    JNIEnv *, jobject, jlong handle, jint index, jboolean mirror_x, jboolean mirror_y)
{
  return project_grease_gp_mirror_stroke(
             from_handle(handle), index, mirror_x ? 1 : 0, mirror_y ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMirrorStrokeAbout(
    JNIEnv *, jobject, jlong handle, jint index, jboolean mirror_x, jboolean mirror_y,
    jfloat center_x, jfloat center_y)
{
  return project_grease_gp_mirror_stroke_about(
      from_handle(handle), index, mirror_x ? 1 : 0, mirror_y ? 1 : 0,
      center_x, center_y) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSubdivideStroke(
    JNIEnv *, jobject, jlong handle, jint index, jint level)
{
  return project_grease_gp_subdivide_stroke(from_handle(handle), index, level) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCloseStroke(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_close_stroke(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeTrimStroke(
    JNIEnv *, jobject, jlong handle, jint index, jint from, jint to, jboolean keep_single_point)
{
  return project_grease_gp_trim_stroke(
             from_handle(handle), index, from, to, keep_single_point ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeTrimStrokeToIntersection(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_trim_stroke_to_intersection(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSplitStroke(
    JNIEnv *, jobject, jlong handle, jint index, jint before_index)
{
  return project_grease_gp_split_stroke(
             from_handle(handle), index, before_index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCreatePolyline(
    JNIEnv *env, jobject, jlong handle, jfloatArray points_xy, jint count,
    jint material_index, jfloat thickness, jboolean cyclic)
{
  if (!points_xy || count < 2 || static_cast<int64_t>(env->GetArrayLength(points_xy)) < static_cast<int64_t>(count) * 2) {
    return JNI_FALSE;
  }

  std::vector<jfloat> xy(static_cast<size_t>(count) * 2u);
  env->GetFloatArrayRegion(points_xy, 0, count * 2, xy.data());

  std::vector<ProjectGreaseGPPoint> points(static_cast<size_t>(count));
  for (int i = 0; i < count; ++i) {
    points[static_cast<size_t>(i)] = {
        xy[static_cast<size_t>(i) * 2u],
        xy[static_cast<size_t>(i) * 2u + 1u],
        0.0f, 1.0f, 1.0f, 0.0f};
  }

  return project_grease_gp_create_polyline(
             from_handle(handle), points.data(), count,
             material_index, thickness, cyclic ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeEraseAt(
    JNIEnv *, jobject, jlong handle, jfloat x, jfloat y, jfloat radius)
{
  return project_grease_gp_erase_at(from_handle(handle), x, y, radius) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSoftEraseAt(
    JNIEnv *, jobject, jlong handle, jfloat x, jfloat y, jfloat radius, jfloat strength)
{
  return project_grease_gp_soft_erase_at(
             from_handle(handle), x, y, radius, strength) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetBrushPostProcess(
    JNIEnv *, jobject, jlong handle, jboolean enabled, jint smooth_level, jfloat smooth_factor,
    jint subdivide, jfloat simplify, jboolean trim)
{
  ProjectGreaseGPLegacyPaintSettings s{enabled ? 1 : 0, smooth_level, smooth_factor, subdivide, simplify, trim ? 1 : 0};
  return project_grease_gp_set_legacy_paint_settings(from_handle(handle), s) != 0;
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetBrushVertexColor(
    JNIEnv *, jobject, jlong handle, jboolean enabled, jfloat r, jfloat g, jfloat b, jfloat factor, jint mode)
{
  float rgb[3] = {r, g, b};
  pg_rgb_s2l(rgb);
  project_grease_gp_set_brush_vertex_color(from_handle(handle), enabled ? 1 : 0, rgb, factor, mode);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeTransformSelected(JNIEnv *env, jobject, jlong handle, jfloatArray matrix)
{
  if (!matrix || env->GetArrayLength(matrix) < 9) return JNI_FALSE;
  float m[9];
  env->GetFloatArrayRegion(matrix, 0, 9, m);
  return project_grease_gp_transform_selected(from_handle(handle), m) != 0;
}

/* Stroke transform modal: phase 0 begin / 1 update / 2 confirm / 3 cancel (project_grease_gp_bridge.h). */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeTransformModal(JNIEnv *env, jobject, jlong handle, jint phase, jfloatArray args)
{
  const jsize n = args ? env->GetArrayLength(args) : 0;
  if (n > 16) return JNI_FALSE;
  float a[16] = {0};
  if (n > 0) env->GetFloatArrayRegion(args, 0, n, a);
  return project_grease_gp_transform_modal(from_handle(handle), phase, a, n) != 0;
}

/* Numeric input key of the open stroke transform: the outputNumInput text, or null when the key was not used. */
extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeTransformNumInput(JNIEnv *env, jobject, jlong handle, jint key)
{
  char text[256];
  if (!project_grease_gp_transform_numinput(from_handle(handle), key, text, sizeof(text))) return nullptr;
  return env->NewStringUTF(text);
}

/* Lasso warp (Blender lattice deform): begin returns the selection box, update takes the lattice's
 * points (2 * nu * nv canvas floats), end keeps (or cancels) the deform. */
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLatticeBegin(JNIEnv *env, jobject, jlong handle)
{
  float b[4];
  if (!project_grease_gp_lattice_begin(from_handle(handle), b)) return nullptr;
  jfloatArray out = env->NewFloatArray(4);
  if (out) env->SetFloatArrayRegion(out, 0, 4, b);
  return out;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLatticeUpdate(
    JNIEnv *env, jobject, jlong handle, jint nu, jint nv, jfloatArray ctrl, jint interp)
{
  if (!ctrl || nu < 2 || nv < 2 || nu > 16 || nv > 16 || env->GetArrayLength(ctrl) < 2 * nu * nv) return JNI_FALSE;
  std::vector<float> c(static_cast<size_t>(2 * nu * nv));
  env->GetFloatArrayRegion(ctrl, 0, 2 * nu * nv, c.data());
  return project_grease_gp_lattice_update(from_handle(handle), nu, nv, c.data(), interp) != 0;
}

/* Ends any open tool session / Lasso Warp on the current document. true = the document changed and
 * the caller must record an undo step. Safe no-op when idle. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCancelToolSession(JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_cancel_tool_session(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLatticeActive(JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_lattice_active(from_handle(handle)) != 0;
}

/* Blender renderer failure latch (process-wide): healthy = not latched off. */
extern "C" int project_grease_android_present_engine_healthy(void);
extern "C" void project_grease_android_present_engine_reset(void);
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeEngineHealthy(JNIEnv *, jobject)
{
  return project_grease_android_present_engine_healthy() != 0;
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeResetEngine(JNIEnv *, jobject)
{
  project_grease_android_present_engine_reset();
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLatticeEnd(JNIEnv *, jobject, jlong handle, jboolean keep)
{
  project_grease_gp_lattice_end(from_handle(handle), keep ? 1 : 0);
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSelectedBounds(JNIEnv *env, jobject, jlong handle)
{
  float b[4];
  if (!project_grease_gp_selected_bounds(from_handle(handle), b)) return nullptr;
  jfloatArray out = env->NewFloatArray(4);
  if (out) env->SetFloatArrayRegion(out, 0, 4, b);
  return out;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeActiveLayer(JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_active_layer(from_handle(handle));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeErase(
    JNIEnv *, jobject, jlong handle, jfloat x, jfloat y, jfloat radius, jint mode,
    jfloat draw_strength, jfloat pressure, jfloat era_strength, jfloat era_thickness)
{
  return project_grease_gp_erase(from_handle(handle), x, y, radius, mode, draw_strength, pressure,
                                 era_strength, era_thickness) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMoveStroke(JNIEnv *, jobject, jlong handle, jint from, jint to)
{
  return project_grease_gp_move_stroke(from_handle(handle), from, to) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeStrokeSelected(JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_stroke_selected(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeClearSelection(
    JNIEnv *, jobject, jlong handle)
{
  project_grease_gp_clear_selection(from_handle(handle));
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLassoSelect(
    JNIEnv *env, jobject, jlong handle, jfloatArray points_xy, jint count,
    jboolean additive, jfloat px_per_unit)
{
  if (!points_xy || count < 3 || static_cast<int64_t>(env->GetArrayLength(points_xy)) < static_cast<int64_t>(count) * 2) {
    return 0;
  }
  std::vector<jfloat> xy(static_cast<size_t>(count) * 2u);
  env->GetFloatArrayRegion(points_xy, 0, count * 2, xy.data());
  return project_grease_gp_lasso_select(
      from_handle(handle), xy.data(), count, additive ? 1 : 0, px_per_unit);
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGetPoint(
    JNIEnv *env, jobject, jlong handle, jint stroke_index, jint point_index)
{
  ProjectGreaseGPPoint point{};
  if (!project_grease_gp_get_point(
          from_handle(handle), stroke_index, point_index, &point)) {
    return nullptr;
  }

  const jfloat values[] = {
      point.x, point.y, point.z,
      point.pressure, point.strength, point.time};
  jfloatArray result = env->NewFloatArray(6);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, 6, values);
  return result;
}


// Save/load state (see project_grease_document_state.h). Float layouts, mirrored in
// ProjectDocumentCodec.kt:
//   stroke info   [material, thickness, cyclic, fillOpacity, fillR, fillG, fillB, fillA]
//   point color   [r, g, b, a]  (bGPDspoint.vert_color; alpha 0 = no vertex color)
//   layer info    [visible, locked, opacity]
//   material info [strokeR, strokeG, strokeB, strokeA, fillR, fillG, fillB, fillA, visible, fillEnabled]
// Colours cross this boundary as display sRGB (what the UI shows and project files store); the DNA
// holds scene-linear colours like Blender (RNA PROP_COLOR: material, vertex and fill colours).
static float pg_s2l(float c)  // srgb_to_linearrgb()
{
  return c < 0.04045f ? (c < 0.0f ? 0.0f : c * (1.0f / 12.92f)) : std::pow((c + 0.055f) * (1.0f / 1.055f), 2.4f);
}
static float pg_l2s(float c)  // linearrgb_to_srgb()
{
  return c < 0.0031308f ? (c < 0.0f ? 0.0f : c * 12.92f) : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}
static void pg_rgb_s2l(float *rgb) { for (int i = 0; i < 3; i++) rgb[i] = pg_s2l(rgb[i]); }
static void pg_rgb_l2s(float *rgb) { for (int i = 0; i < 3; i++) rgb[i] = pg_l2s(rgb[i]); }
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGetStrokeInfo(
    JNIEnv *env, jobject, jlong handle, jint stroke_index)
{
  PGStrokeInfo info{};
  if (!project_grease_gp_get_stroke_info(from_handle(handle), stroke_index, &info)) {
    return nullptr;
  }
  pg_rgb_l2s(info.fill_color);
  const jfloat values[] = {
      static_cast<jfloat>(info.material_index), info.thickness,
      info.cyclic ? 1.0f : 0.0f, info.fill_opacity_fac,
      info.fill_color[0], info.fill_color[1], info.fill_color[2], info.fill_color[3],
      static_cast<jfloat>(info.caps[0]), static_cast<jfloat>(info.caps[1]), info.hardness};
  jfloatArray result = env->NewFloatArray(11);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, 11, values);
  return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeAddStroke(
    JNIEnv *env, jobject, jlong handle, jfloatArray points, jint count, jfloatArray info_values,
    jfloatArray point_colors)
{
  if (!points || !info_values || !point_colors || count < 1 ||
      static_cast<int64_t>(env->GetArrayLength(points)) < static_cast<int64_t>(count) * 6 || env->GetArrayLength(info_values) < 8 ||
      static_cast<int64_t>(env->GetArrayLength(point_colors)) < static_cast<int64_t>(count) * 4) {
    return JNI_FALSE;
  }
  std::vector<jfloat> raw(static_cast<size_t>(count) * 6u);
  env->GetFloatArrayRegion(points, 0, count * 6, raw.data());
  std::vector<jfloat> colors(static_cast<size_t>(count) * 4u);
  env->GetFloatArrayRegion(point_colors, 0, count * 4, colors.data());
  jfloat v[11] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
  const jsize nv = env->GetArrayLength(info_values);
  env->GetFloatArrayRegion(info_values, 0, nv >= 11 ? 11 : (nv >= 10 ? 10 : 8), v);

  std::vector<ProjectGreaseGPPoint> native_points(static_cast<size_t>(count));
  for (int i = 0; i < count; ++i) {
    const jfloat *p = &raw[static_cast<size_t>(i) * 6u];
    native_points[static_cast<size_t>(i)] = {p[0], p[1], p[2], p[3], p[4], p[5]};
  }
  PGStrokeInfo info{};
  info.material_index = static_cast<int>(v[0]);
  info.thickness = v[1];
  info.cyclic = v[2] != 0.0f ? 1 : 0;
  info.fill_opacity_fac = v[3];
  info.fill_color[0] = v[4];
  info.fill_color[1] = v[5];
  info.fill_color[2] = v[6];
  info.fill_color[3] = v[7];
  info.caps[0] = static_cast<int>(v[8]);
  info.caps[1] = static_cast<int>(v[9]);
  info.hardness = v[10];
  pg_rgb_s2l(info.fill_color);
  for (int i = 0; i < count; ++i) pg_rgb_s2l(&colors[static_cast<size_t>(i) * 4u]);
  return project_grease_gp_add_stroke(
             from_handle(handle), native_points.data(), colors.data(), count, &info) != 0;
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGetPointColor(
    JNIEnv *env, jobject, jlong handle, jint stroke_index, jint point_index)
{
  float rgba[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  if (!project_grease_gp_get_point_color(from_handle(handle), stroke_index, point_index, rgba)) {
    return nullptr;
  }
  pg_rgb_l2s(rgba);
  jfloatArray result = env->NewFloatArray(4);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, 4, rgba);
  return result;
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGetLayerInfo(
    JNIEnv *env, jobject, jlong handle, jint index)
{
  PGLayerInfo info{};
  if (!project_grease_gp_get_layer_info(from_handle(handle), index, &info)) {
    return nullptr;
  }
  const jfloat values[] = {info.visible ? 1.0f : 0.0f, info.locked ? 1.0f : 0.0f, info.opacity,
                           info.onion ? 1.0f : 0.0f};
  jfloatArray result = env->NewFloatArray(4);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, 4, values);
  return result;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGetLayerName(
    JNIEnv *env, jobject, jlong handle, jint index)
{
  PGLayerInfo info{};
  if (!project_grease_gp_get_layer_info(from_handle(handle), index, &info)) {
    return nullptr;
  }
  info.name[sizeof(info.name) - 1] = '\0';
  return env->NewStringUTF(info.name);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetLayerOpacity(
    JNIEnv *, jobject, jlong handle, jint index, jfloat opacity)
{
  return project_grease_gp_set_layer_opacity(from_handle(handle), index, opacity) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeVertexGroupCount(JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_vertex_group_count(from_handle(handle));
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeVertexGroupName(JNIEnv *env, jobject, jlong handle, jint group)
{
  char name[64] = {};
  if (!project_grease_gp_vertex_group_name(from_handle(handle), group, name, sizeof(name))) return nullptr;
  return env->NewStringUTF(name);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeVertexGroupAdd(JNIEnv *env, jobject, jlong handle, jstring name)
{
  const char *chars = name ? env->GetStringUTFChars(name, nullptr) : nullptr;
  const int index = project_grease_gp_vertex_group_add(from_handle(handle), chars);
  if (chars) env->ReleaseStringUTFChars(name, chars);
  return index;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeVertexGroupRemove(JNIEnv *, jobject, jlong handle, jint group)
{
  return project_grease_gp_vertex_group_remove(from_handle(handle), group) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeVertexGroupRename(JNIEnv *env, jobject, jlong handle, jint group, jstring name)
{
  if (!name) return JNI_FALSE;
  const char *chars = env->GetStringUTFChars(name, nullptr);
  if (!chars) return JNI_FALSE;
  const int ok = project_grease_gp_vertex_group_rename(from_handle(handle), group, chars);
  env->ReleaseStringUTFChars(name, chars);
  return ok != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeVertexGroupActive(JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_vertex_group_active(from_handle(handle));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetVertexGroupActive(JNIEnv *, jobject, jlong handle, jint group)
{
  return project_grease_gp_set_vertex_group_active(from_handle(handle), group) != 0;
}

/* [group0, weight0, group1, weight1, ...] of one point, empty when it has no weights, null when invalid. */
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGetPointWeights(JNIEnv *env, jobject, jlong handle, jint stroke, jint point)
{
  const int n = project_grease_gp_point_weight_count(from_handle(handle), stroke, point);
  jfloatArray result = env->NewFloatArray(n * 2);
  if (!result) return nullptr;
  for (int k = 0; k < n; ++k) {
    int group = 0;
    float weight = 0.0f;
    if (!project_grease_gp_point_weight_at(from_handle(handle), stroke, point, k, &group, &weight)) continue;
    const jfloat pair[2] = {static_cast<jfloat>(group), weight};
    env->SetFloatArrayRegion(result, k * 2, 2, pair);
  }
  return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetPointWeight(JNIEnv *, jobject, jlong handle, jint stroke, jint point, jint group, jfloat weight)
{
  return project_grease_gp_set_point_weight(from_handle(handle), stroke, point, group, weight) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLayerUseMask(JNIEnv *, jobject, jlong handle, jint layer)
{
  return project_grease_gp_layer_use_mask(from_handle(handle), layer) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetLayerUseMask(JNIEnv *, jobject, jlong handle, jint layer, jboolean enabled)
{
  return project_grease_gp_set_layer_use_mask(from_handle(handle), layer, enabled ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMaskCount(JNIEnv *, jobject, jlong handle, jint layer)
{
  return project_grease_gp_mask_count(from_handle(handle), layer);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMaskAdd(JNIEnv *, jobject, jlong handle, jint layer, jint mask_layer)
{
  return project_grease_gp_mask_add(from_handle(handle), layer, mask_layer) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMaskRemove(JNIEnv *, jobject, jlong handle, jint layer, jint index)
{
  return project_grease_gp_mask_remove(from_handle(handle), layer, index) != 0;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMaskName(JNIEnv *env, jobject, jlong handle, jint layer, jint index)
{
  char name[128] = {};
  int flags = 0;
  if (!project_grease_gp_mask_get(from_handle(handle), layer, index, name, sizeof(name), &flags)) return nullptr;
  return env->NewStringUTF(name);
}

/* bit 0 hidden, bit 1 inverted; -1 when the entry does not exist. */
extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMaskFlags(JNIEnv *, jobject, jlong handle, jint layer, jint index)
{
  char name[128] = {};
  int flags = 0;
  if (!project_grease_gp_mask_get(from_handle(handle), layer, index, name, sizeof(name), &flags)) return -1;
  return flags;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMaskSetFlags(JNIEnv *, jobject, jlong handle, jint layer, jint index, jint flags)
{
  return project_grease_gp_mask_set_flags(from_handle(handle), layer, index, flags) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeModifierCount(
    JNIEnv *, jobject, jlong handle, jint layer)
{
  return project_grease_gp_modifier_count(from_handle(handle), layer);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeModifierAdd(
    JNIEnv *, jobject, jlong handle, jint layer, jint type)
{
  return project_grease_gp_modifier_add(from_handle(handle), layer, type);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeModifierRemove(
    JNIEnv *, jobject, jlong handle, jint layer, jint index)
{
  return project_grease_gp_modifier_remove(from_handle(handle), layer, index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeModifierMove(
    JNIEnv *, jobject, jlong handle, jint layer, jint from, jint to)
{
  return project_grease_gp_modifier_move(from_handle(handle), layer, from, to) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeModifierSetEnabled(
    JNIEnv *, jobject, jlong handle, jint layer, jint index, jboolean enabled)
{
  return project_grease_gp_modifier_set_enabled(from_handle(handle), layer, index, enabled ? 1 : 0) != 0;
}

/* params: the float parameters of the modifier (see ModifierStack.kt packing). */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeModifierSetParams(
    JNIEnv *env, jobject, jlong handle, jint layer, jint index, jfloatArray params)
{
  if (!params) return JNI_FALSE;
  const jsize count = env->GetArrayLength(params);
  if (count < 0 || count > PG_MOD_MAX_PARAMS) return JNI_FALSE;
  float values[PG_MOD_MAX_PARAMS] = {};
  env->GetFloatArrayRegion(params, 0, count, values);
  return project_grease_gp_modifier_set_params(from_handle(handle), layer, index, values, count) != 0;
}

/* Returns [type, enabled, param0, param1, ...] or null. */
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeModifierGet(
    JNIEnv *env, jobject, jlong handle, jint layer, jint index)
{
  int type = 0, enabled = 0;
  float params[PG_MOD_MAX_PARAMS] = {};
  const int n = project_grease_gp_modifier_get(
      from_handle(handle), layer, index, &type, &enabled, params, PG_MOD_MAX_PARAMS);
  if (n < 0) return nullptr;
  jfloat values[PG_MOD_MAX_PARAMS + 2];
  values[0] = static_cast<jfloat>(type);
  values[1] = static_cast<jfloat>(enabled);
  for (int i = 0; i < n; ++i) values[i + 2] = params[i];
  jfloatArray result = env->NewFloatArray(n + 2);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, n + 2, values);
  return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeModifierApply(
    JNIEnv *, jobject, jlong handle, jint layer, jint index)
{
  return project_grease_gp_modifier_apply(from_handle(handle), layer, index) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxCount(
    JNIEnv *, jobject, jlong handle, jint layer)
{
  return project_grease_gp_fx_count(from_handle(handle), layer);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxAdd(
    JNIEnv *, jobject, jlong handle, jint layer, jint type)
{
  return project_grease_gp_fx_add(from_handle(handle), layer, type);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxRemove(
    JNIEnv *, jobject, jlong handle, jint layer, jint index)
{
  return project_grease_gp_fx_remove(from_handle(handle), layer, index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxMove(
    JNIEnv *, jobject, jlong handle, jint layer, jint from, jint to)
{
  return project_grease_gp_fx_move(from_handle(handle), layer, from, to) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxSetEnabled(
    JNIEnv *, jobject, jlong handle, jint layer, jint index, jboolean enabled)
{
  return project_grease_gp_fx_set_enabled(from_handle(handle), layer, index, enabled ? 1 : 0) != 0;
}

/* Effect target: 0 whole layer, 1 strokes only, 2 fills only. */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxSetTarget(
    JNIEnv *, jobject, jlong handle, jint layer, jint index, jint target)
{
  return project_grease_gp_fx_set_target(from_handle(handle), layer, index, target) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxGetTarget(
    JNIEnv *, jobject, jlong handle, jint layer, jint index)
{
  return project_grease_gp_fx_target(from_handle(handle), layer, index);
}

/* params: the float parameters of the effect (see ShaderFx.kt packing). */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxSetParams(
    JNIEnv *env, jobject, jlong handle, jint layer, jint index, jfloatArray params)
{
  if (!params) return JNI_FALSE;
  const jsize count = env->GetArrayLength(params);
  if (count < 0 || count > PG_FX_MAX_PARAMS) return JNI_FALSE;
  float values[PG_FX_MAX_PARAMS] = {};
  env->GetFloatArrayRegion(params, 0, count, values);
  return project_grease_gp_fx_set_params(from_handle(handle), layer, index, values, count) != 0;
}

/* Returns [type, enabled, param0, param1, ...] or null. */
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFxGet(
    JNIEnv *env, jobject, jlong handle, jint layer, jint index)
{
  int type = 0, enabled = 0;
  float params[PG_FX_MAX_PARAMS] = {};
  const int n = project_grease_gp_fx_get(
      from_handle(handle), layer, index, &type, &enabled, params, PG_FX_MAX_PARAMS);
  if (n < 0) return nullptr;
  jfloat values[PG_FX_MAX_PARAMS + 2];
  values[0] = static_cast<jfloat>(type);
  values[1] = static_cast<jfloat>(enabled);
  for (int i = 0; i < n; ++i) values[i + 2] = params[i];
  jfloatArray result = env->NewFloatArray(n + 2);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, n + 2, values);
  return result;
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeGetMaterialInfo(
    JNIEnv *env, jobject, jlong handle, jint index)
{
  PGMaterialInfo info{};
  if (!project_grease_gp_get_material_info(from_handle(handle), index, &info)) {
    return nullptr;
  }
  pg_rgb_l2s(info.stroke_rgba);
  pg_rgb_l2s(info.fill_rgba);
  const jfloat values[] = {
      info.stroke_rgba[0], info.stroke_rgba[1], info.stroke_rgba[2], info.stroke_rgba[3],
      info.fill_rgba[0], info.fill_rgba[1], info.fill_rgba[2], info.fill_rgba[3],
      info.visible ? 1.0f : 0.0f, info.fill_enabled ? 1.0f : 0.0f, info.stroke_enabled ? 1.0f : 0.0f};
  jfloatArray result = env->NewFloatArray(11);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, 11, values);
  return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetPoint(
    JNIEnv *, jobject, jlong handle, jint stroke_index, jint point_index,
    jfloat x, jfloat y, jfloat z, jfloat pressure, jfloat strength, jfloat time)
{
  ProjectGreaseGPPoint point{};
  point.x = x; point.y = y; point.z = z;
  point.pressure = pressure; point.strength = strength; point.time = time;
  return project_grease_gp_set_point(
      from_handle(handle), stroke_index, point_index, point) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeOperatorCall(
    JNIEnv *env, jobject, jlong handle, jstring idname, jint cfra, jint actcol, jfloatArray props)
{
  if (!idname) return 2; /* OPERATOR_CANCELLED */
  const char *name = env->GetStringUTFChars(idname, nullptr);
  if (!name) return 2;
  const jsize count = props ? env->GetArrayLength(props) : 0;
  std::vector<float> values(static_cast<size_t>(count));
  if (count > 0) env->GetFloatArrayRegion(props, 0, count, values.data());
  const int result = project_grease_gp_operator_call(from_handle(handle), name, cfra, actcol, values.data(), static_cast<int>(count));
  env->ReleaseStringUTFChars(idname, name);
  return result;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeEraseModal(JNIEnv *, jobject, jlong handle, jint phase, jboolean changed)
{
  return project_grease_gp_erase_modal(from_handle(handle), phase, changed ? 1 : 0);
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetSceneFps(JNIEnv *, jobject, jint fps)
{
  pg_mod_set_scene_fps(fps);
}

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetSceneRange(JNIEnv *, jobject, jint sfra, jint efra)
{
  pg_mod_set_scene_range(sfra, efra);
}

namespace project_grease::gp { extern int pg_erase_fills_holdout; extern int pg_erase_fill_hits; }
/* Pixel eraser for fills: on, the eraser leaves fill-only strokes alone and counts the touches. */
extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetEraseFillsHoldout(JNIEnv *, jobject, jboolean on)
{
  project_grease::gp::pg_erase_fills_holdout = on ? 1 : 0;
}
/* Touches of fills since the last call (reset). */
extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeTakeEraseFillHits(JNIEnv *, jobject)
{
  const int n = project_grease::gp::pg_erase_fill_hits;
  project_grease::gp::pg_erase_fill_hits = 0;
  return n;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeAutokeyHeld(JNIEnv *, jobject, jlong handle, jint cfra)
{
  return project_grease_gp_autokey_held(from_handle(handle), cfra);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCurveEditSet(JNIEnv *, jobject, jlong handle, jboolean on)
{
  return project_grease_gp_curve_edit_set(from_handle(handle), on ? 1 : 0) ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCurveEditOn(JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_curve_edit_on(from_handle(handle)) ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCurvePoints(JNIEnv *env, jobject, jlong handle)
{
  const int n = project_grease_gp_curve_points(from_handle(handle), nullptr, 0);
  std::vector<float> v(static_cast<size_t>(n) * 13);
  if (n > 0) project_grease_gp_curve_points(from_handle(handle), v.data(), n);
  jfloatArray a = env->NewFloatArray(static_cast<jsize>(v.size()));
  if (a && !v.empty()) env->SetFloatArrayRegion(a, 0, static_cast<jsize>(v.size()), v.data());
  return a;
}
extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCurveSelect(JNIEnv *, jobject, jlong handle, jint layer, jint stroke,
                                                                      jint point, jint part, jboolean extend)
{
  return project_grease_gp_curve_select(from_handle(handle), layer, stroke, point, part, extend ? 1 : 0) ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCurveTranslate(JNIEnv *, jobject, jlong handle, jfloat dx, jfloat dy)
{
  return project_grease_gp_curve_translate(from_handle(handle), dx, dy);
}

/* Fill help lines: [segments, circles, 5 floats per segment..., 4 per circle...]. */
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFillHelpLines(JNIEnv *env, jobject, jlong handle, jfloat extend,
    jint extend_mode, jboolean collide, jint layer_mode, jfloat px_per_unit, jfloat canvas_w, jfloat canvas_h)
{
  const int max_seg = 4096, max_circ = 4096;
  std::vector<float> seg(max_seg * 5), circ(max_circ * 4);
  int nc = 0;
  const int ns = project_grease_gp_fill_help_lines(from_handle(handle), extend, extend_mode, collide ? 1 : 0, layer_mode,
                                                   px_per_unit, canvas_w, canvas_h, seg.data(), max_seg, circ.data(), max_circ, &nc);
  std::vector<float> out;
  out.reserve(2 + ns * 5 + nc * 4);
  out.push_back(float(ns)); out.push_back(float(nc));
  out.insert(out.end(), seg.begin(), seg.begin() + ns * 5);
  out.insert(out.end(), circ.begin(), circ.begin() + nc * 4);
  jfloatArray a = env->NewFloatArray(static_cast<jsize>(out.size()));
  if (a) env->SetFloatArrayRegion(a, 0, static_cast<jsize>(out.size()), out.data());
  return a;
}

extern "C" JNIEXPORT jfloat JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLastWeightSample(JNIEnv *, jobject)
{
  return pg_wm_last_weight_sample ? pg_wm_last_weight_sample() : 0.0f;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeLastPalette(JNIEnv *env, jobject)
{
  const int n = project_grease_gp_last_palette(nullptr, 0);
  std::vector<int> cols(static_cast<size_t>(n));
  if (n > 0) project_grease_gp_last_palette(cols.data(), n);
  jintArray out = env->NewIntArray(n);
  if (out && n > 0) env->SetIntArrayRegion(out, 0, n, reinterpret_cast<const jint *>(cols.data()));
  return out;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeApplyEditCommand(
    JNIEnv *env, jobject, jlong handle, jint command, jfloatArray args)
{
  jfloat *values = nullptr;
  jsize count = 0;
  if (args) {
    count = env->GetArrayLength(args);
    values = env->GetFloatArrayElements(args, nullptr);
    if (!values && count > 0) {
      return JNI_FALSE;
    }
  }

  const int result = project_grease_gp_apply_edit_command(
      from_handle(handle), command, values, static_cast<int>(count));

  if (args && values) {
    env->ReleaseFloatArrayElements(args, values, JNI_ABORT);
  }
  return result != 0 ? JNI_TRUE : JNI_FALSE;
}


extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMaterialCount(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_material_count(from_handle(handle));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeCreateMaterial(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_create_material(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetMaterialColors(
    JNIEnv *env, jobject, jlong handle, jint index,
    jfloatArray stroke, jfloatArray fill)
{
  if (!stroke || !fill ||
      env->GetArrayLength(stroke) < 4 ||
      env->GetArrayLength(fill) < 4) {
    return JNI_FALSE;
  }

  jfloat stroke_rgba[4];
  jfloat fill_rgba[4];
  env->GetFloatArrayRegion(stroke, 0, 4, stroke_rgba);
  env->GetFloatArrayRegion(fill, 0, 4, fill_rgba);
  pg_rgb_s2l(stroke_rgba);
  pg_rgb_s2l(fill_rgba);

  return project_grease_gp_set_material_colors(
             from_handle(handle), index, stroke_rgba, fill_rgba) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetMaterialVisibility(
    JNIEnv *, jobject, jlong handle, jint index, jboolean visible)
{
  return project_grease_gp_set_material_visibility(
             from_handle(handle), index, visible ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetMaterialFillEnabled(
    JNIEnv *, jobject, jlong handle, jint index, jboolean enabled)
{
  return project_grease_gp_set_material_fill_enabled(
             from_handle(handle), index, enabled ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSmoothStroke(
    JNIEnv *, jobject, jlong handle, jint index, jfloat influence, jint iterations)
{
  return project_grease_gp_smooth_stroke(
             from_handle(handle), index, influence, iterations) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeApplyLegacyGeometry(
    JNIEnv *, jobject, jlong handle, jint strokeIndex, jint type,
    jfloat value0, jfloat value1, jfloat value2, jint int0, jint int1,
    jboolean flag0, jboolean flag1)
{
  ProjectGreaseGPLegacyGeometryOp op{};
  op.type = type;
  op.value0 = value0;
  op.value1 = value1;
  op.value2 = value2;
  op.int0 = int0;
  op.int1 = int1;
  op.flag0 = flag0 ? 1 : 0;
  op.flag1 = flag1 ? 1 : 0;
  return project_grease_gp_apply_legacy_geometry_batch(
             from_handle(handle), strokeIndex, &op, 1) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeApplyBlenderModifier(
    JNIEnv *env, jobject, jlong handle, jint index, jstring name, jfloat factor, jint iterations)
{
  if (!name) return JNI_FALSE;
  const char *chars = env->GetStringUTFChars(name, nullptr);
  if (!chars) return JNI_FALSE;
  const int ok = project_grease_gp_apply_blender_modifier_named(
      from_handle(handle), index, chars, factor, iterations);
  env->ReleaseStringUTFChars(name, chars);
  return ok ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetOnionSkin(
    JNIEnv *, jobject, jlong handle, jboolean enabled,
    jint before, jint after, jfloat opacity)
{
  return project_grease_gp_set_onion_skin(
             from_handle(handle), enabled ? 1 : 0, before, after, opacity) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetMultiframeEditing(
    JNIEnv *, jobject, jlong handle, jboolean enabled)
{
  return project_grease_gp_set_multiframe_editing(
             from_handle(handle), enabled ? 1 : 0) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeFillStroke(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_fill_stroke(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryReset(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_history_reset(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryRecord(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_history_record(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryUndo(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_history_undo(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryRedo(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_history_redo(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryCanUndo(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_history_can_undo(from_handle(handle)) != 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryUndoCount(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_history_undo_count(from_handle(handle));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryPush(
    JNIEnv *env, jobject, jlong handle, jstring name)
{
  const char *text = name ? env->GetStringUTFChars(name, nullptr) : nullptr;
  const bool ok = project_grease_gp_history_push(from_handle(handle), text) != 0;
  if (text) env->ReleaseStringUTFChars(name, text);
  return ok;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryActiveIndex(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_history_active_index(from_handle(handle));
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryStepName(
    JNIEnv *env, jobject, jlong handle, jint index)
{
  return env->NewStringUTF(project_grease_gp_history_step_name(from_handle(handle), index));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryJump(
    JNIEnv *, jobject, jlong handle, jint index)
{
  return project_grease_gp_history_jump(from_handle(handle), index) != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeHistoryCanRedo(
    JNIEnv *, jobject, jlong handle)
{
  return project_grease_gp_history_can_redo(from_handle(handle)) != 0;
}

// ---- annotations (project_grease_annotations.h) -------------------------------------------------
extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeAnnotationCommand(
    JNIEnv *env, jobject, jlong handle, jint command, jfloatArray args)
{
  std::vector<float> values;
  if (args) {
    const jsize n = env->GetArrayLength(args);
    values.resize(static_cast<size_t>(n));
    if (n > 0) env->GetFloatArrayRegion(args, 0, n, values.data());
  }
  return project_grease_gp_annotation_command(
      from_handle(handle), command, values.empty() ? nullptr : values.data(), static_cast<int>(values.size()));
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeAnnotationStyle(
    JNIEnv *env, jobject, jlong handle)
{
  float style[6];
  if (!project_grease_gp_annotation_style(from_handle(handle), style)) return nullptr;
  jfloatArray result = env->NewFloatArray(6);
  if (result) env->SetFloatArrayRegion(result, 0, 6, style);
  return result;
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeAnnotationDump(
    JNIEnv *env, jobject, jlong handle)
{
  auto h = from_handle(handle);
  const int need = project_grease_gp_annotation_dump(h, nullptr, 0);
  if (need <= 0) return nullptr;
  std::vector<float> data(static_cast<size_t>(need));
  if (project_grease_gp_annotation_dump(h, data.data(), need) != need) return nullptr;
  jfloatArray result = env->NewFloatArray(need);
  if (result) env->SetFloatArrayRegion(result, 0, need, data.data());
  return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeAnnotationLoad(
    JNIEnv *env, jobject, jlong handle, jfloatArray data)
{
  if (!data) return JNI_FALSE;
  const jsize n = env->GetArrayLength(data);
  std::vector<float> values(static_cast<size_t>(n));
  if (n > 0) env->GetFloatArrayRegion(data, 0, n, values.data());
  return project_grease_gp_annotation_load(from_handle(handle), values.data(), static_cast<int>(n)) ? JNI_TRUE : JNI_FALSE;
}

/* ---- Batch 21: document query and material names ---- */
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeDocQuery(
    JNIEnv *env, jobject, jlong handle, jint what, jfloatArray args)
{
  float in[8] = {};
  jsize n = 0;
  if (args) {
    n = env->GetArrayLength(args);
    if (n > 8) n = 8;
    env->GetFloatArrayRegion(args, 0, n, in);
  }
  const int need = project_grease_gp_doc_query(from_handle(handle), what, in, n, nullptr, 0);
  if (need < 0) return nullptr;
  std::vector<float> out(static_cast<size_t>(need) + 1);
  const int got = project_grease_gp_doc_query(from_handle(handle), what, in, n, out.data(), need);
  if (got < 0) return nullptr;
  jfloatArray result = env->NewFloatArray(got);
  if (!result) return nullptr;
  env->SetFloatArrayRegion(result, 0, got, out.data());
  return result;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeMaterialName(
    JNIEnv *env, jobject, jlong handle, jint slot)
{
  char name[80] = {};
  if (!project_grease_gp_material_name(from_handle(handle), slot, name, sizeof(name))) return nullptr;
  return env->NewStringUTF(name);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetMaterialName(
    JNIEnv *env, jobject, jlong handle, jint slot, jstring name)
{
  if (!name) return JNI_FALSE;
  const char *chars = env->GetStringUTFChars(name, nullptr);
  if (!chars) return JNI_FALSE;
  const int result = project_grease_gp_set_material_name(from_handle(handle), slot, chars);
  env->ReleaseStringUTFChars(name, chars);
  return result != 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeSetMaterialStrokeEnabled(
    JNIEnv *, jobject, jlong handle, jint index, jboolean enabled)
{
  return project_grease_gp_set_material_stroke_enabled(from_handle(handle), index, enabled ? 1 : 0) != 0;
}

/* Rig (PG_ARM_CMD_* / PG_ARM_Q_* in project_grease_gp_bridge.h) */
extern "C" JNIEXPORT jint JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeArmatureCommand(
    JNIEnv *env, jobject, jlong handle, jint command, jint bone, jfloatArray args, jstring name)
{
  std::vector<float> values;
  if (args) {
    const jsize n = env->GetArrayLength(args);
    values.resize(static_cast<size_t>(n));
    if (n > 0) env->GetFloatArrayRegion(args, 0, n, values.data());
  }
  const char *chars = name ? env->GetStringUTFChars(name, nullptr) : nullptr;
  const int result = project_grease_gp_armature_command(from_handle(handle), command, bone,
                                                        values.empty() ? nullptr : values.data(),
                                                        static_cast<int>(values.size()), chars);
  if (chars) env->ReleaseStringUTFChars(name, chars);
  return result;
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeArmatureQuery(
    JNIEnv *env, jobject, jlong handle, jint what, jint bone, jfloat x)
{
  auto h = from_handle(handle);
  const int n = project_grease_gp_armature_query(h, what, bone, x, nullptr, 0);
  if (n <= 0) return env->NewFloatArray(0);
  std::vector<float> out(static_cast<size_t>(n));
  project_grease_gp_armature_query(h, what, bone, x, out.data(), n);
  jfloatArray result = env->NewFloatArray(n);
  if (result) env->SetFloatArrayRegion(result, 0, n, out.data());
  return result;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeArmatureBoneName(
    JNIEnv *env, jobject, jlong handle, jint bone)
{
  char name[64];
  if (!project_grease_gp_armature_bone_name(from_handle(handle), bone, name, sizeof(name))) return nullptr;
  return env->NewStringUTF(name);
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeArmatureJson(JNIEnv *env, jobject, jlong handle)
{
  auto h = from_handle(handle);
  const int n = project_grease_gp_armature_json(h, nullptr, 0);
  std::vector<char> out(static_cast<size_t>(n) + 1, '\0');
  if (n > 0) project_grease_gp_armature_json(h, out.data(), n + 1);
  return env->NewStringUTF(out.data());
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeArmatureLoadJson(
    JNIEnv *env, jobject, jlong handle, jstring json)
{
  const char *chars = json ? env->GetStringUTFChars(json, nullptr) : nullptr;
  const int ok = project_grease_gp_armature_load_json(from_handle(handle), chars ? chars : "");
  if (chars) env->ReleaseStringUTFChars(json, chars);
  return ok ? JNI_TRUE : JNI_FALSE;
}
