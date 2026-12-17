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
##  @file ObserverMode.hpp

File Description:
##  Mode of the observers: enabled, or removed with _NoObserver (default outside Debug & Asan)
##  The code and the library linked must use the same one, checked at the link
\**************************************************************/

#ifndef OBSERVERMODE_H
    #define OBSERVERMODE_H

    //----------------------------------------------------------------//
    /* DEFINE */

    /* only defined by a library built in the same mode: its name is the message of the link error */
    #ifdef _NoObserver
        #define OBSERVER_MODE_SYMBOL libutils_observer_mismatch__library_built_with_observers__remove_D_NoObserver
    #else
        #define OBSERVER_MODE_SYMBOL libutils_observer_mismatch__library_built_without_observers__add_D_NoObserver
    #endif

    /* ELF: the reference must also survive the removal of the unused sections (--gc-sections) */
    #if __has_cpp_attribute(gnu::retain)
        #define OBSERVER_MODE_KEEP [[gnu::used, gnu::retain]]
    #else
        #define OBSERVER_MODE_KEEP [[gnu::used]]
    #endif

    #if defined(_NoObserver) && defined(OBSERVER_MISSING_WARNING) && !defined(NO_OBSERVER_MISSING_WARNING)
        #warning "[MISSING] The observers are disabled (_NoObserver), no observer will work: no leak will be reported [-DNO_OBSERVER_MISSING_WARNING]"
    #endif

//----------------------------------------------------------------//
/* PROTOTYPE */

extern "C" const char OBSERVER_MODE_SYMBOL;

namespace utils::security::observer { // namespace start

// One reference in every unit that includes an observer
#ifdef __ELF__
    OBSERVER_MODE_KEEP static const char* const observerModeLink = &OBSERVER_MODE_SYMBOL;
#else
    // PE has no retained section: --gc-sections drops an unused pointer, never a constructor
    [[gnu::constructor, gnu::used]] static void observerModeLink(void) {asm volatile("" :: "r"(&OBSERVER_MODE_SYMBOL));};
#endif

} // namespace end
#endif /* OBSERVERMODE_H */
