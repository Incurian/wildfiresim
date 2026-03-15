#pragma once

#include <cmath>
#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace wf::test {

using TestFunction = void(*)();

struct TestCase {
    std::string name;
    TestFunction function = nullptr;
};

std::vector<TestCase>& registry();
void registerTest(std::string name, TestFunction function);
[[noreturn]] void fail(const char* expression, const char* file, int line, const std::string& message = {});

} // namespace wf::test

#define WF_TEST(name) \
    static void name(); \
    namespace { \
    const bool name##_registered = []() { \
        ::wf::test::registerTest(#name, &name); \
        return true; \
    }(); \
    } \
    static void name()

#define WF_ASSERT(condition) \
    do { \
        if (!(condition)) { \
            ::wf::test::fail(#condition, __FILE__, __LINE__); \
        } \
    } while (false)

#define WF_ASSERT_MSG(condition, message) \
    do { \
        if (!(condition)) { \
            ::wf::test::fail(#condition, __FILE__, __LINE__, (message)); \
        } \
    } while (false)

#define WF_ASSERT_EQ(expected, actual) \
    do { \
        const auto& wf_expected_value = (expected); \
        const auto& wf_actual_value = (actual); \
        if (!(wf_expected_value == wf_actual_value)) { \
            std::ostringstream wf_out; \
            wf_out << "expected `" << wf_expected_value << "` but got `" << wf_actual_value << "`"; \
            ::wf::test::fail(#actual, __FILE__, __LINE__, wf_out.str()); \
        } \
    } while (false)

#define WF_ASSERT_NEAR(expected, actual, epsilon) \
    do { \
        const auto wf_expected_value = static_cast<double>(expected); \
        const auto wf_actual_value = static_cast<double>(actual); \
        const auto wf_epsilon_value = static_cast<double>(epsilon); \
        if (std::fabs(wf_expected_value - wf_actual_value) > wf_epsilon_value) { \
            std::ostringstream wf_out; \
            wf_out << "expected `" << wf_expected_value << "` but got `" << wf_actual_value \
                   << "` with epsilon `" << wf_epsilon_value << "`"; \
            ::wf::test::fail(#actual, __FILE__, __LINE__, wf_out.str()); \
        } \
    } while (false)
