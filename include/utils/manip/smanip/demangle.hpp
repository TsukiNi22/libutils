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
##  @file demangle.hpp

File Description:
##  Definition of the utils::smanip::demangle
\**************************************************************/

#ifndef DEMANGLE_H
    #define DEMANGLE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include "../../attribute/Attribute.hpp"   // _nodiscard
    #include <string>                          // std::string

namespace utils::smanip { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

/* demangle */
// symbol or typeid(T).name(), unchanged when it can't be demangled ("" for nullptr), a C name like "i" is read as a type
_nodiscard std::string demangle(const char* name);

} // namespace end
#endif /* DEMANGLE_H */
