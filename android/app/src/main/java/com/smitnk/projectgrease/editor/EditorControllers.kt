package com.smitnk.projectgrease.editor

import kotlin.math.pow
import androidx.compose.runtime.getValue
import androidx.compose.runtime.setValue

import com.smitnk.projectgrease.nativebridge.GPNative
import com.smitnk.projectgrease.nativebridge.NativeSafe

// Fill boundary source (Blender brush fill_draw_mode): All, Strokes, Edit Lines.
const val FILL_BOUNDARY_ALL = 0
const val FILL_BOUNDARY_STROKES = 1
const val FILL_BOUNDARY_EDIT_LINES = 2

class NativeEditorBridge : ModifierNative, FxNative {
    var handle: Long = 0L
        private set
    fun attach(value: Long) { handle = value }
    fun historyReset() = handle != 0L && GPNative.nativeHistoryReset(handle)
    fun applyEditCommand(command: Int, args: FloatArray = floatArrayOf()) =
        handle != 0L && GPNative.nativeApplyEditCommand(handle, command, args)
    fun historyRecord() = handle != 0L && GPNative.nativeHistoryRecord(handle)
    fun historyUndo() = handle != 0L && GPNative.nativeHistoryUndo(handle)
    fun historyRedo() = handle != 0L && GPNative.nativeHistoryRedo(handle)
    fun historyCanUndo() = handle != 0L && GPNative.nativeHistoryCanUndo(handle)
    fun historyCanRedo() = handle != 0L && GPNative.nativeHistoryCanRedo(handle)
    fun historyUndoCount() = if (handle != 0L) GPNative.nativeHistoryUndoCount(handle) else 0
    fun historyPush(name:String) = handle != 0L && GPNative.nativeHistoryPush(handle, name)
    fun historyActiveIndex() = if (handle != 0L) GPNative.nativeHistoryActiveIndex(handle) else -1
    fun historyStepName(index:Int):String = if (handle != 0L) GPNative.nativeHistoryStepName(handle, index) else ""
    fun historyJump(index:Int) = handle != 0L && GPNative.nativeHistoryJump(handle, index)
    fun detach() { handle = 0L }
    fun layerCount() = if (handle != 0L) GPNative.nativeLayerCount(handle) else 0
    fun activeLayer() = if (handle != 0L) GPNative.nativeActiveLayer(handle) else -1
    fun setLayerVisibility(index: Int, visible: Boolean) = handle != 0L && GPNative.nativeSetLayerVisibility(handle, index, visible)
    fun setLayerLocked(index: Int, locked: Boolean) = handle != 0L && GPNative.nativeSetLayerLocked(handle, index, locked)
    fun moveLayer(from: Int, to: Int) = handle != 0L && GPNative.nativeMoveLayer(handle, from, to)
    fun duplicateLayer(index: Int) = handle != 0L && GPNative.nativeDuplicateLayer(handle, index)
    fun deleteLayer(index: Int) = handle != 0L && GPNative.nativeDeleteLayer(handle, index)
    fun renameLayer(index: Int, name: String) = handle != 0L && GPNative.nativeRenameLayer(handle, index, name)
    fun createLayer(name: String) = handle != 0L && GPNative.nativeCreateLayer(handle, name)
    fun selectLayer(index: Int) = handle != 0L && GPNative.nativeSelectLayer(handle, index)
    fun frameCount() = if (handle != 0L) GPNative.nativeFrameCount(handle) else 0
    fun frameEnd() = if (handle != 0L) GPNative.nativeFrameEnd(handle) else 1
    fun frameNumbers() = if (handle != 0L) GPNative.nativeFrameNumbers(handle) else intArrayOf()
    fun interpolateFrame(sourceFrame:Int,targetFrame:Int,resultFrame:Int,factor:Float,easingType:Int=0,easingMode:Int=0) =
        handle != 0L && GPNative.nativeInterpolateFrameEased(handle,sourceFrame,targetFrame,resultFrame,factor,easingType,easingMode)
    fun selectFrameOrHold(frame:Int) = handle != 0L && GPNative.nativeSelectFrameOrHold(handle,frame)
    fun render() = handle != 0L && GPNative.nativeRender(handle)
    fun duplicateFrame(sourceFrame:Int,targetFrame:Int)=handle != 0L && GPNative.nativeDuplicateFrame(handle,sourceFrame,targetFrame)
    fun deleteFrame(frameNumber:Int)=handle != 0L && GPNative.nativeDeleteFrame(handle,frameNumber)
    fun createFrame(frame: Int) = handle != 0L && GPNative.nativeCreateFrame(handle, frame)
    fun selectFrame(frame: Int) = handle != 0L && GPNative.nativeSelectFrame(handle, frame)
    fun strokeCount() = if (handle != 0L) GPNative.nativeStrokeCount(handle) else 0
    fun pointCount() = if (handle != 0L) GPNative.nativePointCount(handle) else 0
    fun selectedPointCount() = if (handle != 0L) GPNative.nativeSelectedPointCount(handle) else 0
    fun selectStroke(index: Int) = handle != 0L && GPNative.nativeSelectStroke(handle, index)
    fun strokeCenter(index: Int) = if (handle != 0L) GPNative.nativeStrokeCenter(handle, index) else null
    fun hitTestStroke(x: Float, y: Float, radius: Float) =
        if (handle != 0L) GPNative.nativeHitTestStroke(handle, x, y, radius) else -1
    fun eraseAt(x: Float, y: Float, radius: Float) =
        handle != 0L && GPNative.nativeEraseAt(handle, x, y, radius)
    fun deleteStroke(index: Int) = handle != 0L && GPNative.nativeDeleteStroke(handle, index)
    fun deleteLastStroke() = handle != 0L && GPNative.nativeDeleteLastStroke(handle)
    fun duplicateStroke(index: Int) = handle != 0L && GPNative.nativeDuplicateStroke(handle, index)
    fun translateStroke(index: Int, dx: Float, dy: Float, dz: Float) = handle != 0L && GPNative.nativeTranslateStroke(handle, index, dx, dy, dz)
    fun flipStroke(index: Int) = handle != 0L && GPNative.nativeFlipStroke(handle, index)
    fun rotateStroke(index: Int, radians: Float) = handle != 0L && GPNative.nativeRotateStroke(handle, index, radians)
    fun rotateStrokeAbout(index: Int, radians: Float, centerX: Float, centerY: Float) =
        handle != 0L && GPNative.nativeRotateStrokeAbout(handle, index, radians, centerX, centerY)
    fun scaleStroke(index: Int, scaleX: Float, scaleY: Float) = handle != 0L && GPNative.nativeScaleStroke(handle, index, scaleX, scaleY)
    fun scaleStrokeAbout(index: Int, scaleX: Float, scaleY: Float, centerX: Float, centerY: Float) =
        handle != 0L && GPNative.nativeScaleStrokeAbout(handle, index, scaleX, scaleY, centerX, centerY)
    fun mirrorStroke(index: Int, mirrorX: Boolean, mirrorY: Boolean) = handle != 0L && GPNative.nativeMirrorStroke(handle, index, mirrorX, mirrorY)
    fun mirrorStrokeAbout(index: Int, mirrorX: Boolean, mirrorY: Boolean, centerX: Float, centerY: Float) =
        handle != 0L && GPNative.nativeMirrorStrokeAbout(handle, index, mirrorX, mirrorY, centerX, centerY)
    fun subdivideStroke(index: Int, level: Int) = handle != 0L && GPNative.nativeSubdivideStroke(handle, index, level)
    fun closeStroke(index: Int) = handle != 0L && GPNative.nativeCloseStroke(handle, index)
    fun trimStroke(index: Int, from: Int, to: Int, keepSinglePoint: Boolean) = handle != 0L && GPNative.nativeTrimStroke(handle, index, from, to, keepSinglePoint)
    fun trimStrokeToIntersection(index: Int) = handle != 0L && GPNative.nativeTrimStrokeToIntersection(handle, index)
    fun splitStroke(index: Int, beforeIndex: Int) = handle != 0L && GPNative.nativeSplitStroke(handle, index, beforeIndex)
    fun getPoint(stroke: Int, point: Int) = if (handle != 0L) GPNative.nativeGetPoint(handle, stroke, point) else null
    fun strokeInfo(stroke: Int) = if (handle != 0L) GPNative.nativeGetStrokeInfo(handle, stroke) else null
    fun addStroke(points: FloatArray, count: Int, info: FloatArray, pointColors: FloatArray) =
        handle != 0L && GPNative.nativeAddStroke(handle, points, count, info, pointColors)
    fun pointColor(stroke: Int, point: Int) = if (handle != 0L) GPNative.nativeGetPointColor(handle, stroke, point) else null
    fun layerInfo(index: Int) = if (handle != 0L) GPNative.nativeGetLayerInfo(handle, index) else null
    fun layerName(index: Int) = if (handle != 0L) GPNative.nativeGetLayerName(handle, index) else null
    fun setLayerOpacity(index: Int, opacity: Float) = handle != 0L && GPNative.nativeSetLayerOpacity(handle, index, opacity)
    fun vertexGroupCount() = if (handle != 0L) GPNative.nativeVertexGroupCount(handle) else 0
    fun vertexGroupName(group: Int) = if (handle != 0L) GPNative.nativeVertexGroupName(handle, group) else null
    fun vertexGroupAdd(name: String) = if (handle != 0L) GPNative.nativeVertexGroupAdd(handle, name) else -1
    fun vertexGroupRemove(group: Int) = handle != 0L && GPNative.nativeVertexGroupRemove(handle, group)
    fun vertexGroupRename(group: Int, name: String) = handle != 0L && GPNative.nativeVertexGroupRename(handle, group, name)
    fun vertexGroupActive() = if (handle != 0L) GPNative.nativeVertexGroupActive(handle) else -1
    fun setVertexGroupActive(group: Int) = handle != 0L && GPNative.nativeSetVertexGroupActive(handle, group)
    fun pointWeights(stroke: Int, point: Int) = if (handle != 0L) GPNative.nativeGetPointWeights(handle, stroke, point) else null
    fun setPointWeight(stroke: Int, point: Int, group: Int, weight: Float) =
        handle != 0L && GPNative.nativeSetPointWeight(handle, stroke, point, group, weight)
    fun layerUseMask(layer: Int) = handle != 0L && GPNative.nativeLayerUseMask(handle, layer)
    fun setLayerUseMask(layer: Int, enabled: Boolean) = handle != 0L && GPNative.nativeSetLayerUseMask(handle, layer, enabled)
    fun maskCount(layer: Int) = if (handle != 0L) GPNative.nativeMaskCount(handle, layer) else 0
    fun maskAdd(layer: Int, maskLayer: Int) = handle != 0L && GPNative.nativeMaskAdd(handle, layer, maskLayer)
    fun maskRemove(layer: Int, index: Int) = handle != 0L && GPNative.nativeMaskRemove(handle, layer, index)
    fun maskName(layer: Int, index: Int) = if (handle != 0L) GPNative.nativeMaskName(handle, layer, index) else null
    fun maskFlags(layer: Int, index: Int) = if (handle != 0L) GPNative.nativeMaskFlags(handle, layer, index) else -1
    fun maskSetFlags(layer: Int, index: Int, flags: Int) = handle != 0L && GPNative.nativeMaskSetFlags(handle, layer, index, flags)
    override fun modifierCount(layer: Int) = if (handle != 0L) GPNative.nativeModifierCount(handle, layer) else 0
    override fun modifierAdd(layer: Int, type: Int) = if (handle != 0L) GPNative.nativeModifierAdd(handle, layer, type) else -1
    override fun modifierRemove(layer: Int, index: Int) = handle != 0L && GPNative.nativeModifierRemove(handle, layer, index)
    override fun modifierMove(layer: Int, from: Int, to: Int) = handle != 0L && GPNative.nativeModifierMove(handle, layer, from, to)
    override fun modifierSetEnabled(layer: Int, index: Int, enabled: Boolean) =
        handle != 0L && GPNative.nativeModifierSetEnabled(handle, layer, index, enabled)
    override fun modifierSetParams(layer: Int, index: Int, params: FloatArray) =
        handle != 0L && GPNative.nativeModifierSetParams(handle, layer, index, params)
    override fun modifierGet(layer: Int, index: Int) = if (handle != 0L) GPNative.nativeModifierGet(handle, layer, index) else null
    override fun modifierApply(layer: Int, index: Int) = handle != 0L && GPNative.nativeModifierApply(handle, layer, index)
    override fun fxCount(layer: Int) = if (handle != 0L) GPNative.nativeFxCount(handle, layer) else 0
    override fun fxAdd(layer: Int, type: Int) = if (handle != 0L) GPNative.nativeFxAdd(handle, layer, type) else -1
    override fun fxRemove(layer: Int, index: Int) = handle != 0L && GPNative.nativeFxRemove(handle, layer, index)
    override fun fxMove(layer: Int, from: Int, to: Int) = handle != 0L && GPNative.nativeFxMove(handle, layer, from, to)
    override fun fxSetEnabled(layer: Int, index: Int, enabled: Boolean) =
        handle != 0L && GPNative.nativeFxSetEnabled(handle, layer, index, enabled)
    override fun fxSetParams(layer: Int, index: Int, params: FloatArray) =
        handle != 0L && GPNative.nativeFxSetParams(handle, layer, index, params)
    override fun fxGet(layer: Int, index: Int) = if (handle != 0L) GPNative.nativeFxGet(handle, layer, index) else null
    override fun fxSetTarget(layer: Int, index: Int, target: Int) = handle != 0L && GPNative.nativeFxSetTarget(handle, layer, index, target)
    override fun fxTarget(layer: Int, index: Int) = if (handle != 0L) GPNative.nativeFxGetTarget(handle, layer, index) else FxTarget.LAYER
    fun materialInfo(index: Int) = if (handle != 0L) GPNative.nativeGetMaterialInfo(handle, index) else null
    /** Rig (RigController): PG_ARM_CMD_* commands and PG_ARM_Q_* queries. */
    fun armatureCommand(command: Int, bone: Int = -1, args: FloatArray? = null, name: String? = null) =
        if (handle != 0L) GPNative.nativeArmatureCommand(handle, command, bone, args, name) else -1
    fun armatureQuery(what: Int, bone: Int = -1, x: Float = 0f): FloatArray =
        (if (handle != 0L) GPNative.nativeArmatureQuery(handle, what, bone, x) else null) ?: FloatArray(0)
    fun armatureBoneName(bone: Int) = if (handle != 0L) GPNative.nativeArmatureBoneName(handle, bone) else null
    fun armatureJson() = (if (handle != 0L) GPNative.nativeArmatureJson(handle) else null) ?: ""
    fun armatureLoadJson(json: String) = handle != 0L && GPNative.nativeArmatureLoadJson(handle, json)
    /** Batch 21 document query (PG_DOC_Q_*: 0 frames, 1 layer, 2 material, 3 onion). */
    fun docQuery(what: Int, vararg args: Float) = if (handle != 0L) GPNative.nativeDocQuery(handle, what, args) else null
    fun materialName(slot: Int) = if (handle != 0L) GPNative.nativeMaterialName(handle, slot) else null
    fun setMaterialName(slot: Int, name: String) = handle != 0L && GPNative.nativeSetMaterialName(handle, slot, name)
    fun fillStroke(index: Int) = handle != 0L && GPNative.nativeFillStroke(handle, index)
    fun materialCount() = if (handle != 0L) GPNative.nativeMaterialCount(handle) else 0
    fun createMaterial() = handle != 0L && GPNative.nativeCreateMaterial(handle)
    fun setMaterialColors(index:Int, stroke:FloatArray, fill:FloatArray) = handle != 0L && GPNative.nativeSetMaterialColors(handle,index,stroke,fill)
    fun setMaterialVisibility(index:Int, visible:Boolean) = handle != 0L && GPNative.nativeSetMaterialVisibility(handle,index,visible)
    fun setMaterialFillEnabled(index:Int, enabled:Boolean) = handle != 0L && GPNative.nativeSetMaterialFillEnabled(handle,index,enabled)
    fun setMaterialStrokeEnabled(index:Int, enabled:Boolean) = handle != 0L && GPNative.nativeSetMaterialStrokeEnabled(handle,index,enabled)
    fun smoothStroke(index:Int,influence:Float=0.5f,iterations:Int=2) = handle != 0L && GPNative.nativeSmoothStroke(handle,index,influence,iterations)
    fun setOnionSkin(enabled:Boolean,before:Int,after:Int,opacity:Float) = handle != 0L && GPNative.nativeSetOnionSkin(handle,enabled,before,after,opacity)
    fun setMultiframeEditing(enabled:Boolean) = handle != 0L && GPNative.nativeSetMultiframeEditing(handle,enabled)
    fun applyModifier(strokeIndex:Int,name:String,factor:Float=0.5f,iterations:Int=2):Boolean =
        handle != 0L && GPNative.nativeApplyBlenderModifier(handle,strokeIndex,name,factor,iterations)
    fun legacyGeometry(strokeIndex:Int, type:Int, value0:Float=0f, value1:Float=0f, value2:Float=0f,
                       int0:Int=0, int1:Int=0, flag0:Boolean=false, flag1:Boolean=false):Boolean =
        handle != 0L && GPNative.nativeApplyLegacyGeometry(
            handle, strokeIndex, type, value0, value1, value2, int0, int1, flag0, flag1)
    fun reverseStroke(index:Int) = legacyGeometry(index, 14)
    fun uniformSubdivideStroke(index:Int, targetPoints:Int) =
        legacyGeometry(index, 15, int0=targetPoints, flag0=true)
    fun shrinkStroke(index:Int, distance:Float, mode:Int) =
        legacyGeometry(index, 16, value0=distance, int0=mode)
    fun randomizeStrokeColor(index:Int) = legacyGeometry(index, 17)
}

/**
 * Blender's undo stack (native project_grease_undo.h, a port of undo_system.cc): every step has the
 * name of the operator that pushed it (ED_undo_push(C, op->type->name)), Edit > Undo History jumps
 * to one, and the native types are per mode (armature Edit mode steps hold only the bones).
 */
class HistoryController(private val native: NativeEditorBridge) {
    val canUndo: Boolean get() = native.historyCanUndo()
    val canRedo: Boolean get() = native.historyCanRedo()

    /**
     * Document state kept on the Kotlin side (material texture settings and images) is snapshotted
     * with every native step and restored with it, so undo/redo cover it like the Blender data.
     */
    var captureExtras: () -> Any? = { null }
    var restoreExtras: (Any?) -> Unit = {}
    /** The Kotlin-side extras of each native step, index for index; [at] is the native active step. */
    private val steps = ArrayList<Any?>()
    private var at = -1
    internal val stepCount: Int get() = steps.size
    internal val stepIndex: Int get() = at
    /** Step names, oldest first (Edit > Undo History); [stepIndex] is the current one. */
    val stepNames: List<String> get() = (0 until native.historyUndoCount()).map(native::historyStepName)
    /**
     * The operator that just ran names the next push, as Blender pushes ot->name after it.
     * shortcut: an operator that ran without pushing leaves its name for the next unnamed push; name
     * that call site if it shows up wrong in Undo History.
     */
    var nextName: String? = null
    private var batchName: String? = null

    // History is the actual Blender Legacy GP datablock state, not a UI flag.
    /** Called whenever an edit is recorded (or queued in a batch): keeps the document's dirty flag exact. */
    var onRecorded: () -> Unit = {}
    val isBatching: Boolean get() = batchDepth > 0
    fun markEdit(name: String? = null): Boolean {
        onRecorded()
        val n = name ?: nextName
        nextName = null
        if (batchDepth > 0) { batchChanged = true; if (n != null) batchName = n; return true }
        return record(n ?: DEFAULT_NAME)
    }
    private fun record(name: String): Boolean {
        val ok = native.historyPush(name)
        if (ok) {
            while (steps.size > at + 1) steps.removeAt(steps.size - 1) // a new step drops the redo tail
            steps += captureExtras(); at = steps.size - 1
            // native drops its oldest steps past U.undosteps or U.undomemory: drop the same ones here
            val kept = native.historyUndoCount()
            while (steps.size > kept && at > 0) { steps.removeAt(0); at-- }
        }
        return ok
    }
    /** Nesting depth of open batches: an inner endBatch no longer ends the outer batch. */
    private var batchDepth = 0
    val batchNesting: Int get() = batchDepth
    private var batchChanged = false
    /**
     * One undo step for a whole gesture (Blender's modal transform pushes a single undo on confirm):
     * edits between the outermost beginBatch and its endBatch are recorded once, at the end.
     */
    fun beginBatch(name: String? = null) { if (batchDepth == 0) { batchChanged = false; batchName = null }; if (name != null) batchName = name; batchDepth++ }
    /** Closes one level; the step is recorded when the outermost level closes (true if one was recorded). */
    fun endBatch(): Boolean {
        if (batchDepth == 0) return false
        batchDepth--
        if (batchDepth > 0) return false
        val changed = batchChanged
        batchChanged = false
        return if (changed) record(batchName ?: DEFAULT_NAME) else false
    }
    /** Closes every open level at once (undo, reset, surface loss): what the batch changed is recorded first. */
    fun endAllBatches(): Boolean {
        if (batchDepth == 0) return false
        batchDepth = 1
        return endBatch()
    }
    fun reset(): Boolean {
        batchDepth = 0; batchChanged = false; nextName = null
        steps.clear(); at = -1
        return native.historyReset().also { if (it) { steps += captureExtras(); at = 0 } }
    }
    /** After native moved the active step: restore that step's Kotlin extras. */
    private fun applyActive() {
        val i = native.historyActiveIndex()
        if (i in steps.indices && i != at) { at = i; restoreExtras(steps[i]) }
    }
    fun undo(): Boolean {
        endAllBatches() // an open batch would record the post-undo state as a new step and clear redo
        if (!native.historyUndo()) return false
        applyActive(); return true
    }
    fun redo(): Boolean {
        endAllBatches()
        if (!native.historyRedo()) return false
        applyActive(); return true
    }
    /** Edit > Undo History: load step [index] (BKE_undosys_step_load_from_index). */
    fun jump(index: Int): Boolean {
        endAllBatches()
        if (index == at) return true
        if (!native.historyJump(index)) return false
        applyActive(); return true
    }
    companion object {
        const val MAX_STEPS = 32 // U.undosteps: undoable steps, the current one comes on top
        const val DEFAULT_NAME = "Edit"
        // Blender's ot->name where it is not the idname's words (TRANSFORM_OT_translate is "Move", ...)
        private val OP_NAMES = mapOf("translate" to "Move", "resize" to "Resize", "select_all" to "(De)select All",
            "draw" to "Grease Pencil Draw", "delete" to "Delete", "dissolve" to "Dissolve", "duplicate" to "Duplicate Strokes",
            "extrude" to "Extrude Stroke Points", "copy" to "Copy Strokes", "paste" to "Paste Strokes")
        /** The undo name of operator [idname] (ot->name): GPENCIL_OT_stroke_smooth is "Stroke Smooth". */
        fun opName(idname: String): String {
            val op = idname.substringAfter("_OT_")
            return OP_NAMES[op] ?: op.split('_').joinToString(" ") { it.replaceFirstChar(Char::uppercaseChar) }
        }
        /** ToolSession tools: GPENCIL_OT_draw, sculpt_paint, vertex_paint, weight_paint. */
        fun toolName(tool: Int) = when (tool) {
            0 -> "Grease Pencil Draw"; 1 -> "Stroke Sculpt"; 2 -> "Stroke Vertex Paint"; 3 -> "Stroke Weight Paint"
            else -> DEFAULT_NAME
        }
    }
}

class DocumentController {
    var projectName = "Project Grease"
    var canvasWidth = 1280
    var canvasHeight = 720
    var dirty = false; private set
    /** Counts edits: a save marks only the revision it captured clean, so edits made during the write stay dirty. */
    var revision = 0; private set
    fun markDirty() { dirty = true; revision++ }
    fun markSaved(upToRevision: Int = revision) { if (upToRevision == revision) dirty = false }
}

class AnimationController(private val native: NativeEditorBridge, private val renderFrame: () -> Unit) {
    // Snapshot state: the timeline composable is skipped under strong skipping unless the values it
    // reads are observable, so "+ Frame"/playback would otherwise leave the counter at "Frame 1 / 1".
    var currentFrame by androidx.compose.runtime.mutableIntStateOf(1); private set
    private val fpsState = androidx.compose.runtime.mutableIntStateOf(12)
    val fps: Int get() = fpsState.intValue
    var playing by androidx.compose.runtime.mutableStateOf(false); private set
    /** Play / pause / wrap: (playing, frame); the sound strips follow it. */
    var onPlayback: ((Boolean, Int) -> Unit)? = null
    /** Asked before every playback tick: false while a stroke / tool session is open (the native frame must not change under it). */
    var canAdvance: () -> Boolean = { true }
    /** The playhead moved to another frame (or another layer's frame): selection indices of the old frame are stale. */
    var onFrameChanged: (() -> Unit)? = null
    var loop by androidx.compose.runtime.mutableStateOf(true); private set
    var frameCount by androidx.compose.runtime.mutableIntStateOf(1); private set
    var timelineEnd by androidx.compose.runtime.mutableIntStateOf(1); private set
    /** Native keyframe numbers, re-read after every frame operation. */
    var keyframes by androidx.compose.runtime.mutableStateOf(IntArray(0)); private set
    /** bGPDframe.key_type and GP_FRAME_SELECT of the active layer's keyframes, by frame number. */
    var keyTypes by androidx.compose.runtime.mutableStateOf(emptyMap<Int, Int>()); private set
    var selectedFrames by androidx.compose.runtime.mutableStateOf(emptySet<Int>()); private set
    /** Key frames of a rig bone (its LocRotScale F-Curves) for the dope sheet row; empty without a rig. */
    fun boneKeys(bone: Int): FloatArray = native.armatureQuery(RigController.Q_KEYS, bone)
    fun refreshKeyInfo() {
        val q = native.docQuery(0, -1f) ?: FloatArray(0)
        val types = LinkedHashMap<Int, Int>(); val sel = HashSet<Int>()
        var i = 0
        while (i + 2 < q.size) { val f = q[i].toInt(); types[f] = q[i + 1].toInt(); if (q[i + 2] != 0f) sel += f; i += 3 }
        keyTypes = types; selectedFrames = sel
    }
    /** Scene end frame (a template's frame_end); the timeline shows at least this many frames. 0 = none. */
    private val sceneEndState = androidx.compose.runtime.mutableIntStateOf(0)
    val sceneEnd: Int get() = sceneEndState.intValue
    fun setSceneEnd(value:Int) { sceneEndState.intValue = value.coerceIn(0, 100000); timelineEnd = endFrame() }
    private fun endFrame() = maxOf(native.frameEnd(), sceneEnd).coerceAtLeast(1)
    private val handler = android.os.Handler(android.os.Looper.getMainLooper())
    private val tick = object : Runnable {
        override fun run() {
            if (!playing || native.handle == 0L) return
            if (!canAdvance()) { // a gesture is open: hold the frame, try again next period
                handler.postDelayed(this, (1000L / fps.coerceIn(1, 120)).coerceAtLeast(1L)); return
            }
            val end = endFrame()
            timelineEnd = end
            // real-time playback (Blender's Frame Dropping sync): when a frame took longer than 1/fps
            // to draw (a video layer), the frames it owes are skipped instead of playing slow
            val now = android.os.SystemClock.uptimeMillis()
            val period = 1000f / fps.coerceIn(1, 120)
            owed = if (lastTick == 0L || now - lastTick > 1000) 1f else owed + (now - lastTick) / period
            lastTick = now
            val steps = owed.toInt().coerceIn(1, 4); owed = (owed - steps).coerceAtLeast(0f)
            // screen_animation_step: wraps within the preview range when it is on (PRVRANGEON).
            var step: Int? = currentFrame
            for (k in 0 until steps) step = step?.let { TimelineRules.nextPlaybackFrame(it, timeline.preview, end, loop) }
            val next = step
            if (next == null) {
                playing = false
                onPlayback?.invoke(false, currentFrame)
                return
            }
            if (native.selectFrameOrHold(next)) {
                val wrapped = next < currentFrame
                val moved = next != currentFrame
                currentFrame = next // before the callback: it must see the frame it is leaving for
                if (moved) onFrameChanged?.invoke()
                if (wrapped) onPlayback?.invoke(true, next)
                frameCount = native.frameCount().coerceAtLeast(1)
                renderFrame()
            }
            if (playing) handler.postDelayed(this, (period - (android.os.SystemClock.uptimeMillis() - now)).toLong().coerceAtLeast(1L))
            else lastTick = 0L
        }
    }
    private var lastTick = 0L
    private var owed = 0f

    fun initialize() {
        if (native.handle != 0L) {
            native.selectFrameOrHold(1)
            currentFrame = 1
            frameCount = native.frameCount().coerceAtLeast(1)
            timelineEnd = endFrame(); keyframes = native.frameNumbers(); refreshKeyInfo()
        }
    }
    /** Re-reads frames/keys after an edit but stays on the current frame (initialize() jumps to frame 1). */
    fun refresh() { if (!setFrame(currentFrame)) initialize() }
    fun setFrame(value: Int): Boolean {
        val target = value.coerceAtLeast(1)
        if (native.handle == 0L) return false
        if (!native.selectFrameOrHold(target)) return false
        val moved = target != currentFrame
        currentFrame = target // before the callback: it must see the frame it is leaving for
        if (moved) onFrameChanged?.invoke()
        frameCount = native.frameCount().coerceAtLeast(1)
        timelineEnd = endFrame(); keyframes = native.frameNumbers(); refreshKeyInfo()
        if (moved && playing) onPlayback?.invoke(true, target) // a scrub while playing: the sound jumps with the playhead
        return true
    }
    fun ensureFrame(frameNumber: Int): Boolean {
        val target = frameNumber.coerceAtLeast(1)
        if (native.handle == 0L) return false
        if (native.selectFrame(target)) {
            val moved = target != currentFrame
            currentFrame = target
            if (moved) onFrameChanged?.invoke()
            frameCount = native.frameCount().coerceAtLeast(1)
            timelineEnd = endFrame(); keyframes = native.frameNumbers(); refreshKeyInfo()
            return true
        }
        if (!native.createFrame(target)) return false
        val moved = target != currentFrame
        currentFrame = target
        if (moved) onFrameChanged?.invoke()
        frameCount = native.frameCount().coerceAtLeast(1)
        timelineEnd = endFrame(); keyframes = native.frameNumbers(); refreshKeyInfo()
        return true
    }
    fun duplicateFrame(sourceFrame:Int,targetFrame:Int):Boolean {
        if (native.handle == 0L || targetFrame < 1) return false
        if (!native.duplicateFrame(sourceFrame,targetFrame)) return false
        val moved = targetFrame != currentFrame
        currentFrame=targetFrame; frameCount=native.frameCount().coerceAtLeast(1); timelineEnd = endFrame(); keyframes = native.frameNumbers(); refreshKeyInfo()
        if (moved) onFrameChanged?.invoke()
        return true
    }
    fun frameNumbers(): IntArray = native.frameNumbers().also { keyframes = it; refreshKeyInfo() }
    /** Re-reads frame count/end and re-selects the current frame (or its hold) after native frame edits. */
    fun refreshFromNative(): Boolean = setFrame(currentFrame)

    /** Interpolation easing (Blender's gpencil_interpolate easing): type Linear..Bounce, mode In/Out/In-Out. */
    var easingType = ProjectGreaseSelect.EASE_LINEAR
        private set
    var easingMode = ProjectGreaseSelect.EASE_IN
        private set
    fun setEasing(type:Int, mode:Int) {
        if (type in ProjectGreaseSelect.EASE_LINEAR..ProjectGreaseSelect.EASE_ELASTIC) easingType = type
        if (mode in ProjectGreaseSelect.EASE_IN..ProjectGreaseSelect.EASE_IN_OUT) easingMode = mode
    }
    /** Elastic easing amplitude / period (GPENCIL_OT_interpolate defaults 0.15 / 0.15). */
    var elasticAmplitude = 0.15f; private set
    var elasticPeriod = 0.15f; private set
    fun setElastic(amplitude:Float, period:Float) {
        elasticAmplitude = amplitude.coerceIn(0f, 10f); elasticPeriod = period.coerceIn(0f, 10f)
        ProjectGreaseSelect.easingParams(elasticAmplitude, elasticPeriod).let { native.applyEditCommand(it.id, it.args) }
    }
    /**
     * GPENCIL_OT_interpolate_sequence: every frame strictly between the keyframe before [frame] and the
     * one after gets an in-between (step 1), each eased with the current easing; existing frames in the
     * gap are replaced as Blender does. Returns the number of frames created (one undo step).
     */
    /** GPENCIL_OT_interpolate_sequence options: flip (0 none, 1 always, 2 auto), step, smoothing,
     *  only selected (Edit mode), exclude breakdowns. */
    var interpolateFlip = ProjectGreaseSelect.INTERP_FLIP_AUTO
    var interpolateStep = 1
    var interpolateSmoothFactor = 0f
    var interpolateSmoothSteps = 1
    var interpolateOnlySelected = false
    var interpolateExcludeBreakdowns = false
    /** Blender interpolates between the keys before and after the current frame; on a key the gap
     *  after it is filled (the frame just after the key is used as the current frame). */
    private fun interpolationFrame(frame:Int):Int = if (frame in native.frameNumbers()) frame + 1 else frame
    private fun runInterpolation(frame:Int, single:Boolean):Int {
        if (native.handle == 0L) return 0
        ProjectGreaseSelect.easingParams(elasticAmplitude, elasticPeriod).let { native.applyEditCommand(it.id, it.args) }
        val before = native.frameNumbers().toSet()
        // GPENCIL_OT_interpolate_sequence / GPENCIL_OT_interpolate at `frame` (the undo step is the caller's)
        val r = GPNative.nativeOperatorCall(native.handle, if (single) "GPENCIL_OT_interpolate" else "GPENCIL_OT_interpolate_sequence", frame, 0,
            floatArrayOf(interpolateStep.coerceAtLeast(1).toFloat(), 0f, if (interpolateOnlySelected) 1f else 0f, if (interpolateExcludeBreakdowns) 1f else 0f,
                interpolateFlip.coerceIn(0, 2).toFloat(), interpolateSmoothSteps.coerceIn(1, 3).toFloat(), interpolateSmoothFactor.coerceIn(0f, 2f), easingType.toFloat(), easingMode.toFloat()))
        com.smitnk.projectgrease.CrashLog.event("OP interpolate${if (single) "" else "_sequence"} at $frame -> ${if ((r and 4) != 0) "FINISHED" else "CANCELLED"}")
        if ((r and 4) == 0) return 0
        val made = native.frameNumbers().count { it !in before }.coerceAtLeast(if (single) 1 else 0)
        frameCount = native.frameCount().coerceAtLeast(1)
        timelineEnd = endFrame(); keyframes = native.frameNumbers(); refreshKeyInfo()
        return made
    }
    fun interpolateSequence(frame:Int = currentFrame):Int {
        val made = runInterpolation(interpolationFrame(frame), single = false)
        val moved = frame.coerceAtLeast(1) != currentFrame
        currentFrame = frame.coerceAtLeast(1)
        native.selectFrameOrHold(currentFrame)
        if (moved) onFrameChanged?.invoke()
        return made
    }
    fun interpolateAt(frame:Int):Boolean {
        if (frame in native.frameNumbers()) return false
        if (runInterpolation(frame, single = true) <= 0) return false
        val moved = frame != currentFrame
        currentFrame = frame
        native.selectFrameOrHold(currentFrame)
        if (moved) onFrameChanged?.invoke()
        return true
    }
    fun deleteFrame(frameNumber:Int):Boolean {
        if (native.handle == 0L) return false
        if (native.frameCount() <= 1) return false
        if (!native.deleteFrame(frameNumber)) return false
        val remaining = native.frameNumbers().sorted()
        val target = remaining.lastOrNull { it <= frameNumber }
            ?: remaining.firstOrNull()
            ?: 1
        native.selectFrameOrHold(target)
        currentFrame = target
        frameCount = native.frameCount().coerceAtLeast(1)
        timelineEnd = endFrame(); keyframes = native.frameNumbers(); refreshKeyInfo()
        onFrameChanged?.invoke() // always: the deleted frame's strokes are gone even when the playhead stays
        return true
    }

    fun setFps(value:Int){
        fpsState.intValue=value.coerceIn(1,120)
        runCatching { GPNative.nativeSetSceneFps(fpsState.intValue) }
        if(playing){handler.removeCallbacks(tick);handler.postDelayed(tick,(1000L/fps).coerceAtLeast(1L))
            onPlayback?.invoke(true, currentFrame)} // the sound's time of this frame changed with the rate
    }
    fun togglePlayback(){
        playing=!playing
        lastTick=0L; owed=0f // the time spent paused is not owed as skipped frames
        handler.removeCallbacks(tick)
        if(playing) handler.post(tick)
        onPlayback?.invoke(playing, currentFrame)
    }
    fun toggleLoop(){loop=!loop}

    /** Scene markers and preview range; part of every undo step and saved in the project file. */
    var timeline by androidx.compose.runtime.mutableStateOf(TimelineState()); private set
    fun restoreTimeline(state: TimelineState) { timeline = state }
    /** Scrubbing snaps to the nearest keyframe instead of the nearest frame when on (UI option). */
    var scrubSnapToKeys by androidx.compose.runtime.mutableStateOf(false)
    /** ANIM_OT_change_frame: [position] is a fractional frame; it is rounded (or key-snapped) first. */
    fun scrubTo(position: Float): Boolean {
        val frame = TimelineRules.scrubFrame(position, 1, maxOf(timelineEnd, endFrame()), keyframes, scrubSnapToKeys)
        return frame == currentFrame || setFrame(frame)
    }
    /** Applies a marker / preview-range rule result; false (nothing changed) when the rule refused. */
    fun applyTimeline(state: TimelineState?): Boolean {
        if (state == null || state == timeline) return false
        timeline = state
        return true
    }
    fun stop(){val was=playing;playing=false;lastTick=0L;handler.removeCallbacks(tick);if(was)onPlayback?.invoke(false,currentFrame)}
}

class MaterialController {
    // Closed primitives are outline-only until Fill is explicitly enabled.
    var fillEnabled=false; private set
    var activeMaterial=0; private set
    var thickness=8f; private set
    var opacity=1f; private set
    var colorArgb:Int=0xFF202124.toInt(); private set
    fun select(index:Int){activeMaterial=index.coerceAtLeast(0)}
    fun setColor(value:Int){colorArgb=value}
    fun setFillEnabled(value:Boolean){fillEnabled=value}
    fun setThickness(value:Float){thickness=value.coerceIn(0.5f,500f)}
    fun setOpacity(value:Float){opacity=value.coerceIn(0f,1f)}
}

enum class GreaseMode { DRAW, EDIT, SCULPT, VERTEX_PAINT, WEIGHT_PAINT }

/**
 * Legacy GP default brushes (BKE_gpencil_brush_preset_set, brush.cc of the pinned tree): size,
 * draw_strength, pressure / strength-pressure switches, input samples, active smoothing, angle,
 * hardness and the curve_sensitivity / curve_strength CurveMapping presets (brush_gpencil_curvemap_reset).
 */
enum class BrushPreset(
    val label: String, val size: Float, val strength: Float, val usePressure: Boolean, val useStrengthPressure: Boolean,
    val inputSamples: Int = 10, val activeSmooth: Float = 0.35f, val angle: Float = 0f, val angleFactor: Float = 0f,
    val hardness: Float = 1f, val randomPressure: Float = 0f,
    val pressureCurve: List<Pair<Float, Float>> = listOf(0f to 0f, 1f to 1f), val strengthCurve: List<Pair<Float, Float>> = listOf(0f to 0f, 1f to 1f),
    val kind: Kind = Kind.DRAW, val eraser: EraserMode? = null,
    /** Post-Processing: GP_BRUSH_GROUP_SETTINGS, draw_smoothfac, draw_smoothlvl, draw_subdivide, simplify_f. */
    val postProcess: Boolean = true, val postSmoothFactor: Float = 0f, val postSmoothSteps: Int = 1,
    val postSubdivide: Int = 0, val postSimplify: Float = 0.002f
) {
    PENCIL("Pencil", 20f, 0.6f, true, true),
    PENCIL_SOFT("Pencil Soft", 80f, 0.4f, true, true, hardness = 0.8f, postSimplify = 0f),
    INK_PEN("Ink Pen", 60f, 1.0f, true, false, postSmoothFactor = 0.1f, pressureCurve = listOf(0f to 0f, 0.63448f to 0.375f, 1f to 1f)),
    INK_PEN_ROUGH("Ink Pen Rough", 60f, 1.0f, true, false, randomPressure = 0.6f,
        postProcess = false, postSmoothSteps = 2, postSimplify = 0f,
        pressureCurve = listOf(0f to 0f, 0.55f to 0.45f, 0.85f to 1f)),
    MARKER_BOLD("Marker Bold", 150f, 0.3f, false, false, postSmoothFactor = 0.1f,
        pressureCurve = listOf(0f to 0f, 0.38f to 0.22f, 0.65f to 0.68f, 1f to 1f)),
    MARKER_CHISEL("Marker Chisel", 150f, 1.0f, true, false, activeSmooth = 0.3f,
        angle = (35.0 * Math.PI / 180.0).toFloat(), angleFactor = 0.5f,
        pressureCurve = listOf(0f to 0f, 0.25f to 0.40f, 1f to 1f),
        strengthCurve = listOf(0f to 0f, 0.31f to 0.22f, 0.61f to 0.88f, 1f to 1f)),
    PEN("Pen", 25f, 1.0f, false, false, postSubdivide = 1),
    AIRBRUSH("Airbrush", 300f, 0.4f, true, true, hardness = 0.9f, postProcess = false, postSimplify = 0f),
    FILL_AREA("Fill Area", 5f, 1.0f, false, false, kind = Kind.FILL),
    ERASER_SOFT("Eraser Soft", 30f, 0.5f, true, true, kind = Kind.ERASE, eraser = EraserMode.SOFT),
    ERASER_HARD("Eraser Hard", 30f, 1.0f, false, false, kind = Kind.ERASE, eraser = EraserMode.SOFT),
    ERASER_POINT("Eraser Point", 30f, 1.0f, false, false, kind = Kind.ERASE, eraser = EraserMode.HARD),
    ERASER_STROKE("Eraser Stroke", 30f, 1.0f, false, false, kind = Kind.ERASE, eraser = EraserMode.STROKE);

    enum class Kind { DRAW, FILL, ERASE }
    companion object { val LINEAR_CURVE = listOf(0f to 0f, 1f to 1f) }
}

class BrushController(private val materials: MaterialController) {
    var preset = BrushPreset.PENCIL
        private set
    /** Brush Size is the stroke thickness (one value, as Blender's brush size): every thickness slider,
     *  preset and the Size slider read and write materials.thickness, so the label always matches. */
    val size: Float get() = materials.thickness
    var strength = 1f
        private set
    /** Former power-curve exponent; kept for old callers, the curves below are what Draw uses. */
    var pressureCurve = 1f
        private set
    var usePressure = true; private set
    var useStrengthPressure = false; private set
    var inputSamples = 10; private set
    var activeSmooth = 0.35f; private set // ACTIVE_SMOOTH of the default Pencil preset (BKE_gpencil_brush_preset_set)
    var angle = 0f; private set
    var angleFactor = 0f; private set
    var hardness = 1f; private set
    /** Randomize panel (per point): draw_random_press, draw_random_strength. */
    var randomPressure = 0f; private set
    var randomStrength = 0f; private set
    /** Stroke caps (caps_type: 0 round, 1 flat) and Aspect ratio x / y of new strokes (dots / boxes). */
    var caps = 0; private set
    var aspectX = 1f; private set
    var aspectY = 1f; private set
    fun setHardness(v: Float) { if (v.isFinite()) hardness = v.coerceIn(0.01f, 1f) }
    fun setRandomPressure(v: Float) { if (v.isFinite()) randomPressure = v.coerceIn(0f, 1f) }
    fun setRandomStrength(v: Float) { if (v.isFinite()) randomStrength = v.coerceIn(0f, 1f) }
    fun setCaps(flat: Boolean) { caps = if (flat) 1 else 0 }
    fun setAspect(x: Float, y: Float) { if (x.isFinite() && y.isFinite()) { aspectX = x.coerceIn(0.01f, 1f); aspectY = y.coerceIn(0.01f, 1f) } }
    /** curve_sensitivity and curve_strength (CurveMapping points, evaluated natively). */
    var pressureCurvePoints: List<Pair<Float, Float>> = BrushPreset.LINEAR_CURVE; private set
    var strengthCurvePoints: List<Pair<Float, Float>> = BrushPreset.LINEAR_CURVE; private set

    fun select(value: BrushPreset) {
        preset = value
        strength = value.strength
        usePressure = value.usePressure
        useStrengthPressure = value.useStrengthPressure
        inputSamples = value.inputSamples
        activeSmooth = value.activeSmooth
        angle = value.angle
        angleFactor = value.angleFactor
        hardness = value.hardness
        randomPressure = value.randomPressure
        randomStrength = 0f
        caps = 0; aspectX = 1f; aspectY = 1f
        pressureCurvePoints = value.pressureCurve
        strengthCurvePoints = value.strengthCurve
        pressureCurve = 1f
        materials.setThickness(value.size)
    }

    fun setSize(value: Float) {
        materials.setThickness(value.coerceIn(0.5f, 500f))
    }

    fun setStrength(value: Float) {
        strength = value.coerceIn(0f, 1f)
    }

    fun setPressureCurve(value: Float) {
        pressureCurve = value.coerceIn(0.25f, 3f)
    }
    fun setUsePressure(value: Boolean) { usePressure = value }
    fun setUseStrengthPressure(value: Boolean) { useStrengthPressure = value }
    /** Points sorted by x, 2..8 of them, inside 0..1 (CurveMapping clip rect). */
    fun setPressureCurvePoints(points: List<Pair<Float, Float>>) { pressureCurvePoints = CurvePoints.clean(points) }
    fun setStrengthCurvePoints(points: List<Pair<Float, Float>>) { strengthCurvePoints = CurvePoints.clean(points) }

    fun pressure(input: Float): Float =
        input.coerceIn(0f, 1f).let { it.toDouble().pow(pressureCurve.toDouble()).toFloat() }
}

/** CurveMapping point lists as edited in the UI (2..8 points, sorted, clamped to 0..1). */
object CurvePoints {
    const val MAX = 8
    fun clean(points: List<Pair<Float, Float>>): List<Pair<Float, Float>> {
        val p = points.filter { it.first.isFinite() && it.second.isFinite() }
            .map { it.first.coerceIn(0f, 1f) to it.second.coerceIn(0f, 1f) }.sortedBy { it.first }.take(MAX)
        return if (p.size >= 2) p else BrushPreset.LINEAR_CURVE
    }
    /** Index of the point nearest (x, y) within [radius], or -1. */
    fun hit(points: List<Pair<Float, Float>>, x: Float, y: Float, radius: Float): Int {
        var best = -1; var bd = radius
        points.forEachIndexed { i, (px, py) -> val d = kotlin.math.hypot(px - x, py - y); if (d <= bd) { bd = d; best = i } }
        return best
    }
    /** Adds a point at x on the line between its neighbours (Blender adds where you click). */
    fun insert(points: List<Pair<Float, Float>>, x: Float, y: Float): List<Pair<Float, Float>> =
        if (points.size >= MAX) points else clean(points + (x to y))
    fun remove(points: List<Pair<Float, Float>>, index: Int): List<Pair<Float, Float>> =
        if (points.size <= 2 || index !in points.indices) points else points.filterIndexed { i, _ -> i != index }
}


class ViewController {
    var zoom=1f; private set
    var panX=0f; private set
    var panY=0f; private set
    var showGrid=false; private set
    var showGuides=false; private set
    var snapEnabled=false; private set
    var gridSize=32f; private set
    var guideX=0.5f; private set
    var guideY=0.5f; private set
    fun zoomBy(delta:Float){zoom=(zoom+delta).coerceIn(0.1f,8f)}
    fun setZoom(value:Float){zoom=value.coerceIn(0.1f,8f)}
    fun panBy(dx:Float,dy:Float){panX+=dx;panY+=dy}
    /** Two-finger rotate (radians, clockwise on screen), about the viewport centre. */
    var rotation=0f; private set
    fun setRotation(radians:Float){ if(radians.isFinite()) rotation=radians }
    fun setPan(x:Float,y:Float){ if(x.isFinite()&&y.isFinite()){panX=x;panY=y} }
    fun reset(){zoom=1f;panX=0f;panY=0f;rotation=0f}
    /**
     * Fit canvas: the presenter (update_canvas_map) shows the canvas at 92% of the fitting scale
     * times the zoom, centered plus the pan, so zoom 1 without pan is the whole canvas in view with
     * a 4% margin on each side of the limiting axis.
     */
    fun fitCanvas(){zoom=FIT_ZOOM;panX=0f;panY=0f;rotation=0f} // "Fit canvas" also straightens a turned view
    companion object {
        const val FIT_ZOOM = 1f
        const val FIT_MARGIN = 0.04f
        /** Canvas rectangle (left, top, width, height) in viewport pixels for a zoom / pan, as the presenter lays it out. */
        fun canvasRect(viewW:Float, viewH:Float, canvasW:Float, canvasH:Float, zoom:Float, panX:Float, panY:Float):FloatArray {
            val scale = minOf(viewW/canvasW.coerceAtLeast(1f), viewH/canvasH.coerceAtLeast(1f)) * (1f - 2f*FIT_MARGIN) * zoom
            val w = canvasW*scale; val h = canvasH*scale
            return floatArrayOf((viewW-w)*0.5f+panX, (viewH-h)*0.5f+panY, w, h)
        }
    }
    /** Drawing guide (GP_GUIDE_*: 0 circular, 1 radial, 2 parallel, 3 grid, 4 isometric; -1 off), canvas units. */
    var guideType=-1; private set
    var guideCenterX=640f; private set
    var guideCenterY=360f; private set
    var guideAngle=0f; private set
    var guideSpacing=40f; private set
    fun setDrawingGuide(type:Int, centerX:Float=guideCenterX, centerY:Float=guideCenterY, angle:Float=guideAngle, spacing:Float=guideSpacing){
        guideType=if(type in 0..4) type else -1
        if(centerX.isFinite()) guideCenterX=centerX
        if(centerY.isFinite()) guideCenterY=centerY
        if(angle.isFinite()) guideAngle=angle
        if(spacing.isFinite()) guideSpacing=spacing.coerceIn(4f,1000f)
    }
    fun toggleGrid(){showGrid=!showGrid}
    fun toggleGuides(){showGuides=!showGuides}
    fun toggleSnapping(){snapEnabled=!snapEnabled}
    fun setGridSize(value:Float){gridSize=value.coerceIn(8f,256f)}
    fun setGuide(x:Float,y:Float){guideX=x.coerceIn(0f,1f);guideY=y.coerceIn(0f,1f)}
    fun snap(value:Float):Float {
        if(!snapEnabled) return value
        val size=gridSize.coerceAtLeast(1f)
        return kotlin.math.round(value/size)*size
    }
    fun snapPoint(x:Float,y:Float):Pair<Float,Float> = snap(x) to snap(y)
}

class SelectionController(private val native: NativeEditorBridge) {
    var hasSelection=false; private set
    var selectedStroke=-1; private set
    fun clear(){hasSelection=false; selectedStroke=-1}
    /** Remember the stroke under the last pick without touching the native selection. */
    fun note(index:Int){hasSelection=true; selectedStroke=index}
    fun selectStroke(index:Int):Boolean {
        val ok=native.selectStroke(index)
        if(ok){selectedStroke=index;hasSelection=true}
        return ok
    }
}

enum class EraserMode { HARD, SOFT, STROKE }
enum class SculptBrush {
    SMOOTH, THICKNESS, STRENGTH, GRAB, PUSH, PINCH, TWIST, RANDOMIZE, CLONE
}

/** Sculpt brush selection; the brushes themselves run natively (project_grease_tool_sculpt.c). */
class SculptController {
    var brush = SculptBrush.SMOOTH
        private set
    var invert = false
        private set

    fun isAvailable() =
        FeatureRegistry.capability(FeatureId.SCULPT).state != FeatureState.NOT_IMPLEMENTED

    fun select(value: SculptBrush) { brush = value }

    fun setInvert(value: Boolean) { invert = value }
    /** Multiframe falloff (Blender's Use Falloff): selected frames far from the current one change less. */
    var frameFalloff = false
    /** The brush's Affect toggles (sculpt_mode_flag): Position, Strength, Thickness, UV (Blender's
     *  presets: position only). 0 means the preset's. */
    var affect = ToolSession.AFFECT_POSITION
        private set
    fun toggleAffect(bit: Int) { val v = affect xor bit; if (v != 0) affect = v }
    /** ToolSettings gp_sculpt.flag auto-masking bits, gpencil_selectmode_sculpt, brush curve preset. */
    var automask = 0
        private set
    var selectMask = 0
        private set
    var curvePreset = 0
        private set
    fun toggleAutomask(bit: Int) { automask = automask xor bit }
    fun setSelectMask(mask: Int) { selectMask = mask and 7 }
    fun setCurvePreset(preset: Int) { if (ToolSession.CURVE_PRESETS.any { it.first == preset }) curvePreset = preset }
}

class OnionSkinController {
    var enabled=false; private set
    var beforeFrames=2; private set
    var afterFrames=2; private set
    var opacity=0.35f; private set
    var fade=true; private set
    var selectedLayerOnly=true; private set
    /** bGPdata.onion_keytype (-1 = all, else BEZT_KEYTYPE_*) and GP_ONION_LOOP. */
    var keyTypeFilter=-1; private set
    var loop=false; private set
    fun setFilter(keyType:Int, loop:Boolean){ keyTypeFilter=keyType.coerceIn(-1,4); this.loop=loop }
    fun toggle(){enabled=!enabled}
    fun setBefore(value:Int){beforeFrames=value.coerceIn(0,12)}
    fun setAfter(value:Int){afterFrames=value.coerceIn(0,12)}
    fun setOpacity(value:Float){opacity=value.coerceIn(0f,1f)}
    fun setFade(value:Boolean){fade=value}
    // bGPdata.onion_mode and the ghost colours (Blender defaults: Relative, custom colours on,
    // gcolor_prev green, gcolor_next blue; BKE_gpencil_data_addnew).
    var mode=ProjectGreaseSelect.ONION_MODE_RELATIVE; private set
    var usePrevColor=true; private set
    var useNextColor=true; private set
    var prevColor=0xFF256B23.toInt(); private set
    var nextColor=0xFF201587.toInt(); private set
    fun setStyle(mode:Int, usePrev:Boolean, useNext:Boolean, prev:Int, next:Int){
        if(mode in ProjectGreaseSelect.ONION_MODE_ABSOLUTE..ProjectGreaseSelect.ONION_MODE_SELECTED) this.mode=mode
        usePrevColor=usePrev; useNextColor=useNext; prevColor=prev; nextColor=next
    }
}

/** Stroke or fill texture of a material slot (MaterialGPencilStyle texture settings + the picked image). */
data class MaterialTexture(
    val uri: String? = null, val enabled: Boolean = false, val mix: Float = 0f,
    val scaleX: Float = 1f, val scaleY: Float = 1f, val offsetX: Float = 0f, val offsetY: Float = 0f,
    val angle: Float = 0f, val pixelSize: Float = 100f
)

/** Tools that select or act on the selection: the edit overlay is shown while one is active. */
val SELECTION_TOOLS = setOf(GreaseTool.SELECT, GreaseTool.LASSO, GreaseTool.MOVE, GreaseTool.ROTATE,
    GreaseTool.SCALE, GreaseTool.MIRROR, GreaseTool.BOX_SELECT, GreaseTool.CIRCLE_SELECT)

/** [mode]: the mode the tool is (Sculpt is Sculpt mode); null = a tool of the current mode. */
enum class GreaseTool(val mode: GreaseMode? = null) {
    DRAW, ERASE, SELECT, LASSO, FILL, EYEDROPPER, LINE, RECTANGLE, CIRCLE, ARC, POLYLINE, CURVE, ANNOTATE, MOVE, ROTATE, SCALE, MIRROR, PAN,
    SCULPT(GreaseMode.SCULPT), BOX_SELECT, CIRCLE_SELECT;
    /** Whether the tool can be active in [m]: a mode tool only in its mode, no other tool in Sculpt, no Draw brush in Edit. */
    fun allowedIn(m: GreaseMode): Boolean = if (mode != null) m == mode else m != GreaseMode.SCULPT && !(this == DRAW && m == GreaseMode.EDIT)
}

class ToolController {
    var activeTool=GreaseTool.DRAW; private set
    fun select(tool:GreaseTool):Boolean {
        if(!isAvailable(tool))return false
        activeTool=tool; return true
    }
    fun isAvailable(tool:GreaseTool):Boolean {
        val feature=when(tool){
            GreaseTool.DRAW->FeatureId.FREEHAND; GreaseTool.ERASE->FeatureId.ERASER
            GreaseTool.SELECT->FeatureId.SELECT; GreaseTool.LASSO->FeatureId.LASSO
            GreaseTool.FILL->FeatureId.FILL; GreaseTool.EYEDROPPER->FeatureId.STROKE_COLOR
            GreaseTool.LINE->FeatureId.LINE; GreaseTool.RECTANGLE->FeatureId.RECTANGLE
            GreaseTool.CIRCLE->FeatureId.CIRCLE; GreaseTool.ARC->FeatureId.ARC
            GreaseTool.POLYLINE->FeatureId.POLYLINE; GreaseTool.CURVE->FeatureId.CURVE; GreaseTool.ANNOTATE->FeatureId.ANNOTATIONS; GreaseTool.MOVE->FeatureId.MOVE; GreaseTool.ROTATE->FeatureId.ROTATE; GreaseTool.SCALE->FeatureId.SCALE; GreaseTool.MIRROR->FeatureId.MIRROR; GreaseTool.PAN->FeatureId.PAN
            GreaseTool.SCULPT->FeatureId.SCULPT
            GreaseTool.BOX_SELECT->FeatureId.SELECT_BOX; GreaseTool.CIRCLE_SELECT->FeatureId.SELECT_CIRCLE
        }
        return FeatureRegistry.capability(feature).state!=FeatureState.NOT_IMPLEMENTED
    }
}

private const val HOLDOUT_MATERIAL = "Eraser (holdout)"
private const val CUTTER_MATERIAL = "Lasso cut (holdout)"

class EditorController {
    private val native = NativeEditorBridge()
    /** The native GP document handle (tests, diagnostics). */
    val nativeHandle: Long get() = native.handle
    var selectedLayer = 0
        private set(v) { if (v != field) selection.clear(); field = v }
    val tools=ToolController()
    /** 3D reference scene for Line Art (Scene-lite): OBJ meshes + camera, previewed as a wireframe. */
    val reference=ReferenceScene()
    val document=DocumentController()
    val history=HistoryController(native).also { h ->
        // Kotlin-side state of an undo step: material textures plus the timeline (markers, preview range).
        // photos / videos and audio tracks are Kotlin-side document state: undo covers them too
        h.onRecorded = { document.markDirty() }
        h.captureExtras = { listOf(captureTextures(), animation.timeline, referencesJson(), AudioStrip.listToJson(audioStrips).toString()) }
        h.restoreExtras = { e -> (e as? List<*>)?.let {
            restoreTextures(it[0]); (it[1] as? TimelineState)?.let(animation::restoreTimeline)
            (it[2] as? String)?.let(::restoreReferencesJson)
            (it[3] as? String)?.let { a -> val list = AudioStrip.listFromJson(runCatching { org.json.JSONArray(a) }.getOrNull())
                if (AudioStrip.listToJson(audioStrips).toString() != a) { audioStrips.clear(); audioStrips.addAll(list)
                    audioPlayback?.sync(audioStrips, animation.playing, animation.currentFrame, animation.fps) } }
        } }
    }
    val animation=AnimationController(native) { render() }
    /** Grease Pencil rig (armature, pose, bone keys, Armature modifier, bind); edits then history.markEdit(). */
    val rig=RigController(native).also { it.onUndoName = { n -> history.nextName = n } }
    val materials=MaterialController()
    val brushes=BrushController(materials)
    /** The mode set by setMode; never Sculpt (the Sculpt tool is Sculpt mode). */
    private var baseMode=GreaseMode.DRAW
    /** Derived from the tool, so mode and tool can never disagree. */
    val mode: GreaseMode get() = tools.activeTool.mode ?: baseMode
    var multiframeEditing=false
        private set
    val view=ViewController()
    val selection=SelectionController(native)
    init {
        // a stroke index belongs to one frame of one layer: leaving it drops the selection
        animation.onFrameChanged = { selection.clear(); cancelFrameBoundSessions() }
        // the playback tick never moves the native frame while a stroke / session / batch is open
        animation.canAdvance = { !gestureActive() }
    }
    val sculpt=SculptController()
    val onion=OnionSkinController()
    private var rendererHandle=0L
    fun attachRenderer(handle:Long) {
        rendererHandle = handle
        rendererGeneration++
        gizmo = null // modifier handles of the previous document must not eat the new document's touches
        // one failed Blender draw used to disable the renderer for the rest of the process: a new surface starts clean
        if (!NativeSafe.engineHealthy()) com.smitnk.projectgrease.CrashLog.event("ENGINE unhealthy on attach: resetting")
        NativeSafe.resetEngine()
        engineRecoveries = 0
        contextEpoch = NativeSafe.contextEpoch(handle); failedRenders = 0
        rotoscopeShown.clear() // a new GL context has none of the uploaded reference images
        surfaceReady = handle != 0L
        val gpHandle = if (handle != 0L) GPNative.nativeGetGpHandle(handle) else 0L
        native.attach(gpHandle)
        setMaterialColor(materials.colorArgb)
        animation.initialize()
        selectedLayer = 0
        reapplyOnion() // a new native document starts with the defaults, not with what the UI shows
        reuploadTextures()
        // history.reset(), not native.historyReset(): the Kotlin extras per step must restart with the native stack
        history.reset()
        // Document setup requested before the surface existed (New Project / open from Home): the
        // native document only exists once the EGL renderer is attached, so it runs now.
        if (rendererReady) {
            val pending = pendingDocumentSetup
            pendingDocumentSetup = null
            val snapshot = detachedSnapshot
            detachedSnapshot = null
            // A destroyed surface takes its native renderer and document with it, and a new surface
            // starts from an empty "Layer 1" document: restore the document as it was at detach.
            setupTrace("attach pending=${pending != null} snapshot=${snapshot != null} layers=${native.layerCount()}")
            // a failing setup used to vanish silently and leave the canvas black: report it
            if (pending != null) runCatching { pending() }.onFailure { com.smitnk.projectgrease.CrashLog.event("CRASH setup failed: ${it.javaClass.simpleName}: ${it.message}"); render() }
            else if (snapshot != null) {
                loadDocumentJson(snapshot)
                // the snapshot comes back on frame 1: return to the frame that was shown (strokes on
                // another frame looked deleted after a photo import / export)
                if (detachedFrame > 1 && animation.setFrame(detachedFrame)) render()
            }
            native.activeLayer().takeIf { it >= 0 }?.let { selectedLayer = it }
            val queued = whenAttached.toList(); whenAttached.clear()
            queued.forEach { com.smitnk.projectgrease.CrashLog.event("ATTACH runs a queued action"); it() }
        }
    }
    /** Bumped whenever the native renderer changes: a late fill result for an older renderer is dropped. */
    private var rendererGeneration = 0
    private val whenAttached = ArrayList<() -> Unit>()
    /** Runs [block] once the drawing is attached. A file picker sends the app to the background,
     *  which destroys the surface and its native document; Android hands the picked file back
     *  before the new surface exists, so imports and exports wait for the restored document. */
    fun afterReattach(block: () -> Unit) {
        if (rendererHandle != 0L && rendererReady && surfaceReady) block()
        else { com.smitnk.projectgrease.CrashLog.event("QUEUED until the drawing is back (surface not attached yet)"); whenAttached += block }
    }
    /** Drops exports / imports queued for the project that is being replaced (a project switch, not a surface return). */
    fun discardQueuedActions() {
        if (whenAttached.isNotEmpty()) com.smitnk.projectgrease.CrashLog.event("QUEUE dropped ${whenAttached.size} action(s) of the previous project")
        whenAttached.clear()
    }
    /** The document saved when the surface went away (app in background, surface recreated). */
    private var detachedSnapshot: String? = null
    private var detachedFrame = 1
    private var pendingDocumentSetup: (() -> Unit)? = null
    /**
     * Runs a document setup (template, project load) on the native document. Before the editor's
     * surface is attached there is no native document, and the setup used to be dropped silently
     * (New Project kept "Layer 1"); it is now kept and run on attach. The latest request wins.
     */
    fun runWhenAttached(setup: () -> Unit) {
        setupTrace("runWhenAttached ready=$rendererReady")
        if (rendererReady) setup() else pendingDocumentSetup = setup
    }
    /** Document setup trace (attach / template / restore steps), logged and read by device tests. */
    val setupLog = ArrayList<String>()
    fun setupTrace(msg: String) {
        setupLog += msg
        com.smitnk.projectgrease.CrashLog.event("SETUP $msg")
        runCatching { android.util.Log.i("ProjectGrease", "setup: $msg") }
    }
    /** The window surface is present (false while a picker or another app covers the editor). */
    var surfaceReady = false
        private set
    fun rendererHandleOrZero(): Long = rendererHandle
    /** The surface came back to the same renderer and document: draw, then run what waited. */
    fun surfaceAttached() {
        surfaceReady = true
        com.smitnk.projectgrease.CrashLog.event("SURFACE back: same document, ${native.strokeCount()} strokes on frame ${animation.currentFrame}")
        render()
        val queued = whenAttached.toList(); whenAttached.clear()
        queued.forEach { com.smitnk.projectgrease.CrashLog.event("ATTACH runs a queued action"); it() }
    }
    /** Playback and editing do not mix: every canvas touch, frame / layer edit, undo and export stops it first. */
    fun stopPlayback() { if (animation.playing) animation.stop() }
    fun surfaceDetached() { animation.stop(); surfaceReady = false; cancelActiveGestures() }
    fun detachRenderer(){
        surfaceReady = false
        animation.stop()
        setupTrace("detach ready=$rendererReady")
        cancelActiveGestures()
        if (rendererReady) saveDocumentJson()?.let { detachedSnapshot = it; detachedFrame = animation.currentFrame }
        gizmo = null
        quiesceFill() // the fill worker must be done with the renderer before it is destroyed
        rendererGeneration++
        rendererHandle=0L;native.detach()
    }
    fun resetDocument():Boolean {
        if (rendererHandle == 0L) return false
        cancelActiveGestures()
        val ok=GPNative.nativeResetDocumentEgl(rendererHandle)
        setupTrace("resetDocument ok=$ok")
        if(ok){
            gizmo = null
            clearTextures()
            references.clear(); references.add(Rotoscope()); activeReference = 0; rotoscopeShown.clear(); audioStrips.clear()
            projectSettings = ProjectSettings()
            reapplyOnion()
            selectedLayer=0
            animation.setSceneEnd(0)
            animation.restoreTimeline(TimelineState())
            animation.initialize()
            history.reset()
            document.markDirty()
            render()
        }
        return ok
    }
    /**
     * Ends what the active tool has open before another tool or mode takes over: a polyline is confirmed
     * (Blender's confirm keys), a curve once its handles are shown, a shape being edited; a curve still being
     * dragged, an open transform and a running brush session are dropped.
     */
    private fun endToolGestures() {
        if (polyline.isActive) finishPolyline()
        if (curve.isActive) {
            if (curve.phase == CurveSession.Phase.EDIT) confirmCurve() else cancelCurve()
        }
        if (shapeEdit.isActive) confirmShape()
        if (transformOpen) endTransform(cancel = true)
        if (rendererHandle != 0L && sessionTool >= 0) cancelStroke()
    }
    fun selectTool(tool:GreaseTool):Boolean {
        com.smitnk.projectgrease.CrashLog.event("TOOL $tool (was ${tools.activeTool}, mode $mode)")
        if (!tools.isAvailable(tool)) return false // checked first: a refused tool must not have torn down the open ones
        if (tool != GreaseTool.LASSO) photoLasso = null // a waiting photo loop goes with the lasso
        if (bezierEditing) endBezierEdit() // the curve overlay would otherwise keep eating touches
        if (tool != tools.activeTool) endToolGestures()
        if (warpActive) endWarp(true)
        if (gizmo != null) editModifierHandles(null) // the handle overlay would keep eating every touch
        // Sculpt is one thing: the Sculpt tool is Sculpt mode (mode follows the tool), and any other tool leaves it.
        // The Draw brush is not an Edit-mode tool: picking it goes back to Draw mode.
        if (!tools.select(tool)) return false
        // the axis chips / Type value of the transform tools (Move G, Rotate R, Scale S)
        transformBarMode = when (tool) { GreaseTool.MOVE -> ProjectGreaseSelect.XFORM_TRANSLATE; GreaseTool.ROTATE -> ProjectGreaseSelect.XFORM_ROTATE
            GreaseTool.SCALE -> ProjectGreaseSelect.XFORM_SCALE; else -> -1 }
        if (!tool.allowedIn(mode)) setMode(GreaseMode.DRAW)
        // Re-render so the edit overlay follows the tool at once.
        render()
        return true
    }
    // ---- Native tool session (ToolSession.kt / project_grease_tool_session.h) ----
    /** The session tool the current gesture uses, or -1. */
    private var sessionTool = -1
    private var sessionGestureChanged = false
    private var sessionSeed = 1

    /** Which native session tool a touch on the canvas runs, or -1 (other tools keep their path). */
    fun sessionToolForTouch():Int = when {
        run { validateGizmo(); gizmoActive } -> -1 // modifier handles take the touch (beginStroke path)
        mode == GreaseMode.VERTEX_PAINT && paintsInMode() -> ToolSession.TOOL_VERTEX_PAINT
        mode == GreaseMode.WEIGHT_PAINT && paintsInMode() -> ToolSession.TOOL_WEIGHT_PAINT
        tools.activeTool == GreaseTool.SCULPT -> ToolSession.TOOL_SCULPT
        // Draw mode's Tint tool (GPAINT_TOOL_TINT) runs the vertex paint session
        tools.activeTool == GreaseTool.DRAW && mode == GreaseMode.DRAW && drawTint -> ToolSession.TOOL_VERTEX_PAINT
        tools.activeTool == GreaseTool.DRAW -> ToolSession.TOOL_DRAW
        else -> -1
    }
    /** Draw keeps the grid snapping of the former per-point path; the brushes use raw samples. */
    fun snapForTool(tool:Int, p:Pair<Float,Float>):Pair<Float,Float> =
        if (tool == ToolSession.TOOL_DRAW) view.snapPoint(p.first, p.second) else p
    // the selection tools select in the paint modes too: Vertex Paint's mask paints only what is selected
    private fun paintsInMode() = tools.activeTool != GreaseTool.PAN && tools.activeTool != GreaseTool.EYEDROPPER &&
        tools.activeTool !in SELECTION_TOOLS

    private fun sessionParams(tool:Int, pxPerUnit:Float):FloatArray? {
        val argb = materials.colorArgb
        val r = ((argb shr 16) and 0xFF) / 255f
        val g = ((argb shr 8) and 0xFF) / 255f
        val b = (argb and 0xFF) / 255f
        return when (tool) {
            ToolSession.TOOL_SCULPT -> ToolSession.brushParams(
                ToolSession.sculptTool(sculpt.brush), minOf(sculptBrush.size * uiScale, 500f) / pxPerUnit.coerceAtLeast(1e-3f),
                sculptBrush.strength, pxPerUnit, sculpt.invert, seed = sessionSeed++, automask = sculpt.automask,
                selectMask = sculpt.selectMask, curvePreset = sculpt.curvePreset, activeMaterial = materials.activeMaterial,
                affect = sculpt.affect, frameFalloff = sculpt.frameFalloff)
            ToolSession.TOOL_VERTEX_PAINT -> ToolSession.brushParams(
                ToolSession.vertexTool(if (mode == GreaseMode.DRAW) ProjectGreaseSelect.VPAINT_TINT else vertexPaintBrush), minOf(vertexBrush.size * uiScale, 500f) / pxPerUnit.coerceAtLeast(1e-3f), vertexBrush.strength,
                pxPerUnit, r = r, g = g, b = b, target = vertexPaintTarget, selectMask = vertexSelectMask,
                curvePreset = paintCurvePreset, uiScale = uiScale)
            ToolSession.TOOL_WEIGHT_PAINT -> ToolSession.brushParams(
                weightPaintBrush, minOf(weightBrush.size * uiScale, 500f) / pxPerUnit.coerceAtLeast(1e-3f), weightBrush.strength, pxPerUnit,
                invert = weightPaintSubtract, target = weightPaintGroup, weight = weightPaintValue,
                curvePreset = paintCurvePreset)
            ToolSession.TOOL_DRAW -> ToolSession.DrawSettings(
                material = materials.activeMaterial, thickness = materials.thickness,
                strength = brushes.strength, usePressure = brushes.usePressure,
                useStrengthPressure = brushes.useStrengthPressure,
                pressureCurve = brushes.pressureCurve, inputSamples = legacyInputSamples,
                // the radius is in Blender's UI pixels: on a phone screen that is uiScale device pixels each
                // (12 device px at 2.75x density moved the line by under 2 mm: the stabilizer looked off)
                lazy = legacyLazyEnabled, lazyRadius = legacyLazyRadius * uiScale.coerceAtLeast(1f), lazyFactor = legacyLazyFactor,
                disableStabilizer = legacyDisableStabilizer, manhattan = legacyManhattanThreshold,
                euclidean = legacyEuclideanThreshold, activeSmooth = maxOf(legacyActiveSmooth, brushes.activeSmooth),
                jitter = legacyJitter,
                angleFactor = if (legacyDrawAngleFactor != 0f) legacyDrawAngleFactor else brushes.angleFactor,
                angle = if (legacyDrawAngleFactor != 0f) legacyDrawAngle else brushes.angle,
                guideType = view.guideType, guideX = view.guideCenterX, guideY = view.guideCenterY,
                guideAngle = view.guideAngle, guideSpacing = view.guideSpacing,
                pressureCurvePoints = brushes.pressureCurvePoints, strengthCurvePoints = brushes.strengthCurvePoints,
                pxPerUnit = pxPerUnit,
                randomPressure = brushes.randomPressure, randomStrength = brushes.randomStrength,
                hardness = brushes.hardness, caps = brushes.caps, aspectX = brushes.aspectX, aspectY = brushes.aspectY
            ).toParams()
            else -> null
        }
    }

    /**
     * One input batch for the native tool session: [samples] holds [count] samples of
     * (x, y, pressure, time) in canvas units, every historical sample included. Native applies the
     * tool and renders once. The gesture's END records one undo step when it changed the document.
     */
    /** BKE_gpencil_layer_is_editable(): the active layer is neither locked nor hidden. */
    fun activeLayerEditable():Boolean = layerState()?.let { !it.locked && it.visible } ?: true

    fun toolSamples(tool:Int, samples:FloatArray, count:Int, phase:Int, pxPerUnit:Float = 1f):Int {
        if (rendererHandle == 0L || tool < 0) return 0
        if (phase == ToolSession.PHASE_BEGIN) {
            // gpencil_draw_init(): "Active layer is locked or hidden" cancels the stroke; the sculpt
            // and paint brushes skip non-editable layers (BKE_gpencil_layer_is_editable).
            if (!activeLayerEditable()) { sessionTool = -1; return 0 }
            if (tool == ToolSession.TOOL_WEIGHT_PAINT) syncWeightPaintGroup()
            // Blender paints only selected points while a selection mask is on: with nothing
            // selected that looks like Vertex Paint is broken, so say why
            if (tool == ToolSession.TOOL_VERTEX_PAINT && mode == GreaseMode.VERTEX_PAINT && vertexSelectMask != 0 && native.selectedPointCount() == 0)
                onMessage?.invoke("Selection mask is on: select points first (Lasso), or set the mask to Off")
            sessionTool = tool
            sessionGestureChanged = false
        } else if (tool != sessionTool) {
            return 0
        }
        if (phase == ToolSession.PHASE_BEGIN && tool == ToolSession.TOOL_DRAW) { jitterStrokeColor(); pushBrushPostProcess() }
        // sculpt / vertex / weight paint on a held frame key it first (gpencil_sculpt_paint auto-keying)
        if (phase == ToolSession.PHASE_BEGIN && tool != ToolSession.TOOL_DRAW) autokeyHeld()
        val params = if (phase == ToolSession.PHASE_BEGIN) sessionParams(tool, pxPerUnit) else null
        val t0 = System.nanoTime()
        val result = GPNative.nativeToolSamples(rendererHandle, tool, ToolSession.pack(samples, count, params), count, phase)
        if ((System.nanoTime() - t0) / 1_000_000 >= 120)
            noteIfSlow("tool $tool phase $phase ($count samples) [${GPNative.nativeLastFrameInfo(rendererHandle)}]", t0, t0)
        // a previous gesture whose UP never came was closed natively with edits: record that as its own step
        if (phase == ToolSession.PHASE_BEGIN && (result and ToolSession.RESULT_ENDED) != 0) { history.markEdit(HistoryController.toolName(sessionTool)); document.markDirty() }
        if (phase != ToolSession.PHASE_MOVE)
            com.smitnk.projectgrease.CrashLog.event("SESSION tool $tool phase $phase -> result $result, mode $mode" +
                (if (tool == ToolSession.TOOL_VERTEX_PAINT) ", target $vertexPaintTarget, mask $vertexSelectMask, selected ${native.selectedPointCount()}, colour ${Integer.toHexString(materials.colorArgb)}" else ""))
        if ((result and ToolSession.RESULT_CHANGED) != 0 && tool != ToolSession.TOOL_DRAW) {
            sessionGestureChanged = true
            document.markDirty()
        }
        if (phase == ToolSession.PHASE_END || phase == ToolSession.PHASE_CANCEL) {
            if ((result and ToolSession.RESULT_ENDED) != 0 || sessionGestureChanged) {
                if (phase == ToolSession.PHASE_END && tool == ToolSession.TOOL_DRAW && drawOnBack && (result and ToolSession.RESULT_ENDED) != 0) {
                    // the new stroke is the frame's last: select only it, send it to the back
                    val last = native.strokeCount() - 1
                    if (last > 0 && native.selectStroke(last)) {
                        runSelectCommand(ProjectGreaseSelect.arrange(ProjectGreaseSelect.ARRANGE_BOTTOM))
                        runSelectCommand(ProjectGreaseSelect.all(ProjectGreaseSelect.ACTION_DESELECT))
                    }
                }
                // END, and a CANCEL that left edits behind (native keeps the dabs already applied), is one undo step
                if (phase == ToolSession.PHASE_END || sessionGestureChanged || (result and ToolSession.RESULT_ENDED) != 0) { val t1 = System.nanoTime(); history.markEdit(HistoryController.toolName(tool)); document.markDirty(); noteIfSlow("undo step", t1, t1) }
            }
            sessionTool = -1
            sessionGestureChanged = false
        }
        return result
    }

    /** Blender's preset brushes also pick their tool: Fill Area the fill tool, the erasers Erase. */
    fun selectBrush(preset:BrushPreset) {
        // Blender's eraser presets are their own brush: they never change the drawing brush.
        if (preset.kind == BrushPreset.Kind.ERASE) { selectEraserPreset(preset); selectTool(GreaseTool.ERASE); return }
        brushes.select(preset)
        when (preset.kind) {
            BrushPreset.Kind.FILL -> { selectTool(GreaseTool.FILL); setFillOptions(dilate = 1) }
            BrushPreset.Kind.ERASE -> { selectTool(GreaseTool.ERASE); preset.eraser?.let { setEraserMode(it) } }
            BrushPreset.Kind.DRAW -> if (tools.activeTool == GreaseTool.ERASE || tools.activeTool == GreaseTool.FILL) selectTool(GreaseTool.DRAW)
        }
        setMaterialColor(materials.colorArgb)
    }
    fun setBrushStrength(value:Float) {
        brushes.setStrength(value)
        setMaterialColor(materials.colorArgb)
    }
    fun setMode(value:GreaseMode):Boolean {
        com.smitnk.projectgrease.CrashLog.event("MODE $value (was $mode)")
        if (warpActive) endWarp(true)
        if (gizmo != null) editModifierHandles(null)
        val supported = when (value) {
            GreaseMode.DRAW, GreaseMode.EDIT -> true
            GreaseMode.SCULPT -> FeatureRegistry.capability(FeatureId.SCULPT).state != FeatureState.NOT_IMPLEMENTED
            GreaseMode.VERTEX_PAINT -> FeatureRegistry.capability(FeatureId.VERTEX_PAINT).state != FeatureState.NOT_IMPLEMENTED
            GreaseMode.WEIGHT_PAINT -> FeatureRegistry.capability(FeatureId.WEIGHT_PAINT).state != FeatureState.NOT_IMPLEMENTED
        }
        if (!supported) return false
        if (value != mode) endToolGestures()
        if (value != GreaseMode.EDIT && bezierEditing) endBezierEdit()
        // the Photo lasso option is a Draw-mode control: left on, it would turn every Edit-mode lasso into a photo loop
        if (value != GreaseMode.DRAW) { lassoPhotos = false; photoLasso = null }
        // leaving Sculpt (picking another tool) returns to Draw mode
        baseMode = if (value == GreaseMode.SCULPT) GreaseMode.DRAW else value
        // The mode chip and the sculpt tool are the same switch (the chip alone used to leave Draw active).
        if (value == GreaseMode.SCULPT) tools.select(GreaseTool.SCULPT)
        else if (tools.activeTool == GreaseTool.SCULPT) tools.select(if (value == GreaseMode.EDIT) GreaseTool.SELECT else GreaseTool.DRAW)
        if (value == GreaseMode.WEIGHT_PAINT) syncWeightPaintGroup()
        if (value == GreaseMode.EDIT && tools.activeTool == GreaseTool.DRAW) {
            tools.select(GreaseTool.SELECT)
        }
        return true
    }
    private data class PendingPoint(val x:Float,val y:Float,val pressure:Float,val time:Float)
    private val pendingShapePoints = mutableListOf<PendingPoint>()
    // Snapshot list: the UI draws the noose live while the lasso is dragged (path feedback).
    private val pendingLassoPoints = androidx.compose.runtime.mutableStateListOf<Pair<Float,Float>>()
    /** The lasso path being drawn, canvas units (empty when no lasso is open). */
    val lassoPath: List<Pair<Float,Float>> get() = pendingLassoPoints
    private var pendingShapeTool: GreaseTool? = null
    private var lastShapeAnchors: Pair<Pair<Float,Float>,Pair<Float,Float>>? = null
    private val polyline = PolylineSession()
    private val curve = CurveSession()
    private var curveAwaitingPress = false
    private var curveConfirmOnRelease = false
    private var curveLastX = 0f
    private var curveLastY = 0f
    /** Called when the curve handles change, so the UI can redraw its handle overlay. */
    var onOverlayChanged: (() -> Unit)? = null
    // ---- Rotoscope reference (Image Empty as reference, under the strokes, following the timeline) ----
    /** References, one per photo / video, each tied to a layer (shown while that layer is visible,
     *  drawn in layer order under the strokes). [rotoscope] is the one being edited. */
    val references = mutableListOf(Rotoscope())
    var activeReference = 0
        set(v) { field = if (references.isEmpty()) 0 else v.coerceIn(0, references.size - 1) }
    val rotoscope: Rotoscope get() = references[activeReference.coerceIn(0, references.size - 1)]
    /** Adds an empty reference on [layer] and makes it the edited one. */
    fun addReference(layer: String): Rotoscope {
        if (references.size == 1 && references[0].isEmpty) { references[0].layer = layer; return references[0] }
        if (references.size >= 16) return rotoscope
        val r = Rotoscope().also { it.layer = layer }
        references.add(r); activeReference = references.size - 1; return r
    }
    fun removeReference() {
        if (references.size <= 1) rotoscope.clear() else { references.removeAt(activeReference); activeReference = activeReference }
        rotoscopeChanged(); history.markEdit() // references are in the undo snapshot
    }
    /** Decodes reference frames; set by the UI (needs a Context). */
    var rotoscopeLoader: com.smitnk.projectgrease.ui.RotoscopeLoader? = null
    private val rotoscopeShown = HashMap<Rotoscope, String>()
    private val rotoscopeFailed = HashMap<Rotoscope, String>()
    /** On-canvas placement of the reference: drag moves it, pinch resizes and turns it. */
    var referenceAdjusting by androidx.compose.runtime.mutableStateOf(false)
    /** imageChanged = false for placement / opacity only: the uploaded image stays (re-uploading it
     *  took ~90 ms per frame while a reference was dragged). */
    fun rotoscopeChanged(imageChanged:Boolean = true) { if (imageChanged) { rotoscopeShown.clear(); rotoscopeFailed.clear() }; document.markDirty(); render() }
    fun fitTimelineToRotoscope() { if (rotoscope.usedFrames > 0) animation.setSceneEnd(rotoscope.start + rotoscope.usedFrames - 1) }
    // ---- Sound strips (sequencer sound strips): play with the animation, mixed into the MP4 ----
    val audioStrips = androidx.compose.runtime.mutableStateListOf<AudioStrip>()
    /** Plays them; set by the UI (needs a Context). */
    var audioPlayback: com.smitnk.projectgrease.ui.AudioPlayback? = null
        set(v) { field = v; animation.onPlayback = { playing, frame -> v?.sync(audioStrips, playing, frame, animation.fps) } }
    /** Adds an audio file starting on the current frame. */
    fun addAudio(uri:String, name:String, durationMs:Long, trimStartMs:Long = 0, trimEndMs:Long = 0, start:Int = animation.currentFrame):AudioStrip? {
        if (audioStrips.size >= 16) { onMessage?.invoke("Up to 16 audio tracks"); return null }
        val a = AudioStrip(uri, name).also { it.start = start.coerceAtLeast(1); it.durationMs = durationMs; if (trimEndMs > 0) it.trim(trimStartMs, trimEndMs) }
        a.track = freeAudioTrack(a.start, a.endFrame(animation.fps))
        audioStrips.add(a)
        // the animation grows to hold the sound
        if (durationMs > 0 && animation.sceneEnd < a.endFrame(animation.fps)) animation.setSceneEnd(a.endFrame(animation.fps))
        audioChanged(record = true)
        return a
    }
    fun removeAudio(a:AudioStrip) { audioStrips.remove(a); audioChanged(record = true) }
    /** Locked audio tracks (Blender's channel lock): their clips don't move or trim. */
    private val lockedAudioTracks = androidx.compose.runtime.mutableStateListOf<Int>()
    fun audioTrackLocked(track:Int) = track in lockedAudioTracks
    fun setAudioTrackLocked(track:Int, locked:Boolean) {
        if (locked && track !in lockedAudioTracks) lockedAudioTracks.add(track) else if (!locked) lockedAudioTracks.remove(track)
        document.markDirty()
    }
    /** The first track with nothing between frames [from]..[to] (the top one when all are busy). */
    fun freeAudioTrack(from:Int, to:Int, except:AudioStrip? = null):Int =
        (0 until AudioStrip.MAX_TRACKS).firstOrNull { t -> audioStrips.none { it !== except && it.track == t && it.start <= to && it.endFrame(animation.fps) >= from } } ?: 0
    /** Blender's soft split of [a] at the current frame; false when the frame isn't inside it. */
    fun splitAudio(a:AudioStrip):Boolean {
        if (audioStrips.size >= 16) { onMessage?.invoke("Up to 16 audio clips"); return false }
        val right = a.split(animation.currentFrame, animation.fps) ?: run { onMessage?.invoke("Move the playhead inside the clip to split it"); return false }
        audioStrips.add(audioStrips.indexOf(a) + 1, right); audioChanged(record = true); return true
    }
    /** Cuts the clip's start (or end) at the playhead, dropping that side (Blender: split + delete). */
    fun trimAudioToPlayhead(a:AudioStrip, start:Boolean):Boolean {
        val f = animation.currentFrame
        if (f <= a.start || f > a.endFrame(animation.fps)) { onMessage?.invoke("Move the playhead inside the clip first"); return false }
        val right = a.split(f, animation.fps) ?: return false
        if (start) { a.start = right.start; a.trimStartMs = right.trimStartMs; a.trimEndMs = right.trimEndMs }
        audioChanged(record = true); return true
    }
    /** Blender's strip duplicate: the copy goes right after the clip, on a free track. */
    fun duplicateAudio(a:AudioStrip):AudioStrip? {
        if (audioStrips.size >= 16) { onMessage?.invoke("Up to 16 audio clips"); return null }
        val c = a.copy(); c.start = a.endFrame(animation.fps) + 1
        c.track = freeAudioTrack(c.start, c.endFrame(animation.fps))
        audioStrips.add(c); audioChanged(record = true); return c
    }
    /** After a change to a strip; [record] = one undo step (at the end of a drag, not during it). */
    fun audioChanged(record:Boolean = false) {
        document.markDirty(); if (record) history.markEdit()
        // always: a paused sync also stops and releases the players of deleted clips (they kept sounding)
        audioPlayback?.sync(audioStrips, animation.playing, animation.currentFrame, animation.fps)
        onUiChanged?.invoke()
    }

    /** The copied photo / video (Copy in Photo / video), pasted onto other frames. */
    var referenceClipboard: Rotoscope? = null
        private set
    fun copyReference():Boolean { if (rotoscope.isEmpty) return false; referenceClipboard = rotoscope.copy(); return true }
    /** Pastes the copied photo / video as a new one shown only on the current frame (move / squash it there). */
    fun pasteReference():Boolean {
        val c = referenceClipboard ?: return false
        if (references.size >= 16) { onMessage?.invoke("Up to 16 photos / videos"); return false }
        val r = c.copy().also { it.onFrames.clear(); it.onFrames.add(animation.currentFrame) }
        if (references.size == 1 && references[0].isEmpty) references[0] = r else references.add(r)
        activeReference = references.indexOf(r)
        rotoscopeChanged(); history.markEdit(); return true
    }
    /** References as saved (for undo snapshots). */
    private fun referencesJson():String = org.json.JSONArray(references.map { it.toJson() }).toString()
    private fun restoreReferencesJson(json:String) {
        if (json == referencesJson()) return
        val a = runCatching { org.json.JSONArray(json) }.getOrNull() ?: return
        val active = activeReference
        references.clear()
        for (i in 0 until a.length()) references.add(Rotoscope().also { it.fromJson(a.optJSONObject(i)) })
        if (references.isEmpty()) references.add(Rotoscope())
        activeReference = active
        rotoscopeShown.clear(); rotoscopeFailed.clear()
    }

    // ---- editing photos: the transform box, the eraser and the lasso on the picture itself ----
    /** Photos shown on this frame, top first (the eraser and the lasso work on the top one under the finger). */
    private fun photosHere():List<Rotoscope> = references.filter {
        it.kind == Rotoscope.Kind.IMAGE && it.visible && !it.isEmpty && it.imageFrame(animation.currentFrame) != 0
    }.onEach { r ->
        // the pixel size comes with the upload; read it from the decoded photo when it is not known yet
        if (r.pixW <= 0) rotoscopeLoader?.frame(r, 1)?.let { r.pixW = it.second; r.pixH = it.third }
    }.filter { it.pixW > 0 }.reversed()
    /** The eraser also erases photos (Eraser options). */
    var eraseOnPhotos by androidx.compose.runtime.mutableStateOf(false)
    /** Fills are erased where the finger goes (a holdout stroke along the path, Blender's holdout
     *  material) instead of losing outline points, which closed the fill with straight cuts. */
    var pixelEraseFills by androidx.compose.runtime.mutableStateOf(true)
    /** The eraser path of this gesture (x, y, radius), for the holdout stroke. */
    private val erasePath = ArrayList<Float>()
    private val photoEditBuffers = HashMap<Rotoscope, Triple<IntArray, Int, Int>>()
    /** Clears a circle of [radius] (canvas units) at (x, y) from every photo shown here. */
    fun erasePhotosAt(x:Float, y:Float, radius:Float):Boolean {
        val loader = rotoscopeLoader ?: return false
        val cw = document.canvasWidth; val ch = document.canvasHeight
        var changed = false
        for (r in photosHere()) {
            val buf = photoEditBuffers[r] ?: (loader.editablePixels(r) ?: continue).also { photoEditBuffers[r] = it }
            val (px, py) = r.canvasToPixel(x, y, cw, ch)
            val (kx, ky) = r.pixelScale(cw, ch)
            if (kx <= 0f || ky <= 0f) continue
            if (PhotoPixels.eraseEllipse(buf.first, buf.second, buf.third, px, py, radius / kx, radius / ky)) {
                loader.preview(r, buf.first, buf.second, buf.third); rotoscopeShown.remove(r); changed = true
            }
        }
        return changed
    }
    /** Ends a photo eraser drag: the edited photos are saved, as one undo step. */
    fun endPhotoErase():Boolean { if (!commitPhotoEdits()) return false; history.markEdit(); return true }
    private fun commitPhotoEdits():Boolean {
        if (photoEditBuffers.isEmpty()) return false
        val loader = rotoscopeLoader
        for ((r, b) in photoEditBuffers) loader?.commitEdit(r, b.first, b.second, b.third)
        photoEditBuffers.clear()
        rotoscopeChanged(); return true
    }
    /** Lasso on photos (lasso option): the loop cuts / copies / erases part of the top photo under it. */
    var lassoPhotos by androidx.compose.runtime.mutableStateOf(false)
    /** The last lasso loop over a photo (canvas x, y pairs), waiting for Cut / Copy / Erase. */
    var photoLasso by androidx.compose.runtime.mutableStateOf<FloatArray?>(null)
    /** The photo the loop was drawn over. */
    private fun photoUnder(loop:FloatArray):Rotoscope? {
        val cw = document.canvasWidth; val ch = document.canvasHeight
        var sx = 0f; var sy = 0f; val n = loop.size / 2
        for (i in 0 until n) { sx += loop[2 * i]; sy += loop[2 * i + 1] }
        val cx = sx / n; val cy = sy / n
        return photosHere().firstOrNull { r -> val (u, v) = r.canvasToLocal(cx, cy, cw, ch); val (hw, hh) = r.halfSize(cw, ch); kotlin.math.abs(u) <= hw && kotlin.math.abs(v) <= hh }
            ?: photosHere().firstOrNull()
    }
    /** mode: 0 cut out as its own piece, 1 copy as a new piece, 2 erase. The new piece gets the transform box. */
    fun applyPhotoLasso(mode:Int):Boolean {
        val loop = photoLasso ?: return false
        photoLasso = null
        val loader = rotoscopeLoader ?: return false
        val r = photoUnder(loop) ?: run { onMessage?.invoke("Draw the loop over a photo"); return false }
        val cw = document.canvasWidth; val ch = document.canvasHeight
        val src = loader.editablePixels(r) ?: return false
        val poly = FloatArray(loop.size)
        for (i in 0 until loop.size / 2) { val (px, py) = r.canvasToPixel(loop[2 * i], loop[2 * i + 1], cw, ch); poly[2 * i] = px; poly[2 * i + 1] = py }
        val piece = PhotoPixels.cut(src.first, src.second, src.third, poly, clear = mode != 1)
        com.smitnk.projectgrease.CrashLog.event("PHOTO LASSO mode $mode on ${r.pixW}x${r.pixH} (decoded ${src.second}x${src.third}) canvas ${cw}x$ch, loop in pixels x %.0f..%.0f y %.0f..%.0f -> %s".format(
            (0 until poly.size / 2).minOfOrNull { poly[2 * it] } ?: 0f, (0 until poly.size / 2).maxOfOrNull { poly[2 * it] } ?: 0f,
            (0 until poly.size / 2).minOfOrNull { poly[2 * it + 1] } ?: 0f, (0 until poly.size / 2).maxOfOrNull { poly[2 * it + 1] } ?: 0f,
            piece?.let { "piece ${it.w}x${it.h} at ${it.x},${it.y}" } ?: "nothing inside"))
        if (piece == null) { onMessage?.invoke("The loop has no photo pixels inside"); return false }
        if (mode != 1) loader.commitEdit(r, src.first, src.second, src.third)
        if (mode != 2) {
            if (references.size >= 16) { onMessage?.invoke("Up to 16 photos / videos"); rotoscopeChanged(); history.markEdit(); return true }
            val p = r.pieceAt(piece.x, piece.y, piece.w, piece.h, cw, ch)
            loader.commitEdit(p, piece.px, piece.w, piece.h) // its own PNG
            references.add(references.indexOf(r) + 1, p); activeReference = references.indexOf(p)
            referenceAdjusting = true
        }
        rotoscopeChanged(); history.markEdit()
        return true
    }
    /** GPENCIL_OT_image_to_grease_pencil on the edited photo: its pixels become square dots on a new
     *  "Image Layer", placed where the photo is. shortcut: the photo is shrunk to [maxSide] pixels
     *  (a dot per pixel) and its rotation ignored; Blender converts every pixel. */
    fun photoToDrawing(maxSide:Int = 120, mask:Boolean = false):Boolean {
        val r = rotoscope
        val img = rotoscopeLoader?.editablePixels(r) ?: run { onMessage?.invoke("Pick a photo first"); return false }
        val (px, w, h) = img
        val k = minOf(1f, maxSide.toFloat() / maxOf(w, h))
        val sw = maxOf(1, (w * k).toInt()); val sh = maxOf(1, (h * k).toInt())
        val cw = document.canvasWidth; val ch = document.canvasHeight
        val (hw, hh) = r.halfSize(cw, ch)
        if (hw <= 0f) return false
        val size = 2 * hw / sw
        val (cx, cy) = r.center(cw, ch)
        val props = FloatArray(6 + sw * sh * 4)
        props[0] = sw.toFloat(); props[1] = sh.toFloat(); props[2] = size
        props[3] = cx - hw + size / 2; props[4] = cy - hh + (2 * hh / sh) / 2; props[5] = if (mask) 1f else 0f
        for (y in 0 until sh) for (x in 0 until sw) {
            val c = px[(y * h / sh) * w + (x * w / sw)]
            val o = 6 + (y * sw + x) * 4
            props[o] = ((c shr 16) and 0xFF) / 255f; props[o + 1] = ((c shr 8) and 0xFF) / 255f
            props[o + 2] = (c and 0xFF) / 255f; props[o + 3] = ((c ushr 24) and 0xFF) / 255f
        }
        return layerOperator("GPENCIL_OT_image_to_grease_pencil", *props)
    }
    /** GPENCIL_OT_editmode_toggle / paintmode_toggle / sculptmode_toggle / vertexmode_toggle /
     *  weightmode_toggle: the mode switch (back to Draw when that mode is on already). */
    /** Object mode (no data editing) and which object is active: the GP object or the armature. */
    var objectMode by androidx.compose.runtime.mutableStateOf(false)
    var rigActive by androidx.compose.runtime.mutableStateOf(false)
    /** The studio mode chip name: Object / Edit (armature) / Pose, else the GP mode. */
    val studioModeName:String get() = when {
        objectMode -> "OBJECT"
        rigActive && rig.mode == RigController.MODE_POSE -> "POSE"
        rigActive && rig.mode == RigController.MODE_EDIT -> "EDIT"
        else -> mode.name
    }
    /** Edit / Pose touches go to the rig, not the strokes. */
    val rigTouch:Boolean get() = !objectMode && rigActive && rig.exists && rig.mode != RigController.MODE_OBJECT
    /** object.mode_set / posemode_toggle / armature editmode: Pose and armature Edit need a rig. */
    private fun rigModeToggle(idname:String):Boolean {
        com.smitnk.projectgrease.CrashLog.event("OP $idname")
        val wasEdit = rig.exists && rig.mode == RigController.MODE_EDIT
        when (idname) {
            "OBJECT_OT_mode_set" -> { if (rig.exists) rig.setMode(RigController.MODE_OBJECT); objectMode = true }
            "OBJECT_OT_posemode_toggle" -> { if (!rig.exists || !rig.setMode(RigController.MODE_POSE)) return false; objectMode = false; rigActive = true }
            else -> { if (!rig.setMode(RigController.MODE_EDIT)) return false; objectMode = false; rigActive = true }
        }
        // entering armature Edit mode starts its own undo type, leaving it is one memfile step (ED_undo_push)
        if (wasEdit != (rig.exists && rig.mode == RigController.MODE_EDIT)) history.markEdit("Toggle Edit Mode")
        render(); return true
    }
    /** Object mode: make the armature (true) or the GP object active. */
    fun setActiveObject(armature:Boolean):Boolean {
        if (armature && !rig.exists) return false
        rigActive = armature; render(); return true
    }
    fun modeToggle(idname:String):Boolean {
        val target = when (idname) {
            "GPENCIL_OT_editmode_toggle" -> GreaseMode.EDIT
            "GPENCIL_OT_paintmode_toggle" -> GreaseMode.DRAW
            "GPENCIL_OT_sculptmode_toggle" -> GreaseMode.SCULPT
            "GPENCIL_OT_vertexmode_toggle" -> GreaseMode.VERTEX_PAINT
            "GPENCIL_OT_weightmode_toggle" -> GreaseMode.WEIGHT_PAINT
            "OBJECT_OT_mode_set", "OBJECT_OT_posemode_toggle" -> return rigModeToggle(idname)
            else -> return false
        }
        com.smitnk.projectgrease.CrashLog.event("OP $idname")
        // Edit with the armature active is armature Edit mode (object.mode_set on the active object)
        if (target == GreaseMode.EDIT && rigActive && rig.exists) return rigModeToggle(idname)
        if (rig.exists) rig.setMode(RigController.MODE_OBJECT)
        objectMode = false; rigActive = false
        // Weight Paint on the bound GP object paints the active bone's group (Blender's bone-select in weight paint)
        if (target == GreaseMode.WEIGHT_PAINT && rig.activeBone >= 0) rig.bone(rig.activeBone)?.name?.let { n ->
            vertexGroups().indexOf(n).takeIf { it >= 0 }?.let(::selectVertexGroup) }
        return setMode(if (mode == target && target != GreaseMode.DRAW) GreaseMode.DRAW else target)
    }
    // ---- curve edit mode (Blender's Edit-mode "Curve Editing": strokes edited as bezier curves) ----
    var bezierEditing by androidx.compose.runtime.mutableStateOf(false); private set
    /** Blender's curve_edit_threshold (GP_DEFAULT_CURVE_ERROR 0.1): relative to the stroke size, not pixels (10 made every stroke 2 points). */
    var bezierThreshold = 0.1f
    /** GPENCIL_OT_stroke_enter_editcurve_mode on the selected strokes. */
    fun beginBezierEdit():Boolean {
        if (native.handle == 0L) return false
        if (mode != GreaseMode.EDIT) setMode(GreaseMode.EDIT)
        // nothing selected: every stroke of this frame becomes a curve
        if (native.selectedPointCount() <= 0) selectAll()
        if (native.selectedPointCount() <= 0) { onMessage?.invoke("Curve edit: draw something on this frame first"); return false }
        val ok = runOperator("GPENCIL_OT_stroke_enter_editcurve_mode", bezierThreshold) // a stroke_ operator: auto-keys
        bezierEditing = ok && GPNative.nativeCurveEditOn(native.handle)
        // Start with no curve point selected: the lasso selection carried over made a drag move the whole stroke.
        if (bezierEditing) GPNative.nativeCurveSelect(native.handle, -1, 0, 0, 0, false)
        onUiChanged?.invoke(); return bezierEditing
    }
    fun endBezierEdit() {
        if (native.handle != 0L) GPNative.nativeCurveEditSet(native.handle, false)
        bezierEditing = false; render(); onUiChanged?.invoke()
    }
    fun bezierPoints():FloatArray = if (bezierEditing && native.handle != 0L) GPNative.nativeCurvePoints(native.handle) ?: FloatArray(0) else FloatArray(0)
    /** The point or handle near canvas (x, y): selects it (others off unless extend); false when none. */
    fun bezierPick(x:Float, y:Float, radius:Float, extend:Boolean = false):Boolean {
        val p = bezierPoints(); var best = -1; var part = -1; var bd = radius * radius
        var i = 0
        while (i + 12 < p.size) {
            for (k in 0 until 3) {
                val dx = p[i + 3 + k * 2] - x; val dy = p[i + 4 + k * 2] - y; val d = dx * dx + dy * dy
                // the point wins over its handles when they overlap
                if (d < bd || (d <= bd && k == 1)) { bd = d; best = i; part = k }
            }
            i += 13
        }
        com.smitnk.projectgrease.CrashLog.event("CURVE pick at ${x.toInt()},${y.toInt()} r ${radius.toInt()}: ${p.size / 13} points -> ${if (best < 0) "none" else "point ${p[best + 2].toInt()} part $part"}")
        if (best < 0) { if (!extend) GPNative.nativeCurveSelect(native.handle, -1, 0, 0, 0, false); render(); return false }
        GPNative.nativeCurveSelect(native.handle, p[best].toInt(), p[best + 1].toInt(), p[best + 2].toInt(), part, extend)
        render(); return true
    }
    /** Whether the part at (x, y) is selected already (a drag then moves the whole selection). */
    fun bezierSelectedAt(x:Float, y:Float, radius:Float):Boolean {
        val p = bezierPoints(); var i = 0
        while (i + 12 < p.size) {
            val bits = p[i + 9].toInt()
            for (k in 0 until 3) if (bits and (1 shl k) != 0 && kotlin.math.hypot(p[i + 3 + k * 2] - x, p[i + 4 + k * 2] - y) <= radius) return true
            i += 13
        }
        return false
    }
    fun bezierDrag(dx:Float, dy:Float):Boolean = native.handle != 0L && GPNative.nativeCurveTranslate(native.handle, dx, dy) > 0
    fun bezierDragBegin() { history.beginBatch() }
    fun bezierDragEnd() { com.smitnk.projectgrease.CrashLog.event("CURVE drag end"); history.markEdit(); history.endBatch(); document.markDirty(); render() }
    /** GPENCIL_OT_stroke_editcurve_set_handle_type: 0 Free, 1 Automatic, 2 Vector, 3 Aligned. */
    fun setBezierHandleType(type:Int):Boolean {
        val p = bezierPoints(); var any = false; var i = 0
        while (i + 12 < p.size) { if (p[i + 9].toInt() != 0) { any = true; break }; i += 13 }
        if (!any) { onMessage?.invoke("Tap a curve point first, then pick its handle type"); return false }
        return runOperator("GPENCIL_OT_stroke_editcurve_set_handle_type", type.toFloat())
    }

    /** End of a transform-box drag: one undo step. */
    fun endReferenceTransform() { rotoscopeChanged(imageChanged = false); history.markEdit() }

    /** Shows the edited photo only on the current frame (on = true), or on every frame. */
    fun showReferenceOnlyHere(on:Boolean) {
        rotoscope.onFrames.clear(); if (on) rotoscope.onFrames.add(animation.currentFrame); rotoscopeChanged(); history.markEdit()
    }
    /** Uploads each reference image of the current frame when it changed, in layer order. */
    /** [blocking]: decode video frames now (export) instead of in the background. */
    private fun syncRotoscope(blocking:Boolean = false) {
        if (rendererHandle == 0L) return
        val layerCount = native.layerCount()
        val names = (0 until layerCount).map { native.layerName(it) }
        fun order(r: Rotoscope) = names.indexOf(r.layer).let { if (it < 0) -1 else it }
        val ordered = references.filter { !it.isEmpty }.sortedBy { order(it) }
        GPNative.nativeSelectReferenceSlot(rendererHandle, 0, ordered.size)
        ordered.forEachIndexed { slot, r ->
            GPNative.nativeSelectReferenceSlot(rendererHandle, slot, ordered.size)
            val li = order(r)
            val layerShown = li < 0 || (native.layerInfo(li)?.getOrNull(0) ?: 1f) != 0f
            syncReference(r, layerShown, slot, blocking)
        }
    }
    private fun syncReference(rotoscope: Rotoscope, layerShown: Boolean, slot: Int, blocking: Boolean = false) {
        val n = if (rotoscope.visible && layerShown) rotoscope.imageFrame(animation.currentFrame) else 0
        val key = if (n == 0) "" else rotoscope.kind.name + rotoscope.uris.hashCode() + ":" + n
        // native slots follow layer order, so after a reorder the slot holds another image
        val slotKey = "$key@$slot"
        if (slotKey != rotoscopeShown[rotoscope] && key != rotoscopeFailed[rotoscope]) {
            // a still decodes at once; video frames decode in the background (the last frame stays
            // up meanwhile) so scrubbing and playback never wait on the decoder
            val loader = rotoscopeLoader
            val img = when {
                n == 0 || loader == null -> null
                blocking -> loader.exportFrame(rotoscope, n)
                rotoscope.kind == Rotoscope.Kind.IMAGE -> loader.frame(rotoscope, n)
                // nothing on screen yet (just imported / opened): decode this one frame now, not after
                // the background queue, so the first frame shows at once (reported: first video frame late)
                rotoscopeShown[rotoscope] == null && !animation.playing ->
                    (loader.cached(rotoscope, n) ?: loader.exportFrame(rotoscope, n)).also { loader.prefetch(rotoscope, n + 1, 8) }
                else -> loader.cached(rotoscope, n).also {
                    if (it == null) loader.decodeAsync(rotoscope, n) { if (rotoscopeShown[rotoscope] != slotKey) render() }
                    loader.prefetch(rotoscope, n + 1, 8) // ~90 ms a frame on the phone: stay ahead of playback
                }
            }
            com.smitnk.projectgrease.CrashLog.event("REF sync ${rotoscope.kind} frame $n slot $slot img=${img?.second}x${img?.third} loader=${loader != null}")
            if (img != null || n == 0) {
                val tu = System.nanoTime()
                val uploaded = GPNative.nativeSetReferenceImageEglRenderer(rendererHandle, img?.first, img?.second ?: 0, img?.third ?: 0)
                val um = (System.nanoTime() - tu) / 1_000_000
                if (um >= 20) com.smitnk.projectgrease.CrashLog.event("REF upload frame $n ${img?.second}x${img?.third} slot $slot: $um ms")
                if (!uploaded) com.smitnk.projectgrease.CrashLog.event("REF upload frame $n failed (GL context busy): retried on the next draw")
                if (img == null || !uploaded) rotoscopeShown.remove(rotoscope) else { rotoscopeShown[rotoscope] = slotKey; rotoscope.pixW = img.second; rotoscope.pixH = img.third }
            } else if (rotoscope.kind == Rotoscope.Kind.IMAGE) {
                // a photo that does not decode is tried once, not on every frame
                rotoscopeFailed[rotoscope] = key
                com.smitnk.projectgrease.CrashLog.noteSlow("photo reference did not decode: ${rotoscope.uris.firstOrNull()}")
                onMessage?.invoke("Couldn't open this photo: pick it again from Photo / video")
            }
        }
        GPNative.nativeSetReferenceTransform(rendererHandle, rotoscope.dx, rotoscope.dy, rotoscope.scale, rotoscope.rotation, rotoscope.stretchX, rotoscope.stretchY)
        GPNative.nativeSetReferenceStyleEglRenderer(rendererHandle, n != 0 && rotoscopeShown.containsKey(rotoscope), rotoscope.opacity)
        GPNative.nativeSetReferenceExportedEglRenderer(rendererHandle, rotoscope.inExport)
    }

    /** The UI re-reads controller state (a colour picked on the canvas changes the swatch). */
    var onUiChanged: (() -> Unit)? = null
    /** A short message for the user (a toast). */
    var onMessage: ((String) -> Unit)? = null
    /** Settings > Use Blender's renderer (saved by the UI); off = the Android presenter only. */
    var useBlenderRenderer = true
    private var slowEngineFrames = 0
    /** Set for the session once Blender's renderer was too slow (see render()). */
    var engineTooSlow = false
        private set
    /** GL version and whether Blender's draw engine renders (diagnostics). */
    fun rendererInfo(): String = if (rendererHandle != 0L) GPNative.nativeRendererInfo(rendererHandle) else "no renderer"

    /** Sculpt / Vertex Paint / Weight Paint brushes are Blender's own brushes, not the pen: size in
     *  screen pixels and strength from BKE_gpencil_brush_preset_set (Smooth Stroke, Vertex Draw,
     *  Weight Draw: size 25; strength 0.3, 0.8, 0.3). */
    class ModeBrush(size:Float, strength:Float) {
        var size = size; private set
        var strength = strength; private set
        fun setSize(v:Float) { size = v.coerceIn(1f, 500f) }
        fun setStrength(v:Float) { strength = v.coerceIn(0f, 1f) }
    }
    val sculptBrush = ModeBrush(25f, 0.3f)
    val vertexBrush = ModeBrush(25f, 0.8f)
    val weightBrush = ModeBrush(25f, 0.3f)
    /** The brush a canvas touch uses in this mode when it is not the pen, or null. */
    fun activeModeBrush():ModeBrush? = when {
        mode == GreaseMode.SCULPT || tools.activeTool == GreaseTool.SCULPT -> sculptBrush
        mode == GreaseMode.VERTEX_PAINT -> vertexBrush
        mode == GreaseMode.WEIGHT_PAINT -> weightBrush
        tools.activeTool == GreaseTool.DRAW && drawTint -> vertexBrush
        else -> null
    }

    /** Draw mode colour, Blender's Material / Vertex Color switch (GPPAINT_FLAG_USE_VERTEXCOLOR).
     *  Vertex Color (default here): each new stroke takes the brush colour, earlier strokes keep
     *  theirs. Material: strokes use the material colour, and editing it recolours every stroke
     *  with that material, as in Blender. */
    var vertexColorMode = true; private set
    fun setVertexColorMode(on:Boolean) { vertexColorMode = on; pushBrushVertexColor() }
    /** Brush Mix Factor (vertex_factor): how strongly the vertex colour covers the material colour. */
    var vertexFactor = 1f; private set
    fun updateVertexFactor(f:Float) { vertexFactor = f.coerceIn(0f,1f); pushBrushVertexColor() }
    /** Paint mode for new strokes: 0 Stroke, 1 Fill, 2 Both (GPPAINT_MODE_STROKE / FILL / BOTH). */
    var drawVertexTarget = 2; private set
    fun updateDrawVertexTarget(m:Int) { drawVertexTarget = m.coerceIn(0,2); pushBrushVertexColor() }
    /** Random Hue / Saturation / Value per stroke (brush random settings): the brush vertex colour
     *  of this stroke only, the picked colour stays. */
    private fun jitterStrokeColor() {
        if (!vertexColorMode) return
        if (randomHue <= 0f && randomSaturation <= 0f && randomValue <= 0f) { pushBrushVertexColor(); return }
        val hsv = FloatArray(3); android.graphics.Color.colorToHSV(materials.colorArgb, hsv)
        fun r() = kotlin.random.Random.nextFloat() * 2f - 1f
        hsv[0] = ((hsv[0] + r() * randomHue * 180f) % 360f + 360f) % 360f
        hsv[1] = (hsv[1] + r() * randomSaturation).coerceIn(0f, 1f)
        hsv[2] = (hsv[2] + r() * randomValue).coerceIn(0f, 1f)
        pushBrushVertexColor(android.graphics.Color.HSVToColor(hsv))
    }
    /** The Draw commit's Post-Processing (gpencil_stroke_newfrombuffer) for the selected preset. */
    private fun pushBrushPostProcess() {
        if (native.handle == 0L) return
        val p = brushes.preset
        GPNative.nativeSetBrushPostProcess(native.handle, p.postProcess, p.postSmoothSteps, p.postSmoothFactor,
            p.postSubdivide, p.postSimplify, false)
    }
    private fun pushBrushVertexColor(argb: Int = materials.colorArgb) {
        if (native.handle == 0L) return
        val c = colorToFloats(argb)
        GPNative.nativeSetBrushVertexColor(native.handle, vertexColorMode, c[0], c[1], c[2], vertexFactor, drawVertexTarget)
    }
    /** Curve handles in canvas space (start, end, cp1, cp2) while they can be edited, else empty. */
    fun curveHandles(): List<Pair<Float, Float>> = curve.handles()
    val curveEditing: Boolean get() = curve.phase == CurveSession.Phase.EDIT
    val polylineEditing: Boolean get() = polyline.isActive
    /** Commits the edited curve (gpencil_primitive.c confirm). */
    fun confirmCurve(): Boolean {
        val anchors = curve.anchors()
        curve.reset()
        curveAwaitingPress = false
        curveConfirmOnRelease = false
        showPrimitivePreview(null)
        onOverlayChanged?.invoke()
        val points = blenderPrimitivePoints(ProjectGreasePrimitive.CURVE, anchors)
        val ok = points != null && commitPrimitivePoints(points, false)
        if (!ok) render()
        return ok
    }
    /** Discards the curve being edited. */
    fun cancelCurve() {
        curve.reset()
        curveAwaitingPress = false
        curveConfirmOnRelease = false
        showPrimitivePreview(null)
        onOverlayChanged?.invoke()
        render()
    }
    /** Finger hit radius in canvas units: ~40 dp on screen (set by the canvas view on each touch). */
    var touchRadiusPx = 110f
    /** Blender's U.pixelsize on this screen (display density): brush sizes are UI pixels, so a 25 px
     *  brush is ~2 mm on a phone without it (vertex paint looked like it did nothing). */
    var uiScale = 1f
    var screenPxPerUnit = 0f
    private fun curveHitRadius(): Float =
        if (screenPxPerUnit > 0f) touchRadiusPx / screenPxPerUnit else 32f / view.zoom.coerceAtLeast(0.1f)
    private fun showCurvePreview() {
        showPrimitivePreview(blenderPrimitivePoints(ProjectGreasePrimitive.CURVE, curve.anchors()))
        onOverlayChanged?.invoke()
    }
    private var polylineAwaitingPress = false
    private var polylineLastX = 0f
    private var polylineLastY = 0f

    private var legacyInputSamples = 4
    private var legacyLazyEnabled = false
    private var legacyLazyRadius = 75f // Blender's brush defaults: smooth_stroke_radius 75 px, factor 0.9
    private var legacyLazyFactor = 0.9f
    private var legacyDisableStabilizer = false
    private var legacyManhattanThreshold = 1
    private var legacyEuclideanThreshold = 2f // U.gp_euclideandist (userdef_default.c)
    private var legacyActiveSmooth = 0f
    private var legacyJitter = 0f
    private var legacyDrawAngleFactor = 0f
    private var legacyDrawAngle = 0f

    var stabilizerEnabled = false
        private set
    var stabilizerFactor = 0.9f
        private set
    var stabilizerRadius = 75f
        private set
    var spacing = 0f
        private set

    fun setStabilizer(enabled:Boolean, factor:Float=stabilizerFactor, radius:Float=stabilizerRadius) {
        legacyLazyEnabled=enabled
        // Blender's RNA ranges (smooth_stroke_factor, smooth_stroke_radius px)
        legacyLazyFactor=factor.coerceIn(0.5f,0.99f)
        legacyLazyRadius=radius.coerceIn(10f,200f)
        stabilizerEnabled=enabled
        stabilizerFactor=legacyLazyFactor
        stabilizerRadius=legacyLazyRadius
    }
    fun setSpacing(value:Float) {
        spacing=value.coerceIn(0f,100f)
        legacyEuclideanThreshold = if (value > 0f) value else 2f // 0 restores Blender's default filter (U.gp_euclideandist)
    }

    /** Active smoothing of the Legacy GP brush (0 = off, 1 = strongest). */
    fun setActiveSmooth(value:Float) { legacyActiveSmooth = value.coerceIn(0f, 1f) }

    private var gizmoGestureFirst = false
    private var shapeAwaitingPress = false
    private var shapeConfirmOnRelease = false
    fun beginStroke():Boolean {
        if (rendererHandle == 0L) return false
        validateGizmo()
        if (gizmoActive) { gizmoGestureFirst = true; return true }
        if (shapeEdit.isActive && tools.activeTool in setOf(GreaseTool.LINE, GreaseTool.RECTANGLE, GreaseTool.CIRCLE, GreaseTool.ARC)) {
            shapeAwaitingPress = true; shapeConfirmOnRelease = false; return true
        }
        // The primitive tools create strokes: not on a locked or hidden layer (gpencil_primitive_invoke).
        if (tools.activeTool in setOf(GreaseTool.LINE, GreaseTool.RECTANGLE, GreaseTool.CIRCLE, GreaseTool.ARC,
                GreaseTool.POLYLINE, GreaseTool.CURVE) && !activeLayerEditable()) return false
        return when (tools.activeTool) {
            GreaseTool.BOX_SELECT -> { areaStart = null; boxSelectRect = null; true }
            GreaseTool.CIRCLE_SELECT -> {
                areaFirstDab = true
                // every dab selects: the whole drag is one undo step, not one per touch sample
                if (!circleBatchOpen || !history.isBatching) { history.beginBatch("Circle Select"); circleBatchOpen = true }
                true
            }
            // Draw runs in the native tool session (toolSamples), not through beginStroke.
            GreaseTool.LASSO -> { pendingLassoPoints.clear(); true }
            GreaseTool.POLYLINE -> {
                // The polyline outlives a single gesture: each gesture adds a vertex.
                polylineAwaitingPress = true
                true
            }
            GreaseTool.ANNOTATE -> {
                if (annotationEraser) true
                else GPNative.nativeAnnotationCommand(native.handle, ANNOT_BEGIN, null) != 0
            }
            GreaseTool.CURVE -> {
                // The curve outlives a gesture too: first the line, then handle drags.
                curveAwaitingPress = true
                curveConfirmOnRelease = false
                true
            }
            GreaseTool.LINE, GreaseTool.RECTANGLE, GreaseTool.CIRCLE, GreaseTool.ARC -> {
                pendingShapePoints.clear()
                pendingShapeTool = tools.activeTool
                true
            }
            else -> false
        }
    }

    fun addStrokePoint(x:Float,y:Float,pressure:Float,timeSeconds:Float){
        if (rendererHandle == 0L) return
        if (gizmoActive) {
            if (gizmoGestureFirst) { gizmoGestureFirst = false; gizmoPress(x, y) } else gizmoMove(x, y)
            return
        }
        if (shapeEdit.isActive && (shapeAwaitingPress || shapeEdit.dragging >= 0 || shapeConfirmOnRelease)) {
            if (shapeAwaitingPress) {
                shapeAwaitingPress = false
                val hit = shapeEdit.press(x, y, curveHitRadius())
                com.smitnk.projectgrease.CrashLog.event("SHAPE press at %.0f,%.0f radius %.0f -> ${if (hit) "handle ${shapeEdit.dragging}" else "missed (confirms)"}; handles ${shapeEdit.handles().joinToString { "%.0f,%.0f".format(it.first, it.second) }}".format(x, y, curveHitRadius()))
                if (!hit) shapeConfirmOnRelease = true
            } else if (!shapeConfirmOnRelease) {
                val snapped = view.snapPoint(x, y)
                shapeEdit.move(snapped.first, snapped.second); showShapePreview()
            }
            return
        }
        if (tools.activeTool == GreaseTool.BOX_SELECT) {
            val start = areaStart ?: (x to y).also { areaStart = it }
            boxSelectRect = floatArrayOf(start.first, start.second, x, y)
            onOverlayChanged?.invoke()
            return
        }
        if (tools.activeTool == GreaseTool.CIRCLE_SELECT) {
            selectCircleAt(x, y, circleSelectRadius(), areaFirstDab)
            areaFirstDab = false
            return
        }
        if (tools.activeTool == GreaseTool.LASSO) {
            val snapped=view.snapPoint(x,y)
            pendingLassoPoints += snapped.first to snapped.second
        } else if (tools.activeTool == GreaseTool.POLYLINE) {
            val snapped=view.snapPoint(x,y)
            polylineLastX = snapped.first
            polylineLastY = snapped.second
            if (polylineAwaitingPress) {
                polyline.press(snapped.first, snapped.second)
                polylineAwaitingPress = false
            } else {
                polyline.move(snapped.first, snapped.second)
            }
            showPrimitivePreview(
                blenderPrimitivePoints(ProjectGreasePrimitive.POLYLINE, polyline.previewVertices())
            )
        } else if (tools.activeTool == GreaseTool.ANNOTATE) {
            if (annotationEraser) {
                if (GPNative.nativeAnnotationCommand(native.handle, ANNOT_ERASE, floatArrayOf(x, y, annotationEraserRadius())) != 0) {
                    document.markDirty()
                }
            } else {
                GPNative.nativeAnnotationCommand(native.handle, ANNOT_ADD_POINT, floatArrayOf(x, y))
            }
        } else if (tools.activeTool == GreaseTool.CURVE) {
            val snapped=view.snapPoint(x,y)
            curveLastX = snapped.first
            curveLastY = snapped.second
            if (curveAwaitingPress) {
                curveAwaitingPress = false
                // A press away from every handle confirms; the rest of that gesture is ignored.
                if (curve.press(snapped.first, snapped.second, curveHitRadius()) == CurveSession.Press.CONFIRM) {
                    curveConfirmOnRelease = true
                    return
                }
            } else if (!curveConfirmOnRelease) {
                curve.move(snapped.first, snapped.second)
            }
            if (!curveConfirmOnRelease) showCurvePreview()
        } else if (pendingShapeTool != null) {
            val snapped=view.snapPoint(x,y)
            pendingShapePoints += PendingPoint(snapped.first, snapped.second, pressure.coerceIn(0f,1f), timeSeconds)
            showPrimitivePreview(generatedShapePoints())
        }
    }

    /**
     * Shape geometry from Blender 3.6.23 gpencil_primitive.c, run natively
     * (project_grease_blender_primitive.c). Anchors are start/end for shapes and
     * the vertices for a polyline. Edges 0 = Blender's operator defaults.
     */
    private fun blenderPrimitivePoints(type:Int, anchors:List<Pair<Float,Float>>):FloatArray? {
        if (anchors.size < 2) return null
        val packed = FloatArray(anchors.size * 2)
        anchors.forEachIndexed { i, p ->
            packed[i * 2] = p.first
            packed[i * 2 + 1] = p.second
        }
        val points = GPNative.nativeGenerateBlenderPrimitive(type, packed, 0, false) ?: return null
        return if (points.size >= 4 && points.size % 2 == 0) points else null
    }

    private fun generatedShapePoints():FloatArray? {
        val tool = pendingShapeTool ?: return null
        val type = ProjectGreasePrimitive.forTool(tool) ?: return null
        val first = pendingShapePoints.firstOrNull() ?: return null
        val last = pendingShapePoints.last()
        // A tap without a drag is not a shape.
        if (first.x == last.x && first.y == last.y) return null
        lastShapeAnchors = (first.x to first.y) to (last.x to last.y)
        return blenderPrimitivePoints(type, listOf(first.x to first.y, last.x to last.y))
    }

    private fun showPrimitivePreview(xy:FloatArray?) {
        if (rendererHandle == 0L) return
        if (xy == null) {
            GPNative.nativeClearPreviewStrokeEglRenderer(rendererHandle)
            return
        }
        val count = xy.size / 2
        val packed = FloatArray(count * 3)
        for (i in 0 until count) {
            packed[i * 3] = xy[i * 2]
            packed[i * 3 + 1] = xy[i * 2 + 1]
            packed[i * 3 + 2] = 1f
        }
        GPNative.nativeSetPreviewStrokeEglRenderer(rendererHandle, packed, materials.thickness)
    }

    /**
     * Commits exactly the previewed Blender geometry, as the primitive operator
     * moves its temporary stroke into the frame. Uses the GP handle, not the
     * EGL renderer handle.
     */
    /** GPENCIL_OT_primitive_* (confirm): the stroke generated from the control points natively. */
    private fun commitPrimitive(type:Int, anchors:List<Pair<Float,Float>>, edges:Int):Boolean {
        if (anchors.size < 2) return false
        val idname = when (type) {
            ProjectGreasePrimitive.LINE -> "GPENCIL_OT_primitive_line"
            ProjectGreasePrimitive.POLYLINE -> "GPENCIL_OT_primitive_polyline"
            ProjectGreasePrimitive.BOX -> "GPENCIL_OT_primitive_box"
            ProjectGreasePrimitive.CIRCLE -> "GPENCIL_OT_primitive_circle"
            else -> "GPENCIL_OT_primitive_curve"
        }
        val props = FloatArray(4 + anchors.size * 2)
        props[0] = type.toFloat(); props[1] = edges.toFloat()
        props[2] = materials.activeMaterial.toFloat(); props[3] = materials.thickness
        anchors.forEachIndexed { i, p -> props[4 + i * 2] = p.first; props[5 + i * 2] = p.second }
        val ok = runOperator(idname, *props)
        if (ok) { selection.selectStroke(native.strokeCount() - 1); animation.refreshFromNative() }
        return ok
    }
    private fun commitPrimitivePoints(xy:FloatArray, cyclic:Boolean):Boolean {
        if (native.handle == 0L || xy.size < 4) return false
        val created = GPNative.nativeCreatePolyline(
            native.handle, xy, xy.size / 2,
            materials.activeMaterial, materials.thickness, cyclic
        )
        if (created) {
            selection.selectStroke(native.strokeCount() - 1)
            history.markEdit(); document.markDirty(); render()
        }
        return created
    }

    private fun finishPolyline():Boolean {
        val vertices = polyline.vertices
        polyline.reset()
        polylineAwaitingPress = false
        showPrimitivePreview(null)
        val ok = commitPrimitive(ProjectGreasePrimitive.POLYLINE, vertices, 0)
        if (!ok) render()
        return ok
    }

    fun endStroke(){
        if (rendererHandle == 0L) return
        if (gizmoActive) { gizmoRelease(); return }
        if (shapeEdit.isActive && (shapeConfirmOnRelease || shapeEdit.dragging >= 0 || shapeAwaitingPress)) {
            // A tap (no move) away from every handle confirms, as a click outside does in gpencil_primitive.c.
            if (shapeAwaitingPress && shapeEdit.dragging < 0) shapeConfirmOnRelease = true
            shapeAwaitingPress = false
            if (shapeConfirmOnRelease) { shapeConfirmOnRelease = false; confirmShape() } else { shapeEdit.release(); showShapePreview() }
            return
        }
        if (tools.activeTool == GreaseTool.BOX_SELECT) {
            val r = boxSelectRect
            boxSelectRect = null; areaStart = null
            onOverlayChanged?.invoke()
            if (r != null) selectBox(minOf(r[0], r[2]), minOf(r[1], r[3]), maxOf(r[0], r[2]), maxOf(r[1], r[3])) else render()
            return
        }
        if (tools.activeTool == GreaseTool.CIRCLE_SELECT) { endCircleBatch(); render(); return }
        if (tools.activeTool == GreaseTool.LASSO) {
            val noose = pendingLassoPoints.toList()
            pendingLassoPoints.clear()
            if (!(lassoPhotos && mode == GreaseMode.DRAW)) photoLasso = null // a stroke lasso drops a waiting photo loop
            if (lassoPhotos && mode == GreaseMode.DRAW) { // the Photo chip only exists in Draw mode

                // the loop is over a photo: it waits for Cut out / Copy out / Erase
                photoLasso = if (noose.size >= 3) FloatArray(noose.size * 2) { i -> if (i % 2 == 0) noose[i / 2].first else noose[i / 2].second } else null
                com.smitnk.projectgrease.CrashLog.event("PHOTO LASSO ${noose.size} points")
                onUiChanged?.invoke(); render(); return
            }
            if (lassoCutInside && mode == GreaseMode.DRAW) {
                // Project Grease's own mode (not Blender's): lasso-select the points inside, then
                // GPENCIL_OT_delete (points), one undo step; the rest of each stroke stays
                autokeyHeld()
                val before = native.strokeCount(); val pointsBefore = native.pointCount()
                history.beginBatch()
                val holed = holdoutLoopOverFills(noose)
                val cut = withFillsLocked {
                    val pick = ProjectGreaseSelect.lasso(ProjectGreaseSelect.OP_SET, ProjectGreaseSelect.MODE_POINT, noose)
                    val picked = pick != null && native.applyEditCommand(pick.id, pick.args)
                    picked && native.selectedPointCount() > 0 && deleteSelectedPoints()
                } || holed
                if (holed) { history.markEdit(); document.markDirty(); render() }
                history.endBatch()
                com.smitnk.projectgrease.CrashLog.event("CUT INSIDE ${noose.size} noose points -> cut=$cut, strokes $before -> ${native.strokeCount()}, points $pointsBefore -> ${native.pointCount()}")
                if (!cut) { runOperator("GPENCIL_OT_select_all", ProjectGreaseSelect.ACTION_DESELECT.toFloat()); render() }
                return
            }
            if (lassoCut && mode == GreaseMode.DRAW) {
                // Cutter (GPENCIL_OT_stroke_cutter, Draw mode): the segment under the lasso is cut out up
                // to the crossings, with points inserted exactly there
                val before = native.strokeCount(); val pointsBefore = native.pointCount()
                val path = FloatArray(1 + noose.size * 2)
                noose.forEachIndexed { i, p -> path[1 + i * 2] = p.first; path[2 + i * 2] = p.second }
                history.beginBatch()
                val holed = holdoutLoopOverFills(noose)
                val cut = withFillsLocked { runOperator("GPENCIL_OT_stroke_cutter", *path) && native.pointCount() != pointsBefore } || holed
                if (holed) { history.markEdit(); document.markDirty(); render() }
                history.endBatch()
                if (cut) selection.clear()
                // which part went: lasso bounds (canvas) and strokes / points before -> after
                com.smitnk.projectgrease.CrashLog.event("CUT ${noose.size} noose points in x %.0f..%.0f y %.0f..%.0f -> cut=$cut, strokes $before -> ${native.strokeCount()}, points $pointsBefore -> ${native.pointCount()}".format(
                    noose.minOfOrNull { it.first } ?: 0f, noose.maxOfOrNull { it.first } ?: 0f, noose.minOfOrNull { it.second } ?: 0f, noose.maxOfOrNull { it.second } ?: 0f))
                if (!cut) render()
                return
            }
            val ok = lassoSelect(noose)
            com.smitnk.projectgrease.CrashLog.event("LASSO ${noose.size} noose points, op $selectOp, select mode $activeSelectMode -> ok=$ok, selected ${native.selectedPointCount()} of ${native.pointCount()} points")
            return
        }
        if (tools.activeTool == GreaseTool.POLYLINE) {
            when (polyline.release(polylineLastX, polylineLastY)) {
                PolylineSession.Release.FINISH -> finishPolyline()
                PolylineSession.Release.CONTINUE -> showPrimitivePreview(
                    blenderPrimitivePoints(ProjectGreasePrimitive.POLYLINE, polyline.previewVertices())
                )
            }
            return
        }
        if (tools.activeTool == GreaseTool.ANNOTATE) {
            if (!annotationEraser && GPNative.nativeAnnotationCommand(native.handle, ANNOT_END, null) != 0) {
                document.markDirty()
            }
            render()
            return
        }
        if (tools.activeTool == GreaseTool.CURVE) {
            if (curveConfirmOnRelease) {
                confirmCurve()
            } else {
                curve.release(curveLastX, curveLastY)
                showCurvePreview()
            }
            return
        }
        val shapeTool = pendingShapeTool
        val finalPoints = generatedShapePoints()
        showPrimitivePreview(null)
        pendingShapePoints.clear()
        pendingShapeTool = null
        val type = shapeTool?.let { ProjectGreasePrimitive.forTool(it) } ?: return
        if (finalPoints != null) {
            // gpencil_primitive.c keeps the shape editable (handles, subdivisions, extrude) until it
            // is confirmed; the shape shows as the preview meanwhile.
            val anchors = lastShapeAnchors
            if (anchors != null && shapeEdit.start(type, anchors.first, anchors.second)) showShapePreview()
            else commitPrimitivePoints(finalPoints, ProjectGreasePrimitive.isCyclic(type))
        }
    }

    /** Hook the touch view sets: clears its own gesture flags (strokeOpen, pointers, move/pinch state). */
    var onCancelGestures: (() -> Unit)? = null
    /** Hook the touch view sets: true while a finger gesture is open on the canvas. */
    var isGestureOpenInView: (() -> Boolean)? = null
    /** True while a tool session, history batch, warp, gizmo drag or finger gesture is open (autosave waits for idle). */
    fun gestureActive(): Boolean =
        sessionTool >= 0 || history.isBatching || warpActive || gizmoDrag >= 0 || transformOpen || fillRunning ||
            eraseGestureChanged || pendingShapeTool != null || pendingLassoPoints.isNotEmpty() || (isGestureOpenInView?.invoke() ?: false)
    /**
     * One place that ends every open gesture before the document is replaced, saved, exported, undone
     * or its surface goes: native tool session (recorded for undo when it changed the document),
     * Kotlin-side stroke/shape state, open history batch, warp (reverted) and gizmo drag.
     */
    fun cancelActiveGestures() {
        stopPlayback()
        runCatching {
            if (warpActive) endWarp(false)
            if (transformOpen) endTransform(cancel = true) // else transformOpen stays true after the native cancel below
            if (eraseGestureChanged || eraseGestureMarks > 0) endErase() // records the part already erased
            if (rendererHandle != 0L && sessionTool >= 0) cancelStroke() // records a changed brush gesture
            else cancelPendingStrokeState()
            // the native session may still be open (hand-over, refused BEGIN): end it and record what it changed
            if (native.handle != 0L && NativeSafe.cancelToolSession(native.handle)) { history.markEdit(); document.markDirty(); render() } // takes the GP handle, not the renderer's
            sessionTool = -1; sessionGestureChanged = false
            gizmoRelease()
            history.endAllBatches()
            onCancelGestures?.invoke()
        }.onFailure { com.smitnk.projectgrease.CrashLog.event("cancelActiveGestures failed: ${it.javaClass.simpleName}: ${it.message}") }
    }
    /** The playhead moved: handles of an open gizmo drag / shape / curve / polyline belong to the old frame. A warp is reverted natively (resyncWarp). */
    private fun cancelFrameBoundSessions() {
        gizmoRelease()
        if (shapeEdit.isActive) cancelShape()
        if (curve.isActive) cancelCurve()
        if (polyline.isActive) { polyline.reset(); polylineAwaitingPress = false; showPrimitivePreview(null); onOverlayChanged?.invoke(); render() }
    }
    private fun cancelPendingStrokeState() {
        pendingShapePoints.clear(); pendingShapeTool = null; pendingLassoPoints.clear()
    }
    fun cancelStroke(){
        endCircleBatch()
        if (rendererHandle != 0L && sessionTool >= 0) {
            toolSamples(sessionTool, FloatArray(0), 0, ToolSession.PHASE_CANCEL)
        }
        pendingShapePoints.clear()
        pendingShapeTool=null
        pendingLassoPoints.clear()
        if (tools.activeTool == GreaseTool.ANNOTATE && !annotationEraser && native.handle != 0L) {
            GPNative.nativeAnnotationCommand(native.handle, ANNOT_CANCEL, null)
        }
        if (tools.activeTool == GreaseTool.CURVE) {
            curveAwaitingPress = false
            curveConfirmOnRelease = false
            curve.cancelGesture()
            showCurvePreview()
        } else if (tools.activeTool == GreaseTool.POLYLINE) {
            polyline.cancelGesture()
            polylineAwaitingPress = false
            showPrimitivePreview(
                blenderPrimitivePoints(ProjectGreasePrimitive.POLYLINE, polyline.previewVertices())
            )
        } else {
            showPrimitivePreview(null)
        }
    }
    fun selectStrokeInLasso(points:List<Pair<Float,Float>>):Boolean = lassoSelect(points)
    /** GPENCIL_OT_select_lasso: mode, select mode, then the path. */
    private fun lassoSelect(points:List<Pair<Float,Float>>):Boolean {
        if (points.size < 3 || points.any { !it.first.isFinite() || !it.second.isFinite() }) return false
        val props = FloatArray(2 + points.size * 2)
        props[0] = selectOp.toFloat(); props[1] = ProjectGreaseSelect.areaMode(activeSelectMode).toFloat()
        points.forEachIndexed { i, p -> props[2 + i * 2] = p.first; props[3 + i * 2] = p.second }
        return runOperator("GPENCIL_OT_select_lasso", *props)
    }

    // ---- Blender 3.6.23 Legacy GP selection (native/blender_gp/project_grease_blender_select.c) ----
    // Point vs. stroke select mode and the eSelectOp used by lasso/box/circle selection.
    // Edit-mode select mode switch (Point / Stroke / Segment); Stroke picks whole strokes as before.
    var selectMode = ProjectGreaseSelect.MODE_STROKE
        private set
    /** Vertex Paint selects by its mask (ts->gpencil_selectmode_vertex: points, whole strokes or
     *  segments), as Blender does in that mode; every other mode by the Edit select mode. */
    val activeSelectMode:Int get() = if (mode != GreaseMode.VERTEX_PAINT) selectMode else when (vertexSelectMask) {
        ToolSession.SELECT_MASK_POINT -> ProjectGreaseSelect.MODE_POINT
        ToolSession.SELECT_MASK_SEGMENT -> ProjectGreaseSelect.MODE_SEGMENT
        else -> ProjectGreaseSelect.MODE_STROKE
    }
    var selectOp = ProjectGreaseSelect.OP_SET
        private set
    fun setSelectMode(value:Int):Boolean {
        if (!ProjectGreaseSelect.isValidSelectMode(value)) return false
        selectMode = value
        pickEntireStrokes = value == ProjectGreaseSelect.MODE_STROKE
        return true
    }
    fun setSelectOp(value:Int):Boolean {
        if (!ProjectGreaseSelect.isValidOp(value)) return false
        selectOp = value
        return true
    }

    /** Runs a native selection command; selection changes are undoable like Blender's operators. */
    private fun runSelectCommand(command:ProjectGreaseSelect.Command?):Boolean {
        if (command == null || native.handle == 0L) return false
        val changed = native.applyEditCommand(command.id, command.args)
        if (changed) {
            history.markEdit()
            document.markDirty()
            render()
        }
        return changed
    }
    fun selectAll(action:Int = ProjectGreaseSelect.ACTION_SELECT) = runOperator("GPENCIL_OT_select_all", action.toFloat())
    fun deselectAll() = selectAll(ProjectGreaseSelect.ACTION_DESELECT)
    fun invertSelection() = selectAll(ProjectGreaseSelect.ACTION_INVERT)
    fun selectLinked() = runOperator("GPENCIL_OT_select_linked")
    fun selectAlternate(unselectEnds:Boolean=false) = runOperator("GPENCIL_OT_select_alternate", if (unselectEnds) 1f else 0f)
    fun selectMore() = runOperator("GPENCIL_OT_select_more")
    fun selectLess() = runOperator("GPENCIL_OT_select_less")
    fun selectLastPoints(onlySelectedStrokes:Boolean=false, extend:Boolean=false) =
        runOperator("GPENCIL_OT_select_last", if (onlySelectedStrokes) 1f else 0f, if (extend) 1f else 0f)
    fun selectBox(x0:Float, y0:Float, x1:Float, y1:Float) =
        runOperator("GPENCIL_OT_select_box", x0, y0, x1, y1, selectOp.toFloat(), ProjectGreaseSelect.areaMode(activeSelectMode).toFloat())
    /** One dab of a circle-select gesture; only the first dab of a SET gesture replaces the selection. */
    fun selectCircleAt(x:Float, y:Float, radius:Float, isFirst:Boolean) =
        runSelectCommand(ProjectGreaseSelect.circle(selectOp, ProjectGreaseSelect.areaMode(activeSelectMode), x, y, radius, isFirst))

    fun fillSelectedStroke():Boolean {
        // every selected stroke (Select All / Lasso select in native), else the last tapped one
        val sel=(0 until native.strokeCount()).filter{GPNative.nativeStrokeSelected(native.handle,it)}
            .ifEmpty{listOf(selection.selectedStroke).filter{it>=0}}
        val ok=sel.isNotEmpty()&&sel.map{native.fillStroke(it)}.all{it}
        if(ok){history.markEdit();document.markDirty();render()}
        return ok
    }

    /** GP_ONION_FADE: ghosts fade with their keyframe distance. */
    fun setOnionFade(enabled:Boolean):Boolean {
        if (native.handle == 0L) return false
        native.applyEditCommand(ProjectGreaseSelect.CMD_ONION_FADE, ProjectGreaseSelect.onionFade(enabled).args)
        onion.setFade(enabled)
        render()
        return true
    }
    /** Per-layer "Use onion skinning" (GP_LAYER_ONIONSKIN). */
    fun layerOnion(index:Int = selectedLayer):Boolean = (native.layerInfo(index)?.getOrNull(3) ?: 1f) != 0f
    fun setLayerOnion(index:Int, enabled:Boolean):Boolean {
        val command = ProjectGreaseSelect.onionLayer(index, enabled) ?: return false
        val ok = native.applyEditCommand(command.id, command.args)
        if (ok) { history.markEdit(); document.markDirty(); render() }
        return ok
    }
    /** The onion overlay settings live in the editor; re-apply them after the document is replaced. */
    /**
     * Re-pushes the overlay settings the native history snapshots also hold (onion skin AND multiframe editing):
     * undo / redo / reset / load / attach revert or default them natively while the Kotlin side (and the UI) keeps its value.
     */
    private fun reapplyOnion() {
        if (native.handle != 0L) native.setMultiframeEditing(multiframeEditing)
        native.setOnionSkin(onion.enabled, onion.beforeFrames, onion.afterFrames, onion.opacity)
        native.applyEditCommand(ProjectGreaseSelect.CMD_ONION_FADE, ProjectGreaseSelect.onionFade(onion.fade).args)
        ProjectGreaseSelect.onionStyle(onion.mode, onion.usePrevColor, onion.useNextColor, onion.prevColor, onion.nextColor)
            ?.let { native.applyEditCommand(it.id, it.args) }
        ProjectGreaseSelect.onionFilter(onion.keyTypeFilter, onion.loop)?.let { native.applyEditCommand(it.id, it.args) }
    }
    /** Onion mode (Relative / Absolute / Selected) and the custom ghost colours before / after. */
    fun setOnionStyle(mode:Int = onion.mode, usePrevColor:Boolean = onion.usePrevColor, useNextColor:Boolean = onion.useNextColor,
                      prevColor:Int = onion.prevColor, nextColor:Int = onion.nextColor):Boolean {
        val command = ProjectGreaseSelect.onionStyle(mode, usePrevColor, useNextColor, prevColor, nextColor) ?: return false
        if (native.handle == 0L || !native.applyEditCommand(command.id, command.args)) return false
        onion.setStyle(mode, usePrevColor, useNextColor, prevColor, nextColor)
        render()
        return true
    }
    // ---- Vertex-group operators on the selection (active group) and layer operators (edit7) ----
    fun assignSelectionToGroup(weight:Float = 1f) = runOperator("GPENCIL_OT_vertex_group_assign", weightPaintGroup.toFloat(), weight)
    fun removeSelectionFromGroup() = runOperator("GPENCIL_OT_vertex_group_remove_from", weightPaintGroup.toFloat())
    fun selectGroupPoints() = runOperator("GPENCIL_OT_vertex_group_select", weightPaintGroup.toFloat())
    fun deselectGroupPoints() = runOperator("GPENCIL_OT_vertex_group_deselect", weightPaintGroup.toFloat())
    fun invertGroupWeights() = runOperator("GPENCIL_OT_vertex_group_invert", weightPaintGroup.toFloat())
    fun normalizeGroupWeights() = runOperator("GPENCIL_OT_vertex_group_normalize", weightPaintGroup.toFloat())
    /** GPENCIL_OT_vertex_group_smooth on the active group. */
    fun smoothGroupWeights(factor:Float = 0.5f, repeat:Int = 1) = runOperator("GPENCIL_OT_vertex_group_smooth", weightPaintGroup.toFloat(), factor, repeat.toFloat())
    /** GPENCIL_OT_vertex_group_normalize_all: each point's weights over all groups sum to 1 (active group kept). */
    fun normalizeAllGroups(lockActive:Boolean = true) = runOperator("GPENCIL_OT_vertex_group_normalize_all", if (lockActive) 1f else 0f, weightPaintGroup.toFloat())
    /** GPENCIL_OT_layer_change: switch to layer [index], or -1 for a new layer. */
    fun changeLayer(index:Int):Boolean = layerOperator("GPENCIL_OT_layer_change", index.toFloat())
    /** GPENCIL_OT_lock_layer: lock and hide the materials the active layer does not use here. */
    fun lockMaterialsUnusedByLayer() = runOperator("GPENCIL_OT_lock_layer")
    /** GPENCIL_OT_recalc_geometry: rebuild every stroke's fill triangles and lengths. */
    fun recalcGeometry() = runOperator("GPENCIL_OT_recalc_geometry")
    /** GPENCIL_OT_stroke_apply_thickness: the layer's thickness change goes into its strokes. */
    fun applyLayerThickness() = runOperator("GPENCIL_OT_stroke_apply_thickness")
    /** GPENCIL_OT_reset_transform_fill: fill texture offset / rotation / scale of the selection back to default. */
    fun resetFillTransform() = runOperator("GPENCIL_OT_reset_transform_fill", 3f)
    /** GPENCIL_OT_interpolate_reverse: delete the interpolated (breakdown) frames around this frame. */
    fun deleteBreakdowns():Boolean { val ok = runOperator("GPENCIL_OT_interpolate_reverse"); if (ok) onUiChanged?.invoke(); return ok }
    /** Merges the active layer into the one below; native makes the lower layer active, so does the editor. */
    /** GPENCIL_OT_layer_merge (Active): the active layer into the one below. */
    fun mergeLayerDown():Boolean = layerOperator("GPENCIL_OT_layer_merge", 0f)
    /** GPENCIL_OT_layer_merge (All): every layer combined into the active one. */
    fun mergeAllLayers():Boolean = layerOperator("GPENCIL_OT_layer_merge", 1f)
    /** Blender's layer operators (project_grease_wm_layer.c); the active layer follows Blender's. */
    private fun layerOperator(idname:String, vararg props:Float):Boolean {
        if (native.handle == 0L) return false
        native.selectLayer(selectedLayer)
        val ok = runOperator(idname, *props)
        if (ok) {
            selectedLayer = native.activeLayer().coerceAtLeast(0)
            animation.refreshFromNative()
            render()
        }
        return ok
    }
    /** GPENCIL_OT_layer_isolate with Affect Visibility: the other layers locked and hidden, again to restore. */
    fun isolateLayer() = runOperator("GPENCIL_OT_layer_isolate", 1f)
    fun lockAllLayers() = runOperator("GPENCIL_OT_lock_all")
    fun unlockAllLayers() = runOperator("GPENCIL_OT_unlock_all")

    /** Outline modifier, baked: each selected open stroke becomes the closed perimeter of its shape. */
    fun outlineSelection(thickness:Int = 2) = runOperator("GPENCIL_OT_stroke_outline", thickness.toFloat(), 8f)

    // ---- Project settings (ProjectSettings.java), saved in the project file under "settings" ----
    var projectSettings = ProjectSettings()
        private set(v) { field = v; runCatching { GPNative.nativeSetSceneRange(v.frameStart, v.frameEnd) } } // Time Offset's scene range
    /** Applies validated settings: canvas size, fps and the timeline end; null or an error message. */
    fun applyProjectSettings(settings:ProjectSettings):String? {
        settings.validate()?.let { return it }
        projectSettings = settings
        document.canvasWidth = settings.width
        document.canvasHeight = settings.height
        animation.setFps(settings.fps)
        animation.setSceneEnd(settings.frameEnd)
        document.markDirty()
        render()
        return null
    }

    // ---- Material textures ----
    private val materialTextures = HashMap<Int, MaterialTexture>()
    private val textureImages = HashMap<Int, Triple<IntArray, Int, Int>>()
    private fun textureKey(slot:Int, fill:Boolean) = slot * 2 + if (fill) 1 else 0
    fun materialTexture(slot:Int = materials.activeMaterial, fill:Boolean):MaterialTexture =
        materialTextures[textureKey(slot, fill)] ?: MaterialTexture()
    /** Texture images whose URI is known but whose pixels are not loaded (after opening a project). */
    fun texturesNeedingImages():List<Triple<Int, Boolean, String>> =
        materialTextures.mapNotNull { (k, t) -> t.uri?.takeIf { textureImages[k] == null && "$k|$it" !in failedTextureUris }?.let { Triple(k / 2, k % 2 == 1, it) } }
    /** (slot, fill, uri) whose image did not decode: not retried on every redraw (the decode runs on the main thread). */
    private val failedTextureUris = HashSet<String>()
    fun markTextureFailed(slot:Int, fill:Boolean, uri:String) {
        failedTextureUris += "${textureKey(slot, fill)}|$uri"
        com.smitnk.projectgrease.CrashLog.event("TEXTURE image of slot $slot (fill=$fill) does not decode: not retried until the project is reopened")
    }
    private class TextureState(val settings: Map<Int, MaterialTexture>, val images: Map<Int, Triple<IntArray, Int, Int>>)
    private fun captureTextures(): Any = TextureState(HashMap(materialTextures), HashMap(textureImages))
    private fun restoreTextures(state: Any?) {
        val t = state as? TextureState ?: return
        if (t.settings == materialTextures && t.images == textureImages) return
        clearTextures()
        materialTextures.putAll(t.settings); textureImages.putAll(t.images)
        if (rendererHandle != 0L) for ((key, img) in textureImages)
            GPNative.nativeSetMaterialTextureEglRenderer(rendererHandle, key / 2, key % 2 == 1, img.first, img.second, img.third)
    }

    /** Sets the texture settings (and, when given, the image as ARGB pixels) of a material slot. */
    fun setMaterialTexture(slot:Int, fill:Boolean, texture:MaterialTexture, argb:IntArray? = null, width:Int = 0, height:Int = 0):Boolean {
        val command = ProjectGreaseSelect.materialTexture(slot, fill, texture.enabled, texture.mix, texture.scaleX, texture.scaleY,
            texture.offsetX, texture.offsetY, texture.angle, texture.pixelSize) ?: return false
        if (native.handle == 0L || !native.applyEditCommand(command.id, command.args)) return false
        val key = textureKey(slot, fill)
        materialTextures[key] = texture
        if (argb != null && width > 0 && height > 0 && argb.size >= width * height) {
            textureImages[key] = Triple(argb, width, height)
            if (rendererHandle != 0L) GPNative.nativeSetMaterialTextureEglRenderer(rendererHandle, slot, fill, argb, width, height)
        }
        history.markEdit()
        document.markDirty()
        render()
        return true
    }
    private fun clearTextures() {
        if (rendererHandle != 0L) for (key in materialTextures.keys + textureImages.keys)
            GPNative.nativeSetMaterialTextureEglRenderer(rendererHandle, key / 2, key % 2 == 1, null, 0, 0)
        materialTextures.clear(); textureImages.clear()
    }
    /** The presenter drops its textures with the surface; send the cached images again. */
    private fun reuploadTextures() {
        if (rendererHandle == 0L) return
        for ((key, img) in textureImages) GPNative.nativeSetMaterialTextureEglRenderer(rendererHandle, key / 2, key % 2 == 1, img.first, img.second, img.third)
    }
    private fun reapplyTextureSettings() {
        for ((key, t) in materialTextures) {
            ProjectGreaseSelect.materialTexture(key / 2, key % 2 == 1, t.enabled, t.mix, t.scaleX, t.scaleY, t.offsetX, t.offsetY, t.angle, t.pixelSize)
                ?.let { native.applyEditCommand(it.id, it.args) }
        }
    }
    private fun texturesJson():org.json.JSONArray = org.json.JSONArray().apply {
        for ((key, t) in materialTextures.toSortedMap()) put(org.json.JSONObject().put("slot", key / 2).put("fill", key % 2 == 1)
            .put("uri", t.uri ?: "").put("enabled", t.enabled).put("mix", t.mix.toDouble()).put("scaleX", t.scaleX.toDouble())
            .put("scaleY", t.scaleY.toDouble()).put("offsetX", t.offsetX.toDouble()).put("offsetY", t.offsetY.toDouble())
            .put("angle", t.angle.toDouble()).put("pixelSize", t.pixelSize.toDouble()))
    }
    private fun loadTexturesJson(array:org.json.JSONArray?) {
        // images already decoded for the same slot and URI are kept (document restored after the
        // surface was recreated); others are dropped and listed by texturesNeedingImages()
        failedTextureUris.clear() // a reopened project tries its images again, once
        val keep = materialTextures.mapNotNull { (k, t) -> textureImages[k]?.let { img -> Triple(k, t.uri, img) } }
        clearTextures()
        if (array == null) return
        for (i in 0 until array.length()) {
            val o = array.optJSONObject(i) ?: continue
            val slot = o.optInt("slot", -1); if (slot < 0) continue
            fun f(k:String, d:Float) = o.optDouble(k, d.toDouble()).toFloat().takeIf { it.isFinite() } ?: d
            materialTextures[textureKey(slot, o.optBoolean("fill", false))] = MaterialTexture(
                o.optString("uri", "").ifBlank { null }, o.optBoolean("enabled", false), f("mix", 0f), f("scaleX", 1f), f("scaleY", 1f),
                f("offsetX", 0f), f("offsetY", 0f), f("angle", 0f), f("pixelSize", 100f))
        }
        for ((k, uri, img) in keep) if (uri != null && materialTextures[k]?.uri == uri) textureImages[k] = img
        reapplyTextureSettings()
        reuploadTextures()
    }

    // ---- Animation export (GIF / PNG sequence): frames start..end of the project settings ----
    /** Renders every frame of the export range offscreen (holds show the previous keyframe) and hands
     *  each to [sink]; the current frame is restored. False when a frame cannot be rendered. */
    fun renderExportFrames(transparent:Boolean, sink:(FrameSequenceExport.Item, IntArray) -> Unit):Boolean {
        if (rendererHandle == 0L || native.handle == 0L) return false
        val s = projectSettings
        val keys = native.frameNumbers().sorted().toIntArray()
        val plan = FrameSequenceExport.plan(keys, s.frameStart.coerceAtLeast(1), s.frameEnd.coerceAtLeast(s.frameStart.coerceAtLeast(1)), document.projectName.ifBlank { "frame" }.replace(Regex("[^A-Za-z0-9_-]"), "_"), "png")
        cancelActiveGestures()
        val original = animation.currentFrame
        GPNative.nativeSetExportBackgroundEglRenderer(rendererHandle, s.background)
        // shortcut: export renders on the UI thread (GL context) and the screen waits; a progress view needs an async encoder
        return com.smitnk.projectgrease.CrashLog.expectBusy { withoutOnion { renderPlan(plan, original, transparent, sink) } }
    }
    /** Onion skin is a viewport overlay (Blender never renders it): off while exporting, then restored. */
    private fun <T> withoutOnion(block: () -> T): T {
        if (!onion.enabled) return block()
        native.setOnionSkin(false, onion.beforeFrames, onion.afterFrames, onion.opacity)
        try { return block() } finally { native.setOnionSkin(true, onion.beforeFrames, onion.afterFrames, onion.opacity) }
    }
    /** A6: gives the engine's unused pooled render targets back (export-sized ones after an export; all in the background). */
    fun trimGpuMemory(all:Boolean):Int = if (rendererHandle == 0L) 0 else GPNative.nativeTrimMemoryEglRenderer(rendererHandle, all)

    private fun renderPlan(plan: List<FrameSequenceExport.Item>, original: Int, transparent: Boolean, sink:(FrameSequenceExport.Item, IntArray) -> Unit): Boolean {
        val s = projectSettings
        var ok = true
        val step = s.frameStep.coerceIn(1, 100)
        var held: IntArray? = null
        try {
        for ((index, item) in plan.withIndex()) {
            // Frame Step: every Nth frame is rendered and held for the frames in between
            if (step > 1 && index % step != 0 && held != null) { sink(item, held.copyOf()); continue }
            native.selectFrameOrHold(item.frame)
            animation.setFrame(item.frame); syncRotoscope(blocking = true) // video layers: this frame's picture
            val px = GPNative.nativeRenderCanvasPixelsEglRenderer(rendererHandle, document.canvasWidth, document.canvasHeight, transparent || s.transparentBackground)
            if (px == null || px.size != document.canvasWidth * document.canvasHeight) { ok = false; break }
            if (!(transparent || s.transparentBackground)) {
                // composite over the project background colour
                val bg = s.background
                for (i in px.indices) px[i] = over(px[i], bg)
            }
            held = px.copyOf()
            sink(item, px)
        }
        } finally {
            // an encoder or sink failure must not leave the native document on another frame
            if (!animation.setFrame(original)) restoreLayerAndFrame(native.activeLayer().takeIf { it >= 0 } ?: selectedLayer, original)
            render()
            trimGpuMemory(false)
        }
        com.smitnk.projectgrease.CrashLog.event("EXPORT frames done ok=$ok: back on frame $original, ${native.strokeCount()} strokes, ${native.layerCount()} layers, " +
            GPNative.nativeLastFrameInfo(rendererHandle))
        return ok
    }
    private fun over(fg:Int, bg:Int):Int {
        val a = (fg ushr 24) and 255
        if (a == 255) return fg
        fun ch(s:Int) = (((fg ushr s) and 255) * a + ((bg ushr s) and 255) * (255 - a)) / 255
        return (0xFF shl 24) or (ch(16) shl 16) or (ch(8) shl 8) or ch(0)
    }
    fun setOnionSkin(enabled:Boolean,before:Int=2,after:Int=2,opacity:Float=0.35f):Boolean {
        val ok = native.setOnionSkin(enabled,before,after,opacity)
        if (ok) { if (enabled != onion.enabled) onion.toggle(); onion.setBefore(before); onion.setAfter(after); onion.setOpacity(opacity); render() }
        return ok
    }
    /** Vector pages (SVG/PDF export) for [frames]; the layer/frame selection is restored afterwards. */
    /** Layer names in document order (export dialog layer filter). */
    fun exportLayerNames():List<String> {
        if (native.handle == 0L) return emptyList()
        val adapter = NativeDocumentAdapter(native)
        return (0 until adapter.layerCount()).map { adapter.layerRecord(it)?.name?.ifBlank { "Layer ${it + 1}" } ?: "Layer ${it + 1}" }
    }
    /**
     * Puts the layer AND the frame the user was on back after save/export moved them. selectLayer leaves the
     * native frame unset, so the frame must be selected again, and the result must be checked: a failed
     * restore used to leave drawing dead until the user scrubbed.
     */
    private fun restoreLayerAndFrame(layer:Int, frame:Int) {
        if (native.handle == 0L || native.layerCount() <= 0) return
        runCatching {
            native.selectLayer(layer.coerceIn(0, native.layerCount() - 1))
            if (!animation.setFrame(frame)) {
                // the playhead is before this layer's first key: use the first key rather than leave no frame
                val first = native.frameNumbers().minOrNull()
                if (first == null || !animation.setFrame(first)) animation.initialize()
                com.smitnk.projectgrease.CrashLog.event("RESTORE frame $frame not selectable; now on ${animation.currentFrame}")
            }
        }.onFailure { com.smitnk.projectgrease.CrashLog.event("RESTORE failed: ${it.javaClass.simpleName}: ${it.message}") }
    }
    fun exportPages(frames:List<Int>, includeAnnotations:Boolean = false, options:VectorExportOptions = VectorExportOptions()):List<VectorPage> {
        if (native.handle == 0L || frames.isEmpty()) return emptyList()
        cancelActiveGestures()
        // Restore the layer edits go to (the native active layer), not a possibly stale index.
        val originalLayer = native.activeLayer().takeIf { it >= 0 } ?: selectedLayer
        selectedLayer = originalLayer
        val originalFrame = animation.currentFrame
        var pages: List<VectorPage>
        try {
            pages = VectorExport.pages(NativeDocumentAdapter(native), document.canvasWidth, document.canvasHeight, frames, options)
        } finally {
            restoreLayerAndFrame(originalLayer, originalFrame)
            render()
        }
        if (includeAnnotations) {
            val dump = annotationDump()
            val style = annotationStyle()
            pages = pages.map { page ->
                val notes = AnnotationData.exportLayer(dump, style, page.frame)
                if (notes == null) page else VectorPage(page.frame, page.width, page.height, page.layers + notes, page.clip)
            }
        }
        return pages
    }

    fun saveDocumentJson():String? = saveDocumentTree()?.toString()

    /** The document as a JSON tree; turning it into text is slow for big projects, so autosave does that off the UI thread. */
    fun saveDocumentTree():org.json.JSONObject? {
        if (native.handle == 0L) return null
        cancelActiveGestures()
        // Restore the layer edits go to (the native active layer), not a possibly stale index.
        val originalLayer = native.activeLayer().takeIf { it >= 0 } ?: selectedLayer
        selectedLayer = originalLayer
        val originalFrame = animation.currentFrame
        val obj = try {
            ProjectDocumentCodec.encodeTree(
                NativeDocumentAdapter(native),
                document.canvasWidth, document.canvasHeight, animation.fps, originalFrame, animation.sceneEnd,
                animation.timeline
            )
        } finally {
            restoreLayerAndFrame(originalLayer, originalFrame)
            render()
        }
        // Project settings, material textures and annotations have their own keys (older files have none).
        // one section failing (a NaN in a photo's geometry) must not drop the sections after it
        fun section(name:String, block:()->Unit) = runCatching(block).onFailure {
            com.smitnk.projectgrease.CrashLog.event("save: section $name skipped: ${it.javaClass.simpleName}: ${it.message}")
        }
        section("settings") { obj.put("settings", org.json.JSONObject(projectSettings.toJson())) }
        section("textures") { if (materialTextures.isNotEmpty()) obj.put("textures", texturesJson()) }
        section("references") {
            references.firstOrNull { !it.isEmpty }?.let { obj.put("rotoscope", it.toJson()) } // older readers
            references.filter { !it.isEmpty }.takeIf { it.isNotEmpty() }?.let { l -> obj.put("references", org.json.JSONArray(l.map { it.toJson() })) }
        }
        section("audio") {
            if (audioStrips.isNotEmpty()) obj.put("audio", AudioStrip.listToJson(audioStrips))
            if (lockedAudioTracks.isNotEmpty()) obj.put("audioLocked", org.json.JSONArray(lockedAudioTracks.toList()))
        }
        section("annotations") { AnnotationData.toJson(annotationDump(), annotationStyle())?.let { obj.put("annotations", it) } }
        return obj
    }

    fun loadDocumentJson(raw:String):Boolean {
        if (native.handle == 0L) return false
        val parsed = ProjectDocumentCodec.parse(raw) ?: return false
        cancelActiveGestures()
        if (!GPNative.nativeResetDocumentEgl(rendererHandle)) return false
        gizmo = null
        reapplyOnion()
        document.canvasWidth = (parsed.width ?: document.canvasWidth).coerceAtLeast(1)
        document.canvasHeight = (parsed.height ?: document.canvasHeight).coerceAtLeast(1)
        animation.setFps((parsed.fps ?: animation.fps).coerceIn(1,120))
        animation.setSceneEnd(parsed.frameEnd)
        animation.restoreTimeline(parsed.timeline)
        if (!ProjectDocumentCodec.restore(parsed, NativeDocumentAdapter(native), brushes.size)) {
            // the native document was already reset above: the old history and dirty state no longer describe it
            history.reset(); document.markDirty(); render()
            return false
        }
        val rawJson = runCatching { org.json.JSONObject(raw) }.getOrNull()
        // "settings": older files use defaults with the file's canvas size, fps and end frame
        projectSettings = rawJson?.optJSONObject("settings")?.let { ProjectSettings.fromJson(it.toString()) }
            ?: ProjectSettings().apply {
                width = document.canvasWidth; height = document.canvasHeight; fps = animation.fps
                if (parsed.frameEnd > 0) frameEnd = parsed.frameEnd
            }
        if (projectSettings.validate() == null) {
            document.canvasWidth = projectSettings.width; document.canvasHeight = projectSettings.height
            animation.setFps(projectSettings.fps); animation.setSceneEnd(projectSettings.frameEnd)
        }
        loadTexturesJson(rawJson?.optJSONArray("textures"))
        references.clear(); activeReference = 0; rotoscopeShown.clear(); rotoscopeFailed.clear()
        audioStrips.clear(); audioStrips.addAll(AudioStrip.listFromJson(rawJson?.optJSONArray("audio")))
        audioPlayback?.sync(audioStrips, false, animation.currentFrame, animation.fps) // the old project's sounds stop
        lockedAudioTracks.clear(); rawJson?.optJSONArray("audioLocked")?.let { a -> for (i in 0 until a.length()) lockedAudioTracks.add(a.optInt(i)) }
        val refs = rawJson?.optJSONArray("references")
        if (refs != null) for (i in 0 until refs.length()) references.add(Rotoscope().also { it.fromJson(refs.optJSONObject(i)) })
        else references.add(Rotoscope().also { it.fromJson(rawJson?.optJSONObject("rotoscope")) })
        if (references.isEmpty()) references.add(Rotoscope())
        val notes = AnnotationData.fromJson(runCatching { org.json.JSONObject(raw).optJSONObject("annotations") }.getOrNull())
        if (notes != null) {
            notes.style?.let { GPNative.nativeAnnotationCommand(native.handle, ANNOT_SET_STYLE, it) }
            GPNative.nativeAnnotationLoad(native.handle, notes.dump)
        }
        native.activeLayer().takeIf { it >= 0 }?.let { selectedLayer = it }
        // an armature-only document has no layers, but still starts with a clean history, saved state and view
        if (parsed.layers != null) {
            syncActiveMaterial(parsed.materials.firstOrNull())
            val targetFrame = parsed.frame.coerceAtLeast(1)
            native.selectFrameOrHold(targetFrame)
            animation.setFrame(targetFrame)
        }
        history.reset()
        document.markSaved()
        render()
        return true
    }

    /** Brings the palette UI state in line with the loaded material 0 (the editor's active material). */
    private fun syncActiveMaterial(material:MaterialRecord?) {
        materials.select(0)
        if (material == null) return
        syncMaterialUi(material)
    }
    private fun syncMaterialUi(material:MaterialRecord) {
        val s = material.stroke
        fun channel(v:Float) = (v.coerceIn(0f,1f) * 255f + 0.5f).toInt()
        materials.setColor((channel(s[3]) shl 24) or (channel(s[0]) shl 16) or (channel(s[1]) shl 8) or channel(s[2]))
        materials.setFillEnabled(material.fillEnabled)
        pushMaterialColor()
    }

    /** Layer state as the native document holds it; null when there is no such layer. */
    fun layerState(index:Int = selectedLayer):LayerRecord? = NativeDocumentAdapter(native).layerRecord(index)

    // ---- Layer masks (the layer is drawn only where its mask layers have coverage) ----
    fun layerName(index:Int):String = native.layerName(index) ?: ("Layer "+(index+1))
    fun layerMasks(layer:Int = selectedLayer):List<MaskRecord> = NativeDocumentAdapter(native).layerMasks(layer)
    fun layerUsesMask(layer:Int = selectedLayer):Boolean = native.layerUseMask(layer)
    private fun maskChanged(ok:Boolean):Boolean {
        if(ok){history.markEdit();document.markDirty();render()}
        return ok
    }
    fun setLayerUsesMask(enabled:Boolean, layer:Int = selectedLayer) = maskChanged(native.setLayerUseMask(layer, enabled))
    fun addLayerMask(maskLayer:Int, layer:Int = selectedLayer):Boolean {
        if (layer == selectedLayer) {
            // GPENCIL_OT_layer_mask_add on the active layer; the mask switch in the same undo step
            history.beginBatch()
            val ok = runOperator("GPENCIL_OT_layer_mask_add", maskLayer.toFloat())
            if (ok && !native.layerUseMask(layer)) { native.setLayerUseMask(layer, true); history.markEdit(); render() }
            history.endBatch()
            return ok
        }
        val ok = native.maskAdd(layer, maskLayer)
        // Adding a first mask turns the mask on, as picking a mask layer in Blender's UI does.
        if (ok && !native.layerUseMask(layer)) native.setLayerUseMask(layer, true)
        return maskChanged(ok)
    }
    fun removeLayerMask(index:Int, layer:Int = selectedLayer) =
        if (layer == selectedLayer) runOperator("GPENCIL_OT_layer_mask_remove", index.toFloat())
        else maskChanged(native.maskRemove(layer, index))
    /** GPENCIL_OT_layer_mask_move: the active layer's mask `index` one place up (-1) or down (1). */
    fun moveLayerMask(index:Int, direction:Int) = runOperator("GPENCIL_OT_layer_mask_move", index.toFloat(), direction.toFloat())
    fun setLayerMaskFlags(index:Int, hidden:Boolean, inverted:Boolean, layer:Int = selectedLayer) =
        maskChanged(native.maskSetFlags(layer, index, (if (hidden) 1 else 0) or (if (inverted) 2 else 0)))

    fun setMultiframeEditing(enabled:Boolean):Boolean {
        val ok=native.setMultiframeEditing(enabled)
        if(ok){ multiframeEditing=enabled; render() }
        return ok
    }
    // Fill tool options (Blender fill brush): leak size (0 = Blender's ceil(3 x precision)),
    // dilate (negative contracts), boundary source.
    var fillLeak = 0; private set
    var fillDilate = 1; private set
    var fillBoundary = FILL_BOUNDARY_ALL; private set
    /** Fill "Extend Lines" (brush fill_extend_fac, Blender default 0). */
    var fillExtend = 0f; private set
    fun setFillExtend(value:Float) { fillExtend = if (value.isFinite()) value.coerceIn(0f, 10f) else 0f }
    /** Fill "Precision" (brush fill_factor, Blender default 1, range 0.05..8). */
    var fillPrecision = 1f; private set
    /** Extend Lines "Collide" (GP_BRUSH_FILL_STROKE_COLLIDE): only extensions that hit a stroke close gaps. */
    var fillCollide = false; private set
    /** Blender's fill brush: Extend Lines (0) or Radius (1) gap closing, which layers bound the
     *  fill (GP_FILL_GPLMODE_*: 0 visible, 1 active, 2 all above, 3 all below, 4 above, 5 below) and
     *  whether the help lines show while the Fill tool is on (Show Lines). */
    var fillExtendMode = 0; private set
    var fillLayerMode = 0; private set
    var fillShowLines by androidx.compose.runtime.mutableStateOf(true)
    fun setFillModes(extendMode:Int = fillExtendMode, layerMode:Int = fillLayerMode) {
        fillExtendMode = if (extendMode == 1) 1 else 0; fillLayerMode = layerMode.coerceIn(0, 5); render()
    }
    /** The help lines shown with the Fill tool: [segments, circles, ...] (see GPNative.nativeFillHelpLines). */
    fun fillHelpLines():FloatArray? {
        if (native.handle == 0L || !fillShowLines || fillExtend <= 0f || tools.activeTool != GreaseTool.FILL) return null
        return GPNative.nativeFillHelpLines(native.handle, fillExtend, fillExtendMode, fillCollide, fillLayerMode,
            screenPxPerUnit.coerceAtLeast(1e-3f), document.canvasWidth.toFloat(), document.canvasHeight.toFloat())
    }
    fun setFillPrecision(value:Float = fillPrecision, collide:Boolean = fillCollide) {
        fillPrecision = if (value.isFinite()) value.coerceIn(0.05f, 8f) else 1f
        fillCollide = collide
    }
    fun setFillOptions(leak:Int = fillLeak, dilate:Int = fillDilate, boundary:Int = fillBoundary) {
        fillLeak = leak.coerceIn(0, 100)
        fillDilate = dilate.coerceIn(-40, 40)
        fillBoundary = boundary.coerceIn(FILL_BOUNDARY_ALL, FILL_BOUNDARY_EDIT_LINES)
    }
    /** The Fill tool's material (Blender pins a fill material on the Fill brush): a fill-only slot
     *  named "Fill" in the current colour, found or made. Turning fill on for the active material
     *  instead filled every line drawn with it (open strokes too) and gave the fill a black outline. */
    fun fillMaterialSlot():Int? {
        val c = colorToFloats(materials.colorArgb)
        val count = native.materialCount()
        for (i in 0 until count) {
            val m = native.materialInfo(i) ?: continue
            if (native.materialName(i)?.startsWith("Fill") == true && m.size >= 10 && m[9] > 0.5f &&
                (0..2).all { kotlin.math.abs(m[4 + it] - c[it]) < 0.01f }) return i
        }
        if (!native.createMaterial()) return null
        val rgba = floatArrayOf(c[0], c[1], c[2], 1f)
        native.setMaterialColors(count, rgba, rgba)
        native.setMaterialFillEnabled(count, true)
        native.setMaterialStrokeEnabled(count, false)
        native.setMaterialName(count, "Fill " + String.format("#%06X", materials.colorArgb and 0xFFFFFF))
        return count
    }

    /** uptimeMillis when the last fill finished: taps made while it ran are dropped (each would
     *  start another full-screen fill and the waits add up to a freeze). */
    var lastFillEndMs = 0L
        private set
    /** [cx], [cy]: the tap in canvas units, for recolouring a fill already there when no new area is found. */
    fun fillAt(x: Float, y: Float, cx: Float = Float.NaN, cy: Float = Float.NaN): Boolean {
        if (rendererHandle == 0L || !activeLayerEditable()) return false
        if (fillRunning) return false // one fill at a time; a dropped tap must not create a material slot or change options
        stopPlayback() // the fill commits to the current frame: it must not move on
        GPNative.nativeSetFillOptionsEglRenderer(rendererHandle, fillLeak, fillDilate, fillBoundary)
        GPNative.nativeSetFillExtendEglRenderer(rendererHandle, fillExtend)
        GPNative.nativeSetFillModesEglRenderer(rendererHandle, fillExtendMode, fillLayerMode)
        GPNative.nativeSetFillPrecisionEglRenderer(rendererHandle, (fillPrecision / uiScale.coerceAtLeast(1f)).coerceAtLeast(0.05f), fillCollide) // Blender resolution at UI scale 1: the precision is per UI pixel
        // the fill's material slot is made when the result is committed (a failed capture or a stale result must not leak one)
        // Blender's fill boundary search runs on a worker: only the mask capture (GL) and the stroke
        // commit hold the screen, so a tap no longer freezes it for half a second.
        val t0 = System.nanoTime()
        val handle = rendererHandle
        if (!GPNative.nativeFillCaptureEglRenderer(handle, x.toInt(), y.toInt())) {
            com.smitnk.projectgrease.CrashLog.event("FILL at %.0f,%.0f: capture failed".format(x, y))
            return false
        }
        val captureMs = (System.nanoTime() - t0) / 1_000_000
        fillRunning = true
        val thickness = materials.thickness
        val generation = rendererGeneration
        // the fill belongs to this frame / layer / document state: a result for another one is dropped
        val capFrame = animation.currentFrame
        val capLayer = native.activeLayer()
        val capRevision = document.revision
        fillFuture = try { fillWorker.submit(Runnable {
            val t1 = System.nanoTime()
            var found = false
            try { found = GPNative.nativeFillComputeEglRenderer(handle) }
            catch (t: Throwable) { com.smitnk.projectgrease.CrashLog.event("FILL compute failed: ${t.javaClass.simpleName}: ${t.message}") }
            val computeMs = (System.nanoTime() - t1) / 1_000_000
            mainHandler.post {
                // checked before clearing fillRunning: a stale callback must not clear the flag of a newer fill (detach clears it)
                if (handle != rendererHandle || generation != rendererGeneration) return@post // the renderer is gone or replaced
                fillRunning = false
                val stale = found && (animation.currentFrame != capFrame || native.activeLayer() != capLayer || document.revision != capRevision)
                if (stale) {
                    com.smitnk.projectgrease.CrashLog.event("FILL dropped: the drawing changed during the fill (frame $capFrame -> ${animation.currentFrame}, layer $capLayer -> ${native.activeLayer()}, revision $capRevision -> ${document.revision})")
                    lastFillEndMs = android.os.SystemClock.uptimeMillis()
                    NativeSafe.fillDiscard(handle) // frees the native capture / job
                    onMessage?.invoke("Fill cancelled: the drawing changed while it was working")
                    render()
                    return@post
                }
                val slot = fillMaterialSlot()
                if (slot == null) { NativeSafe.fillDiscard(handle); lastFillEndMs = android.os.SystemClock.uptimeMillis(); render(); return@post }
                val ok = found && GPNative.nativeFillCommitEglRenderer(handle, slot, thickness)
                if (!ok) NativeSafe.fillDiscard(handle) // nothing committed: free the capture / job natively
                noteIfSlow("fill ok=$ok", t0, t0)
                com.smitnk.projectgrease.CrashLog.event("FILL at %.0f,%.0f slot $slot -> ok=$ok in ${(System.nanoTime() - t0) / 1_000_000} ms (capture $captureMs ms, outline $computeMs ms in the background)".format(x, y))
                lastFillEndMs = android.os.SystemClock.uptimeMillis()
                // Blender's fill sees an existing fill as boundary: tapping one again failed every time.
                // Like a paint bucket, it now takes the new colour instead.
                val recoloured = !ok && cx.isFinite() && recolorFillAt(cx, cy, slot)
                if (!ok && !recoloured) onMessage?.invoke("Fill works inside a closed shape: tap inside one, or close the gap")
                if (recoloured) { history.markEdit(); document.markDirty() }
                if (ok) { history.markEdit(); document.markDirty() }
                render()
            }
        }) } catch (e: java.util.concurrent.RejectedExecutionException) { fillRunning = false; null }
        return true
    }
    private var fillRunning = false
    private var fillFuture: java.util.concurrent.Future<*>? = null
    /** Waits for a running fill compute so the native renderer is never destroyed under it. */
    fun quiesceFill() {
        fillFuture?.let { runCatching { it.get(5, java.util.concurrent.TimeUnit.SECONDS) } }
        fillFuture = null
        fillRunning = false
    }
    /** The topmost fill-only stroke (a Fill material) around canvas (x, y) gets material [slot]
     *  (GPENCIL_OT_stroke_change_color on just that stroke); false when the tap is on none. */
    private fun recolorFillAt(x: Float, y: Float, slot: Int): Boolean {
        var hit = -1
        for (i in native.strokeCount() - 1 downTo 0) {
            val info = native.strokeInfo(i) ?: continue
            val mat = info[0].toInt()
            if (mat == slot || native.materialName(mat)?.startsWith("Fill") != true) continue
            val xs = ArrayList<Float>(); val ys = ArrayList<Float>()
            var k = 0
            while (k < 20000) { val p = native.getPoint(i, k) ?: break; xs.add(p[0]); ys.add(p[1]); k++ }
            if (xs.size >= 3 && pointInPolygon(x, y, xs, ys)) { hit = i; break }
        }
        if (hit < 0) return false
        GPNative.nativeClearSelection(native.handle)
        if (!native.selectStroke(hit)) return false
        val r = GPNative.nativeOperatorCall(native.handle, "GPENCIL_OT_stroke_change_color", animation.currentFrame, slot + 1, FloatArray(0))
        GPNative.nativeClearSelection(native.handle)
        val ok = (r and 0xff) and 4 != 0
        com.smitnk.projectgrease.CrashLog.event("FILL recolour stroke $hit to slot $slot -> $ok")
        return ok
    }
    /** Strokes of this frame that show a fill (index, outline x, outline y). */
    private fun filledStrokes(): List<Triple<Int, List<Float>, List<Float>>> {
        val out = ArrayList<Triple<Int, List<Float>, List<Float>>>()
        for (i in 0 until native.strokeCount()) {
            val mat = native.strokeInfo(i)?.get(0)?.toInt() ?: continue
            if ((native.materialInfo(mat)?.getOrNull(9) ?: 0f) <= 0.5f) continue
            if (materialRecord(mat)?.let { it.locked || !it.visible } == true) continue // as withFillsLocked: locked / hidden materials are not edited
            val xs = ArrayList<Float>(); val ys = ArrayList<Float>()
            var k = 0
            while (k < 20000) { val p = native.getPoint(i, k) ?: break; xs.add(p[0]); ys.add(p[1]); k++ }
            if (k == 20000 && native.getPoint(i, k) != null) continue // over the read cap: reshaping the truncated outline would lose the rest
            if (xs.size >= 3) out.add(Triple(i, xs, ys))
        }
        return out
    }
    /**
     * Fills cut with the lasso. Blender's cutter and point delete reshape a fill along straight lines,
     * and the earlier hole (an invisible holdout loop) left the cut part there, invisible but still
     * selectable. Now each fill the loop touches is redrawn without the loop's area: its fill is
     * rasterized, the loop is cleared out, and the traced outline(s) (holes kept, see withHolesJoined)
     * replace it in place, same material and colour, same draw order. The fills are then locked for
     * the Blender operator (withFillsLocked) so it only cuts lines.
     */
    private fun holdoutLoopOverFills(noose: List<Pair<Float, Float>>): Boolean {
        if (noose.size < 3 || !activeLayerEditable()) return false
        val lx = noose.map { it.first }; val ly = noose.map { it.second }
        val loop = android.graphics.Path().apply { moveTo(lx[0], ly[0]); for (k in 1 until lx.size) lineTo(lx[k], ly[k]); close() }
        val clear = android.graphics.Paint().apply { isAntiAlias = false; xfermode = android.graphics.PorterDuffXfermode(android.graphics.PorterDuff.Mode.CLEAR) }
        val changed = reshapeFills({ xs, ys -> xs.indices.any { pointInPolygon(xs[it], ys[it], lx, ly) } || noose.any { pointInPolygon(it.first, it.second, xs, ys) } }) { it.drawPath(loop, clear) }
        com.smitnk.projectgrease.CrashLog.event("CUT fills: reshaped=$changed")
        return changed
    }
    /**
     * Pixel eraser on fills, made real at the end of the gesture: the fills under the eraser path
     * (x, y, radius triples) get the path cut out of their geometry (as the lasso does), and the
     * gesture's live holdout marks are removed, so nothing invisible stays behind for the lasso.
     */
    private fun erasePathFromFills(path: FloatArray): Boolean {
        if (path.size < 3) return false
        val n = path.size / 3
        val clear = android.graphics.Paint().apply { isAntiAlias = false; style = android.graphics.Paint.Style.STROKE; strokeCap = android.graphics.Paint.Cap.ROUND; strokeJoin = android.graphics.Paint.Join.ROUND; xfermode = android.graphics.PorterDuffXfermode(android.graphics.PorterDuff.Mode.CLEAR) }
        val dot = android.graphics.Paint().apply { isAntiAlias = false; xfermode = clear.xfermode }
        val area = floatArrayOf(Float.MAX_VALUE, Float.MAX_VALUE, -Float.MAX_VALUE, -Float.MAX_VALUE)
        var radius = 0f
        for (k in 0 until n) {
            area[0] = minOf(area[0], path[3 * k]); area[1] = minOf(area[1], path[3 * k + 1])
            area[2] = maxOf(area[2], path[3 * k]); area[3] = maxOf(area[3], path[3 * k + 1])
            radius = maxOf(radius, path[3 * k + 2])
        }
        area[0] -= radius; area[1] -= radius; area[2] += radius; area[3] += radius
        return reshapeFills({ xs, ys ->
            (0 until n).any { k ->
                val x = path[3 * k]; val y = path[3 * k + 1]; val r = path[3 * k + 2]
                pointInPolygon(x, y, xs, ys) || xs.indices.any { (xs[it] - x) * (xs[it] - x) + (ys[it] - y) * (ys[it] - y) <= r * r }
            }
        }, area, radius) { c ->
            for (k in 0 until n) {
                c.drawCircle(path[3 * k], path[3 * k + 1], path[3 * k + 2], dot)
                if (k > 0) { clear.strokeWidth = path[3 * k + 2] * 2f; c.drawLine(path[3 * k - 3], path[3 * k - 2], path[3 * k], path[3 * k + 1], clear) }
            }
        }
    }
    /** Redraws each fill [touches] accepts with [cut] cleared out of it, in place (see holdoutLoopOverFills).
     *  [area] (minX, minY, maxX, maxY), when given, skips fills whose bounds miss it; the mask covers each
     *  fill's bounds plus [radius] (clipped to the canvas, as the full-canvas mask was) instead of the canvas. */
    private fun reshapeFills(touches: (List<Float>, List<Float>) -> Boolean, area: FloatArray? = null, radius: Float = 0f, cut: (android.graphics.Canvas) -> Unit): Boolean {
        val w = document.canvasWidth; val h = document.canvasHeight
        val fill = android.graphics.Paint().apply { isAntiAlias = false; style = android.graphics.Paint.Style.FILL }
        var changed = false
        // from the top down, so the indices below stay valid while strokes are replaced
        for ((i, xs, ys) in filledStrokes().asReversed()) {
            val name = native.strokeInfo(i)?.let { native.materialName(it[0].toInt()) }
            if (name == HOLDOUT_MATERIAL || name == CUTTER_MATERIAL) continue
            val minX = xs.min(); val minY = ys.min(); val maxX = xs.max(); val maxY = ys.max()
            if (area != null && (maxX < area[0] || minX > area[2] || maxY < area[1] || minY > area[3])) continue
            if (!touches(xs, ys)) continue
            val info = native.strokeInfo(i)?.copyOf(11) ?: continue
            info[2] = 1f // cyclic
            val p0 = native.getPoint(i, 0) ?: continue
            val c0 = GPNative.nativeGetPointColor(native.handle, i, 0) ?: FloatArray(4)
            // integer offset: the cropped mask rasterizes exactly the pixels the full-canvas one did
            val left = kotlin.math.floor(minX - radius - 2f).toInt().coerceIn(0, w - 1); val top = kotlin.math.floor(minY - radius - 2f).toInt().coerceIn(0, h - 1)
            val bw = (kotlin.math.ceil(maxX + radius + 2f).toInt().coerceAtMost(w) - left).coerceAtLeast(1)
            val bh = (kotlin.math.ceil(maxY + radius + 2f).toInt().coerceAtMost(h) - top).coerceAtLeast(1)
            val bmp = android.graphics.Bitmap.createBitmap(bw, bh, android.graphics.Bitmap.Config.ALPHA_8)
            val canvas = android.graphics.Canvas(bmp)
            canvas.translate(-left.toFloat(), -top.toFloat())
            canvas.drawPath(android.graphics.Path().apply { moveTo(xs[0], ys[0]); for (k in 1 until xs.size) lineTo(xs[k], ys[k]); close() }, fill)
            cut(canvas)
            val alpha = java.nio.ByteBuffer.allocate(bmp.rowBytes * bh); bmp.copyPixelsToBuffer(alpha); bmp.recycle()
            val stride = alpha.capacity() / bh
            val outlines = withHolesJoined(ImageTrace.trace(BooleanArray(bw * bh) { alpha.get(it / bw * stride + it % bw).toInt() != 0 }, bw, bh, 0.75f, 3))
            if (!native.deleteStroke(i)) continue
            var at = i
            for (o in outlines) {
                val n = o.size
                val pts = FloatArray(n * 6); val colors = FloatArray(n * 4)
                for (k in 0 until n) {
                    pts[6 * k] = o[k][0] + left; pts[6 * k + 1] = o[k][1] + top; pts[6 * k + 2] = p0[2]
                    pts[6 * k + 3] = p0.getOrElse(3) { 1f }; pts[6 * k + 4] = p0.getOrElse(4) { 1f }
                    for (c in 0 until 4) colors[4 * k + c] = c0.getOrElse(c) { 0f }
                }
                if (native.addStroke(pts, n, info, colors)) { GPNative.nativeMoveStroke(native.handle, native.strokeCount() - 1, at); at++ }
            }
            changed = true
        }
        if (changed) render()
        return changed
    }
    /** Runs [block] with every fill material (with [fills]) and the eraser / lasso holdouts locked (Blender's
     *  select, cutter and delete skip locked materials), then unlocks them. */
    private fun <T> withFillsLocked(fills: Boolean = true, block: () -> T): T {
        val locked = ArrayList<Int>()
        for (i in 0 until native.materialCount()) {
            val r = materialRecord(i) ?: continue
            val name = native.materialName(i)
            val holdout = name == HOLDOUT_MATERIAL || name == CUTTER_MATERIAL
            if (!r.locked && (holdout || (fills && (native.materialInfo(i)?.getOrNull(9) ?: 0f) > 0.5f))) {
                ProjectGreaseSelect.materialFlags(i, true, !r.visible).let { native.applyEditCommand(it.id, it.args) }; locked.add(i)
            }
        }
        try { return block() } finally {
            for (i in locked) materialRecord(i)?.let { r -> ProjectGreaseSelect.materialFlags(i, false, !r.visible).let { native.applyEditCommand(it.id, it.args) } }
        }
    }
    private fun pointInPolygon(x: Float, y: Float, xs: List<Float>, ys: List<Float>): Boolean {
        var inside = false; var j = xs.size - 1
        for (i in xs.indices) {
            if ((ys[i] > y) != (ys[j] > y) && x < (xs[j] - xs[i]) * (y - ys[i]) / (ys[j] - ys[i]) + xs[i]) inside = !inside
            j = i
        }
        return inside
    }
    private val fillWorker = java.util.concurrent.Executors.newSingleThreadExecutor()
    private val mainHandler = android.os.Handler(android.os.Looper.getMainLooper())

    fun applySelectedModifier(name:String,factor:Float=0.5f,iterations:Int=2):Boolean {
        val index=selection.selectedStroke
        if(index<0)return false
        val ok=native.applyModifier(index,name,factor,iterations)
        if(ok){history.markEdit();document.markDirty();render()}
        return ok
    }

    /** GPENCIL_OT_stroke_smooth on the selected strokes (position and thickness). */
    fun smoothSelectedStroke(influence:Float=0.5f,iterations:Int=2):Boolean =
        runOperator("GPENCIL_OT_stroke_smooth", iterations.toFloat(), influence, 0f, 1f, 1f, 0f, 0f)
    /** GPENCIL_OT_stroke_simplify (adaptive): fewer points where the line stays within `factor`. */
    fun simplifySelectionAdaptive(factor:Float=2f) = runOperator("GPENCIL_OT_stroke_simplify", factor)
    /** GPENCIL_OT_active_frames_delete_all: the drawing shown here, on every editable layer. */
    fun deleteActiveFramesAllLayers() = runOperator("GPENCIL_OT_active_frames_delete_all").also { if (it) animation.refreshFromNative() }
    fun pickColorAt(x:Int,y:Int):Boolean {
        if (rendererHandle == 0L) return false
        val argb = GPNative.nativePickColorEglRenderer(rendererHandle, x, y)
        if ((argb ushr 24) == 0) return false
        val ok = if (vertexColorMode) setMaterialColor(argb) else pickMaterial(argb)
        onUiChanged?.invoke()
        return ok
    }
    /** Eyedropper in Material mode (eyedropper_add_material): select the material with this stroke
     *  colour, or add one, instead of recolouring the active material. */
    private fun pickMaterial(argb:Int):Boolean {
        val c = colorToFloats(argb)
        val count = native.materialCount()
        val match = (0 until count).firstOrNull { i ->
            native.materialInfo(i)?.let { m -> (0..2).all { kotlin.math.abs(m[it] - c[it]) < 0.01f } } ?: false
        }
        val index = match ?: run {
            if (!native.createMaterial()) return false
            val rgba = floatArrayOf(c[0], c[1], c[2], 1f)
            native.setMaterialColors(count, rgba, rgba)
            history.markEdit(); document.markDirty()
            count
        }
        materials.select(index)
        materials.setColor(argb)
        pushMaterialColor()
        return true
    }

    fun setMaterialColor(argb:Int):Boolean {
        materials.setColor(argb)
        if (rendererHandle == 0L) return false
        val c=colorToFloats(argb)
        val alpha=c[3]*materials.opacity
        val before=native.materialInfo(materials.activeMaterial)
        // Vertex Color mode: the brush colour changes, the material keeps its rgb (opacity still applies).
        val rgb = if (vertexColorMode && before != null) before.copyOfRange(0, 3) else c.copyOfRange(0, 3)
        val fillRgb = if (vertexColorMode && before != null) before.copyOfRange(4, 7) else c.copyOfRange(0, 3)
        val stroke=floatArrayOf(rgb[0],rgb[1],rgb[2],alpha)
        val fill=floatArrayOf(fillRgb[0],fillRgb[1],fillRgb[2],alpha)
        val ok=native.setMaterialColors(materials.activeMaterial,stroke,fill)
        if(ok) {
            pushMaterialColor()
            // A material colour change is its own undo step (Blender pushes one per property edit);
            // unrecorded, the next operation's undo would also revert it.
            if (before == null || !before.copyOfRange(0, 8).contentEquals(stroke + fill)) { history.markEdit(); document.markDirty() }
            // the canvas shows the new material colour now, not on the next stroke
            render()
        }
        return ok
    }
    fun selectMaterial(index:Int):Boolean {
        if(index<0 || rendererHandle==0L) return false
        while(native.materialCount() <= index) {
            if(!native.createMaterial()) return false
        }
        materials.select(index)
        return true
    }
    /**
     * Delete material slot `index` (edit5 pg_gp_material_slot_remove): its strokes are deleted, higher
     * slots move down; the last slot stays. The active material follows its slot. Undoable.
     */
    fun deleteMaterial(index:Int = materials.activeMaterial):Boolean {
        val count = native.materialCount()
        if (index < 0 || index >= count || count <= 1) return false
        val command = ProjectGreaseSelect.materialRemove(index) ?: return false
        if (!native.applyEditCommand(command.id, command.args)) return false
        val active = materials.activeMaterial
        val next = when {
            active > index -> active - 1
            active == index -> index.coerceAtMost(count - 2)
            else -> active
        }
        materials.select(next)
        NativeDocumentAdapter(native).materialRecord(next)?.let { syncMaterialUi(it) }
        selection.clear()
        history.markEdit(); document.markDirty(); render()
        return true
    }
    fun materialCount():Int = native.materialCount()

    /** Fit canvas: whole canvas in view (see ViewController.fitCanvas). */
    fun fitCanvas() { view.fitCanvas(); render() }

    /**
     * The current frame as the screen shows it (modifiers, masks, effects; no annotations), rendered
     * offscreen at canvas size: ARGB pixels, top row first, or null when the renderer cannot.
     */
    fun renderCanvasPixels(transparent:Boolean):IntArray? {
        if (rendererHandle == 0L) return null
        val px = GPNative.nativeRenderCanvasPixelsEglRenderer(rendererHandle, document.canvasWidth, document.canvasHeight, transparent)
        render()
        trimGpuMemory(false)
        return px?.takeIf { it.size == document.canvasWidth * document.canvasHeight }
    }

    /**
     * The current frame as the PNG export writes it: like every animation export, transparent when
     * asked or when the project settings say so, otherwise composited over the project background.
     */
    fun exportCanvasPixels(transparent:Boolean):IntArray? {
        val s = projectSettings
        if (rendererHandle == 0L) return null
        stopPlayback()
        GPNative.nativeSetExportBackgroundEglRenderer(rendererHandle, s.background)
        return withoutOnion { renderCanvasPixels(transparent || s.transparentBackground) }
    }

    fun setMaterialFillEnabled(enabled:Boolean):Boolean {
        val was = native.materialInfo(materials.activeMaterial)?.getOrNull(9)?.let { it != 0f }
        materials.setFillEnabled(enabled)
        val ok = native.setMaterialFillEnabled(materials.activeMaterial,enabled)
        if (ok && was != enabled) { history.markEdit(); document.markDirty(); render() }
        return ok
    }
    fun pushMaterialColor(){
        if(rendererHandle==0L)return
        val c=colorToFloats(materials.colorArgb)
        // Material colour and opacity only. Strength is the per-point strength the draw session writes
        // (Blender's brush draw_strength); the presenter applies it once, for the open stroke as for
        // committed ones. Multiplying it in here as well made Strength apply twice.
        GPNative.nativeSetStrokeColorEglRenderer(
            rendererHandle,
            c[0], c[1], c[2], c[3] * materials.opacity
        )
        pushBrushVertexColor()
    }
    /** Display sRGB (UI, files) to the scene-linear rgb Blender's DNA holds (srgb_to_linearrgb). */
    private fun linearRgb(argb:Int):FloatArray = floatArrayOf(
        ColorSpace.srgbToLinear(((argb ushr 16) and 255)/255f),
        ColorSpace.srgbToLinear(((argb ushr 8) and 255)/255f),
        ColorSpace.srgbToLinear((argb and 255)/255f))
    private fun colorToFloats(argb:Int):FloatArray = floatArrayOf(
        ((argb ushr 16) and 255)/255f,
        ((argb ushr 8) and 255)/255f,
        (argb and 255)/255f,
        ((argb ushr 24) and 255)/255f
    )
    fun render(){
        if (warpActive) resyncWarp()
        if(rendererHandle!=0L && surfaceReady){
            val t0=System.nanoTime()
            GPNative.nativeSetCanvasSize(rendererHandle,document.canvasWidth,document.canvasHeight)
            GPNative.nativeSetViewTransform(rendererHandle,view.zoom,view.panX,view.panY)
            GPNative.nativeSetViewRotation(rendererHandle,view.rotation)
            val tr=System.nanoTime()
            syncRotoscope()
            val rotoMs=(System.nanoTime()-tr)/1_000_000
            // Weight Paint mode shows the active group's weights (blue 0 .. red 1) instead of the colors.
            GPNative.nativeSetWeightView(rendererHandle, if (mode == GreaseMode.WEIGHT_PAINT) weightPaintGroup else -1)
            GPNative.nativeSetVertexOpacity(rendererHandle, vertexOpacity)
            GPNative.nativeSetEngine(rendererHandle, useBlenderRenderer && !engineTooSlow)
            val tw=System.nanoTime()
            // Blender's edit overlay (points, selected ones highlighted) whenever selecting is possible:
            // Edit mode, or a select/lasso/transform tool picked from the rail in another mode.
            GPNative.nativeSetSelectionOverlay(rendererHandle, selectionOverlayVisible())
            GPNative.nativeSetOverlayUnselected(rendererHandle, mode == GreaseMode.EDIT)
            GPNative.nativeSetGuide(rendererHandle, if (tools.activeTool == GreaseTool.DRAW) view.guideType else -1,
                view.guideCenterX, view.guideCenterY, view.guideAngle, view.guideSpacing)
            val t1=System.nanoTime()
            if ((t1-t0)/1_000_000 >= 50) com.smitnk.projectgrease.CrashLog.event("RENDER setup ${(t1-t0)/1_000_000} ms: view ${(tr-t0)/1_000_000} ms, photo/video reference $rotoMs ms, weight/opacity/engine ${(tw-tr)/1_000_000 - rotoMs} ms, overlays/guide ${(t1-tw)/1_000_000} ms, mode $mode")
            var drew = GPNative.nativeRenderEgl(rendererHandle)
            if(!drew) com.smitnk.projectgrease.CrashLog.event("RENDER failed: ${GPNative.nativeLastFrameInfo(rendererHandle)}")
            // a replaced EGL context has none of the uploaded textures / reference images: send them again and redraw
            if (contextChanged(drew)) drew = GPNative.nativeRenderEgl(rendererHandle)
            // the native engine latches itself off after one failed Blender draw: look, reset it and draw again
            if (useBlenderRenderer && !engineTooSlow) recoverEngineIfLatched()
            val ms=(System.nanoTime()-t0)/1_000_000
            if(ms>=120) noteIfSlow("render [${GPNative.nativeLastFrameInfo(rendererHandle)}]", t0, t1)
            // Blender's renderer too slow on this GPU: three frames over 250 ms in a row switch to
            // the Android renderer for this session (Settings keeps the user's choice).
            if(useBlenderRenderer && !engineTooSlow){
                slowEngineFrames = if(ms>250) slowEngineFrames+1 else 0
                if(slowEngineFrames>=3){
                    engineTooSlow=true
                    com.smitnk.projectgrease.CrashLog.noteSlow("switched to the Android renderer: Blender's renderer took over 250 ms per frame")
                    onMessage?.invoke("Blender's renderer is too slow on this phone: switched to the fast renderer")
                    GPNative.nativeSetEngine(rendererHandle,false)
                    GPNative.nativeRenderEgl(rendererHandle)
                }
            }
        }
        if (transformSettings.proportional || transformSettings.pivot == ProjectGreaseSelect.PIVOT_CURSOR) overlayTick++
    }
    private var engineRecoveries = 0
    private var contextEpoch = -1
    private var failedRenders = 0
    /**
     * EGL context loss: native replaces the context itself when EGL reports it lost (that render returns false).
     * Repeated failed renders ask for a recovery explicitly. When the context epoch changed, GL textures and the
     * uploaded reference images are gone: upload them again. True when a redraw is needed.
     */
    private fun contextChanged(drew:Boolean):Boolean {
        if (drew) failedRenders = 0
        else if (++failedRenders >= 3) {
            failedRenders = 0
            com.smitnk.projectgrease.CrashLog.event("EGL: 3 renders failed in a row: recovering the context")
            NativeSafe.recoverContext(rendererHandle)
        }
        val epoch = NativeSafe.contextEpoch(rendererHandle)
        if (epoch == contextEpoch) return false
        val first = contextEpoch < 0
        contextEpoch = epoch
        if (first) return false // first look after attach: the surface was just created, nothing to re-upload
        com.smitnk.projectgrease.CrashLog.event("EGL context replaced (epoch $epoch): uploading textures and reference images again")
        rotoscopeShown.clear()
        reuploadTextures()
        syncRotoscope()
        return true
    }
    /** nativeEngineHealthy() false after a render: clear the latch and redraw; after 3 failures in a row use the Android renderer. */
    private fun recoverEngineIfLatched() {
        if (NativeSafe.engineHealthy()) { engineRecoveries = 0; return }
        engineRecoveries++
        com.smitnk.projectgrease.CrashLog.event("ENGINE latched off after a render (attempt $engineRecoveries): ${GPNative.nativeLastFrameInfo(rendererHandle)}")
        NativeSafe.resetEngine()
        if (engineRecoveries >= 3) {
            engineTooSlow = true
            onMessage?.invoke("Blender's renderer failed: switched to the fast renderer")
            GPNative.nativeSetEngine(rendererHandle, false)
        }
        GPNative.nativeRenderEgl(rendererHandle)
    }
    /** Report entry for a step over 120 ms (setup = Kotlin side before the native call), with the frame's size. */
    fun noteIfSlow(what:String, t0:Long, t1:Long){
        val total=(System.nanoTime()-t0)/1_000_000
        if(total<120) return
        com.smitnk.projectgrease.CrashLog.noteSlow("$what ${total} ms (setup ${(t1-t0)/1_000_000} ms) engine=$useBlenderRenderer " +
            "strokes=${native.strokeCount()} points=${native.pointCount()} materials=${native.materialCount()} tool=${tools.activeTool} mode=$mode")
    }
    /** Bumped on renders while the proportional circle or 2D cursor overlay is visible. */
    var overlayTick by androidx.compose.runtime.mutableIntStateOf(0)
    fun selectionOverlayVisible():Boolean = mode == GreaseMode.EDIT || tools.activeTool in SELECTION_TOOLS ||
        (mode == GreaseMode.VERTEX_PAINT && vertexSelectMask != 0) // the points the mask paints
    fun layerCount() = native.layerCount()

    // Live modifier stack of the selected layer (see ModifierStack.kt). Every change is an undo step
    // and redraws; parameter drags call setModifierParam(commit = false) and commitModifierEdit() once.
    fun modifiers(layer:Int=selectedLayer):List<ModifierRecord> = ModifierStackCommands.list(native,layer)
    private fun modifierChanged(ok:Boolean):Boolean {
        if(ok){history.markEdit();document.markDirty();render()}
        return ok
    }
    fun addModifier(type:Int,layer:Int=selectedLayer):Boolean = modifierChanged(ModifierStackCommands.add(native,layer,type)>=0)
    fun removeModifier(index:Int,layer:Int=selectedLayer):Boolean { gizmo = null; return modifierChanged(ModifierStackCommands.remove(native,layer,index)) }
    fun moveModifier(index:Int,delta:Int,layer:Int=selectedLayer):Boolean { gizmo = null; return modifierChanged(ModifierStackCommands.moveBy(native,layer,index,delta)) }
    fun setModifierEnabled(index:Int,enabled:Boolean,layer:Int=selectedLayer):Boolean = modifierChanged(ModifierStackCommands.setEnabled(native,layer,index,enabled))
    fun setModifierParam(index:Int,paramIndex:Int,value:Float,commit:Boolean=true,layer:Int=selectedLayer):Boolean {
        val ok=ModifierStackCommands.setParam(native,layer,index,paramIndex,value)
        if(ok){ if(commit){history.markEdit()}; document.markDirty(); render() }
        return ok
    }
    fun commitModifierEdit():Boolean = history.markEdit()

    // Shader effects of a layer (see ShaderFx.kt): a 2D post-pass over the rendered layer, same
    // undo/redraw behaviour as the modifier stack. Strokes are never changed.
    fun effects(layer:Int=selectedLayer):List<FxRecord> = FxCommands.list(native,layer)
    fun addEffect(type:Int,layer:Int=selectedLayer):Boolean = modifierChanged(FxCommands.add(native,layer,type)>=0)
    fun removeEffect(index:Int,layer:Int=selectedLayer):Boolean = modifierChanged(FxCommands.remove(native,layer,index))
    fun moveEffect(index:Int,delta:Int,layer:Int=selectedLayer):Boolean = modifierChanged(FxCommands.moveBy(native,layer,index,delta))
    fun setEffectEnabled(index:Int,enabled:Boolean,layer:Int=selectedLayer):Boolean = modifierChanged(FxCommands.setEnabled(native,layer,index,enabled))
    /** Whole layer, strokes only or fills only ([FxTarget]). */
    fun setEffectTarget(index:Int,target:Int,layer:Int=selectedLayer):Boolean = modifierChanged(FxCommands.setTarget(native,layer,index,target))
    fun setEffectParam(index:Int,paramIndex:Int,value:Float,commit:Boolean=true,layer:Int=selectedLayer):Boolean {
        val ok=FxCommands.setParam(native,layer,index,paramIndex,value)
        if(ok){ if(commit){history.markEdit()}; document.markDirty(); render() }
        return ok
    }
    fun commitEffectEdit():Boolean = history.markEdit()
    /** Bakes the modifier into the layer's strokes (all frames) and removes it from the stack. */
    fun applyLayerModifier(index:Int,layer:Int=selectedLayer):Boolean = modifierChanged(ModifierStackCommands.apply(native,layer,index))

    fun setLayerVisibility(index:Int, visible:Boolean):Boolean {
        val ok=native.setLayerVisibility(index,visible)
        if(ok){history.markEdit();document.markDirty();render()}
        return ok
    }
    fun setLayerLocked(index:Int, locked:Boolean):Boolean {
        val ok=native.setLayerLocked(index,locked)
        if(ok){history.markEdit();document.markDirty();render()}
        return ok
    }
    fun moveLayer(from:Int,to:Int):Boolean {
        // one step: GPENCIL_OT_layer_move (UP = -1 towards the top, DOWN = 1)
        if (to == from + 1 || to == from - 1) { selectedLayer = from; return layerOperator("GPENCIL_OT_layer_move", if (to > from) -1f else 1f) }
        // shortcut: a jump of several places keeps the app's own move (Blender moves one step per call)
        val ok=native.moveLayer(from,to)
        if(ok){selectedLayer=to;history.markEdit();document.markDirty();render()}
        return ok
    }
    /** GPENCIL_OT_layer_duplicate: empty = keyframes only, below the layer (Blender's "Empty Keyframes"). */
    fun duplicateLayer(index:Int=selectedLayer, empty:Boolean=false):Boolean { selectedLayer = index; return layerOperator("GPENCIL_OT_layer_duplicate", if (empty) 1f else 0f) }
    /** GPENCIL_OT_layer_remove: locked layers stay; the layer below becomes active. */
    fun deleteLayer(index:Int=selectedLayer):Boolean {
        gizmo = null
        val previousLayer = selectedLayer
        selectedLayer = index
        // the layer's photos / video go with it (they stayed on screen until the project was reopened);
        // removed first so the layer's undo step holds the state without them
        val name = native.layerName(index)
        val sameName = (0 until native.layerCount()).count { native.layerName(it) == name }
        val saved = references.map { it.copy() }
        var removedRef = false
        if (name != null && sameName == 1 && references.any { it.layer == name }) {
            removedRef = true
            references.removeAll { it.layer == name }
            if (references.isEmpty()) references.add(Rotoscope())
            activeReference = 0
            rotoscopeChanged()
        }
        val ok = layerOperator("GPENCIL_OT_layer_remove")
        if (!ok) {
            // size alone cannot tell: the blank Rotoscope added when the list emptied keeps it equal
            if (removedRef) { references.clear(); references.addAll(saved); rotoscopeChanged() }
            selectedLayer = previousLayer; native.selectLayer(previousLayer)
        }
        return ok
    }
    fun renameLayer(index:Int=selectedLayer,name:String):Boolean {
        val ok=native.renameLayer(index,name)
        if(ok){history.markEdit();document.markDirty();render()}
        return ok
    }
    /**
     * Fills a freshly reset document from a template (GreaseTemplates): layers bottom to top, one
     * material slot per template material (stroke color, fill enabled when it has a fill color),
     * fps and the scene end frame. The top layer and material 0 end up active.
     */
    fun applyTemplate(template:GreaseTemplates.Template):Boolean {
        setupTrace("applyTemplate ${template.id} handle=${native.handle != 0L} layers=${native.layerCount()}")
        if (native.handle == 0L || template.layers.isEmpty()) return false
        if (native.layerCount() == 0) {
            if (!native.createLayer(template.layers[0])) { setupTrace("createLayer0 failed"); return false }
        } else {
            native.renameLayer(0, template.layers[0])
        }
        native.selectLayer(0)
        if (native.frameCount() == 0) native.createFrame(1)
        for (name in template.layers.drop(1)) {
            if (!native.createLayer(name)) { setupTrace("createLayer $name failed"); return false }
            native.createFrame(1)
        }
        template.materials.forEachIndexed { i, m ->
            while (native.materialCount() <= i) if (!native.createMaterial()) { setupTrace("createMaterial failed"); return false }
            val stroke = colorToFloats(m.stroke)
            val fill = m.fill?.let { colorToFloats(it) } ?: stroke
            native.setMaterialColors(i, stroke, fill)
            native.setMaterialFillEnabled(i, m.fill != null)
        }
        selectedLayer = native.layerCount() - 1
        native.selectLayer(selectedLayer)
        animation.setFps(template.fps)
        animation.initialize()
        animation.setSceneEnd(template.endFrame)
        animation.restoreTimeline(TimelineState())
        materials.select(0)
        template.materials.firstOrNull()?.let { materials.setColor(it.stroke) }
        pushMaterialColor()
        history.reset()
        document.markDirty()
        render()
        return true
    }

    // ---- Annotations (native/blender_gp/project_grease_annotations.h) ------------------------------
    // Separate overlay data like Blender's annotation tool: drawn over the drawing with a fixed
    // screen-space thickness, saved in the project file, left out of export unless asked. Edits
    // are saved with the project but are not undo steps (they are not part of the drawing).
    private companion object {
        const val ANNOT_BEGIN = 0; const val ANNOT_ADD_POINT = 1; const val ANNOT_END = 2; const val ANNOT_CANCEL = 3
        const val ANNOT_ERASE = 4; const val ANNOT_CLEAR = 5; const val ANNOT_SET_STYLE = 6; const val ANNOT_SET_VISIBLE = 7
        const val ANNOT_COUNT = 8
    }
    /** Annotate tool mode: false draws notes, true erases notes only. */
    var annotationEraser = false
        private set
    fun setAnnotationEraser(value:Boolean) { annotationEraser = value }
    private fun annotationEraserRadius():Float = 16f / view.zoom.coerceAtLeast(0.1f)
    /** r, g, b, a, thickness (px), visible. */
    fun annotationStyle():FloatArray = (if (native.handle != 0L) GPNative.nativeAnnotationStyle(native.handle) else null)
        ?: floatArrayOf(0f, 0.6f, 1f, 1f, 3f, 1f)
    val annotationColorArgb:Int get() {
        val s = annotationStyle()
        fun c(v:Float) = (v.coerceIn(0f, 1f) * 255f + 0.5f).toInt()
        return (c(s[3]) shl 24) or (c(s[0]) shl 16) or (c(s[1]) shl 8) or c(s[2])
    }
    private fun setAnnotationStyle(rgba:FloatArray, thickness:Float):Boolean {
        if (native.handle == 0L) return false
        val ok = GPNative.nativeAnnotationCommand(native.handle, ANNOT_SET_STYLE, floatArrayOf(rgba[0], rgba[1], rgba[2], rgba[3], thickness)) != 0
        if (ok) { document.markDirty(); render() }
        return ok
    }
    fun setAnnotationColor(argb:Int):Boolean = setAnnotationStyle(colorToFloats(argb or (0xFF shl 24)), annotationStyle()[4])
    fun setAnnotationThickness(px:Float):Boolean { val s = annotationStyle(); return setAnnotationStyle(s, px) }
    fun annotationCount():Int = if (native.handle != 0L) GPNative.nativeAnnotationCommand(native.handle, ANNOT_COUNT, null) else 0
    fun clearAnnotations():Boolean {
        if (native.handle == 0L) return false
        val ok = GPNative.nativeAnnotationCommand(native.handle, ANNOT_CLEAR, null) != 0
        if (ok) { document.markDirty(); render() }
        return ok
    }
    val annotationsVisible:Boolean get() = annotationStyle()[5] != 0f
    fun setAnnotationsVisible(visible:Boolean):Boolean {
        if (native.handle == 0L) return false
        val ok = GPNative.nativeAnnotationCommand(native.handle, ANNOT_SET_VISIBLE, floatArrayOf(if (visible) 1f else 0f)) != 0
        if (ok) render()
        return ok
    }
    private fun annotationDump():FloatArray? = if (native.handle != 0L) GPNative.nativeAnnotationDump(native.handle) else null

    /**
     * Adds planned strokes (StrokeImport) to the active frame as one undo step: first the new
     * material slots, then each stroke through the same polyline path as the primitives. With
     * [newLayer] the strokes go to a new layer of that name, otherwise to the active layer.
     * Returns the number of strokes created.
     */
    fun importStrokes(plan:StrokeImport.Plan, newLayer:String? = null):Int {
        if (native.handle == 0L || plan.strokes.isEmpty()) return 0
        if (newLayer != null) {
            if (!native.createLayer(newLayer)) return 0
            selectedLayer = (native.layerCount() - 1).coerceAtLeast(0)
            native.createFrame(animation.currentFrame)
            native.selectFrameOrHold(animation.currentFrame)
        } else if (native.frameCount() == 0) {
            native.createFrame(animation.currentFrame)
        }
        for (m in plan.newMaterials) {
            val index = native.materialCount()
            if (!native.createMaterial()) break
            native.setMaterialColors(index, m.stroke, m.fill)
            native.setMaterialFillEnabled(index, m.fillEnabled)
        }
        var created = 0
        for (s in plan.strokes) {
            if (s.material >= native.materialCount()) continue
            if (GPNative.nativeCreatePolyline(native.handle, s.xy, s.xy.size / 2, s.material, s.thickness, s.cyclic)) created++
        }
        if (created > 0 || newLayer != null) {
            animation.refresh()
            history.markEdit(); document.markDirty(); render()
        }
        return created
    }

    private fun existingMaterials():List<MaterialRecord> {
        val adapter = NativeDocumentAdapter(native)
        return (0 until native.materialCount()).map { adapter.materialRecord(it) ?: MaterialRecord(FloatArray(4), FloatArray(4), true, false) }
    }

    /**
     * Line Art from the 3D reference (ReferenceScene): Blender's Line Art strokes, mapped to the canvas,
     * become strokes on a new "Line Art" layer at the current frame, in the active color.
     * Returns the stroke count.
     */
    fun generateLineArt(thickness:Float = 3f, includeHidden:Boolean = false):Int {
        val strokes = reference.lineArtStrokes(document.canvasWidth, document.canvasHeight, if (includeHidden) 1 else 0)
        if (strokes.isEmpty()) return 0
        val color = materials.colorArgb or (0xFF shl 24)
        val sources = strokes.map { xy -> StrokeImport.Source((0 until xy.size / 2).map { floatArrayOf(xy[it * 2], xy[it * 2 + 1]) }, false, color, null, thickness) }
        val fit = StrokeImport.fit(0f, 0f, document.canvasWidth.toFloat(), document.canvasHeight.toFloat(), document.canvasWidth, document.canvasHeight)
        return importStrokes(StrokeImport.plan(sources, fit, existingMaterials()), newLayer = "Line Art")
    }

    /**
     * Bake Line Art to frames: for every frame of [fromFrame, toFrame] the reference camera orbits
     * linearly from yawFrom to yawTo (ReferenceCamera.orbitAt) and that frame's Line Art strokes are
     * written to the same keyframe of a new "Line Art bake" layer. The reference camera is restored.
     * Returns the number of frames that received strokes.
     */
    fun bakeLineArt(fromFrame:Int, toFrame:Int, yawFrom:Float, yawTo:Float, thickness:Float = 3f, includeHidden:Boolean = false):Int {
        if (native.handle == 0L || toFrame < fromFrame || reference.isEmpty) return 0
        val w = document.canvasWidth
        val h = document.canvasHeight
        val saved = reference.camera
        val color = materials.colorArgb or (0xFF shl 24)
        val fit = StrokeImport.fit(0f, 0f, w.toFloat(), h.toFloat(), w, h)
        if (!native.createLayer("Line Art bake")) return 0
        selectedLayer = (native.layerCount() - 1).coerceAtLeast(0)
        var baked = 0
        try {
            for (f in fromFrame..toFrame) {
                val t = if (toFrame == fromFrame) 0f else (f - fromFrame).toFloat() / (toFrame - fromFrame)
                reference.setCamera(saved.orbitAt(yawFrom, yawTo, t), w, h)
                val strokes = reference.lineArtStrokes(w, h, if (includeHidden) 1 else 0)
                native.createFrame(f)
                native.selectFrameOrHold(f)
                if (strokes.isEmpty()) continue
                val sources = strokes.map { xy -> StrokeImport.Source((0 until xy.size / 2).map { floatArrayOf(xy[it * 2], xy[it * 2 + 1]) }, false, color, null, thickness) }
                val plan = StrokeImport.plan(sources, fit, existingMaterials())
                for (m in plan.newMaterials) {
                    val index = native.materialCount()
                    if (!native.createMaterial()) break
                    native.setMaterialColors(index, m.stroke, m.fill)
                    native.setMaterialFillEnabled(index, m.fillEnabled)
                }
                var created = 0
                for (s in plan.strokes) {
                    if (s.material >= native.materialCount()) continue
                    if (GPNative.nativeCreatePolyline(native.handle, s.xy, s.xy.size / 2, s.material, s.thickness, s.cyclic)) created++
                }
                if (created > 0) baked++
            }
        } finally {
            reference.setCamera(saved, w, h)
            animation.refresh()
            history.markEdit(); document.markDirty(); render()
        }
        return baked
    }

    /** Import SVG: every shape becomes a stroke on the active layer/frame; the viewBox is fitted into the canvas. */
    fun importSvg(svg:String):Int {
        val sources = StrokeImport.fromSvg(SvgImport.parse(svg))
        val box = StrokeImport.svgViewBox(svg) ?: StrokeImport.bounds(sources) ?: return 0
        val fit = StrokeImport.fit(box[0], box[1], box[2], box[3], document.canvasWidth, document.canvasHeight)
        return importStrokes(StrokeImport.plan(sources, fit, existingMaterials()))
    }

    /**
     * Trace image: outlines of the thresholded image become closed, filled strokes on a new
     * "Trace" layer, scaled to the canvas, in the active color.
     */
    fun traceImage(argb:IntArray, width:Int, height:Int, threshold:Float, traceBright:Boolean, tolerance:Float):Int {
        if (width <= 0 || height <= 0 || argb.size < width * height) return 0
        val outlines = ImageTrace.trace(ImageTrace.mask(argb, width, height, threshold, traceBright), width, height, tolerance, 3)
        val color = materials.colorArgb or (0xFF shl 24)
        val sources = outlines.map { StrokeImport.Source(it, true, color, color, 1f) }
        val fit = StrokeImport.fit(0f, 0f, width.toFloat(), height.toFloat(), document.canvasWidth, document.canvasHeight)
        return importStrokes(StrokeImport.plan(sources, fit, existingMaterials()), newLayer = "Trace")
    }

    /**
     * Merge shapes: the selected strokes become one solid shape, the way drawing apps merge (Blender's
     * Merge only chains their points into one line, which looked unchanged and cut oddly). The strokes
     * are drawn as they look (width = thickness x pressure, fills filled) into a mask, its outline is
     * traced (the Trace image code) and becomes one filled stroke in the first stroke's colour, in
     * place of the originals. One undo step.
     */
    fun mergeShapes():Boolean {
        if (native.handle == 0L || !activeLayerEditable()) return false
        val sel = (0 until native.strokeCount()).filter { GPNative.nativeStrokeSelected(native.handle, it) }
        if (sel.isEmpty()) { onMessage?.invoke("Merge: lasso the strokes to merge first"); return false }
        val w = document.canvasWidth; val h = document.canvasHeight
        val bmp = android.graphics.Bitmap.createBitmap(w, h, android.graphics.Bitmap.Config.ALPHA_8)
        val canvas = android.graphics.Canvas(bmp)
        val line = android.graphics.Paint().apply { isAntiAlias = false; style = android.graphics.Paint.Style.STROKE; strokeCap = android.graphics.Paint.Cap.ROUND; strokeJoin = android.graphics.Paint.Join.ROUND; color = android.graphics.Color.BLACK }
        val area = android.graphics.Paint().apply { isAntiAlias = false; style = android.graphics.Paint.Style.FILL; color = android.graphics.Color.BLACK }
        val clear = android.graphics.Paint().apply { isAntiAlias = false; xfermode = android.graphics.PorterDuffXfermode(android.graphics.PorterDuff.Mode.CLEAR) }
        var colour = materials.colorArgb
        var first = true
        // the selected strokes as they look, then every eraser / lasso-cut holdout above them cleared out
        for (i in sel.first() until native.strokeCount()) {
            val info = native.strokeInfo(i) ?: continue
            val mi = info[0].toInt()
            val name = native.materialName(mi)
            val holdout = name == HOLDOUT_MATERIAL || name == CUTTER_MATERIAL
            if (!holdout && i !in sel) continue
            val m = native.materialInfo(mi)
            val pts = ArrayList<FloatArray>()
            var j = 0
            while (j < 20000) { pts.add(native.getPoint(i, j) ?: break); j++ }
            if (pts.isEmpty()) continue
            if (first && !holdout && m != null) { // the shape keeps the first stroke's colour (its line, or its fill for a fill)
                first = false
                val c = if (m[10] > 0.5f) 0 else 4
                colour = (0xFF shl 24) or ((m[c] * 255).toInt().coerceIn(0, 255) shl 16) or ((m[c + 1] * 255).toInt().coerceIn(0, 255) shl 8) or (m[c + 2] * 255).toInt().coerceIn(0, 255)
            }
            val areaPaint = if (holdout) clear else area
            if ((name == CUTTER_MATERIAL || (!holdout && m != null && m[9] > 0.5f)) && pts.size >= 3) {
                val path = android.graphics.Path(); path.moveTo(pts[0][0], pts[0][1]); for (p in pts.drop(1)) path.lineTo(p[0], p[1]); path.close()
                canvas.drawPath(path, areaPaint)
            }
            if (name == HOLDOUT_MATERIAL || (!holdout && (m == null || m[10] > 0.5f))) {
                val lp = if (holdout) android.graphics.Paint(line).apply { xfermode = clear.xfermode } else line
                if (pts.size == 1) { lp.strokeWidth = info[1] * pts[0][3]; canvas.drawPoint(pts[0][0], pts[0][1], lp) }
                for (q in 1 until pts.size) {
                    lp.strokeWidth = (info[1] * (pts[q - 1][3] + pts[q][3]) * 0.5f).coerceAtLeast(1f)
                    canvas.drawLine(pts[q - 1][0], pts[q - 1][1], pts[q][0], pts[q][1], lp)
                }
            }
        }
        val rowBytes = bmp.rowBytes // ALPHA_8 rows can be padded on some devices
        val alpha = java.nio.ByteBuffer.allocate(rowBytes * h); bmp.copyPixelsToBuffer(alpha); bmp.recycle()
        val mask = BooleanArray(w * h) { alpha.get(it / w * rowBytes + it % w).toInt() != 0 }
        val outlines = withHolesJoined(ImageTrace.trace(mask, w, h, 0.75f, 3))
        if (outlines.isEmpty()) { onMessage?.invoke("Merge: nothing to merge"); return false }
        history.beginBatch()
        val removed = deleteSelectedPoints()
        val sources = outlines.map { StrokeImport.Source(it, true, colour, colour, 1f) }
        val fit = StrokeImport.fit(0f, 0f, w.toFloat(), h.toFloat(), w, h)
        val added = importStrokes(StrokeImport.plan(sources, fit, existingMaterials()))
        if (added > 0) { history.markEdit(); document.markDirty() }
        history.endBatch()
        com.smitnk.projectgrease.CrashLog.event("MERGE shapes: ${sel.size} strokes -> $added outline(s), originals removed=$removed")
        render()
        return added > 0
    }

    /**
     * Traced outlines come as separate loops, holes included; filled one by one a ring became a solid
     * disc. A loop inside an odd number of others is a hole: it is spliced into its enclosing loop
     * through a zero-width slit (the keyhole), so one fill stroke has the hole.
     */
    private fun withHolesJoined(loops: List<List<FloatArray>>): List<List<FloatArray>> {
        fun inside(p: FloatArray, loop: List<FloatArray>) = pointInPolygon(p[0], p[1], loop.map { it[0] }, loop.map { it[1] })
        val depth = loops.map { l -> loops.count { o -> o !== l && o.size >= 3 && inside(l[0], o) } }
        val outers = loops.indices.filter { depth[it] % 2 == 0 }.associateWith { ArrayList(loops[it]) }
        for (h in loops.indices) {
            if (depth[h] % 2 == 0) continue
            // the enclosing outer: the one containing the hole one level up
            val o = outers.keys.firstOrNull { depth[it] == depth[h] - 1 && inside(loops[h][0], loops[it]) } ?: continue
            val outer = outers.getValue(o); val hole = loops[h]
            var bi = 0; var bj = 0; var best = Float.MAX_VALUE
            for (i in outer.indices) for (j in hole.indices) {
                val dx = outer[i][0] - hole[j][0]; val dy = outer[i][1] - hole[j][1]
                if (dx * dx + dy * dy < best) { best = dx * dx + dy * dy; bi = i; bj = j }
            }
            val ring = hole.subList(bj, hole.size) + hole.subList(0, bj + 1)
            outer.addAll(bi + 1, ring + listOf(outer[bi]))
        }
        return outers.values.toList()
    }

    /** GPENCIL_OT_layer_add (above the active layer, keyed at the current frame), then named: one undo step. */
    fun createLayer(name:String):Boolean {
        history.beginBatch()
        val ok = layerOperator("GPENCIL_OT_layer_add")
        if (ok && name.isNotBlank()) native.renameLayer(selectedLayer, name)
        if (ok) { history.markEdit(); animation.refresh(); render() }
        history.endBatch()
        return ok
    }
    fun selectLayer(index:Int):Boolean {
        stopPlayback()
        val ok = native.selectLayer(index)
        if (ok) {
            selectedLayer = index
            animation.refresh()
            render()
        }
        return ok
    }
    fun createFrame(frame:Int):Boolean {
        stopPlayback()
        val ok = animation.ensureFrame(frame)
        if (ok) {
            history.markEdit()
            document.markDirty()
            render()
        }
        return ok
    }
    /** Timeline frame edits as one undo step each (Blender's ACTION_OT_duplicate / delete, interpolate). */
    private fun frameEdit(ok:Boolean):Boolean {
        if (ok) { history.markEdit(); document.markDirty(); render() }
        return ok
    }
    fun duplicateFrame(sourceFrame:Int, targetFrame:Int):Boolean { stopPlayback(); return frameEdit(animation.duplicateFrame(sourceFrame, targetFrame)) }
    fun deleteFrame(frameNumber:Int):Boolean { stopPlayback(); return frameEdit(animation.deleteFrame(frameNumber)) }
    fun interpolateFrameAt(frame:Int):Boolean { stopPlayback(); return frameEdit(animation.interpolateAt(frame)) }
    fun interpolateSequence(frame:Int = animation.currentFrame):Int { stopPlayback(); return animation.interpolateSequence(frame).also { frameEdit(it > 0) } }

    fun selectFrame(frame:Int):Boolean {
        stopPlayback()
        // the warp holds the points of this frame: keep it before leaving (another frame's strokes would be bent)
        if (warpActive) endWarp(true)
        val ok = animation.ensureFrame(frame)
        if (ok) render()
        return ok
    }
    fun frameNumbers(): IntArray = native.frameNumbers()
    fun strokeCount() = native.strokeCount()
    fun pointCount() = native.pointCount()
    fun selectedPointCount() = native.selectedPointCount()
    /** True once the EGL surface (and with it the native document) is up. */
    val rendererReady:Boolean get() = rendererHandle != 0L && native.handle != 0L
    fun selectStroke(index:Int)=selection.selectStroke(index)
    fun joinSelectedStrokes():Boolean {
        val ok=native.applyEditCommand(7)
        if(ok){history.markEdit();document.markDirty();selection.clear();render()}
        return ok
    }
    fun selectFirstPoints(onlySelectedStrokes:Boolean=false, extend:Boolean=false):Boolean =
        runOperator("GPENCIL_OT_select_first", if (onlySelectedStrokes) 1f else 0f, if (extend) 1f else 0f)
    fun selectGroupedByLayer():Boolean =
        runOperator("GPENCIL_OT_select_grouped", 0f)
    fun selectGroupedByMaterial():Boolean =
        runOperator("GPENCIL_OT_select_grouped", 1f)
    fun moveSelectedStroke(dx:Float,dy:Float):Boolean = translateSelectedStroke(dx,dy)
    fun hitTestAndSelectStroke(x:Float, y:Float, radius:Float = 24f):Boolean {
        // The select tool is a plain Blender click-select.
        if (tools.activeTool == GreaseTool.SELECT) return pickSelect(x, y)
        val index = native.hitTestStroke(x, y, radius)
        if (index < 0) return false
        // Transform tools: pass-through keeps the current selection when the tapped stroke is
        // part of it, so move/rotate/scale/mirror act on everything that is selected.
        runSelectCommand(ProjectGreaseSelect.pick(
            x, y, ProjectGreaseSelect.pickRadiusSquared(view.zoom),
            ProjectGreaseSelect.PICK_ENTIRE or ProjectGreaseSelect.PICK_PASSTHROUGH,
            ProjectGreaseSelect.MODE_STROKE))
        if (selectionPivot() == null) return selection.selectStroke(index)
        selection.note(index)
        return true
    }
    var eraserMode = EraserMode.HARD
        private set
    private var eraseGestureChanged = false
    fun setEraserMode(value:EraserMode) { eraserMode = value }
    /** The eraser brush (BKE_gpencil_brush_preset_set erasers), separate from the drawing brush as in
     *  Blender: size in screen pixels, draw_strength, GP_BRUSH_USE_PRESSURE, era_strength_f / 100 and
     *  era_thickness_f / 100. Defaults are Eraser Point's size with Eraser Hard's soft settings. */
    var eraserSize = 30f; private set
    var eraserDrawStrength = 1f; private set
    var eraserUsePressure = false; private set
    var eraStrength = 1f; private set
    var eraThickness = 0.5f; private set
    fun setEraserSize(value:Float) { eraserSize = value.coerceIn(1f, 500f) }
    fun selectEraserPreset(preset:BrushPreset) {
        eraserSize = preset.size
        eraserDrawStrength = preset.strength
        eraserUsePressure = preset.usePressure
        eraStrength = 1f // era_strength_f 100 in both soft presets
        eraThickness = if (preset == BrushPreset.ERASER_SOFT) 0.1f else 0.5f
        preset.eraser?.let { setEraserMode(it) }
    }
    /** Eraser radius in canvas units: Blender's eraser size is screen pixels (p->radius = eraser->size). */
    fun eraserRadius(pxPerUnit:Float):Float = eraserSize / pxPerUnit.coerceAtLeast(1e-3f)

    /** gpencil_stroke_doeraser() at canvas (x, y); [pressure] is the touch pressure (finger: 1). */
    fun eraseAt(x:Float, y:Float, radius:Float, recordHistory:Boolean = true, pressure:Float = 1f):Boolean {
        val press = if (eraserUsePressure) pressure.coerceIn(0.01f, 1f) else 1f
        val mode = when (eraserMode) { EraserMode.HARD -> 0; EraserMode.SOFT -> 1; EraserMode.STROKE -> 2 }
        val fills = pixelEraseFills && mode != 2
        val ok = native.handle != 0L && GPNative.nativeErase(native.handle, x, y, radius * press, mode or (if (fills) 8 else 0),
            eraserDrawStrength, press, eraStrength, eraThickness)
        erasePath.add(x); erasePath.add(y); erasePath.add(radius * press)
        if (recordHistory) eraseFillsAlongPath() // a single tap
        else if (erasePath.size >= 3 * 8) eraseFillsAlongPath(live = true) // during a drag: erase the fill as the finger goes
        android.util.Log.d("PGErase", "erase x=$x y=$y r=${radius * press} mode=$mode -> $ok")
        val photo = eraseOnPhotos && erasePhotosAt(x, y, radius * press)
        if (photo && recordHistory) commitPhotoEdits() // a single tap: saved with this undo step
        if (photo && !ok) { if (recordHistory) history.markEdit(); render(); return true }
        if (ok) {
            selection.clear()
            eraseGestureChanged = true
            document.markDirty()
            if (recordHistory) {
                history.markEdit()
                eraseGestureChanged = false
                render()
            }
        }
        return ok
    }
    /** Starts an erase drag: Blender's modal GPENCIL_OT_draw in eraser mode (cancels a running paint operator). */
    fun beginErase() {
        autokeyHeld(); erasePath.clear(); eraseGestureSamples = 0; eraseGestureHits = 0; eraseGestureFilled = false; eraseGestureMarks = 0; eraseGesturePath.clear()
        if (native.handle != 0L) { runCatching { GPNative.nativeTakeEraseFillHits() }; GPNative.nativeEraseModal(native.handle, 0, false) }
    }
    /** When the gesture touched a fill: one holdout stroke along the eraser path (as wide as the eraser)
     *  on this layer, so the fills under it turn transparent there. Clears the path. */
    private var eraseGestureSamples = 0
    private var eraseGestureHits = 0
    private var eraseGestureFilled = false
    private val eraseGesturePath = ArrayList<Float>()
    private var eraseGestureMarks = 0
    private fun eraseFillsAlongPath(live: Boolean = false):Boolean {
        val path = erasePath.toFloatArray(); erasePath.clear()
        // a live chunk keeps its last sample so the next chunk joins it without a gap
        if (live && path.size >= 3) for (k in path.size - 3 until path.size) erasePath.add(path[k])
        val hits = if (native.handle == 0L) 0 else runCatching { GPNative.nativeTakeEraseFillHits() }.getOrElse { com.smitnk.projectgrease.CrashLog.event("ERASE fill hits unavailable: $it"); 0 }
        eraseGestureSamples += path.size / 3; eraseGestureHits += hits
        for (v in path) eraseGesturePath.add(v)
        if (!live) {
            // the live preview was overlay only (never in the document): drop it, cut the fills for real
            if ((eraseGestureMarks > 0 || eraseGestureHits > 0) && native.handle != 0L) {
                if (rendererHandle != 0L) GPNative.nativeClearPreviewStrokeEglRenderer(rendererHandle)
                val cut = erasePathFromFills(eraseGesturePath.toFloatArray())
                com.smitnk.projectgrease.CrashLog.event("ERASE fills: cut from the fills=$cut")
                if (cut) { eraseGestureChanged = true; eraseGestureFilled = true }
            }
            eraseGestureMarks = 0; eraseGesturePath.clear()
            if (path.isNotEmpty()) com.smitnk.projectgrease.CrashLog.event("ERASE gesture: $eraseGestureSamples samples, fills like paint=$pixelEraseFills, mode $eraserMode, fill touches $eraseGestureHits")
            eraseGestureSamples = 0; eraseGestureHits = 0
            return eraseGestureFilled
        }
        return showFillEraseMark(hits)
    }
    /** Live preview along the eraser path once it touched a fill: renderer overlay only, never a document stroke (no save / undo / export). */
    private fun showFillEraseMark(hits: Int): Boolean {
        if (rendererHandle == 0L || (hits <= 0 && eraseGestureMarks == 0) || eraseGesturePath.size < 3) return false
        val n = eraseGesturePath.size / 3
        val packed = FloatArray(n * 3)
        var radius = 0f
        for (i in 0 until n) {
            packed[3 * i] = eraseGesturePath[3 * i]; packed[3 * i + 1] = eraseGesturePath[3 * i + 1]; packed[3 * i + 2] = 1f
            radius = maxOf(radius, eraseGesturePath[3 * i + 2])
        }
        if (!GPNative.nativeSetPreviewStrokeEglRenderer(rendererHandle, packed, radius * 2f)) return false
        eraseGestureMarks++; render()
        return true
    }
    /** Ends an erase gesture: one undo step when it changed the document (the operator FINISHED); true then. */
    fun endErase():Boolean {
        val filled = eraseFillsAlongPath() || eraseGestureFilled
        eraseGestureFilled = false
        if (endPhotoErase()) { eraseGestureChanged = false; if (native.handle != 0L) GPNative.nativeEraseModal(native.handle, 2, true); return true }
        val changed = eraseGestureChanged || filled
        if (native.handle != 0L) GPNative.nativeEraseModal(native.handle, 2, changed)
        if (changed) history.markEdit()
        eraseGestureChanged = false
        return changed
    }
    /** Drops an erase drag (a second finger landed): no fill cut, no preview, no undo or redo step; what the
     *  stroke eraser removed comes back from the last recorded step (beginErase records none of its own). */
    fun cancelErase() {
        erasePath.clear(); eraseGesturePath.clear(); eraseGestureMarks = 0; eraseGestureSamples = 0; eraseGestureHits = 0; eraseGestureFilled = false
        if (native.handle != 0L) { runCatching { GPNative.nativeTakeEraseFillHits() }; GPNative.nativeEraseModal(native.handle, 2, false) }
        if (rendererHandle != 0L) GPNative.nativeClearPreviewStrokeEglRenderer(rendererHandle)
        // a photo eraser drag in progress: drop its pixel buffers and show the stored images again
        if (photoEditBuffers.isNotEmpty()) { photoEditBuffers.keys.forEach { rotoscopeShown.remove(it) }; photoEditBuffers.clear() }
        if (eraseGestureChanged) {
            eraseGestureChanged = false
            // undo + redo lands on the current step again without recording one, so the redo tail stays
            if (history.canUndo) { history.undo(); history.redo() } else if (history.canRedo) { history.redo(); history.undo() }
            reapplyOnion(); restoreSelectedStroke(); animation.refresh()
        }
        render()
    }
    fun deleteSelectedStroke():Boolean{val i=selection.selectedStroke;if(i<0)return false;val ok=native.deleteStroke(i);if(ok){selection.clear();history.markEdit();document.markDirty();render()};return ok}
    fun deleteLastStroke():Boolean{val ok=native.deleteLastStroke();if(ok){history.markEdit();document.markDirty();render()};return ok}
    fun duplicateSelectedStroke():Boolean{val i=selection.selectedStroke;if(i<0)return false;val ok=native.duplicateStroke(i);if(ok){history.markEdit();document.markDirty();render()};return ok}
    /** Move (G) of the selected points by (dx, dy): one Blender transform (project_grease_transform.c). */
    fun translateSelectedStroke(dx:Float,dy:Float):Boolean = transformOnce(ProjectGreaseSelect.XFORM_TRANSLATE,dx,dy)
    fun flipSelectedStroke():Boolean{val i=selection.selectedStroke;if(i<0)return false;val ok=native.flipStroke(i);if(ok){history.markEdit();document.markDirty();render()};return ok}
    /** Median of every selected point (native stroke_center(-1)); null when nothing is selected. */
    fun selectionPivot():FloatArray? = native.strokeCenter(-1)?.takeIf { it.size >= 2 }
    fun selectedStrokeCenter():FloatArray? {
        selectionPivot()?.let { return it }
        val i=selection.selectedStroke
        if(i<0) return null
        return native.strokeCenter(i)
    }
    /** Tapping selects whole strokes (true) or the nearest point only (false, Blender's point mode). */
    var pickEntireStrokes = true
        private set
    fun setPickEntireStrokes(value:Boolean) { pickEntireStrokes = value }

    /** Blender gpencil_select_exec(): nearest point under the tap; a tap on empty space deselects. */
    fun pickSelect(x:Float, y:Float):Boolean {
        val flags = ProjectGreaseSelect.PICK_DESELECT_ALL or
            (if (if (mode == GreaseMode.VERTEX_PAINT) activeSelectMode == ProjectGreaseSelect.MODE_STROKE else pickEntireStrokes) ProjectGreaseSelect.PICK_ENTIRE else 0)
        val radiusSquared = ProjectGreaseSelect.pickRadiusSquared(view.zoom)
        val before = native.selectedPointCount()
        val changed = if (activeSelectMode == ProjectGreaseSelect.MODE_SEGMENT)
            runSelectCommand(ProjectGreaseSelect.segmentPick(x, y, radiusSquared, ProjectGreaseSelect.PICK_DESELECT_ALL))
        else runOperator("GPENCIL_OT_select", x, y, radiusSquared.toFloat(), flags.toFloat(),
            ProjectGreaseSelect.areaMode(activeSelectMode).toFloat()) && native.selectedPointCount() != before
        val index = native.hitTestStroke(x, y, 24f)
        if (index >= 0) selection.note(index) else if (changed) selection.clear()
        return changed || index >= 0
    }
    fun dashSelection(dash:Int=3, gap:Int=2) = runSelectCommand(ProjectGreaseSelect.dash(dash, gap))
    fun multiplySelection(copies:Int=2, distance:Float=8f) = runSelectCommand(ProjectGreaseSelect.multiply(copies, distance))
    fun arraySelection(count:Int=3, dx:Float=60f, dy:Float=0f) = runSelectCommand(ProjectGreaseSelect.array(count, dx, dy))
    fun mergeSelectionByDistance(threshold:Float=2f) = runOperator("GPENCIL_OT_stroke_merge_by_distance", threshold, 0f)
    fun toggleSelectionCaps(type:Int=ProjectGreaseSelect.CAPS_TOGGLE_BOTH) = runOperator("GPENCIL_OT_stroke_caps_set", type.toFloat())
    fun setSelectionStartPoint() = runOperator("GPENCIL_OT_stroke_start_set")
    fun separateSelectionToLayer() = runOperator("GPENCIL_OT_stroke_separate", 2f)
    fun separateSelection(mode:Int=ProjectGreaseSelect.SEPARATE_POINT) = runOperator("GPENCIL_OT_stroke_separate", mode.toFloat())
    fun moveSelectionToLayer(index:Int) = runOperator("GPENCIL_OT_move_to_layer", index.toFloat())
    /** Copy does not change the document; call native directly so no undo step is recorded. */
    /** Runs a Blender operator by its idname through the native operator layer (poll, exec);
     *  a FINISHED operator flagged OPTYPE_UNDO becomes one undo step, as in Blender. */
    /** Operators that change strokes in place: on a held frame they first get the frame's own key. */
    private val editsInPlace = listOf("GPENCIL_OT_stroke_", "GPENCIL_OT_delete", "GPENCIL_OT_dissolve", "GPENCIL_OT_extrude",
        "GPENCIL_OT_duplicate", "GPENCIL_OT_snap_to", "GPENCIL_OT_paste", "GPENCIL_OT_reset_transform_fill", "GPENCIL_OT_vertex_group_assign",
        "GPENCIL_OT_vertex_group_remove_from", "GPENCIL_OT_vertex_group_smooth", "GPENCIL_OT_vertex_group_normalize", "GPENCIL_OT_vertex_group_invert")
    /**
     * Blender's auto-keying (always on here) for an edit on a frame that only shows an earlier key:
     * the eraser, transform, sculpt and paste copy that key to the current frame first
     * (BKE_gpencil_frame_addcopy), so the edit does not change every frame the key is held on.
     * The app does it for its other in-place edits too (the cutter, delete, stroke operators).
     */
    fun autokeyHeld():Boolean {
        if (native.handle == 0L) return false
        val n = GPNative.nativeAutokeyHeld(native.handle, animation.currentFrame)
        if (n > 0) { com.smitnk.projectgrease.CrashLog.event("AUTOKEY frame ${animation.currentFrame}: $n layer(s) keyed from the held drawing"); animation.refreshFromNative() }
        return n > 0
    }
    fun runOperator(idname:String, vararg props:Float):Boolean {
        if (native.handle == 0L) return false
        // operators can rebuild strokes under the warp's point pointers (Copy / Paste were used mid-warp): finish it first
        if (warpActive) endWarp(true)
        if (editsInPlace.any { idname.startsWith(it) }) { stopPlayback(); autokeyHeld() }
        val r = GPNative.nativeOperatorCall(native.handle, idname, animation.currentFrame, materials.activeMaterial + 1, props)
        val finished = (r and 0xff) and 4 != 0
        // material operators change ob->actcol (material_set, set_active_material)
        val actcol = (r ushr 16) and 0xffff
        if (finished && actcol >= 1 && actcol - 1 != materials.activeMaterial) selectMaterial(actcol - 1)
        com.smitnk.projectgrease.CrashLog.event("OP $idname ${props.take(8).joinToString()}${if (props.size > 8) " … (${props.size} values)" else ""} -> ${if (finished) "FINISHED" else "CANCELLED"}")
        if (finished && ((r shr 8) and 2) != 0) { history.markEdit(HistoryController.opName(idname)); document.markDirty() }
        if (finished) render()
        return finished
    }
    fun copySelection():Boolean = runOperator("GPENCIL_OT_copy")
    /** Toolbar Copy: the selection, or the whole frame when nothing is selected (selection left as it was). */
    fun quickCopy():Boolean {
        if (native.selectedPointCount() > 0) return copySelection()
        // the count is the active layer's: on an empty active layer it said "nothing" while other layers had strokes
        selectAll()
        val ok = copySelection()
        deselectAll(); render()
        return ok
    }
    /** GPENCIL_OT_select_vertex_color: also select points whose vertex colour hue matches a selected point's. */
    fun selectSameVertexColor(threshold:Int = 0) = runOperator("GPENCIL_OT_select_vertex_color", threshold.toFloat(), activeSelectMode.toFloat())
    /** Blender's material slot operators (gpencil_data.c) on the active material. */
    fun hideActiveMaterial(others:Boolean=false) = runOperator("GPENCIL_OT_material_hide", if (others) 1f else 0f)
    fun revealMaterials() = runOperator("GPENCIL_OT_material_reveal")
    fun lockAllMaterials() = runOperator("GPENCIL_OT_material_lock_all")
    fun unlockAllMaterials() = runOperator("GPENCIL_OT_material_unlock_all")
    fun lockUnusedMaterials() = runOperator("GPENCIL_OT_material_lock_unused")
    fun isolateMaterial(affectVisibility:Boolean=true) = runOperator("GPENCIL_OT_material_isolate", if (affectVisibility) 1f else 0f)
    fun selectByActiveMaterial(deselect:Boolean=false) = runOperator("GPENCIL_OT_material_select", if (deselect) 1f else 0f)
    fun pickMaterialFromSelection() = runOperator("GPENCIL_OT_set_active_material")
    /** GPENCIL_OT_stroke_merge: one new stroke from the selected points (byPoint = POINT mode, ordered
     *  around their centre; else stroke by stroke, nearest end first). deleteOld = clear_stroke. */
    fun mergeSelectedStrokes(byPoint:Boolean = false, deleteOld:Boolean = true, cyclic:Boolean = false) =
        runOperator("GPENCIL_OT_stroke_merge", if (byPoint) 1f else -1f, 0f, 0f, if (cyclic) 1f else 0f, 0f,
            if (deleteOld) 1f else 0f, brushes.size)
    /** GPENCIL_OT_stroke_merge_material: strokes of near-identical materials move to one slot. */
    fun mergeSimilarMaterials(hue:Float = 0.001f, sat:Float = 0.001f, value:Float = 0.001f) =
        runOperator("GPENCIL_OT_stroke_merge_material", hue, sat, value)
    /** Adds the palette the last palette operator made to the vertex colour palette; how many were new. */
    private fun takeNativePalette():Int {
        var added = 0
        for (rgb in GPNative.nativeLastPalette()) if (addPaletteColor(rgb or 0xFF000000.toInt())) added++
        return added
    }
    /** GPENCIL_OT_extract_palette_vertex: the vertex colours in use become palette swatches. */
    fun extractPaletteFromVertexColors(onlySelected:Boolean = false, threshold:Int = 1):Int {
        if (!runOperator("GPENCIL_OT_extract_palette_vertex", if (onlySelected) 1f else 0f, threshold.toFloat())) return 0
        return takeNativePalette()
    }
    /** GPENCIL_OT_material_to_vertex_color: material colours move into vertex colours (plain
     *  materials per type), a palette of them is made and unused materials are removed. */
    fun materialsToVertexColor(onlySelected:Boolean = false, removeUnused:Boolean = true):Boolean {
        val ok = runOperator("GPENCIL_OT_material_to_vertex_color", if (removeUnused) 1f else 0f, 1f, if (onlySelected) 1f else 0f)
        if (ok) { takeNativePalette(); selectMaterial(materials.activeMaterial.coerceIn(0, (native.materialCount() - 1).coerceAtLeast(0))) }
        return ok
    }
    /** GPENCIL_OT_brush_reset: the active brush back to its preset (BKE_gpencil_brush_preset_set). */
    fun resetBrush() { if (mode == GreaseMode.WEIGHT_PAINT) { weightPaintValue = 1f; weightPaintSubtract = false } else selectBrush(brushes.preset) }
    /** GPENCIL_OT_guide_rotate: angle (radians), increment adds to the current angle; angle_compat_rad(a, pi). */
    fun rotateGuide(angle:Float = (Math.PI / 2).toFloat(), increment:Boolean = true) {
        val a = if (increment) view.guideAngle + angle else angle
        val pi = Math.PI.toFloat()
        view.setDrawingGuide(view.guideType, angle = a + kotlin.math.floor((pi - a) / (2f * pi) + 0.5f) * 2f * pi)
        render()
    }
    /** Next canvas tap samples the weight (GPENCIL_OT_weight_sample) instead of painting. */
    var weightSampleArmed by androidx.compose.runtime.mutableStateOf(false)
    /** GPENCIL_OT_weight_sample at canvas (x, y): the brush weight becomes the weight found there. */
    fun sampleWeightAt(x:Float, y:Float):Boolean {
        weightSampleArmed = false
        val radius = minOf(weightBrush.size * uiScale, 500f) / screenPxPerUnit.coerceAtLeast(1e-3f)
        if (native.handle == 0L) return false
        val r = GPNative.nativeOperatorCall(native.handle, "GPENCIL_OT_weight_sample", animation.currentFrame, materials.activeMaterial + 1,
            floatArrayOf(x, y, radius, weightPaintGroup.toFloat()))
        val ok = (r and 0xff) == 4
        if (ok) weightPaintValue = GPNative.nativeLastWeightSample().coerceIn(0f, 1f) else onMessage?.invoke("No weighted points under the brush")
        onUiChanged?.invoke()
        return ok
    }
    /** GPENCIL_OT_snap_to_cursor: selected strokes move onto the 2D cursor (offset = keep their shape). */
    fun snapSelectionToCursor(keepShape:Boolean = true) =
        runOperator("GPENCIL_OT_snap_to_cursor", transformSettings.cursorX, transformSettings.cursorY, if (keepShape) 1f else 0f)
    /** GPENCIL_OT_snap_cursor_to_selected: the 2D cursor to the selection (bounds centre with the
     *  Bounding Box pivot, else the median point). */
    fun snapCursorToSelection():Boolean {
        val p = if (transformSettings.pivot == ProjectGreaseSelect.PIVOT_BOUNDS) {
            selectionBounds()?.takeIf { it.size >= 4 }?.let { b -> floatArrayOf((b[0] + b[2]) / 2f, (b[1] + b[3]) / 2f) }
        } else selectionPivot()
        if (p == null) return false
        setCursor2D(p[0], p[1]); return true
    }
    /** GPENCIL_OT_brush_reset_all: every brush (draw, eraser, sculpt, weight, vertex) back to its preset. */
    fun resetAllBrushes() {
        selectBrush(brushes.preset); weightPaintValue = 1f; weightPaintSubtract = false
        onUiChanged?.invoke()
    }
    /** GPENCIL_OT_weight_toggle_direction: Add / Subtract of the weight Draw brush. */
    fun toggleWeightDirection() { weightPaintSubtract = !weightPaintSubtract }
    /** GPENCIL_OT_hide / GPENCIL_OT_reveal (layers). */
    fun hideLayers(others:Boolean=false) = runOperator("GPENCIL_OT_hide", if (others) 1f else 0f)
    fun revealLayers() = runOperator("GPENCIL_OT_reveal", 1f)
    /** GPENCIL_OT_paste: type 1 = Paste to Active, -1 = Paste by Layer; onBack = behind all strokes. */
    fun pasteStrokes(byLayer:Boolean = false, onBack:Boolean = false) =
        runOperator("GPENCIL_OT_paste", if (byLayer) -1f else 1f, if (onBack) 1f else 0f)
    /** GPENCIL_OT_delete type: 0 points, 1 strokes, 2 frame. */
    fun deleteSelectedStrokes() = runOperator("GPENCIL_OT_delete", 1f).also { if (it) selection.clear() }
    fun deleteSelectedPoints() = runOperator("GPENCIL_OT_delete", 0f).also { if (it) selection.clear() }
    fun applyThicknessModifier(factor:Float, normalize:Boolean=false, thickness:Int=0) =
        runSelectCommand(ProjectGreaseSelect.thicknessModifier(factor, normalize, thickness))
    fun applyOpacityModifier(mode:Int, factor:Float, normalize:Boolean=false, hardness:Float=1f) =
        runSelectCommand(ProjectGreaseSelect.opacityModifier(mode, factor, normalize, hardness))
    fun applyLengthModifier(start:Float, end:Float, mode:Int=ProjectGreaseSelect.LENGTH_RELATIVE) =
        runSelectCommand(ProjectGreaseSelect.lengthModifier(start, end, mode))
    /** Tint the selected strokes toward the current color (vertex colors, like Blender's Tint). */
    fun applyTintModifier(factor:Float, mode:Int=ProjectGreaseSelect.PAINT_BOTH):Boolean {
        val c = linearRgb(materials.colorArgb)
        return runSelectCommand(ProjectGreaseSelect.tintModifier(mode, factor, c[0], c[1], c[2]))
    }
    fun applyColorModifier(hue:Float=0.5f, saturation:Float=1f, value:Float=1f, mode:Int=ProjectGreaseSelect.MODIFY_BOTH) =
        runSelectCommand(ProjectGreaseSelect.colorModifier(mode, hue, saturation, value))
    /** direction: ProjectGreaseSelect.ARRANGE_*; the operator takes Blender's UP -1, DOWN 1, TOP 2, BOTTOM 3. */
    fun arrangeSelection(direction:Int) = runOperator("GPENCIL_OT_stroke_arrange", when (direction) {
        ProjectGreaseSelect.ARRANGE_TOP -> 2f; ProjectGreaseSelect.ARRANGE_UP -> -1f
        ProjectGreaseSelect.ARRANGE_DOWN -> 1f; else -> 3f })
    fun assignActiveMaterialToSelection() = runOperator("GPENCIL_OT_stroke_change_color")
    fun resetSelectionVertexColor(mode:Int=ProjectGreaseSelect.PAINT_BOTH) = paintOp("GPENCIL_OT_stroke_reset_vertex_color", mode.toFloat())
    fun flipSelection() = runOperator("GPENCIL_OT_stroke_flip")
    fun setSelectionCyclic(type:Int) = runOperator("GPENCIL_OT_stroke_cyclical_set", type.toFloat())
    fun snapSelectionToGrid() = runOperator("GPENCIL_OT_snap_to_grid", view.gridSize)
    fun duplicateSelection() = runOperator("GPENCIL_OT_duplicate")
    fun dissolveSelection(type:Int=ProjectGreaseSelect.DISSOLVE_POINTS) = runOperator("GPENCIL_OT_dissolve", type.toFloat())
    fun splitSelection() = runOperator("GPENCIL_OT_stroke_split")
    // ---- Lasso actions: break off, cut, shear (TFM_SHEAR), perspective ----
    /** Break off: the selected points become their own stroke (GPENCIL_OT_stroke_split), so moving
     *  them no longer stretches the rest of the stroke. */
    fun breakOffSelection() = splitSelection()
    /** Cut: copy (GPENCIL_OT_copy) then delete the selected points; Paste brings them back. */
    fun cutSelection():Boolean = copySelection() && deleteSelectedPoints()
    fun selectionBounds():FloatArray? = if (native.handle != 0L) GPNative.nativeSelectedBounds(native.handle) else null
    private fun transformSelection(m:FloatArray):Boolean {
        val ok = native.handle != 0L && GPNative.nativeTransformSelected(native.handle, m)
        if (ok) { history.markEdit(); document.markDirty(); render() }
        return ok
    }
    /** Shear about the selection centre: x += fx * (y - cy), y += fy * (x - cx). */
    fun shearSelection(fx:Float, fy:Float):Boolean {
        val b = selectionBounds() ?: return false
        val cx = (b[0] + b[2]) * 0.5f; val cy = (b[1] + b[3]) * 0.5f
        return transformSelection(floatArrayOf(1f, fx, -fx * cy, fy, 1f, -fy * cx, 0f, 0f, 1f))
    }
    /** Perspective (not a Blender operator; added for touch): the selection box becomes a trapezoid,
     *  kx > 0 narrows the top edge by kx of the width, ky > 0 the right edge by ky of the height. */
    fun perspectiveSelection(kx:Float, ky:Float):Boolean {
        val b = selectionBounds() ?: return false
        val w = b[2] - b[0]; val h = b[3] - b[1]
        if (w < 1f || h < 1f) return false
        val src = floatArrayOf(b[0], b[1], b[2], b[1], b[2], b[3], b[0], b[3])
        val dst = floatArrayOf(b[0] + kx * w * 0.5f, b[1], b[2] - kx * w * 0.5f, b[1] + ky * h * 0.5f,
            b[2], b[3] - ky * h * 0.5f, b[0], b[3])
        return transformSelection(Homography.fromQuads(src, dst) ?: return false)
    }
    // ---- Lasso warp: Blender's lattice deform (project_grease_blender_lattice.c) on the selection ----
    /** The lattice over the selection's box while warping (null otherwise): nu x nv points, u fastest. */
    var warpPoints: FloatArray? = null; private set
    var warpNu = 2; private set
    var warpNv = 2; private set
    /** Lattice interpolation, Blender's KEY_LINEAR 0 / KEY_CARDINAL 1 / KEY_BSPLINE 2. */
    var warpInterp = 0; private set
    private var warpBounds: FloatArray? = null
    val warpActive get() = warpPoints != null
    /** Starts (or regrids) the warp; 2 x 2 is a free-distort box, more points a warp mesh. */
    fun beginWarp(nu:Int = warpNu, nv:Int = warpNv):Boolean {
        if (!warpActive) autokeyHeld()
        if (native.handle == 0L) return false
        if (warpActive) GPNative.nativeLatticeEnd(native.handle, false)
        val b = GPNative.nativeLatticeBegin(native.handle) ?: run { warpPoints = null; com.smitnk.projectgrease.CrashLog.event("WARP begin -> false"); return false }
        com.smitnk.projectgrease.CrashLog.event("WARP begin ${nu}x$nv")
        warpNu = nu.coerceIn(2, 6); warpNv = nv.coerceIn(2, 6); warpBounds = b
        warpPoints = FloatArray(2 * warpNu * warpNv).also { p ->
            for (j in 0 until warpNv) for (i in 0 until warpNu) {
                p[2 * (j * warpNu + i)] = b[0] + (b[2] - b[0]) * i / (warpNu - 1)
                p[2 * (j * warpNu + i) + 1] = b[1] + (b[3] - b[1]) * j / (warpNv - 1)
            }
        }
        onOverlayChanged?.invoke()
        return true
    }
    fun setWarpInterp(i:Int) { warpInterp = i.coerceIn(0, 2); pushWarp() }
    /** Moves lattice point [index] (or every point for -1, a move of the whole box) by dx, dy canvas units. */
    fun dragWarp(index:Int, dx:Float, dy:Float) {
        val p = warpPoints ?: return
        if (index < 0) for (k in p.indices) p[k] += if (k % 2 == 0) dx else dy
        else if (index < p.size / 2) { p[2 * index] += dx; p[2 * index + 1] += dy }
        pushWarp()
    }
    /** The lattice point within radius of x, y (canvas units), or -1. */
    fun warpPointAt(x:Float, y:Float, radius:Float):Int {
        val p = warpPoints ?: return -1
        var best = -1; var bestD = radius * radius
        for (k in 0 until p.size / 2) {
            val d = (p[2 * k] - x) * (p[2 * k] - x) + (p[2 * k + 1] - y) * (p[2 * k + 1] - y)
            if (d <= bestD) { bestD = d; best = k }
        }
        return best
    }
    private fun pushWarp() {
        val p = warpPoints ?: return
        if (GPNative.nativeLatticeUpdate(native.handle, warpNu, warpNv, p, warpInterp)) render()
        onOverlayChanged?.invoke()
    }
    /**
     * Another native operator confirms an open warp silently (it edits the strokes the lattice holds). The overlay
     * then dropped out of step with native: warpPoints still set, every drag pushed to nothing, Cancel reverted nothing.
     * Called before every render: when native no longer has the warp open, the Kotlin side lets go of it too (a warp reverted by a
     * frame / layer change is closed natively as well).
     */
    private fun resyncWarp() {
        if (warpPoints == null || native.handle == 0L || NativeSafe.latticeActive(native.handle)) return
        com.smitnk.projectgrease.CrashLog.event("WARP closed natively (confirmed by another operation, or reverted by a frame / layer change): overlay dropped")
        warpPoints = null; warpBounds = null
        document.markDirty() // the operation that confirmed it records its own undo step; a revert changed nothing
        onOverlayChanged?.invoke()
    }
    /** Apply keeps the warp as one undo step; Cancel puts the points back. */
    fun endWarp(apply:Boolean) {
        if (!warpActive) return
        if (native.handle != 0L) GPNative.nativeLatticeEnd(native.handle, apply)
        com.smitnk.projectgrease.CrashLog.event("WARP ${if (apply) "apply" else "cancel"}")
        warpPoints = null; warpBounds = null
        if (apply) { history.markEdit(); document.markDirty() }
        render(); onOverlayChanged?.invoke()
    }
    fun joinSelection(leaveGaps:Boolean=false) = runOperator("GPENCIL_OT_stroke_join", 0f, if (leaveGaps) 1f else 0f)
    /** GPENCIL_OT_stroke_join (Join and Copy): the joined stroke is new; the originals stay. */
    fun joinCopySelection(leaveGaps:Boolean=false) = runOperator("GPENCIL_OT_stroke_join", 1f, if (leaveGaps) 1f else 0f)
    // ---- Vertex Paint mode: one undo step per drag (dabs do not snapshot history) ----
    var vertexPaintBrush = ProjectGreaseSelect.VPAINT_DRAW
        private set
    /** Lasso Cut mode (Blender's Cutter tool): the lasso cuts the points inside it away. */
    var lassoCut = false
    /** Lasso erases exactly the points inside the loop (not Blender's cutter). */
    var lassoCutInside = false
    /** Draw on back (GP_TOOL_FLAG_PAINT_ONBACK): new strokes go under the frame's other strokes. */
    var drawOnBack = false
    /** Brush random Hue / Saturation / Value per stroke (Vertex Color mode), 0..1 each. */
    var randomHue = 0f; var randomSaturation = 0f; var randomValue = 0f
    var vertexPaintTarget = ProjectGreaseSelect.PAINT_BOTH // brush.cc: gpencil_settings->vertex_mode = GPPAINT_MODE_BOTH
        private set
    fun setVertexPaintBrush(brush:Int) { if (brush in ProjectGreaseSelect.VPAINT_DRAW..ProjectGreaseSelect.VPAINT_TINT) vertexPaintBrush = brush }
    /** Vertex colour palette (Paint.palette swatches): picking one makes it the paint colour. */
    val vertexPalette = androidx.compose.runtime.mutableStateListOf<Int>()
    fun addPaletteColor(argb:Int = materials.colorArgb):Boolean { if (argb in vertexPalette || vertexPalette.size >= 64) return false; vertexPalette.add(argb); document.markDirty(); return true }
    fun removePaletteColor(index:Int):Boolean { if (index !in vertexPalette.indices) return false; vertexPalette.removeAt(index); document.markDirty(); return true }
    fun usePaletteColor(index:Int):Boolean { val c = vertexPalette.getOrNull(index) ?: return false; materials.setColor(c); return true }
    fun setVertexPaintTarget(target:Int) { if (target in ProjectGreaseSelect.PAINT_STROKE..ProjectGreaseSelect.PAINT_BOTH) vertexPaintTarget = target }
    /** Draw mode's Tint tool: paints vertex colour with the active colour instead of drawing. */
    var drawTint by androidx.compose.runtime.mutableStateOf(false)
    /** gpencil_selectmode_vertex (GP_VERTEX_MASK_SELECTMODE_*) and the paint brushes' falloff curve preset. */
    var vertexSelectMask = 0
    /** Viewport Overlay "Vertex Paint Opacity" (gpencil_vertex_paint_opacity): vertex colours shown fainter. */
    var vertexOpacity = 1f
    var paintCurvePreset = 0
    /** Mirror modifier as copies, about the selection median (Blender uses the object origin). */
    fun mirrorSelectionCopy(axisX:Boolean, axisY:Boolean):Boolean {
        val pivot = selectionPivot() ?: return false
        return runSelectCommand(ProjectGreaseSelect.mirrorCopy(axisX, axisY, pivot[0], pivot[1]))
    }
    // ---- Weight Paint: one undo step per drag ----
    var weightPaintGroup = 0
        private set
    var weightPaintValue = 1f
        private set
    /** GPWEIGHT_TOOL_* (Draw, Blur, Average, Smear). */
    var weightPaintBrush = ToolSession.GPWEIGHT_DRAW
        private set
    /** Draw subtracts the weight instead of adding it (Blender's brush direction). */
    var weightPaintSubtract = false
        private set
    fun setWeightPaintBrush(brush:Int) { if (brush in ToolSession.GPWEIGHT_DRAW..ToolSession.GPWEIGHT_SMEAR) weightPaintBrush = brush }
    fun setWeightPaintSubtract(value:Boolean) { weightPaintSubtract = value }
    fun setWeightPaintGroup(group:Int) { if (group >= 0) weightPaintGroup = group }
    fun setWeightPaintValue(value:Float) { weightPaintValue = value.coerceIn(0f, 1f) }
    /** The group to paint: the document's active vertex group, created ("Group") when there is none. */
    fun syncWeightPaintGroup() {
        if (native.handle == 0L) return
        // Weight Paint creates the first group itself (as Blender does on the first stroke): an undo
        // step of its own, so undoing a paint stroke keeps the group.
        if (native.vertexGroupCount() == 0 && native.vertexGroupAdd("Group") >= 0) { history.markEdit(); document.markDirty() }
        val active = native.vertexGroupActive()
        weightPaintGroup = if (active >= 0) active else 0
    }
    fun vertexGroups():List<String> = (0 until native.vertexGroupCount()).map { native.vertexGroupName(it) ?: "Group" }
    fun selectVertexGroup(group:Int):Boolean {
        if (!native.setVertexGroupActive(group)) return false
        weightPaintGroup = group
        render()
        return true
    }
    private fun vertexGroupChanged(ok:Boolean):Boolean {
        if (ok) { history.markEdit(); document.markDirty(); render() }
        return ok
    }
    fun addVertexGroup(name:String = "Group"):Boolean {
        val index = native.vertexGroupAdd(name)
        if (index >= 0) { native.setVertexGroupActive(index); weightPaintGroup = index }
        return vertexGroupChanged(index >= 0)
    }
    fun renameVertexGroup(group:Int, name:String) = vertexGroupChanged(native.vertexGroupRename(group, name))
    fun removeVertexGroup(group:Int):Boolean {
        val ok = native.vertexGroupRemove(group)
        if (ok) syncWeightPaintGroup()
        return vertexGroupChanged(ok)
    }
    fun applyThicknessModifierWithWeights(factor:Float, invert:Boolean=false) =
        runSelectCommand(ProjectGreaseSelect.thicknessModifierVGroup(weightPaintGroup, invert, factor))
    fun selectByVertexColor(threshold:Float=0.05f, extend:Boolean=false):Boolean {
        val c = linearRgb(materials.colorArgb)
        return runSelectCommand(ProjectGreaseSelect.selectVertexColor(c[0], c[1], c[2], threshold, extend))
    }
    fun normalizeSelection(mode:Int, value:Float) = runOperator("GPENCIL_OT_stroke_normalize", mode.toFloat(), value)
    fun simplifySelectionFixed(steps:Int=1) = runOperator("GPENCIL_OT_stroke_simplify_fixed", steps.toFloat())
    fun sampleSelection(length:Float) = runOperator("GPENCIL_OT_stroke_sample", length, 0.1f)
    fun extrudeSelection() = runOperator("GPENCIL_OT_extrude")
    private var randomSeed = 0
    fun selectRandom(ratio:Float=0.5f) = runOperator("GPENCIL_OT_select_random", ratio, (randomSeed++).toFloat(), 1f)
    /** Insert a blank keyframe at the current frame, shifting later frames (GPENCIL_OT_blank_frame_add). */
    fun insertBlankFrame() = runOperator("GPENCIL_OT_blank_frame_add", 0f)
        .also { if (it) { animation.refreshFromNative(); render() } }
    fun setFillColor(argb:Int) = linearRgb(argb).let { c -> runSelectCommand(ProjectGreaseSelect.fillColor(materials.activeMaterial,
        c[0], c[1], c[2], ((argb ushr 24) and 0xFF)/255f)) }
    fun cleanLoosePoints(limit:Int=1) = runOperator("GPENCIL_OT_frame_clean_loose", limit.toFloat())
    /** GPENCIL_OT_frame_clean_fill: deletes the "no fill" boundary strokes (active frame or all frames). */
    fun cleanFillBoundaries(allFrames:Boolean=false) = runOperator("GPENCIL_OT_frame_clean_fill", if (allFrames) 1f else 0f)
    fun cleanDuplicateFrames() = runOperator("GPENCIL_OT_frame_clean_duplicate")
        .also { if (it) { animation.refreshFromNative(); render() } }
    /** GPENCIL_OT_frame_duplicate (Active): go to the next frame, the held drawing is copied there
     *  (nothing when that frame already has a key, as in Blender). */
    fun duplicateFrameToNext():Boolean {
        if (!animation.setFrame(animation.currentFrame + 1)) return false
        val ok = runOperator("GPENCIL_OT_frame_duplicate", 0f)
        animation.refreshFromNative(); render()
        return ok
    }
    /** Paint menu operators (gpencil_vertex_ops.c): with the Vertex Paint selection mask off Blender
     *  treats nothing as selected and the operator applies to every stroke. */
    /** Vertex Paint menu operators (gpencil_vertex_ops.c): with the selection mask off, Blender
     *  works on every stroke, so the selection is cleared first. */
    private fun paintOp(idname:String, vararg props:Float): Boolean {
        if (mode == GreaseMode.VERTEX_PAINT && vertexSelectMask == 0) runOperator("GPENCIL_OT_select_all", ProjectGreaseSelect.ACTION_DESELECT.toFloat())
        return runOperator(idname, *props)
    }
    fun setSelectionVertexColor(mode:Int=vertexPaintTarget):Boolean {
        val c = linearRgb(materials.colorArgb)
        return paintOp("GPENCIL_OT_vertex_color_set", mode.toFloat(), 1f, c[0], c[1], c[2])
    }
    fun invertSelectionVertexColor(mode:Int=vertexPaintTarget) = paintOp("GPENCIL_OT_vertex_color_invert", mode.toFloat())
    fun selectionVertexColorBrightnessContrast(b:Float, c:Float, mode:Int=vertexPaintTarget) =
        paintOp("GPENCIL_OT_vertex_color_brightness_contrast", mode.toFloat(), b, c)
    fun selectionVertexColorHsv(h:Float=0.5f, s:Float=1f, v:Float=1f, mode:Int=vertexPaintTarget) =
        paintOp("GPENCIL_OT_vertex_color_hsv", mode.toFloat(), h, s, v)
    fun selectionVertexColorLevels(offset:Float, gain:Float, mode:Int=vertexPaintTarget) =
        paintOp("GPENCIL_OT_vertex_color_levels", mode.toFloat(), offset, gain)
    /** Rotate (R) by [radians] (counter-clockwise in canvas coordinates) about the pivot point setting. */
    fun rotateSelectedStroke(radians:Float):Boolean = transformOnce(ProjectGreaseSelect.XFORM_ROTATE,-radians,0f)
    /** The centre is the pivot point setting's (Blender has no centre argument); kept for the callers. */
    fun rotateSelectedStrokeAround(radians:Float,centerX:Float,centerY:Float):Boolean = rotateSelectedStroke(radians)
    fun scaleSelectedStroke(scaleX:Float,scaleY:Float):Boolean = transformOnce(ProjectGreaseSelect.XFORM_SCALE,scaleX,scaleY)
    fun scaleSelectedStrokeAround(scaleX:Float,scaleY:Float,centerX:Float,centerY:Float):Boolean = scaleSelectedStroke(scaleX,scaleY)
    fun mirrorSelectedStroke(mirrorX:Boolean,mirrorY:Boolean):Boolean = mirrorSelectedStrokeAround(mirrorX,mirrorY,0f,0f)
    /** Mirror (Ctrl M, X / Y axis) about the pivot point setting. */
    fun mirrorSelectedStrokeAround(mirrorX:Boolean,mirrorY:Boolean,centerX:Float,centerY:Float):Boolean =
        (mirrorX && transformOnce(ProjectGreaseSelect.XFORM_MIRROR,0f,0f)) or (mirrorY && transformOnce(ProjectGreaseSelect.XFORM_MIRROR,1f,0f))
    /** GPENCIL_OT_stroke_subdivide: a point between each pair of selected points, `level` times. */
    fun subdivideSelectedStroke(level:Int=1):Boolean = runOperator("GPENCIL_OT_stroke_subdivide", level.coerceIn(1, 10).toFloat())
    fun closeSelectedStroke():Boolean{val i=selection.selectedStroke;if(i<0)return false;val ok=native.closeStroke(i);if(ok){history.markEdit();document.markDirty();render()};return ok}
    fun trimSelectedStroke(from:Int,to:Int,keepSinglePoint:Boolean=true):Boolean{val i=selection.selectedStroke;if(i<0)return false;val ok=native.trimStroke(i,from,to,keepSinglePoint);if(ok){history.markEdit();document.markDirty();render()};return ok}
    fun reverseSelectedStroke():Boolean {
        val index=selection.selectedStroke
        if(index<0)return false
        val ok=native.reverseStroke(index)
        if(ok)history.markEdit()
        return ok
    }
    fun uniformSubdivideSelectedStroke(targetPoints:Int):Boolean {
        val index=selection.selectedStroke
        if(index<0)return false
        val ok=native.uniformSubdivideStroke(index,targetPoints)
        if(ok)history.markEdit()
        return ok
    }
    fun shrinkSelectedStroke(distance:Float,mode:Int):Boolean {
        val index=selection.selectedStroke
        if(index<0)return false
        val ok=native.shrinkStroke(index,distance,mode)
        if(ok)history.markEdit()
        return ok
    }
    fun randomizeSelectedStrokeColor():Boolean {
        val index=selection.selectedStroke
        if(index<0)return false
        val ok=native.randomizeStrokeColor(index)
        if(ok)history.markEdit()
        return ok
    }

    /** GPENCIL_OT_stroke_trim: each selected stroke trimmed at its self-intersection. */
    fun trimSelectedStrokeToIntersection():Boolean = runOperator("GPENCIL_OT_stroke_trim")
    fun splitSelectedStroke(beforeIndex:Int):Boolean{val i=selection.selectedStroke;if(i<0)return false;val ok=native.splitStroke(i,beforeIndex);if(ok){history.markEdit();document.markDirty();render()};return ok}
    /**
     * Undo/redo restore the selection with the document (GP_STROKE_SELECT is stroke data): the
     * "selected stroke" the stroke menu acts on follows it instead of being dropped.
     */
    private fun restoreSelectedStroke() {
        val first = native.docQuery(ProjectGreaseSelect.DOC_Q_SELECTED_STROKES)?.firstOrNull()?.toInt()
        if (first != null && first >= 0) selection.note(first) else selection.clear()
    }
    fun undo():Boolean {
        if (warpActive) { endWarp(false); return true } // undo during a warp cancels it
        cancelActiveGestures()
        return afterHistoryStep(history.undo())
    }
    /** Edit > Undo History: jump to step [index]. */
    fun undoHistoryJump(index:Int):Boolean {
        if (warpActive) endWarp(false)
        cancelActiveGestures()
        return afterHistoryStep(history.jump(index))
    }
    private fun afterHistoryStep(ok:Boolean):Boolean {
        if (ok) {
            // a memfile step from before armature Edit mode is Object mode again (the rig's mode is in it)
            if (rigActive && rig.exists) objectMode = rig.mode == RigController.MODE_OBJECT
            else if (!rig.exists) rigActive = false // undoing the armature's creation
            // the step may have removed the layer / material / vertex group the UI had selected
            native.activeLayer().takeIf { it >= 0 }?.let { selectedLayer = it }
            if (materials.activeMaterial >= native.materialCount()) materials.select(0)
            if (weightPaintGroup >= native.vertexGroupCount()) weightPaintGroup = native.vertexGroupActive().coerceAtLeast(0)
            validateGizmo()
            if (bezierEditing) bezierEditing = native.handle != 0L && GPNative.nativeCurveEditOn(native.handle)
            reapplyOnion()
            restoreSelectedStroke()
            animation.refresh()
            document.markDirty()
            render()
        }
        return ok
    }
    fun redo():Boolean {
        if (warpActive) endWarp(false) // committing would record a step and drop the redo tail
        cancelActiveGestures()
        return afterHistoryStep(history.redo())
    }

    // =========================================================================================
    // Batch 21: keyframe types, frame selection, layer blend / tint / line change, materials,
    // onion filter, canvas handles of modifiers, primitive edit phase, box / circle select.
    // =========================================================================================
    private fun docChanged(ok:Boolean):Boolean { if (ok) { history.markEdit(); document.markDirty(); render() }; return ok }

    /** Key type of keyframe [frame] (BEZT_KEYTYPE_*) on the active layer, 0 when not a keyframe. */
    fun frameKeyType(frame:Int):Int = animation.keyTypes[frame] ?: 0
    /** Sets the key type of keyframe [frame]; the selected keyframes too when [frame] is one of them. */
    /** Pivot, proportional editing and increment snapping (ToolSettings) for selection transforms. */
    var transformSettings by androidx.compose.runtime.mutableStateOf(ProjectGreaseSelect.TransformSettings())
    /** Next canvas tap places the 2D cursor (pivot "2D Cursor"). */
    var placingCursor2D = false
    fun setPivot(pivot:Int):Boolean { if (pivot !in ProjectGreaseSelect.PIVOT_MEDIAN..ProjectGreaseSelect.PIVOT_CURSOR) return false; transformSettings = transformSettings.copy(pivot = pivot); render(); return true }
    /** 2D cursor placement (tap with the 2D Cursor pivot). */
    fun setCursor2D(x:Float, y:Float) { if (x.isFinite() && y.isFinite()) { transformSettings = transformSettings.copy(cursorX = x, cursorY = y); render() } }
    fun toggleProportional():Boolean { transformSettings = transformSettings.copy(proportional = !transformSettings.proportional); render(); return transformSettings.proportional }
    fun setProportionalConnected(on:Boolean) { transformSettings = transformSettings.copy(connected = on) }
    fun setProportionalFalloff(falloff:Int):Boolean { if (falloff !in ProjectGreaseSelect.FALLOFF_VALUES) return false; transformSettings = transformSettings.copy(falloff = falloff); return true }
    /** Proportional size (pinch while transforming), clamped like Blender's 0.00001..5000 range. */
    fun setProportionalSize(size:Float) { if (size.isFinite()) { transformSettings = transformSettings.copy(size = size.coerceIn(0.00001f, 5000f)); restartTransform(); render() } }
    fun setSnapIncrement(increment:Float) { transformSettings = transformSettings.copy(snapIncrement = if (increment.isFinite() && increment > 0f) increment else 0f) }
    // ---- Stroke transform: Blender 3.6.23's transform modal (native project_grease_transform.c) ----
    private var transformMode by androidx.compose.runtime.mutableIntStateOf(-1)
    private var transformValue = floatArrayOf(0f, 0f)
    val transformOpen:Boolean get() = transformMode >= 0
    /** The transform of the active Move / Rotate / Scale tool, during and after its drags (the lock chips show for it); -1: none. */
    var transformBarMode by androidx.compose.runtime.mutableIntStateOf(-1)
    /** Axis constraint (transform_constraints.c): X 1 | Y 2 | Z 4, two axes = a plane lock (Shift+the other); kept for the next drags. */
    var transformAxes by androidx.compose.runtime.mutableIntStateOf(0); private set
    /** TransformKeys.ORIENT_GLOBAL / LOCAL (V3D_ORIENT_*). */
    var transformOrient by androidx.compose.runtime.mutableIntStateOf(TransformKeys.ORIENT_GLOBAL); private set
    /** Blender's numinput header text while values are typed; null when no typing. */
    var transformNumText by androidx.compose.runtime.mutableStateOf<String?>(null); private set
    /** Sets the constraint (live on the open transform). axes 0 removes it. */
    fun setTransformConstraint(axes:Int, orient:Int = transformOrient):Boolean {
        if (axes !in 0..7 || orient !in TransformKeys.ORIENT_GLOBAL..TransformKeys.ORIENT_LOCAL) return false
        transformAxes = axes; transformOrient = orient
        if (!transformOpen) return true
        val ok = GPNative.nativeTransformModal(native.handle, 4, floatArrayOf(axes.toFloat(), orient.toFloat()))
        if (ok) render()
        return ok
    }
    /** Typed value (Blender's numinput): opens the transform of [mode] if none is open, then one key
     *  (digit, '.', '-' negate, '=' expression, + * / ( ), TransformKeys.BACKSPACE / TAB). Applies live. */
    fun transformNumKey(key:Int, mode:Int = transformBarMode):Boolean {
        if (!transformOpen && (mode !in ProjectGreaseSelect.XFORM_TRANSLATE..ProjectGreaseSelect.XFORM_SCALE || !beginTransform(mode))) return false
        val text = GPNative.nativeTransformNumInput(native.handle, key) ?: return false
        transformNumText = text
        render()
        return true
    }
    /** Opens the transform of the selection (mode XFORM_*): TransData, proportional factors and pivot
     *  are made once, from the settings now; false when nothing is selected. */
    fun beginTransform(mode:Int):Boolean {
        endTransform()
        val s = transformSettings
        fun f(b:Boolean) = if (b) 1f else 0f
        val args = floatArrayOf(mode.toFloat(), s.pivot.toFloat(), s.cursorX, s.cursorY, f(s.proportional), f(s.connected),
            s.falloff.toFloat(), s.size, f(sculpt.frameFalloff), f(s.snapIncrement > 0f), s.snapIncrement)
        if (native.handle == 0L || !GPNative.nativeTransformModal(native.handle, 0, args)) return false
        if (transformAxes != 0) GPNative.nativeTransformModal(native.handle, 4, floatArrayOf(transformAxes.toFloat(), transformOrient.toFloat()))
        transformMode = mode; transformValue = floatArrayOf(if (mode == ProjectGreaseSelect.XFORM_SCALE) 1f else 0f, if (mode == ProjectGreaseSelect.XFORM_SCALE) 1f else 0f)
        return true
    }
    /** The gesture's total value since begin: (dx, dy), (angle in Blender's sign, 0), (sx, sy), (axis, 0). */
    fun updateTransform(a:Float, b:Float):Boolean {
        if (!transformOpen || !a.isFinite() || !b.isFinite()) return false
        transformValue = floatArrayOf(a, b)
        val ok = GPNative.nativeTransformModal(native.handle, 1, transformValue)
        if (ok) render()
        return ok
    }
    /** Confirm (one undo step) or cancel (the points go back). */
    fun endTransform(cancel:Boolean = false):Boolean {
        if (!transformOpen) return false
        transformMode = -1
        transformNumText = null
        val ok = native.handle != 0L && GPNative.nativeTransformModal(native.handle, if (cancel) 3 else 2, null)
        if (ok && !cancel) { history.markEdit(); document.markDirty() }
        render()
        return ok
    }
    /** Blender recomputes the proportional factors when the size changes mid-transform. */
    private fun restartTransform() {
        if (!transformOpen || native.handle == 0L) return
        val mode = transformMode; val v = transformValue
        transformMode = -1
        GPNative.nativeTransformModal(native.handle, 3, null)
        if (beginTransform(mode)) updateTransform(v[0], v[1])
    }
    private fun transformOnce(mode:Int, a:Float, b:Float):Boolean {
        if (!beginTransform(mode)) return false
        val ok = updateTransform(a, b)
        return endTransform(cancel = !ok) && ok
    }
    /** The transform centre of the pivot setting, for the gesture's angle / radius (Blender's center2d). */
    fun transformCenter():FloatArray? {
        val s = transformSettings
        return when (s.pivot) {
            ProjectGreaseSelect.PIVOT_CURSOR -> floatArrayOf(s.cursorX, s.cursorY)
            ProjectGreaseSelect.PIVOT_BOUNDS -> selectionBounds()?.takeIf { it.size >= 4 }?.let { b -> floatArrayOf((b[0] + b[2]) / 2f, (b[1] + b[3]) / 2f) }
            else -> selectionPivot()
        }
    }
    /** Dope sheet (action editor) frame operators; each is one undo step. */
    private fun runFrameCommand(c:ProjectGreaseSelect.Command?):Boolean {
        if (c == null) return false
        val ok = native.applyEditCommand(c.id, c.args)
        animation.refreshKeyInfo()
        return docChanged(ok)
    }
    fun boxSelectFrames(fmin:Int, fmax:Int, extend:Boolean = false) = runFrameCommand(ProjectGreaseSelect.framesSelectRange(fmin, fmax, extend))
    fun moveSelectedFrames(offset:Int) = offset != 0 && runFrameCommand(ProjectGreaseSelect.framesMove(offset))
    fun scaleSelectedFrames(factor:Float) = runFrameCommand(ProjectGreaseSelect.framesScale(animation.currentFrame, factor))
    fun copySelectedFrames():Boolean { val c = ProjectGreaseSelect.framesCopy(); return native.applyEditCommand(c.id, c.args) }
    fun pasteFrames() = runFrameCommand(ProjectGreaseSelect.framesPaste(animation.currentFrame))
    fun setDashSegments(offset:Int, segments:List<Pair<Int,Int>>) = docChanged(ProjectGreaseSelect.dashSegments(offset, segments)?.let { native.applyEditCommand(it.id, it.args) } ?: false)
    /**
     * ACTION_OT_keyframe_type: applies to the selected keyframes when [frame] is one of them or is not a
     * keyframe itself (long press on a hold cell with a selection); otherwise just to [frame].
     */
    fun setFrameKeyType(frame:Int, type:Int):Boolean {
        val selected = animation.selectedFrames.filter { it in animation.keyframes }.toSet()
        val isKey = frame in animation.keyframes
        val targets = when {
            frame in selected -> selected
            !isKey -> selected
            else -> setOf(frame)
        }
        if (targets.isEmpty()) return false
        var any = false
        for (f in targets) ProjectGreaseSelect.frameKeyType(f, type)?.let { any = native.applyEditCommand(it.id, it.args) || any }
        animation.refreshKeyInfo()
        return docChanged(any)
    }
    // ---- scene markers and preview range (TimelineRules); each change is one undo step ----
    private fun timelineChanged(state:TimelineState?):Boolean {
        if (!animation.applyTimeline(state)) return false
        history.markEdit(); document.markDirty(); return true
    }
    private fun markerEdit(rule:(List<TimeMarker>) -> List<TimeMarker>?):Boolean =
        timelineChanged(rule(animation.timeline.markers)?.let { animation.timeline.copy(markers = it) })
    /** MARKER_OT_add at the current frame (named "F_<frame>", selected alone); refused when one is there. */
    fun addMarker(frame:Int = animation.currentFrame) = markerEdit { TimelineRules.addMarker(it, frame) }
    fun renameMarker(name:String) = markerEdit { TimelineRules.renameMarker(it, name) }
    fun moveSelectedMarkers(offset:Int) = markerEdit { TimelineRules.moveMarkers(it, offset) }
    fun deleteSelectedMarkers() = markerEdit { TimelineRules.deleteMarkers(it) }
    /** Marker selection is not an undo step in this app (frame selection is not either). */
    fun selectMarker(frame:Int, extend:Boolean = false):Boolean =
        animation.applyTimeline(animation.timeline.copy(markers = TimelineRules.selectMarker(animation.timeline.markers, frame, extend)))
    fun setPreviewRange(start:Int, end:Int) = timelineChanged(animation.timeline.copy(preview = TimelineRules.setPreviewRange(start, end)))
    fun clearPreviewRange() = timelineChanged(animation.timeline.copy(preview = PreviewRange()))
    /** Timeline drag: moves the current frame to the whole frame under [position] (no undo step, like Blender). */
    fun scrubTo(position:Float):Boolean { stopPlayback(); val ok = animation.scrubTo(position); if (ok) render(); return ok }

    /** Timeline frame selection (GP_FRAME_SELECT): replace, toggle or extend; drives multiframe editing. */
    fun selectTimelineFrame(frame:Int, mode:Int = ProjectGreaseSelect.FRAME_SELECT_TOGGLE):Boolean {
        val c = ProjectGreaseSelect.frameSelect(frame, mode)
        val ok = native.applyEditCommand(c.id, c.args)
        animation.refreshKeyInfo()
        // GP_FRAME_SELECT is in the undo snapshots: a selection left out of the history is rolled back
        // (or brought back) by the next undo / redo, so it is a step like Blender's action.select ops
        if (ok) { history.markEdit(); document.markDirty(); render() }
        return ok
    }
    fun deselectTimelineFrames():Boolean {
        val c = ProjectGreaseSelect.frameDeselect()
        val ok = native.applyEditCommand(c.id, c.args)
        animation.refreshKeyInfo()
        if (ok) { history.markEdit(); document.markDirty(); render() }
        return ok
    }

    // ---- layer blend / tint / line change / pass (saved in the project file) ----
    fun setLayerBlend(mode:Int, layer:Int = selectedLayer):Boolean =
        ProjectGreaseSelect.layerBlend(layer, mode)?.let { docChanged(native.applyEditCommand(it.id, it.args)) } ?: false
    fun setLayerTint(argb:Int, factor:Float, layer:Int = selectedLayer):Boolean {
        val c = linearRgb(argb)
        val cmd = ProjectGreaseSelect.layerTint(layer, c[0], c[1], c[2], factor.coerceIn(0f, 1f))
        return docChanged(native.applyEditCommand(cmd.id, cmd.args))
    }
    fun setLayerLineChange(px:Int, layer:Int = selectedLayer):Boolean =
        docChanged(ProjectGreaseSelect.layerLineChange(layer, px).let { native.applyEditCommand(it.id, it.args) })
    fun setLayerPass(pass:Int, layer:Int = selectedLayer):Boolean =
        docChanged(ProjectGreaseSelect.layerPass(layer, pass).let { native.applyEditCommand(it.id, it.args) })

    // ---- materials: name, order, lock / hide / solo, line type, pass ----
    /** Gradient fill (GP_MATERIAL_FILL_STYLE_GRADIENT); null turns it back to a solid fill. */
    fun setMaterialGradient(slot:Int, gradient:FloatArray?):Boolean {
        val g = gradient ?: (materialRecord(slot)?.gradient ?: return false)
        return docChanged(ProjectGreaseSelect.materialGradient(slot, gradient != null, g)?.let { native.applyEditCommand(it.id, it.args) } ?: false)
    }
    fun setMaterialOptions(slot:Int, strokeHoldout:Boolean, fillHoldout:Boolean, selfOverlap:Boolean) =
        docChanged(ProjectGreaseSelect.materialOptions(slot, strokeHoldout, fillHoldout, selfOverlap).let { native.applyEditCommand(it.id, it.args) })
    fun materialRecord(slot:Int = materials.activeMaterial):MaterialRecord? = NativeDocumentAdapter(native).materialRecord(slot)
    fun materialName(slot:Int):String = native.materialName(slot)?.takeIf { it.isNotBlank() } ?: "Material ${slot + 1}"
    fun renameMaterial(slot:Int, name:String):Boolean {
        return docChanged(native.setMaterialName(slot, name.trim()))
    }
    /** Moves a slot (GPENCIL_OT_material_slot_move): strokes keep their material, textures follow. */
    fun moveMaterial(slot:Int, delta:Int):Boolean {
        val to = slot + delta
        if (slot !in 0 until native.materialCount() || to !in 0 until native.materialCount()) return false
        val c = ProjectGreaseSelect.materialMove(slot, to)
        if (!native.applyEditCommand(c.id, c.args)) return false
        remapMaterialTextures(slot, to)
        if (materials.activeMaterial == slot) materials.select(to)
        else if (materials.activeMaterial == to) materials.select(slot)
        return docChanged(true)
    }
    private fun remapMaterialTextures(from:Int, to:Int) {
        fun map(slot:Int) = when {
            slot == from -> to
            from < to && slot in (from + 1)..to -> slot - 1
            from > to && slot in to until from -> slot + 1
            else -> slot
        }
        val t = HashMap(materialTextures); val img = HashMap(textureImages)
        clearTextures()
        for ((k, v) in t) materialTextures[map(k / 2) * 2 + k % 2] = v
        for ((k, v) in img) textureImages[map(k / 2) * 2 + k % 2] = v
        reapplyTextureSettings(); reuploadTextures()
    }
    fun setMaterialLocked(slot:Int, locked:Boolean):Boolean {
        val r = materialRecord(slot) ?: return false
        return docChanged(ProjectGreaseSelect.materialFlags(slot, locked, !r.visible).let { native.applyEditCommand(it.id, it.args) })
    }
    fun setMaterialHidden(slot:Int, hidden:Boolean):Boolean {
        val r = materialRecord(slot) ?: return false
        return docChanged(ProjectGreaseSelect.materialFlags(slot, r.locked, hidden).let { native.applyEditCommand(it.id, it.args) })
    }
    fun soloMaterial(slot:Int = materials.activeMaterial):Boolean =
        docChanged(ProjectGreaseSelect.materialSolo(slot).let { native.applyEditCommand(it.id, it.args) })
    fun setMaterialLineType(mode:Int, alignment:Int = 0, rotation:Float = 0f, slot:Int = materials.activeMaterial):Boolean =
        ProjectGreaseSelect.materialMode(slot, mode, alignment, rotation)?.let { docChanged(native.applyEditCommand(it.id, it.args)) } ?: false
    fun setMaterialPass(pass:Int, slot:Int = materials.activeMaterial):Boolean =
        docChanged(ProjectGreaseSelect.materialPass(slot, pass).let { native.applyEditCommand(it.id, it.args) })

    // ---- onion keyframe-type filter and loop (bGPdata.onion_keytype / GP_ONION_LOOP) ----
    fun setOnionFilter(keyType:Int = onion.keyTypeFilter, loop:Boolean = onion.loop):Boolean {
        val c = ProjectGreaseSelect.onionFilter(keyType, loop) ?: return false
        native.applyEditCommand(c.id, c.args)
        onion.setFilter(keyType, loop)
        render()
        return true
    }

    // ---- modifier custom curve and canvas handles ----
    fun setModifierCurve(index:Int, use:Boolean, points:List<Pair<Float,Float>>, layer:Int = selectedLayer):Boolean {
        val m = modifiers(layer).getOrNull(index) ?: return false
        return modifierChanged(ModifierStackCommands.setAll(native, layer, index, ModifierSpecs.withCurve(m.params, use, CurvePoints.clean(points).take(7))))
    }
    /** The modifier whose handles are shown and dragged on the canvas (Hook, Lattice, Weight Proximity, Mirror). */
    var gizmo:Pair<Int,Int>? = null; private set
    val gizmoActive:Boolean get() = gizmo != null
    /** Drops a gizmo whose modifier or layer is gone (it would otherwise take every touch, invisibly). */
    private fun validateGizmo() {
        if (gizmo != null && gizmoHandles().isEmpty()) { gizmo = null; gizmoDrag = -1; onOverlayChanged?.invoke() }
    }
    fun editModifierHandles(index:Int?, layer:Int = selectedLayer) {
        gizmo = index?.let { layer to it }
        onOverlayChanged?.invoke()
        render()
    }
    fun gizmoHandles():List<Pair<Float,Float>> {
        val (layer, index) = gizmo ?: return emptyList()
        val m = modifiers(layer).getOrNull(index) ?: return emptyList()
        return ModifierSpecs.canvasHandles(m.type, m.params)
    }
    private var gizmoDrag = -1
    private fun gizmoPress(x:Float, y:Float):Boolean {
        val handles = gizmoHandles()
        gizmoDrag = CurvePoints.hit(handles, x, y, curveHitRadius())
        return gizmoDrag >= 0
    }
    private fun gizmoMove(x:Float, y:Float) {
        val (layer, index) = gizmo ?: return
        if (gizmoDrag < 0) return
        val m = modifiers(layer).getOrNull(index) ?: return
        if (ModifierStackCommands.setAll(native, layer, index, ModifierSpecs.moveHandle(m.type, m.params, gizmoDrag, x, y))) {
            document.markDirty(); render(); onOverlayChanged?.invoke()
        }
    }
    private fun gizmoRelease() { if (gizmoDrag >= 0) history.markEdit(); gizmoDrag = -1 }

    // ---- primitive edit phase (gpencil_primitive.c IN_PROGRESS / edit handles) ----
    private val shapeEdit = ShapeEditSession()
    val shapeEditing:Boolean get() = shapeEdit.isActive
    fun shapeHandles():List<Pair<Float,Float>> = shapeEdit.handles()
    /** Subdivisions (Blender's "edges", + / - keys); 0 = Blender's default for the type. */
    fun shapeSubdivisions():Int = shapeEdit.edges
    fun changeShapeSubdivisions(delta:Int):Boolean {
        if (!shapeEdit.isActive) return false
        val base = if (shapeEdit.edges > 0) shapeEdit.edges else GPNative.nativeBlenderPrimitiveDefaultEdges(shapeEdit.type).coerceAtLeast(1)
        shapeEdit.edges = (base + delta).coerceIn(1, 128)
        showShapePreview(); return true
    }
    /** Extrude (E key): a line becomes a polyline with a new end point to drag. */
    fun extrudeShape():Boolean = shapeEdit.extrude().also { if (it) showShapePreview() }
    fun confirmShape():Boolean {
        if (!shapeEdit.isActive) return false
        val type = shapeEdit.effectiveType()
        val anchors = shapeEdit.anchors(); val edges = shapeEdit.edges
        shapeEdit.reset(); showPrimitivePreview(null); onOverlayChanged?.invoke()
        val ok = commitPrimitive(type, anchors, edges)
        com.smitnk.projectgrease.CrashLog.event("SHAPE confirm type $type, ${anchors.size} control points -> ok=$ok")
        if (!ok) render()
        return ok
    }
    fun cancelShape() { shapeEdit.reset(); showPrimitivePreview(null); onOverlayChanged?.invoke(); render() }
    private fun showShapePreview() {
        showPrimitivePreview(blenderPrimitivePointsEdges(shapeEdit.effectiveType(), shapeEdit.anchors(), shapeEdit.edges))
        onOverlayChanged?.invoke()
    }
    private fun blenderPrimitivePointsEdges(type:Int, anchors:List<Pair<Float,Float>>, edges:Int):FloatArray? {
        if (anchors.size < 2) return null
        val packed = FloatArray(anchors.size * 2)
        anchors.forEachIndexed { i, p -> packed[i * 2] = p.first; packed[i * 2 + 1] = p.second }
        val points = GPNative.nativeGenerateBlenderPrimitive(type, packed, edges, false) ?: return null
        return if (points.size >= 4 && points.size % 2 == 0) points else null
    }

    // ---- box / circle select tools ----
    private var areaStart:Pair<Float,Float>? = null
    private var areaFirstDab = true
    private var circleBatchOpen = false
    private fun endCircleBatch() { if (circleBatchOpen) { circleBatchOpen = false; if (history.isBatching) history.endBatch() } }
    /** Box being dragged (canvas units, x0 y0 x1 y1) for the overlay, or null. */
    var boxSelectRect:FloatArray? = null; private set
    fun circleSelectRadius():Float = brushes.size.coerceAtLeast(4f)
}

/** Constants of the transform's constraint / numeric input (project_grease_transform.h, project_grease_numinput.h). */
object TransformKeys {
    const val ORIENT_GLOBAL = 0 // V3D_ORIENT_GLOBAL
    const val ORIENT_LOCAL = 1  // V3D_ORIENT_LOCAL
    const val BACKSPACE = 8     // PG_NUM_KEY_BACKSPACE
    const val TAB = 9           // PG_NUM_KEY_TAB
}
