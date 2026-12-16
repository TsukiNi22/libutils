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
##  @file MemoryLeakNotifier.cpp

File Description:
##  Declaration of the memory leak notifier destructor
\**************************************************************/

#include "utils/security/observer/MemoryLeakNotifier.hpp"
#include "utils/security/observer/Trace.hpp"
#include "utils/attribute/Attribute.hpp"
#include <iostream>
#include <sstream>

_cold void utils::security::observer::MemoryLeakNotifier::trigger(void)
{
    // Check for instance existance
    if (this->_links.empty()) return;

    // Build the warning message
    std::ostringstream oss;
    oss << "[WARNING] Memory leak detected (origin: " << this->_origin << ")" << std::endl;
    oss << "-- At least one instance wasn't properly closed --" << std::endl;
    utils::security::observer::trace::Cache cache; // local: no static during the static destruction
    for (const auto &[id, instance]: this->_links) {
        oss << "  " << id << " - " << instance << std::endl;
        const auto it = this->_traces.find(id);
        if (it != this->_traces.end()) oss << utils::security::observer::trace::format(it->second, cache);
    }

    // Display warning
    std::cerr << oss.str();
}
