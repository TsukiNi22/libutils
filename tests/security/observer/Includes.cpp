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
##  @file Includes.cpp

File Description:
##  The observers are reachable with utils.hpp alone, even with only its _Observer section
\**************************************************************/

#define _Observer
#include "utils.hpp"
#include <gtest/gtest.h>
#include <memory>

// local to this test file
namespace {
class Safe: private utils::security::observer::Observer<"Safe"> {};
class Unsafe: private utils::security::observer::UnsafeObserver<"Unsafe"> {};
} // namespace

TEST(Includes, ObserverReachableFromUtilsHpp)
{
    const std::unique_ptr<Safe> safe(new Safe());
    const std::unique_ptr<Unsafe> unsafe(new Unsafe());
    std::unique_ptr<utils::security::observer::INotifier>& notifier = utils::security::observer::instances::notifiers()[0];
    utils::security::observer::trace::Cache cache;
    const utils::security::observer::Trace trace;

    EXPECT_NE(dynamic_cast<utils::security::observer::MemoryLeakNotifier*>(notifier.get()), nullptr);
    EXPECT_NO_THROW((void)utils::security::observer::trace::enabled());
    EXPECT_EQ(utils::security::observer::trace::format(trace, cache), "");
}
