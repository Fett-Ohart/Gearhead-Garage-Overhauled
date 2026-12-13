// Minimal test helper: CHECK(expr) records failures; main returns non-zero if any failed.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <vector>

namespace check {
inline int failures = 0;
inline int checks = 0;
struct Test { const char* name; std::function<void()> fn; };
inline std::vector<Test>& tests() { static std::vector<Test> t; return t; }
struct Register { Register(const char* n, std::function<void()> f) { tests().push_back({n, std::move(f)}); } };
inline int run_all() {
    const char* only = std::getenv("GH_TEST_ONLY");  // comma-separated test names (re-running the ones that failed)
    for (auto& t : tests()) {
        if (only && !std::strstr(only, t.name)) continue;
        int before = failures;
        t.fn();
        std::printf("%s %s\n", failures == before ? "ok  " : "FAIL", t.name);
    }
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
}  // namespace check

#define CHECK_CAT2(a, b) a##b
#define CHECK_CAT(a, b) CHECK_CAT2(a, b)
#define TEST(name) static void name(); static check::Register CHECK_CAT(reg_, name)(#name, name); static void name()
#define CHECK(expr) do { ++check::checks; if (!(expr)) { ++check::failures; \
    std::printf("  %s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #expr); } } while (0)
