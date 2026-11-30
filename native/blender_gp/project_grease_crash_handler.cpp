/* Native crash recorder: a crash in C/C++ code (SIGSEGV, SIGABRT, ...) never reaches the Kotlin
 * crash log, so the app showed "No crash recorded" for native crashes. On such a signal this writes
 * the signal, the fault address and a backtrace with library + symbol names to the same file
 * (Menu > Last crash report), then lets the previous handler run (the system still sees the crash). */
#include <jni.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <unwind.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {
char g_path[512];
struct sigaction g_old[32];
const int kSignals[] = {SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL};
std::atomic<bool> g_installed{false};
std::atomic<bool> g_in_handler{false};
alignas(16) char g_altstack[64 * 1024];

struct Trace { void **pcs; int n, max; };
_Unwind_Reason_Code unwind_cb(struct _Unwind_Context *ctx, void *arg)
{
  Trace *t = static_cast<Trace *>(arg);
  const uintptr_t pc = _Unwind_GetIP(ctx);
  if (pc && t->n < t->max) t->pcs[t->n++] = reinterpret_cast<void *>(pc);
  return t->n < t->max ? _URC_NO_REASON : _URC_END_OF_STACK;
}

/* Everything below is async-signal-safe: write() and plain integer formatting only (no snprintf,
 * no dladdr, no malloc). Symbols are resolved later from the logged addresses + module map. */
void put(int fd, const char *s)
{
  if (!s) return;
  size_t n = 0;
  while (s[n]) n++;
  (void)!write(fd, s, n);
}

void put_hex(int fd, uintptr_t v)
{
  char buf[2 + sizeof(uintptr_t) * 2 + 1];
  char *e = buf + sizeof buf;
  char *p = e;
  do { *--p = "0123456789abcdef"[v & 15]; v >>= 4; } while (v);
  *--p = 'x';
  *--p = '0';
  (void)!write(fd, p, size_t(e - p));
}

void put_dec(int fd, int v)
{
  char buf[16];
  char *e = buf + sizeof buf;
  char *p = e;
  unsigned u = v < 0 ? 0u - unsigned(v) : unsigned(v);
  do { *--p = char('0' + u % 10); u /= 10; } while (u);
  if (v < 0) *--p = '-';
  (void)!write(fd, p, size_t(e - p));
}

/* Copies the executable mapped modules ("r-xp" lines of .so files) so addresses can be resolved. */
void put_modules(int fd)
{
  const int mfd = open("/proc/self/maps", O_RDONLY);
  if (mfd < 0) return;
  char buf[4096];
  char line[320];
  size_t ll = 0;
  bool overflow = false;
  ssize_t r;
  while ((r = read(mfd, buf, sizeof buf)) > 0) {
    for (ssize_t i = 0; i < r; i++) {
      if (buf[i] != '\n') {
        if (ll < sizeof line - 2) line[ll++] = buf[i]; else overflow = true;
        continue;
      }
      line[ll] = '\0';
      bool exec = false, so = false;
      for (size_t k = 0; k + 4 < ll; k++) {
        if (line[k] == ' ' && line[k + 1] == 'r' && line[k + 2] == '-' && line[k + 3] == 'x') { exec = true; break; }
      }
      for (size_t k = 0; k + 2 < ll; k++) {
        if (line[k] == '.' && line[k + 1] == 's' && line[k + 2] == 'o') { so = true; break; }
      }
      if (exec && so && !overflow) { line[ll++] = '\n'; (void)!write(fd, line, ll); }
      ll = 0;
      overflow = false;
    }
  }
  close(mfd);
}

void on_signal(int sig, siginfo_t *info, void *uctx)
{
  (void)uctx;
  if (!g_in_handler.exchange(true)) {
    const int fd = open(g_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
      put(fd, "Project Grease native crash: signal ");
      put_dec(fd, sig);
      put(fd, sig == SIGSEGV ? " (SIGSEGV)" : sig == SIGABRT ? " (SIGABRT)" : sig == SIGBUS ? " (SIGBUS)" :
                sig == SIGFPE ? " (SIGFPE)" : " (SIGILL)");
      put(fd, ", fault address ");
      put_hex(fd, info ? reinterpret_cast<uintptr_t>(info->si_addr) : 0);
      put(fd, "\n\n");
      void *pcs[48];
      Trace t{pcs, 0, 48};
      _Unwind_Backtrace(unwind_cb, &t);
      for (int i = 0; i < t.n; i++) {
        put(fd, "#");
        if (i < 10) put(fd, "0");
        put_dec(fd, i);
        put(fd, " pc ");
        put_hex(fd, reinterpret_cast<uintptr_t>(pcs[i]));
        put(fd, "\n");
      }
      put(fd, "\nModules (executable mappings):\n");
      put_modules(fd);
      close(fd);
    }
  }
  // hand over to the previous handler (the system's crash dump), as if we were not here
  sigaction(sig, &g_old[sig], nullptr);
  raise(sig);
}
}  // namespace

extern "C" JNIEXPORT void JNICALL
Java_com_smitnk_projectgrease_nativebridge_GPNative_nativeInstallCrashHandler(JNIEnv *env, jobject, jstring path)
{
  const char *p = path ? env->GetStringUTFChars(path, nullptr) : nullptr;
  if (!p) return;
  /* idempotent: a second install would store on_signal itself in g_old and recurse on a crash */
  if (g_installed.exchange(true)) {
    env->ReleaseStringUTFChars(path, p);
    return;
  }
  std::snprintf(g_path, sizeof g_path, "%s", p);
  env->ReleaseStringUTFChars(path, p);
  stack_t ss{};
  ss.ss_sp = g_altstack;
  ss.ss_size = sizeof g_altstack;
  ss.ss_flags = 0;
  sigaltstack(&ss, nullptr);  // covers the installing thread; other threads fall back to their own stack
  struct sigaction sa{};
  sa.sa_sigaction = on_signal;
  sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
  sigemptyset(&sa.sa_mask);
  for (int s : kSignals) sigaction(s, &sa, &g_old[s]);
}
