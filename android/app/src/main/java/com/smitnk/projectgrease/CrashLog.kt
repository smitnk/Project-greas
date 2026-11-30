package com.smitnk.projectgrease

import android.content.Context
import android.content.Intent
import android.os.Build
import java.io.File

/** Keeps the stack trace of the last app crash (Kotlin / Java) so it can be shared from the menu. */
object CrashLog {
    private fun file(context: Context) = File(context.filesDir, "last_crash.txt")

    private val installed = java.util.concurrent.atomic.AtomicBoolean(false)

    /** Idempotent: a second call (activity recreated) must not chain the handler onto itself or re-register the native one. */
    fun install(context: Context) {
        val app = context.applicationContext
        if (!installed.compareAndSet(false, true)) { if (logFile == null) logFile = File(app.filesDir, "activity_log.txt"); return }
        logFile = File(app.filesDir, "activity_log.txt")
        event("---- app start: ${Build.MANUFACTURER} ${Build.MODEL}, Android ${Build.VERSION.RELEASE}")
        // native (C/C++) crashes land in the same file
        runCatching { com.smitnk.projectgrease.nativebridge.GPNative.nativeInstallCrashHandler(file(app).absolutePath) }
        val previous = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { thread, error ->
            event("CRASH ${error.javaClass.simpleName}: ${error.message}")
            runCatching {
                file(app).writeText("Project Grease crash  ${java.util.Date()}\nAndroid ${Build.VERSION.RELEASE} (API ${Build.VERSION.SDK_INT}), " +
                    "${Build.MANUFACTURER} ${Build.MODEL}\nthread ${thread.name}\n\n${error.stackTraceToString()}")
            }
            previous?.uncaughtException(thread, error)
        }
    }

    private fun freezeFile(context: Context) = File(context.filesDir, "last_freeze.txt")
    private val slow = ArrayDeque<String>()

    /** A freeze is not a crash: a watchdog thread writes where the main thread is stuck after 3 s. */
    private var watching = false
    /** Long main-thread work that is expected (export): the watchdog doesn't call it a freeze. */
    private val busyDepth = java.util.concurrent.atomic.AtomicInteger()
    internal val expectedBusy: Boolean get() = busyDepth.get() > 0
    /** A counter, not a flag: overlapping / nested exports must not clear each other's "expected" state when the first one ends. */
    fun <T> expectBusy(block: () -> T): T { busyDepth.incrementAndGet(); try { return block() } finally { busyDepth.decrementAndGet() } }
    fun watchFreezes(context: Context) {
        if (watching) return
        watching = true
        val app = context.applicationContext
        val main = android.os.Handler(android.os.Looper.getMainLooper())
        Thread({
            var tick = 0L
            val seen = java.util.concurrent.atomic.AtomicLong(0)
            while (true) {
                val want = ++tick
                main.post { seen.set(want) }
                Thread.sleep(3000)
                if (seen.get() >= want) continue
                if (expectedBusy) { while (seen.get() < want) Thread.sleep(500); continue }
                val t = android.os.Looper.getMainLooper().thread
                event("FREEZE main thread stuck >3 s at ${t.stackTrace.take(4).joinToString(" < ")}")
                runCatching {
                    freezeFile(app).writeText("Project Grease froze (main thread stuck over 3 s)  ${java.util.Date()}\n" +
                        "${Build.MANUFACTURER} ${Build.MODEL}, Android ${Build.VERSION.RELEASE}\n\n" +
                        t.stackTrace.joinToString("\n") { "  at $it" } + "\n\nSlow steps before it:\n" + synchronized(slow) { slow.joinToString("\n") })
                }
                while (seen.get() < want) Thread.sleep(500) // one record per freeze
            }
        }, "pg-freeze-watch").apply { isDaemon = true }.start()
    }

    /** Remembers the last slow steps (render, fill, export) for the report; also in the activity log. */
    fun noteSlow(what: String) {
        synchronized(slow) {
            slow.addLast("${java.text.SimpleDateFormat("HH:mm:ss", java.util.Locale.US).format(java.util.Date())} $what")
            while (slow.size > 15) slow.removeFirst()
        }
        event("SLOW $what")
    }

    // Activity log (Menu > Activity log): every tool, touch, result and error, kept in a file so it
    // survives a crash or a forced close. shortcut: capped at ~400 KB by keeping the newer half.
    private var logFile: File? = null
    private val stamp = java.text.SimpleDateFormat("HH:mm:ss.SSS", java.util.Locale.US)
    fun event(what: String) {
        android.util.Log.i("PGLog", what) // also in logcat: emulator runs and adb bug reports see the activity log
        val f = logFile ?: return
        val bug = detectBug(what)
        val time = synchronized(stamp) { stamp.format(java.util.Date()) }
        val line = "$time $what\n" + (bug?.let { "$time BUG $it\n" } ?: "")
        if (bug != null) synchronized(bugs) { bugs.addLast("$time $bug"); while (bugs.size > 40) bugs.removeFirst() }
        synchronized(this) {
            runCatching {
                f.appendText(line)
                if (f.length() > 400_000) { val t = f.readText(); f.writeText(t.substring(t.length / 2)) }
            }
        }
    }
    // ---- Bug catcher: each log line is checked against known symptoms; a hit adds a "BUG" line that
    // names the problem, and the list of this session's bugs heads the shared log and crash report.
    private val bugs = ArrayDeque<String>()
    private var engineGlErrors = 0
    private val glInEngine = Regex("""(\d+) in engine, last (0x[0-9a-fA-F]+)""")
    private var passGlErrors = 0
    private val glInPass = Regex("""(\d+) in passes \(last (0x[0-9a-fA-F]+) at pass ([^)]*)\)""")
    private val slowMs = Regex("""\] (\d+) ms|ok=\w+ (\d+) ms""")
    private val detectLock = Any()
    /** Locked: the GL-error counters below are written from whichever thread logs (render, export worker, main). */
    internal fun detectBug(what: String): String? = synchronized(detectLock) { detectBugLocked(what) }
    private fun detectBugLocked(what: String): String? {
        if (what.startsWith("BUG")) return null
        glInPass.find(what)?.let { m ->
            val n = m.groupValues[1].toInt()
            val grew = n > passGlErrors; passGlErrors = n
            val driver = Regex("""driver says \(\d+\): (.*?)(, paper |$)""").find(what)?.groupValues?.get(1)?.let { " - driver: $it" } ?: ""
            if (grew) return "GL: Blender engine pass '${m.groupValues[3]}' raised GL error ${m.groupValues[2]} ($n so far)$driver"
        }
        glInEngine.find(what)?.let { m ->
            val n = m.groupValues[1].toInt()
            val grew = n > engineGlErrors; engineGlErrors = n
            if (grew) return "GL: Blender engine raised GL error ${m.groupValues[2]} (${n} so far) - the frame may draw wrong"
        }
        return when {
            what.startsWith("CRASH") -> "CRASH: app crashed - see Last crash report"
            what.startsWith("FREEZE") -> "FREEZE: main thread blocked over 3 s"
            // a lasso tap and warp with nothing selected are user input, already answered by a message
            what.startsWith("LASSO") || what == "WARP begin -> false" -> null
            // a tap outside every closed shape: fill only works inside one (by design, for speed on phones)
            (what.startsWith("FILL at") || what.startsWith("SLOW fill")) && what.contains("ok=false") -> null
            what.contains(" -> false") || what.contains("ok=false") -> "FAILED: " + what.take(90)
            what.startsWith("SLOW") && (slowMs.find(what)?.groupValues?.drop(1)?.firstOrNull { it.isNotEmpty() }?.toIntOrNull() ?: 0) >= 1000 ->
                "SLOW: step over 1 s - " + what.removePrefix("SLOW ").take(60)
            what.contains("did not decode") || what.startsWith("MESSAGE Couldn't") -> "IMPORT: " + what.take(90)
            else -> null
        }
    }
    fun bugSummary(): String = synchronized(bugs) {
        if (bugs.isEmpty()) "Bugs caught this session: none" else bugs.joinToString("\n", "Bugs caught this session (${bugs.size}):\n")
    }

    fun readLog(): String = bugSummary() + "\n\n" + runCatching { logFile?.readText() }.getOrNull().orEmpty().ifEmpty { "Nothing recorded yet." }
    fun clearLog() { synchronized(this) { runCatching { logFile?.writeText("") } } }

    fun read(context: Context): String? {
        val parts = listOfNotNull(
            file(context).takeIf { it.isFile }?.let { runCatching { it.readText() }.getOrNull() },
            freezeFile(context).takeIf { it.isFile }?.let { runCatching { it.readText() }.getOrNull() },
            synchronized(bugs) { bugs.isNotEmpty() }.takeIf { it }?.let { bugSummary() },
            synchronized(slow) { slow.takeIf { it.isNotEmpty() }?.joinToString("\n", "Slow steps this session:\n") })
        return parts.takeIf { it.isNotEmpty() }?.joinToString("\n\n")
    }
    fun clear(context: Context) { file(context).delete(); freezeFile(context).delete(); synchronized(slow) { slow.clear() } }

    fun share(context: Context, text: String) {
        val send = Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, text)
            .putExtra(Intent.EXTRA_SUBJECT, "Project Grease crash report")
        context.startActivity(Intent.createChooser(send, "Share crash report").addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
    }
}
