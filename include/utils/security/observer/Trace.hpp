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
##  @file Trace.hpp

File Description:
##  Creation trace of the observed instances, shown in the leak report (UTILS_OBSERVER_TRACE=1)
##  Linux only, file:line need the debug info (-g) and llvm-symbolizer
\**************************************************************/

#ifndef TRACE_H
    #define TRACE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include "../../attribute/Attribute.hpp"   // _nodiscard
    #include <unordered_map>                   // std::unordered_map
    #include <cstddef>                         // std::size_t
    #include <string>                          // std::string
    #include <vector>                          // std::vector
    #include <array>                           // std::array

namespace utils::security::observer { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

struct Trace {
    std::array<void*, 24> frames{}; // raw addresses, translated only at the report
    std::size_t count = 0; // 0 = not captured
};

} // namespace end

namespace utils::security::observer::trace { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

struct Frame {
    std::string function;
    std::string place; // basename:line:column, or module+0xoffset without debug info
    std::string file;  // path of the source, empty without debug info
};

//----------------------------------------------------------------//
/* TYPEDEF */

using Cache = std::unordered_map<void*, std::vector<utils::security::observer::trace::Frame>>; // an address is translated once

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard bool enabled(void) noexcept;
void enable(const bool status) noexcept; // instances created from now on, the captured traces are kept

_nodiscard utils::security::observer::Trace capture(void) noexcept; // call stack of the caller, empty if not supported
_nodiscard std::string format(const utils::security::observer::Trace& trace, utils::security::observer::trace::Cache& cache); // one line per frame, up to the main

} // namespace end
#endif /* TRACE_H */
