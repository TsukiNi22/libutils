/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 16/12/2026 by @author Tsukini

File Name:
##  @file Trace.cpp

File Description:
##  Unit tests of the creation trace of the observed instances
\**************************************************************/

#include "tools/Sanitizer.hpp"
#include "tools/Observer.hpp"
#include "tools/TempDir.hpp"
#include "utils.hpp"
#include <gtest/gtest.h>
#include <cstdlib>
#include <sstream>
#include <memory>
#include <string>
#include <vector>
#include <regex>

/* ------------------------------- Trace ------------------------------- */

// local to this test file
namespace {

class Traced: private utils::security::observer::Observer<"Traced"> {
    public:
        Traced(void) = default;
        Traced(const Traced& other) = default;
        Traced(Traced&& other) = default;
        Traced& operator=(Traced&& other) = default;
};

class ObserverTraceTest: public ::testing::Test {
    private:
        bool _status = false;

    protected:
        void SetUp(void) override
        {
            this->_status = utils::security::observer::trace::enabled();
        };
        void TearDown(void) override
        {
            utils::security::observer::trace::enable(this->_status);
        };
};

} // namespace

// Stands for a template of the library: demangled with its return type before its name
namespace utils::trace_test { // namespace start
template<typename T>
static std::unique_ptr<T> make(void)
{
    return std::unique_ptr<T>(new T());
}
} // namespace end

// Report of the memory leak notifier with the instances still alive
static std::string report_(void)
{
    ::testing::internal::CaptureStderr();
    utils::security::observer::instances::notifiers()[0]->trigger();
    return ::testing::internal::GetCapturedStderr();
}

TEST_F(ObserverTraceTest, ReportUnchangedWhenOff)
{
    SKIP_WITHOUT_OBSERVERS();
    utils::security::observer::trace::enable(false);
    const std::unique_ptr<Traced> instance(new Traced());

    const std::string report = std::regex_replace(report_(), std::regex(R"(\(origin: [^)]*\))"), "(origin: X)");

    EXPECT_EQ(std::regex_replace(report, std::regex(R"(  \d+ - )"), "  N - "),
        "[WARNING] Memory leak detected (origin: X)\n"
        "-- At least one instance wasn't properly closed --\n"
        "  N - Traced\n");
}

TEST_F(ObserverTraceTest, EmptyTraceHasNoLine)
{
    utils::security::observer::trace::Cache cache;

    EXPECT_EQ(utils::security::observer::trace::format(utils::security::observer::Trace{}, cache), "");
}

#ifdef __linux__

    // The file & line of the frames need llvm-symbolizer
    static bool hasSymbolizer_(void)
    {
        return std::system("llvm-symbolizer --version > /dev/null 2>&1") == 0;
    }

    // Trace of every "Traced" instance of the report (empty = no trace)
    static std::vector<std::string> traces_(const std::string& report)
    {
        std::vector<std::string> traces;
        std::istringstream stream(report);
        std::string line;
        bool traced = false;

        while (std::getline(stream, line)) {
            if (line.starts_with("      #")) {
                if (traced) traces.back() += line + '\n';
                continue;
            }
            traced = line.ends_with(" - Traced");
            if (traced) traces.emplace_back();
        }
        return traces;
    }

    // Text shown by the terminal: without the sequences of the hyperlinks
    static std::string visible_(const std::string& trace)
    {
        return std::regex_replace(trace, std::regex("\x1b\\]8;;[^\x1b]*\x1b\\\\"), "");
    }

    // Number of the traces with a frame at this line of this file
    static std::size_t at_(const std::vector<std::string>& traces, const int line)
    {
        const std::string place = "Trace.cpp:" + std::to_string(line) + ":";
        std::size_t count = 0;

        for (const std::string& trace: traces)
            if (trace.find(place) != std::string::npos) ++count;
        return count;
    }

    TEST_F(ObserverTraceTest, CaptureFillsTheStack)
    {
        const utils::security::observer::Trace trace = utils::security::observer::trace::capture();

        EXPECT_GT(trace.count, 0u);
        EXPECT_LE(trace.count, trace.frames.size());
    }

    TEST_F(ObserverTraceTest, ReportsTheCreationPlace)
    {
        SKIP_WITHOUT_OBSERVERS();
        utils::security::observer::trace::enable(true);
        const int line = __LINE__ + 1;
        const std::unique_ptr<Traced> instance(new Traced());

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 1u);
        EXPECT_NE(traces[0].find("#1 "), std::string::npos) << traces[0];
        EXPECT_EQ(traces[0].find("utils::security"), std::string::npos) << traces[0];
        if (!hasSymbolizer_()) GTEST_SKIP() << "llvm-symbolizer not found: no file & line";
        EXPECT_EQ(at_(traces, line), 1u) << traces[0];
    }

    TEST_F(ObserverTraceTest, PlaceLinksToTheFile)
    {
        SKIP_WITHOUT_OBSERVERS();
        if (!hasSymbolizer_()) GTEST_SKIP() << "llvm-symbolizer not found: no file & line";
        utils::security::observer::trace::enable(true);
        const int line = __LINE__ + 1;
        const std::unique_ptr<Traced> instance(new Traced());

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 1u);

        // shown: basename:line:column, target: the full path
        const std::string open = "\x1b]8;;file://" + std::string(__FILE__) + "\x1b\\";
        const std::size_t link = traces[0].find(open + "Trace.cpp:" + std::to_string(line) + ":");
        ASSERT_NE(link, std::string::npos) << traces[0];
        EXPECT_NE(traces[0].find("\x1b]8;;\x1b\\\n", link), std::string::npos) << traces[0]; // closed at the end of the line
    }

    TEST_F(ObserverTraceTest, ColumnsStayAlignedWithTheLinks)
    {
        SKIP_WITHOUT_OBSERVERS();
        utils::security::observer::trace::enable(true);
        const std::unique_ptr<Traced> instance = utils::trace_test::make<Traced>();

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 1u);

        // "      #N " then the function on 30 columns, unless its name is longer
        std::istringstream stream(visible_(traces[0]));
        std::string line;
        while (std::getline(stream, line)) {
            const std::size_t function = line.find(' ', line.find('#')) + 1;
            const std::size_t place = line.rfind(' ') + 1;
            EXPECT_EQ(line.find('\x1b'), std::string::npos) << line;
            if (place - function <= 31) {EXPECT_EQ(place - function, 31u) << line;}
        }
    }

    TEST_F(ObserverTraceTest, TemplateFramesOfTheLibraryAreHidden)
    {
        SKIP_WITHOUT_OBSERVERS();
        utils::security::observer::trace::enable(true);
        const int line = __LINE__ + 1;
        const std::unique_ptr<Traced> instance = utils::trace_test::make<Traced>();

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 1u);
        EXPECT_EQ(traces[0].find("trace_test::make"), std::string::npos) << traces[0];
        if (!hasSymbolizer_()) GTEST_SKIP() << "llvm-symbolizer not found: no file & line";
        EXPECT_EQ(at_(traces, line), 1u) << traces[0];
    }

    TEST_F(ObserverTraceTest, CopyHasItsOwnTrace)
    {
        SKIP_WITHOUT_OBSERVERS();
        utils::security::observer::trace::enable(true);
        const int created = __LINE__ + 1;
        const std::unique_ptr<Traced> original(new Traced());
        const int copied = __LINE__ + 1;
        const std::unique_ptr<Traced> copy(new Traced(*original));

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 2u);
        if (!hasSymbolizer_()) GTEST_SKIP() << "llvm-symbolizer not found: no file & line";
        EXPECT_EQ(at_(traces, created), 1u);
        EXPECT_EQ(at_(traces, copied), 1u);
    }

    TEST_F(ObserverTraceTest, MoveKeepsTheCreationTrace)
    {
        SKIP_WITHOUT_OBSERVERS();
        utils::security::observer::trace::enable(true);
        const int created = __LINE__ + 1;
        const std::unique_ptr<Traced> original(new Traced());
        const int moved = __LINE__ + 1;
        const std::unique_ptr<Traced> target(new Traced(std::move(*original)));

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 1u); // the moved one is no longer linked
        if (!hasSymbolizer_()) GTEST_SKIP() << "llvm-symbolizer not found: no file & line";
        EXPECT_EQ(at_(traces, created), 1u) << traces[0];
        EXPECT_EQ(at_(traces, moved), 0u) << traces[0];
    }

    TEST_F(ObserverTraceTest, MoveAssignmentTakesTheTraceOfTheSource)
    {
        SKIP_WITHOUT_OBSERVERS();
        utils::security::observer::trace::enable(true);
        const int replaced = __LINE__ + 1;
        const std::unique_ptr<Traced> target(new Traced());
        const int created = __LINE__ + 1;
        const std::unique_ptr<Traced> source(new Traced());
        *target = std::move(*source);

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 1u);
        if (!hasSymbolizer_()) GTEST_SKIP() << "llvm-symbolizer not found: no file & line";
        EXPECT_EQ(at_(traces, created), 1u) << traces[0];
        EXPECT_EQ(at_(traces, replaced), 0u) << traces[0];
    }

    TEST_F(ObserverTraceTest, DisabledKeepsTheCapturedTraces)
    {
        SKIP_WITHOUT_OBSERVERS();
        utils::security::observer::trace::enable(true);
        const std::unique_ptr<Traced> traced(new Traced());
        utils::security::observer::trace::enable(false);
        const std::unique_ptr<Traced> untraced(new Traced());

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 2u);
        EXPECT_NE(traces[0].empty(), traces[1].empty()); // only the first one has a trace
    }

    TEST_F(ObserverTraceTest, ReusedIdHasNoOldTrace)
    {
        SKIP_WITHOUT_OBSERVERS();
        utils::security::observer::trace::enable(true);
        std::unique_ptr<Traced> instance(new Traced());
        instance.reset(); // id given back with its trace
        utils::security::observer::trace::enable(false);
        instance.reset(new Traced());

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 1u);
        EXPECT_EQ(traces[0], "");
    }

    TEST_F(ObserverTraceTest, ClearRemovesTheTraces)
    {
        SKIP_WITHOUT_OBSERVERS();
        // leaked on purpose: the ids are freed by the clear, the instances can't be destroyed
        tests::tools::ScopedLeak leak;

        utils::security::observer::trace::enable(true);
        (void)new Traced();
        utils::security::observer::instances::notifiers()[0]->clear(true);
        utils::security::observer::trace::enable(false);
        (void)new Traced();

        const std::vector<std::string> traces = traces_(report_());
        utils::security::observer::instances::notifiers()[0]->clear(true);

        ASSERT_EQ(traces.size(), 1u);
        EXPECT_EQ(traces[0], "");
    }

    TEST_F(ObserverTraceTest, WithoutSymbolizerStillGivesAPlace)
    {
        SKIP_WITHOUT_OBSERVERS();
        tests::tools::TempDir empty;
        tests::tools::ScopedEnv path("PATH", empty.path().string());

        utils::security::observer::trace::enable(true);
        const std::unique_ptr<Traced> instance(new Traced());

        const std::vector<std::string> traces = traces_(report_());

        ASSERT_EQ(traces.size(), 1u);
        EXPECT_NE(traces[0].find("unit_tests+0x"), std::string::npos) << traces[0]; // module+offset, for addr2line
        EXPECT_EQ(traces[0].find(".cpp:"), std::string::npos) << traces[0];
        EXPECT_EQ(traces[0].find('\x1b'), std::string::npos) << traces[0]; // no file, no link
    }

    TEST_F(ObserverTraceTest, EnabledByTheEnvironment)
    {
        // The status is read once by process: a new process for each value
        GTEST_FLAG_SET(death_test_style, "threadsafe");
        tests::tools::ScopedEnv env("UTILS_OBSERVER_TRACE", "1");

        EXPECT_EXIT(std::exit(utils::security::observer::trace::enabled() ? 0 : 1), ::testing::ExitedWithCode(0), "");

        tests::tools::ScopedEnv::set("UTILS_OBSERVER_TRACE", "0");
        EXPECT_EXIT(std::exit(utils::security::observer::trace::enabled() ? 1 : 0), ::testing::ExitedWithCode(0), "");

        tests::tools::ScopedEnv::unset("UTILS_OBSERVER_TRACE"); // off by default
        EXPECT_EXIT(std::exit(utils::security::observer::trace::enabled() ? 1 : 0), ::testing::ExitedWithCode(0), "");
    }

    TEST_F(ObserverTraceTest, ReportedAtTheEndOfTheProgram)
    {
        SKIP_WITHOUT_OBSERVERS();
        // The report runs during the static destruction
        GTEST_FLAG_SET(death_test_style, "threadsafe");
        tests::tools::ScopedEnv env("UTILS_OBSERVER_TRACE", "1");

        EXPECT_EXIT({
            tests::tools::ScopedLeak leak;
            (void)new Traced();
            std::exit(0);
        }, ::testing::ExitedWithCode(0), "Traced.*#1 ");
    }

#endif
