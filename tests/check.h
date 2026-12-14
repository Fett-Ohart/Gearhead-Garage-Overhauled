// Minimal test helper: CHECK(expr) records failures; main returns non-zero if any failed.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <functional>
#include <vector>

namespace check {
inline int failures = 0;
inline int checks = 0;
struct Test { const char* name; std::function<void()> fn; };
inline std::vector<Test>& tests() { static std::vector<Test> t; return t; }
struct Register { Register(const char* n, std::function<void()> f) { tests().push_back({n, std::move(f)}); } };
inline int run_all() {
    // GH_TEST_ONLY=a,b runs only the tests whose names contain one of those words (re-running failures)
    const char* only = std::getenv("GH_TEST_ONLY");
    for (auto& t : tests()) {
        if (only && *only) {
            bool hit = false;
            std::string list = only;
            for (size_t a = 0; a <= list.size();) {
                size_t b = list.find(',', a);
                if (b == std::string::npos) b = list.size();
                if (b > a && std::string(t.name).find(list.substr(a, b - a)) != std::string::npos) hit = true;
                a = b + 1;
            }
            if (!hit) continue;
        }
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
