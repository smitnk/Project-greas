package com.smitnk.projectgrease.ui

import android.media.MediaCodec
import android.media.MediaCodecInfo
import android.media.MediaFormat
import android.media.MediaMuxer
import com.smitnk.projectgrease.editor.EditorController
import com.smitnk.projectgrease.editor.VideoFrames
import java.io.File
import java.io.FileDescriptor
import java.util.concurrent.CountDownLatch
import java.util.concurrent.atomic.AtomicInteger
import android.content.Context
import android.media.Image
import com.smitnk.projectgrease.editor.AudioStrip
import java.nio.ByteBuffer

/**
 * MP4 (H.264) export of the project's frame range: every frame rendered offscreen by
 * [EditorController.renderExportFrames] (project settings start..end, held frames repeat their
 * keyframe), converted to YUV 4:2:0 into the encoder's input images, encoded by MediaCodec and
 * written by MediaMuxer at the project fps. Frames are rendered on the calling (GL) thread; YUV conversion,
 * audio mix, encoding and muxing run on a background thread. Returns the number of frames written (0 on failure).
 */
object VideoExport {
    /** Poll rounds (about 10 ms each) without progress after which the encoder is given up on. */
    private const val MAX_IDLE = 500

    fun exportToFile(controller: EditorController, file: File): Int {
        val n = exportBlocking(controller, { runCatching { MediaMuxer(file.absolutePath, MediaMuxer.OutputFormat.MUXER_OUTPUT_MPEG_4) }.getOrNull() }, {})
        if (n <= 0) runCatching { file.delete() } // a failed export leaves no half-written file
        return n
    }

    fun exportToDescriptor(controller: EditorController, fd: FileDescriptor): Int =
        exportBlocking(controller, { runCatching { MediaMuxer(fd, MediaMuxer.OutputFormat.MUXER_OUTPUT_MPEG_4) }.getOrNull() }, {})

    private fun exportBlocking(controller: EditorController, openMuxer: () -> MediaMuxer?, cleanup: () -> Unit): Int {
        val result = AtomicInteger(0); val latch = CountDownLatch(1)
        exportAsync(controller, openMuxer, cleanup) { result.set(it); latch.countDown() }
        latch.await()
        return result.get()
    }

    /**
     * Renders the frames on the calling thread (the engine's GL context) and encodes them on a worker
     * thread. [openMuxer] and [cleanup] run on the worker (SAF descriptor open / close); [onDone] gets
     * the number of frames written (0 on failure) on the worker thread.
     */
    fun exportAsync(controller: EditorController, openMuxer: () -> MediaMuxer?, cleanup: () -> Unit, onDone: (Int) -> Unit) {
        val srcW = controller.document.canvasWidth
        val (w, h) = VideoFrames.evenSize(srcW, controller.document.canvasHeight)
        val fps = controller.projectSettings.fps.coerceIn(1, 120)
        val s = controller.projectSettings
        val first = s.frameStart.coerceAtLeast(1)
        val ctx = controller.audioPlayback?.appContext
        val strips = if (ctx == null) emptyList() else controller.audioStrips.toList()
        val session = Session(srcW, w, h, fps, ctx, strips, first, s.frameEnd.coerceAtLeast(first) - first + 1)
        val worker = FrameWorker()
        worker.submit { session.start(openMuxer()) }
        val ok = try {
            controller.renderExportFrames(false) { _, argb -> worker.submit { session.frame(argb) } }
        } catch (e: Exception) { false }
        worker.finish({ session.finish(ok && worker.failure == null) }) { n -> runCatching(cleanup); onDone(n) }
    }

    /** The encoder side of one export; every method runs on the worker thread, in order. */
    private class Session(
        val srcW: Int, val w: Int, val h: Int, val fps: Int,
        val ctx: Context?, val strips: List<AudioStrip>, val first: Int, val count: Int
    ) {
        private var muxer: MediaMuxer? = null
        private var codec: MediaCodec? = null
        private var audio: AudioMix.Encoded? = null
        private var track = -1
        private var muxing = false
        private var frames = 0
        private val info = MediaCodec.BufferInfo()

        fun start(m: MediaMuxer?) {
            muxer = m ?: error("no muxer")
            val format = MediaFormat.createVideoFormat(MediaFormat.MIMETYPE_VIDEO_AVC, w, h).apply {
                setInteger(MediaFormat.KEY_COLOR_FORMAT, MediaCodecInfo.CodecCapabilities.COLOR_FormatYUV420Flexible)
                setInteger(MediaFormat.KEY_BIT_RATE, VideoFrames.bitRate(w, h, fps))
                setInteger(MediaFormat.KEY_FRAME_RATE, fps)
                setInteger(MediaFormat.KEY_I_FRAME_INTERVAL, 1)
            }
            val c = MediaCodec.createEncoderByType(MediaFormat.MIMETYPE_VIDEO_AVC)
            codec = c
            // the sound strips, mixed and encoded first: the muxer needs every track before it starts
            audio = if (ctx == null || strips.isEmpty()) null else AudioMix.encodeForExport(ctx, strips, fps, first, count)
            c.configure(format, null, null, MediaCodec.CONFIGURE_FLAG_ENCODE)
            c.start()
        }

        private fun drain(endOfStream: Boolean) {
            val c = codec ?: return
            val mx = muxer ?: return
            var idle = 0
            while (true) {
                val index = c.dequeueOutputBuffer(info, if (endOfStream) 10_000L else 0L)
                when {
                    index == MediaCodec.INFO_OUTPUT_FORMAT_CHANGED -> {
                        idle = 0
                        if (!muxing) {
                            track = mx.addTrack(c.outputFormat)
                            val a = audio
                            val audioTrack = if (a != null) mx.addTrack(a.format) else -1
                            mx.start(); muxing = true
                            if (a != null && audioTrack >= 0) for ((bytes, ai) in a.samples) mx.writeSampleData(audioTrack, ByteBuffer.wrap(bytes), ai)
                        }
                    }
                    index >= 0 -> {
                        idle = 0
                        val buf = c.getOutputBuffer(index)
                        if (buf != null && info.size > 0 && muxing && (info.flags and MediaCodec.BUFFER_FLAG_CODEC_CONFIG) == 0) {
                            buf.position(info.offset); buf.limit(info.offset + info.size)
                            mx.writeSampleData(track, buf, info)
                        }
                        c.releaseOutputBuffer(index, false)
                        if ((info.flags and MediaCodec.BUFFER_FLAG_END_OF_STREAM) != 0) return
                    }
                    else -> { // try again later (or buffers changed): wait for the last frames only when finishing
                        if (!endOfStream) return
                        if (++idle > MAX_IDLE) error("encoder did not finish")
                    }
                }
            }
        }

        private fun inputBuffer(c: MediaCodec): Int {
            var tries = 0
            while (true) {
                val i = c.dequeueInputBuffer(10_000L)
                if (i >= 0) return i
                drain(false)
                if (++tries > MAX_IDLE) error("encoder input stalled")
            }
        }

        fun frame(argb: IntArray) {
            val c = codec ?: error("encoder not started")
            val index = inputBuffer(c)
            val image = runCatching { c.getInputImage(index) }.getOrNull()
            try {
                var size = w * h * 3 / 2
                if (image != null) fillImage(image, argb)
                else { val bb = c.getInputBuffer(index) ?: error("no input buffer"); fillBuffer(bb, argb); size = minOf(size, bb.capacity()) }
                c.queueInputBuffer(index, 0, size, VideoFrames.presentationTimeUs(frames, fps), 0)
            } finally { runCatching { image?.close() } }
            frames++
            drain(false)
        }

        private fun fillImage(image: Image, argb: IntArray) {
            val planes = image.planes
            val yb = planes[0].buffer; val ub = planes[1].buffer; val vb = planes[2].buffer
            val yBase = yb.position(); val uBase = ub.position(); val vBase = vb.position()
            val y = ByteArray(yb.remaining()); val u = ByteArray(ub.remaining()); val v = ByteArray(vb.remaining())
            yb.duplicate().get(y); ub.duplicate().get(u); vb.duplicate().get(v)
            VideoFrames.argbToYuv420(argb, srcW, w, h, y, planes[0].rowStride, planes[0].pixelStride,
                u, v, planes[1].rowStride, planes[1].pixelStride, planes[2].rowStride, planes[2].pixelStride)
            yb.duplicate().apply { position(yBase) }.put(y)
            // U and V share one interleaved buffer on many encoders (pixel stride 2): writing both
            // arrays back whole put the stale copy of one over the other (blue lost: white came out
            // yellow, sky blue green). Write only each plane's own samples, at the plane's own position.
            val ud = ub.duplicate(); val vd = vb.duplicate()
            val crs = planes[1].rowStride; val cps = planes[1].pixelStride
            val vrs = planes[2].rowStride; val vps = planes[2].pixelStride
            for (row in 0 until h / 2) for (col in 0 until w / 2) {
                val ui = row * crs + col * cps; val vi = row * vrs + col * vps
                if (ui < u.size && uBase + ui < ud.limit()) ud.put(uBase + ui, u[ui])
                if (vi < v.size && vBase + vi < vd.limit()) vd.put(vBase + vi, v[vi])
            }
        }

        /** Encoders that give no Image: the buffer is taken as tightly packed NV12 (Y, then interleaved U V). */
        private fun fillBuffer(bb: ByteBuffer, argb: IntArray) {
            val y = ByteArray(w * h); val u = ByteArray(w / 2 * (h / 2)); val v = ByteArray(w / 2 * (h / 2))
            VideoFrames.argbToYuv420(argb, srcW, w, h, y, w, 1, u, v, w / 2, 1)
            bb.clear()
            bb.put(y)
            for (i in u.indices) { bb.put(u[i]); bb.put(v[i]) }
        }

        /** Ends the stream and closes everything; the frames written, or 0 when [ok] is false or anything failed. */
        fun finish(ok: Boolean): Int {
            var result = 0
            var stopped = false
            try {
                val c = codec
                if (ok && c != null) {
                    val eos = inputBuffer(c)
                    c.queueInputBuffer(eos, 0, 0, VideoFrames.presentationTimeUs(frames, fps), MediaCodec.BUFFER_FLAG_END_OF_STREAM)
                    drain(true)
                    if (muxing) { muxer?.stop(); stopped = true; result = frames }
                }
            } catch (e: Exception) {
                result = 0
            } finally {
                codec?.let { runCatching { it.stop() }; runCatching { it.release() } }
                if (muxing && !stopped) runCatching { muxer?.stop() }
                runCatching { muxer?.release() }
            }
            return result
        }
    }
}
