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
##  @file ObserverMode.cpp

File Description:
##  Unit tests of the observer modes: enabled (Debug & Asan) or removed (_NoObserver)
\**************************************************************/

#include "tools/Sanitizer.hpp"
#include "utils.hpp"
#include <gtest/gtest.h>
#include <type_traits>
#include <string>

/* ------------------------------- ObserverMode ------------------------------- */

// local to this test file
namespace {
class Observed: private utils::security::observer::Observer<"Observed"> {
    public:
        int value = 0;
};
class UnsafeObserved: private utils::security::observer::UnsafeObserver<"UnsafeObserved"> {
    public:
        int value = 0;
};
class Member: private utils::security::observer::Observer<"Member"> {
    public:
        Observed observed; // an observed member first: no address shared with the base
};
} // namespace

// Report of the memory leak notifier with the instances still alive
static std::string report_(void)
{
    ::testing::internal::CaptureStderr();
    utils::security::observer::instances::notifiers()[0]->trigger();
    return ::testing::internal::GetCapturedStderr();
}

// A class meant to be inherited can be deleted through its base in both modes
TEST(ObserverMode, InheritableClassesKeepAVirtualDestructor)
{
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::arguments::ArgParser>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::arguments::Settings>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::encapsulation::Dup>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::encapsulation::Pipe>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::encapsulation::Poll>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::encapsulation::Process>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::encapsulation::SharedMemory>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::encapsulation::SharedObject>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::network::Client>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::network::Server>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::pool::Cluster<int>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::pool::Middlewares<int, int>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::pool::Middlewares<int, void>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::pool::Middlewares<void, int>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::pool::Middlewares<void, void>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::system::HybridMemory<int>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::system::LoadBalancer<utils::type::Worker>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::system::Scheduler>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::type::BidirectionalLookupTable<int, int>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::type::BidirectionalLookupTable<int, std::string>>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::type::Freezable>));
    EXPECT_TRUE((std::has_virtual_destructor_v<utils::type::Worker>));
}

#ifdef _NoObserver

    TEST(ObserverMode, ObserversAreEmpty)
    {
        EXPECT_TRUE((std::is_empty_v<utils::security::observer::Observer<"Empty">>));
        EXPECT_TRUE((std::is_empty_v<utils::security::observer::UnsafeObserver<"Empty">>));
        EXPECT_TRUE((std::is_empty_v<utils::security::observer::AObserver<"Empty">>));
        EXPECT_FALSE((std::is_polymorphic_v<utils::security::observer::Observer<"Empty">>));
        EXPECT_TRUE((std::is_trivially_copyable_v<utils::security::observer::Observer<"Empty">>));
    }

    TEST(ObserverMode, InheritingCostsNothing)
    {
        EXPECT_EQ(sizeof(Observed), sizeof(int));
        EXPECT_EQ(sizeof(UnsafeObserved), sizeof(int));
        EXPECT_EQ(sizeof(Member), sizeof(int));
        EXPECT_EQ(sizeof(utils::type::Vector2<int>), sizeof(void*) + 2 * sizeof(int)); // vtable of IVector
    }

    TEST(ObserverMode, NothingIsRegistered)
    {
        utils::security::observer::trace::enable(true);
        _unused const Observed observed;
        _unused const UnsafeObserved unsafe;
        const utils::type::Vector2<int> vector{1, 2};

        EXPECT_EQ(report_(), "");
        utils::security::observer::trace::enable(false);
    }

#else

    TEST(ObserverMode, InstancesAreRegistered)
    {
        const Observed observed;
        const std::string report = report_();

        EXPECT_FALSE((std::is_empty_v<utils::security::observer::Observer<"Empty">>));
        EXPECT_GT(sizeof(Observed), sizeof(int));
        EXPECT_NE(report.find(" - Observed"), std::string::npos) << report;
    }

#endif
