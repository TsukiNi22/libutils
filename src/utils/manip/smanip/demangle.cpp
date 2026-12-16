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
##  @file demangle.cpp

File Description:
##  Readable name of a mangled one
##  No static object: called by the leak report during the static destruction
\**************************************************************/

#include "utils/manip/smanip/demangle.hpp"
#include "utils/attribute/Attribute.hpp"
#include <cxxabi.h>
#include <cstdlib>
#include <memory>
#include <string>

_cold _nodiscard std::string utils::smanip::demangle(const char* name)
{
    if (!name) _unlikely {return {};}

    int status = 0;
    const std::unique_ptr<char, void(*)(void*)> demangled(abi::__cxa_demangle(name, nullptr, nullptr, &status), std::free);
    return (status == 0 && demangled) ? demangled.get() : name;
}
