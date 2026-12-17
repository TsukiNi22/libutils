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
##  @file Observer.hpp

File Description:
##  Tests that need observed instances: skipped when the observers are removed (_NoObserver)
\**************************************************************/

#ifndef TESTS_OBSERVER_H
    #define TESTS_OBSERVER_H

    //----------------------------------------------------------------//
    /* DEFINE */

    #ifdef _NoObserver
        #define SKIP_WITHOUT_OBSERVERS() GTEST_SKIP() << "No observer with _NoObserver"
    #else
        #define SKIP_WITHOUT_OBSERVERS() static_cast<void>(0)
    #endif

#endif /* TESTS_OBSERVER_H */
