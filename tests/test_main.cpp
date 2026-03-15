#include "test_harness.hpp"

#include <algorithm>
#include <iostream>

namespace wf::test {

std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

void registerTest(std::string name, TestFunction function) {
    registry().push_back(TestCase{std::move(name), function});
}

[[noreturn]] void fail(const char* expression, const char* file, int line, const std::string& message) {
    std::ostringstream out;
    out << file << ':' << line << " assertion failed: " << expression;
    if (!message.empty()) {
        out << " (" << message << ')';
    }
    throw std::runtime_error(out.str());
}

} // namespace wf::test

int main() {
    auto& tests = wf::test::registry();
    std::sort(tests.begin(), tests.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.name < rhs.name;
    });

    std::size_t passed = 0;
    std::size_t failed = 0;
    for (const auto& test : tests) {
        try {
            test.function();
            ++passed;
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& ex) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << ": " << ex.what() << '\n';
        } catch (...) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << ": unknown exception" << '\n';
        }
    }

    std::cout << "Ran " << tests.size() << " tests: " << passed << " passed, " << failed << " failed." << '\n';
    return failed == 0 ? 0 : 1;
}
