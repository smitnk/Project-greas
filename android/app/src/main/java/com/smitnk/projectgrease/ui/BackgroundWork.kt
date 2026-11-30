package com.smitnk.projectgrease.ui

import android.os.Handler
import android.os.Looper
import java.util.concurrent.ExecutorService
import java.util.concurrent.Executors
import java.util.concurrent.RejectedExecutionException
import java.util.concurrent.Semaphore

private val mainHandler by lazy { Handler(Looper.getMainLooper()) }
private val ioPool: ExecutorService by lazy {
    Executors.newCachedThreadPool { r -> Thread(r, "pg-io").apply { isDaemon = true } }
}

/** Runs [block] on the main thread (inline when already there). */
internal fun runOnMain(block: () -> Unit) {
    if (Looper.myLooper() == Looper.getMainLooper()) block() else mainHandler.post(block)
}

/**
 * Runs [work] (file / SAF I/O, decoding, encoding: nothing that touches the engine or a view) on a
 * background thread, then [done] with its result on the main thread; [fallback] when it throws.
 */
internal fun <T> inBackground(fallback: T, work: () -> T, done: (T) -> Unit) {
    ioPool.execute {
        val r = try { work() } catch (t: Throwable) {
            com.smitnk.projectgrease.CrashLog.noteSlow("background work failed: ${t.stackTraceToString().take(800)}"); fallback
        }
        runOnMain { done(r) }
    }
}

/**
 * One background thread that runs submitted export work in order. [submit] only blocks the caller
 * (the GL / UI thread rendering frames) while [permits] frames are already waiting, so a slow encoder
 * cannot pile up unbounded copies of frames.
 */
internal class FrameWorker(permits: Int = 3) {
    private val ex = Executors.newSingleThreadExecutor { r -> Thread(r, "pg-export").apply { isDaemon = true } }
    private val sem = Semaphore(permits)
    @Volatile var failure: Throwable? = null

    fun submit(task: () -> Unit) {
        sem.acquireUninterruptibly()
        try {
            ex.execute { try { if (failure == null) task() } catch (t: Throwable) { failure = t } finally { sem.release() } }
        } catch (e: RejectedExecutionException) { sem.release() }
    }

    /** After every queued task: [last] runs, then [done] with its result (both on the worker thread), then the thread stops. */
    fun finish(last: () -> Int, done: (Int) -> Unit) {
        ex.execute {
            val r = try { last() } catch (t: Throwable) { 0 }
            try { done(r) } catch (t: Throwable) { }
        }
        ex.shutdown()
    }
}
