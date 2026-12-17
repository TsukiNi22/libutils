/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 16/08/2026 by @author Tsukini

File Name:
##  @file Observer.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "utils/security/observer/INotifier.hpp"
#include "utils/security/observer/Observer.hpp"
#include "tools/Sanitizer.hpp"
#include "utils.hpp"
#include <gtest/gtest.h>
#include <functional>
#include <memory>
#include <string>
#include <regex>

struct ObserverLeakCase {
    std::string name;
    std::function<void()> generateLeak;
    std::string expectedOutput;
};
std::ostream& operator<<(std::ostream& os, const ObserverLeakCase& c) {return os << c.name;}

class ObserverTest: public ::testing::TestWithParam<ObserverLeakCase> {};

TEST_P(ObserverTest, DetectsLeak) {
    const ObserverLeakCase& testCase = GetParam();

    ASSERT_GT(utils::security::observer::instances::notifiers().size(), 0) << "See test: MemoryLeakNotifer::GlobalNotifiersArrayEmplacement";
    testing::internal::CaptureStderr();

    // generate the things to observe (leaked on purpose: not reported by LeakSanitizer)
    tests::tools::ScopedLeak leak;
    testCase.generateLeak();

    // Trigger & Reset MemoryLeakNotifer instances
    std::unique_ptr<utils::security::observer::INotifier>& notifier = utils::security::observer::instances::notifiers()[0];
    notifier->trigger();
    notifier->clear(true);

    std::string output = testing::internal::GetCapturedStderr();
    #ifdef _NoObserver
        EXPECT_EQ(output, ""); // nothing observed: no leak reported
    #else
        static const std::regex originRegex(R"(\(origin: [^)]*\))");
        ASSERT_EQ(std::regex_replace(output, originRegex, "(origin: X)"), testCase.expectedOutput);
    #endif
}

// local to this test file
namespace {
class SimpleClass: private utils::security::observer::Observer<"SimpleClass"> {};
class SubClass: private utils::security::observer::Observer<"SubClass"> {
    private:
        _unused SimpleClass _class1;
        _unused SimpleClass _class2;
};
} // namespace

INSTANTIATE_TEST_SUITE_P(LeakCases, ObserverTest,
    ::testing::Values(
        ObserverLeakCase{
            "SimpleClass",
            [](void) {
                void* ptr = new SimpleClass();
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  1 - SimpleClass\n"
        },
        ObserverLeakCase{
            "SimpleClassAttribution",
            [](void) {
                SimpleClass* ptr = new SimpleClass();
                SimpleClass simp;
                *ptr = simp;
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  1 - SimpleClass\n"
        },
        ObserverLeakCase{
            "SimpleClassMove",
            [](void) {
                SimpleClass* ptr = new SimpleClass();
                SimpleClass simp;
                *ptr = std::move(simp);
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  2 - SimpleClass\n"
        },
        ObserverLeakCase{
            "SimpleClassCreateFrom",
            [](void) {
                SimpleClass simp;
                SimpleClass* ptr = new SimpleClass(simp);
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  2 - SimpleClass\n"
        },
        ObserverLeakCase{
            "SimpleClassCreateMove",
            [](void) {
                SimpleClass simp;
                SimpleClass* ptr = new SimpleClass(std::move(simp));
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  1 - SimpleClass\n"
        },
        ObserverLeakCase{
            "SubClass",
            [](void) {
                void* ptr = new SubClass();
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  3 - SimpleClass\n"
            "  2 - SimpleClass\n"
            "  1 - SubClass\n"
        },
        ObserverLeakCase{
            "SubClassAttribution",
            [](void) {
                SubClass* ptr = new SubClass();
                SubClass sub;
                *ptr = sub;
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  3 - SimpleClass\n"
            "  2 - SimpleClass\n"
            "  1 - SubClass\n"
        },
        ObserverLeakCase{
            "SubClassMove",
            [](void) {
                SubClass* ptr = new SubClass();
                SubClass sub;
                *ptr = std::move(sub);
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  6 - SimpleClass\n"
            "  5 - SimpleClass\n"
            "  4 - SubClass\n"
        },
        ObserverLeakCase{
            "SubClassCreateFrom",
            [](void) {
                SubClass sub;
                SubClass* ptr = new SubClass(sub);
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  6 - SimpleClass\n"
            "  5 - SimpleClass\n"
            "  4 - SubClass\n"
        },
        ObserverLeakCase{
            "SubClassCreateMove",
            [](void) {
                SubClass sub;
                SubClass* ptr = new SubClass(std::move(sub));
                (void)ptr;
            },
            "[WARNING] Memory leak detected (origin: X)\n"
            "-- At least one instance wasn't properly closed --\n"
            "  3 - SimpleClass\n"
            "  2 - SimpleClass\n"
            "  1 - SubClass\n"
        }
    ),
    [](const ::testing::TestParamInfo<ObserverLeakCase>& info) {return info.param.name;}
);
