#include "strings.h"
#include <cstring>
#include <optional>
#include <print>

int main() {
    strings::string str1 = "This is a test for SSO";
    strings::string<strings::size_32> view = "test";
    const strings::string view1 = "test";
    const strings::str view2 = "test";
    const strings::str view3 = "test";
    const strings::str view4 = "test1";

    // C strings on the stack
    constexpr char stack_equal[] = "test";
    constexpr char stack_greater[] = "test1";

    // C strings on the heap
    const auto heap_equal = new char[]("test");
    const auto heap_greater = new char[]("test1");

    if (auto res = str1.find(view); res.has_value()) {
        std::println("{} Substring found at position: {}", view, res.value());
    } else {
        std::println("{} Substring not found", view);
    }
    std::size_t count{};

    // string to string test
    if (view > str1) {
        std::println("string/string \">\" Test passed.");
        ++count;
    }
    if (str1 < view) {
        std::println("string/string \"<\" Test passed.");
        ++count;
    }
    if (view >= view1) {
        std::println("string/string \">=\" Test passed.");
        ++count;
    }
    if (view1 <= view) {
        std::println("string/string \"<=\" Test passed.");
        ++count;
    }
    if (view == view1) {
        std::println("string/string \"==\" Test passed.");
        ++count;
    }
    if (view != str1) {
        std::println("string/string \"!=\" Test passed.");
        ++count;
    }

    // str to str test
    if (view4 > view2) {
        std::println("str/str \">\" Test passed.");
        ++count;
    }
    if (view2 < view4) {
        std::println("str/str \"<\" Test passed.");
        ++count;
    }
    if (view2 >= view3) {
        std::println("str/str \">=\" Test passed.");
        ++count;
    }
    if (view3 <= view2) {
        std::println("str/str \"<=\" Test passed.");
        ++count;
    }
    if (view2 == view3) {
        std::println("str/str \"==\" Test passed.");
        ++count;
    }
    if (view2 != view4) {
        std::println("str/str \"!=\" Test passed.");
        ++count;
    }

    // str to string test
    if (view2 > str1) {
        std::println("str/string \">\" Test passed.");
        ++count;
    }
    if (view2 < str1 == false) {
        std::println("str/string \"<\" Test passed.");
        ++count;
    }
    if (view2 >= view1) {
        std::println("str/string \">=\" Test passed.");
        ++count;
    }
    if (view2 <= view1) {
        std::println("str/string \"<=\" Test passed.");
        ++count;
    }
    if (view2 == view1) {
        std::println("str/string \"==\" Test passed.");
        ++count;
    }
    if (view2 != str1) {
        std::println("str/string \"!=\" Test passed.");
        ++count;
    }

    // string to str test
    if (view > view4 == false) {
        std::println("string/str \">\" Test passed.");
        ++count;
    }
    if (view < view4) {
        std::println("string/str \"<\" Test passed.");
        ++count;
    }
    if (view >= view2) {
        std::println("string/str \">=\" Test passed.");
        ++count;
    }
    if (view <= view2) {
        std::println("string/str \"<=\" Test passed.");
        ++count;
    }
    if (view == view2) {
        std::println("string/str \"==\" Test passed.");
        ++count;
    }
    if (view != view4) {
        std::println("string/str \"!=\" Test passed.");
        ++count;
    }

    // string to C string test (stack)
    if (stack_greater > view) {
        std::println("string/stack \">\" Test passed.");
        ++count;
    }
    if (view < stack_greater) {
        std::println("string/stack \"<\" Test passed.");
        ++count;
    }
    if (view >= stack_equal) {
        std::println("string/stack \">=\" Test passed.");
        ++count;
    }
    if (view <= stack_equal) {
        std::println("string/stack \"<=\" Test passed.");
        ++count;
    }
    if (view == stack_equal) {
        std::println("string/stack \"==\" Test passed.");
        ++count;
    }
    if (view != stack_greater) {
        std::println("string/stack \"!=\" Test passed.");
        ++count;
    }

    // string to C string test (heap)
    if (heap_greater > view) {
        std::println("string/heap \">\" Test passed.");
        ++count;
    }
    if (view < heap_greater) {
        std::println("string/heap \"<\" Test passed.");
        ++count;
    }
    if (view >= heap_equal) {
        std::println("string/heap \">=\" Test passed.");
        ++count;
    }
    if (view <= heap_equal) {
        std::println("string/heap \"<=\" Test passed.");
        ++count;
    }
    if (view == heap_equal) {
        std::println("string/heap \"==\" Test passed.");
        ++count;
    }
    if (view != heap_greater) {
        std::println("string/heap \"!=\" Test passed.");
        ++count;
    }

    // str to C string test (stack)
    if (stack_greater > view2) {
        std::println("str/stack \">\" Test passed.");
        ++count;
    }
    if (view2 < stack_greater) {
        std::println("str/stack \"<\" Test passed.");
        ++count;
    }
    if (view2 >= stack_equal) {
        std::println("str/stack \">=\" Test passed.");
        ++count;
    }
    if (view2 <= stack_equal) {
        std::println("str/stack \"<=\" Test passed.");
        ++count;
    }
    if (view2 == stack_equal) {
        std::println("str/stack \"==\" Test passed.");
        ++count;
    }
    if (view2 != stack_greater) {
        std::println("str/stack \"!=\" Test passed.");
        ++count;
    }

    // str to C string test (heap)
    if (heap_greater > view2) {
        std::println("str/heap \">\" Test passed.");
        ++count;
    }
    if (view2 < heap_greater) {
        std::println("str/heap \"<\" Test passed.");
        ++count;
    }
    if (view2 >= heap_equal) {
        std::println("str/heap \">=\" Test passed.");
        ++count;
    }
    if (view2 <= heap_equal) {
        std::println("str/heap \"<=\" Test passed.");
        ++count;
    }
    if (view2 == heap_equal) {
        std::println("str/heap \"==\" Test passed.");
        ++count;
    }
    if (view2 != heap_greater) {
        std::println("str/heap \"!=\" Test passed.");
        ++count;
    }
    std::println("{}/48 Tests Passed.", count);

    delete[] heap_equal;
    delete[] heap_greater;
    return 0;
}
