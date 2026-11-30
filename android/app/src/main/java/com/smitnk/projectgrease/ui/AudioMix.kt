package com.smitnk.projectgrease.ui

import android.content.Context
import android.media.AudioFormat
import android.media.MediaCodec
import android.media.MediaCodecInfo
import android.media.MediaExtractor
import android.media.MediaFormat
import android.net.Uri
import com.smitnk.projectgrease.editor.AudioStrip
import java.nio.ByteOrder

/**
 * The sound strips mixed for the MP4 export (Blender mixes the scene's sound strips into the
 * render): each file decoded by the phone's decoder, resampled to 44.1 kHz stereo, placed at its
 * start frame relative to the export's first frame, scaled by its volume, summed and clipped, then
 * encoded to AAC.
 */
object AudioMix {
    const val RATE = 44100
    private const val CH = 2

    class Encoded(val format: MediaFormat, val samples: List<Pair<ByteArray, MediaCodec.BufferInfo>>)

    /** Poll rounds (about 10 ms each) with no progress after which a codec is given up on. */
    private const val MAX_IDLE = 500
    private const val CHUNK = RATE // 1 s of mix per step: the mix is never held whole

    /**
     * Mixed AAC for [frames] scene frames from [frameStart]; null when no strip sounds there. The mix
     * is streamed: every strip is decoded and resampled as it is consumed, summed one second at a time
     * and fed straight to the AAC encoder, so memory does not grow with the length of the timeline.
     */
    fun encodeForExport(context: Context, strips: List<AudioStrip>, fps: Int, frameStart: Int, frames: Int): Encoded? =
        runCatching { stream(context, strips, fps, frameStart, frames) }
            .onFailure { com.smitnk.projectgrease.CrashLog.event("AUDIO mix failed for export: ${it.message}") }.getOrNull()

    private class Active(val src: StripSource, val base: Long, val len: Long, val volume: Float)

    private fun stream(context: Context, strips: List<AudioStrip>, fps: Int, frameStart: Int, frames: Int): Encoded? {
        val f = fps.coerceIn(1, 120)
        val total = (frames.toLong() * RATE / f).coerceAtLeast(0L)
        if (total == 0L) return null
        val active = ArrayList<Active>()
        var enc: AacStream? = null
        try {
            for (s in strips) {
                if (s.muted || s.volume <= 0f) continue
                // sample of the mix where the strip starts (negative: it started before the export range)
                val at = (s.start - frameStart).toLong() * RATE / f
                val into = if (at < 0) -at.toDouble() / RATE else 0.0 // seconds of the strip before the export starts
                val lenSec = s.lengthMs / 1000.0
                val base = at.coerceAtLeast(0L)
                val needSec = minOf((total - base).toDouble() / RATE, lenSec - into)
                if (needSec <= 0) continue
                val skipSec = s.trimStartMs / 1000.0 + into
                val src = StripSource.open(context, Uri.parse(s.uri), skipSec, needSec) ?: continue
                active += Active(src, base, minOf((needSec * RATE).toLong() + 1, total - base), s.volume)
            }
            if (active.isEmpty()) return null
            enc = AacStream()
            var pos = 0L
            while (pos < total) {
                val n = minOf(CHUNK.toLong(), total - pos).toInt()
                val acc = FloatArray(n * CH)
                for (a in active) {
                    val from = maxOf(pos, a.base); val to = minOf(pos + n, a.base + a.len)
                    if (to <= from) continue
                    val out = a.src.read((to - from).toInt())
                    val off = ((from - pos).toInt()) * CH
                    for (i in out.indices) acc[off + i] += out[i] * a.volume
                }
                enc.feed(ShortArray(acc.size) { acc[it].coerceIn(-32768f, 32767f).toInt().toShort() })
                pos += n
            }
            return enc.finish()
        } finally {
            active.forEach { it.src.close() }
            enc?.close()
        }
    }

    /** Linear resampling of interleaved [channels]-channel PCM at [rate] to 44.1 kHz stereo floats. */
    fun resampleStereo(pcm: ShortArray, rate: Int, channels: Int): FloatArray {
        val ch = channels.coerceAtLeast(1)
        val inFrames = pcm.size / ch
        if (inFrames == 0 || rate <= 0) return FloatArray(0)
        val outFrames = (inFrames.toLong() * RATE / rate).toInt()
        val out = FloatArray(outFrames * CH)
        for (i in 0 until outFrames) {
            val pos = i.toDouble() * rate / RATE
            val i0 = pos.toInt().coerceAtMost(inFrames - 1); val i1 = (i0 + 1).coerceAtMost(inFrames - 1)
            val t = (pos - i0).toFloat()
            for (c in 0 until CH) {
                val sc = if (ch == 1) 0 else c.coerceAtMost(ch - 1)
                val a = pcm[i0 * ch + sc].toFloat(); val b = pcm[i1 * ch + sc].toFloat()
                out[i * CH + c] = a + (b - a) * t
            }
        }
        return out
    }

    /** One strip's file decoded on demand: [read] resamples the next output frames to 44.1 kHz stereo. */
    private class StripSource private constructor(
        private val ex: MediaExtractor, private val codec: MediaCodec,
        private var rate: Int, private var ch: Int, private val startUs: Long, private val endUs: Long
    ) {
        private var floatPcm = false
        private var inDone = false
        private var outDone = false
        private var idle = 0
        private val info = MediaCodec.BufferInfo()
        private var buf = ShortArray(1 shl 15)
        private var bufN = 0          // interleaved samples held
        private var baseFrame = 0L    // native frame index of buf[0]
        private var outIndex = 0L     // next 44.1 kHz output frame

        private fun nativeFrames() = bufN / ch.coerceAtLeast(1)

        private fun append(s: ShortArray?, f: FloatArray?, skip: Int) {
            val c = ch.coerceAtLeast(1)
            val size = s?.size ?: f!!.size
            var k = (size - skip).coerceAtLeast(0); k -= k % c
            if (bufN + k > buf.size) buf = buf.copyOf(maxOf(buf.size * 2, bufN + k))
            val from = size - k
            if (s != null) System.arraycopy(s, from, buf, bufN, k)
            else for (i in 0 until k) buf[bufN + i] = (f!![from + i] * 32767f).coerceIn(-32768f, 32767f).toInt().toShort()
            bufN += k
        }

        /** One decode step (feed one input, take one output); gives up after [MAX_IDLE] steps without progress. */
        private fun pump() {
            var progress = false
            try {
                if (!inDone) {
                    val i = codec.dequeueInputBuffer(10_000)
                    if (i >= 0) {
                        val n = ex.readSampleData(codec.getInputBuffer(i)!!, 0)
                        if (n < 0 || ex.sampleTime > endUs) { codec.queueInputBuffer(i, 0, 0, 0, MediaCodec.BUFFER_FLAG_END_OF_STREAM); inDone = true }
                        else { codec.queueInputBuffer(i, 0, n, ex.sampleTime, 0); ex.advance() }
                        progress = true
                    }
                }
                val o = codec.dequeueOutputBuffer(info, 10_000)
                when {
                    o == MediaCodec.INFO_OUTPUT_FORMAT_CHANGED -> {
                        progress = true
                        codec.outputFormat.let {
                            rate = it.getInteger(MediaFormat.KEY_SAMPLE_RATE); ch = it.getInteger(MediaFormat.KEY_CHANNEL_COUNT)
                            floatPcm = it.containsKey(MediaFormat.KEY_PCM_ENCODING) && it.getInteger(MediaFormat.KEY_PCM_ENCODING) == AudioFormat.ENCODING_PCM_FLOAT
                        }
                    }
                    o >= 0 -> {
                        progress = true
                        val b = codec.getOutputBuffer(o)!!.order(ByteOrder.nativeOrder())
                        b.position(info.offset); b.limit(info.offset + info.size)
                        // samples before the skip point (seek lands on an earlier sync frame) are dropped
                        val dropFrames = if (info.presentationTimeUs < startUs) ((startUs - info.presentationTimeUs) * rate / 1_000_000).toInt() else 0
                        if (floatPcm) { val fb = b.asFloatBuffer(); val a = FloatArray(fb.remaining()); fb.get(a); append(null, a, dropFrames * ch) }
                        else { val sb = b.asShortBuffer(); val a = ShortArray(sb.remaining()); sb.get(a); append(a, null, dropFrames * ch) }
                        codec.releaseOutputBuffer(o, false)
                        if ((info.flags and MediaCodec.BUFFER_FLAG_END_OF_STREAM) != 0) outDone = true
                    }
                }
            } catch (e: Exception) {
                com.smitnk.projectgrease.CrashLog.event("AUDIO decode failed for export: ${e.message}")
                outDone = true
            }
            if (progress) idle = 0 else if (++idle > MAX_IDLE) outDone = true
        }

        /** The next [frames] output frames, interleaved stereo floats; shorter when the file ends. */
        fun read(frames: Int): FloatArray {
            val out = FloatArray(frames * CH)
            var produced = 0
            while (produced < frames) {
                val pos = outIndex.toDouble() * rate / RATE
                val i0 = pos.toLong()
                while (i0 + 2 - baseFrame > nativeFrames() && !outDone) pump()
                val avail = nativeFrames()
                val r0 = i0 - baseFrame
                if (r0 >= avail || r0 < 0) break
                val r1 = minOf(r0 + 1, avail - 1L)
                val t = (pos - i0).toFloat()
                for (c in 0 until CH) {
                    val sc = if (ch == 1) 0 else c.coerceAtMost(ch - 1)
                    val a = buf[(r0 * ch + sc).toInt()].toFloat(); val b = buf[(r1 * ch + sc).toInt()].toFloat()
                    out[produced * CH + c] = a + (b - a) * t
                }
                produced++; outIndex++
            }
            // frames behind the read position are not needed again
            val drop = (outIndex.toDouble() * rate / RATE).toLong() - baseFrame
            val d = drop.coerceIn(0L, nativeFrames().toLong()).toInt()
            if (d > 0) { System.arraycopy(buf, d * ch, buf, 0, bufN - d * ch); bufN -= d * ch; baseFrame += d }
            return if (produced == frames) out else out.copyOf(produced * CH)
        }

        fun close() { runCatching { codec.stop() }; runCatching { codec.release() }; runCatching { ex.release() } }

        companion object {
            /** Opens the file's first audio track at [skipSec]; null when it has none or can't be decoded. */
            fun open(context: Context, uri: Uri, skipSec: Double, needSec: Double): StripSource? {
                val ex = MediaExtractor()
                var codec: MediaCodec? = null
                try {
                    ex.setDataSource(context, uri, null)
                    val track = (0 until ex.trackCount).firstOrNull { ex.getTrackFormat(it).getString(MediaFormat.KEY_MIME)?.startsWith("audio/") == true }
                    if (track == null) { ex.release(); return null }
                    ex.selectTrack(track)
                    val inFmt = ex.getTrackFormat(track)
                    if (skipSec > 0) ex.seekTo((skipSec * 1e6).toLong(), MediaExtractor.SEEK_TO_PREVIOUS_SYNC)
                    codec = MediaCodec.createDecoderByType(inFmt.getString(MediaFormat.KEY_MIME)!!)
                    codec.configure(inFmt, null, null, 0); codec.start()
                    val startUs = (skipSec * 1e6).toLong()
                    return StripSource(ex, codec, inFmt.getInteger(MediaFormat.KEY_SAMPLE_RATE), inFmt.getInteger(MediaFormat.KEY_CHANNEL_COUNT),
                        startUs, startUs + (needSec * 1e6).toLong())
                } catch (e: Exception) {
                    com.smitnk.projectgrease.CrashLog.event("AUDIO decode failed for export: ${e.message}")
                    runCatching { codec?.stop() }; runCatching { codec?.release() }; runCatching { ex.release() }
                    return null
                }
            }
        }
    }

    /** AAC encoder fed with 16-bit stereo PCM as it is mixed; the compressed samples are all that is kept. */
    private class AacStream {
        private val codec: MediaCodec
        private val info = MediaCodec.BufferInfo()
        private val samples = ArrayList<Pair<ByteArray, MediaCodec.BufferInfo>>()
        private var outFormat: MediaFormat? = null
        private var done = false
        private var fedFrames = 0L

        init {
            val fmt = MediaFormat.createAudioFormat(MediaFormat.MIMETYPE_AUDIO_AAC, RATE, CH).apply {
                setInteger(MediaFormat.KEY_AAC_PROFILE, MediaCodecInfo.CodecProfileLevel.AACObjectLC)
                setInteger(MediaFormat.KEY_BIT_RATE, 160_000)
                setInteger(MediaFormat.KEY_MAX_INPUT_SIZE, 16384)
            }
            codec = MediaCodec.createEncoderByType(MediaFormat.MIMETYPE_AUDIO_AAC)
            try { codec.configure(fmt, null, null, MediaCodec.CONFIGURE_FLAG_ENCODE); codec.start() }
            catch (e: Exception) { runCatching { codec.release() }; throw e }
        }

        /** Takes the available output; true when anything came out. */
        private fun drain(timeoutUs: Long): Boolean {
            var any = false
            while (!done) {
                val o = codec.dequeueOutputBuffer(info, timeoutUs)
                when {
                    o == MediaCodec.INFO_OUTPUT_FORMAT_CHANGED -> { outFormat = codec.outputFormat; any = true }
                    o >= 0 -> {
                        any = true
                        if (info.size > 0 && (info.flags and MediaCodec.BUFFER_FLAG_CODEC_CONFIG) == 0) {
                            val b = codec.getOutputBuffer(o)!!; b.position(info.offset); b.limit(info.offset + info.size)
                            val bytes = ByteArray(info.size); b.get(bytes)
                            samples += bytes to MediaCodec.BufferInfo().apply { set(0, info.size, info.presentationTimeUs, info.flags) }
                        }
                        codec.releaseOutputBuffer(o, false)
                        if ((info.flags and MediaCodec.BUFFER_FLAG_END_OF_STREAM) != 0) done = true
                    }
                    else -> return any
                }
            }
            return any
        }

        private fun inputBuffer(): Int {
            var tries = 0
            while (true) {
                val i = codec.dequeueInputBuffer(10_000)
                if (i >= 0) return i
                drain(0)
                if (++tries > MAX_IDLE) error("AAC encoder stalled")
            }
        }

        fun feed(pcm: ShortArray) {
            var pos = 0
            while (pos < pcm.size) {
                val i = inputBuffer()
                val buf = codec.getInputBuffer(i)!!.order(ByteOrder.nativeOrder()); buf.clear()
                var k = minOf(buf.capacity() / 2, pcm.size - pos, 2048 * CH)
                k -= k % CH // whole stereo frames only: an odd count would swap the channels of the next buffer
                val pts = fedFrames * 1_000_000L / RATE
                if (k <= 0) { codec.queueInputBuffer(i, 0, 0, pts, 0); error("AAC input buffer too small") }
                buf.asShortBuffer().put(pcm, pos, k); pos += k; fedFrames += k / CH
                codec.queueInputBuffer(i, 0, k * 2, pts, 0)
                drain(0)
            }
        }

        fun finish(): Encoded {
            val i = inputBuffer()
            codec.queueInputBuffer(i, 0, 0, fedFrames * 1_000_000L / RATE, MediaCodec.BUFFER_FLAG_END_OF_STREAM)
            var idle = 0
            while (!done) { if (drain(10_000)) idle = 0 else if (++idle > MAX_IDLE) error("AAC encoder did not finish") }
            return Encoded(outFormat ?: error("AAC encoder gave no format"), samples)
        }

        fun close() { runCatching { codec.stop() }; runCatching { codec.release() } }
    }
}
