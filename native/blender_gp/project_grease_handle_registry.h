// Generation-checked JNI handles. Kotlin holds an opaque token, never a raw pointer: tokens come
// from one process-wide counter (shared by every handle type) and are never reused, so a call with a
// freed handle, a handle whose address was reused by a later object, or a handle of the wrong type
// finds nothing and is refused instead of touching freed memory.
#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <unordered_map>

namespace pg_handles {

inline std::atomic<uint64_t> &token_counter()
{
  static std::atomic<uint64_t> c{0};
  return c;
}

/* A lease on a live object: keeps the registry entry's reference alive for the duration of a call, so a
 * concurrent remove() + wait (see remove_and_wait) cannot free the object under it. Converts to T* so it
 * can be passed straight to the C entry points; a temporary lives until the end of the full expression. */
template<class T> class Ref {
 public:
  Ref() = default;
  explicit Ref(std::shared_ptr<T> p) : p_(std::move(p)) {}
  operator T *() const { return p_.get(); }
  T *get() const { return p_.get(); }
  T *operator->() const { return p_.get(); }
  long use_count() const { return p_.use_count(); }

 private:
  std::shared_ptr<T> p_;
};

/* The registry never owns the object (the deleter is a no-op): the creator still frees it, but only after
 * remove_and_wait() has seen every in-flight lease (Ref) end. */
template<class T> class Registry {
 public:
  static int64_t add(T *p)
  {
    if (!p) return 0;
    std::lock_guard<std::mutex> l(inst().m);
    const int64_t token = static_cast<int64_t>(token_counter().fetch_add(1) + 1);
    inst().live[token] = std::shared_ptr<T>(p, [](T *) {});
    return token;
  }
  /* empty Ref for 0, an unknown, a freed or a wrong-type token */
  static Ref<T> get(int64_t token)
  {
    std::lock_guard<std::mutex> l(inst().m);
    auto it = inst().live.find(token);
    return it == inst().live.end() ? Ref<T>() : Ref<T>(it->second);
  }
  /* Invalidates the token and returns its object (empty if it was not live: a double free). In-flight
   * leases may still be using the object: call wait_unused() before freeing it. */
  static Ref<T> remove(int64_t token)
  {
    std::lock_guard<std::mutex> l(inst().m);
    auto it = inst().live.find(token);
    if (it == inst().live.end()) return Ref<T>();
    Ref<T> r(std::move(it->second));
    inst().live.erase(it);
    return r;
  }
  /* Waits (bounded) until `r` is the only holder, i.e. no JNI call still uses the object. */
  static void wait_unused(const Ref<T> &r, int max_ms = 5000)
  {
    for (int i = 0; i < max_ms && r.use_count() > 1; i++) std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  static Ref<T> remove_and_wait(int64_t token)
  {
    Ref<T> r = remove(token);
    if (r.get()) wait_unused(r);
    return r;
  }

 private:
  std::mutex m;
  std::unordered_map<int64_t, std::shared_ptr<T>> live;
  static Registry &inst() { static Registry r; return r; }
};

}  // namespace pg_handles
