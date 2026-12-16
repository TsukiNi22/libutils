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
##  Definition of the capture and of the translation of the creation traces
##  No static object with a destructor: the report runs during the static destruction
\**************************************************************/

#include "utils/security/observer/Trace.hpp"
#include "utils/manip/smanip/demangle.hpp"
#include "utils/attribute/Attribute.hpp"
#include "utils/manip/iomanip/ANSI.hpp"
#include "utils/platform/Dlfcn.hpp"
#include <string_view>
#include <cstdlib>
#include <string>
#include <atomic>

#if defined(__linux__) && __has_include(<execinfo.h>)
    #define UTILS_TRACE_SUPPORTED
    #include <system_error>
    #include <filesystem>
    #include <execinfo.h>
    #include <sys/auxv.h>
    #include <cstdint>
    #include <iomanip>
    #include <sstream>
    #include <cstdio>
    #include <link.h>
#endif

//----------------------------------------------------------------//
/* STATUS */

_cold static bool fromEnv_(void) noexcept
{
    #ifdef UTILS_TRACE_SUPPORTED
        // Ignored by a setuid program: the report runs a program found in the PATH
        const char* value = ::secure_getenv("UTILS_OBSERVER_TRACE");
    #else
        const char* value = std::getenv("UTILS_OBSERVER_TRACE");
    #endif

    if (!value) return false;
    return !std::string_view(value).empty() && std::string_view(value) != "0";
}

// Function local static: an instance can be created before the main
_hot static std::atomic<bool>& status_(void) noexcept
{
    static std::atomic<bool> status{fromEnv_()};
    return status;
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (the state stays private to the .cpp)
_hot bool utils::security::observer::trace::enabled(void) noexcept
{
    return status_().load(std::memory_order_relaxed);
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (the state stays private to the .cpp)
_cold void utils::security::observer::trace::enable(const bool status) noexcept
{
    status_().store(status, std::memory_order_relaxed);
}

//----------------------------------------------------------------//
/* CAPTURE */

_hot utils::security::observer::Trace utils::security::observer::trace::capture(void) noexcept
{
    utils::security::observer::Trace trace;

    #ifdef UTILS_TRACE_SUPPORTED
        const int count = ::backtrace(trace.frames.data(), static_cast<int>(trace.frames.size()));
        if (count > 0) _likely {trace.count = static_cast<std::size_t>(count);}
    #endif
    return trace;
}

//----------------------------------------------------------------//
/* TRANSLATION */

#ifdef UTILS_TRACE_SUPPORTED

    // Protect the path given to the shell
    _cold static std::string quote_(const std::string& path)
    {
        std::string result = "'";

        for (const char c: path) {
            if (c == '\'') result += "'\\''";
            else result += c;
        }
        return result + "'";
    }

    // Path of the module: the program is known by its argv[0], maybe not a valid path
    _cold static std::string modulePath_(const Dl_info& info)
    {
        Dl_info program{};
        std::error_code error;

        // The program headers are in the program: same base = the address is in the program
        if (utils::platform::dladdr(reinterpret_cast<void*>(::getauxval(AT_PHDR)), &program) == 0
            || program.dli_fbase != info.dli_fbase) return info.dli_fname;
        const std::string path = std::filesystem::read_symlink("/proc/self/exe", error).string();
        return error ? std::string(info.dli_fname) : path;
    }

    // Split the "path:line:column" of llvm-symbolizer: the place shown is short, the link needs the path
    _cold static utils::security::observer::trace::Frame source_(const std::string& function, const std::string& location)
    {
        const std::size_t column = location.rfind(':');
        const std::size_t line = (column == std::string::npos || column == 0) ? std::string::npos : location.rfind(':', column - 1);
        const std::string file = location.substr(0, line);

        return {function, std::filesystem::path(file).filename().string() + location.substr(file.size()), file};
    }

    // Several frames for one address when functions are inlined
    _cold static std::vector<utils::security::observer::trace::Frame> resolve_(void* frame)
    {
        std::vector<utils::security::observer::trace::Frame> frames;
        Dl_info info{};

        // Return address: -1 to be on the call itself
        const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(frame) - 1;
        if (utils::platform::dladdr(reinterpret_cast<void*>(address), &info) == 0 || !info.dli_fname) return frames;

        const std::string path = modulePath_(info);
        const std::string module = std::filesystem::path(path).filename().string();

        // A non PIE program is loaded at its link address: no base to remove
        const ElfW(Ehdr)* header = static_cast<const ElfW(Ehdr)*>(info.dli_fbase);
        const std::uintptr_t offset = address - ((header->e_type == ET_EXEC) ? 0 : reinterpret_cast<std::uintptr_t>(info.dli_fbase));

        // Place of a frame without debug info, can be given to addr2line
        std::ostringstream raw;
        raw << module << "+0x" << std::hex << offset;

        // Ask the function, file and line (no download of debug info)
        std::ostringstream command;
        command << "DEBUGINFOD_URLS= llvm-symbolizer --obj=" << quote_(path)
                << " 0x" << std::hex << offset << " 2>/dev/null";

        std::string output;
        if (FILE* pipe = ::popen(command.str().c_str(), "r")) {
            std::array<char, 512> buffer{};
            while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe)) output += buffer.data();
            (void)::pclose(pipe);
        }

        // One line for the function, one for the place
        std::istringstream stream(output);
        std::string function;
        std::string place;
        while (std::getline(stream, function) && !function.empty() && std::getline(stream, place)) {
            if (place.starts_with("??")) frames.push_back({function, raw.str(), ""});
            else frames.push_back(source_(function, place));
        }
        if (!frames.empty()) return frames;

        // No llvm-symbolizer: only the name of the function, when it is exported
        // Only a C++ symbol is mangled, a C name like "f" would be read as a type
        const std::string_view symbol = info.dli_sname ? info.dli_sname : "??";
        frames.push_back({symbol.starts_with("_Z") ? utils::smanip::demangle(info.dli_sname) : std::string(symbol), raw.str(), ""});
        return frames;
    }

    // Entry of the C API: unmangled, so no argument and no namespace in its name
    _cold static bool isEntry_(const std::string_view function)
    {
        return function.starts_with("utils_") && function.find_first_of("(:") == std::string_view::npos;
    }

    // Function of the library: a template is demangled with its return type before its name
    _cold static bool isLibrary_(const std::string_view function)
    {
        std::size_t start = 0;
        std::size_t depth = 0;

        for (std::size_t i = 0; i < function.size(); ++i) {
            const char c = function[i];
            if (c == '<') ++depth;
            else if (c == '>' && depth > 0) --depth;
            else if (depth == 0 && c == ' ') start = i + 1;
            // Arguments or operator: the name is already started
            else if (depth == 0 && (c == '(' || function.substr(i).starts_with("operator"))) break;
        }
        return function.substr(start).starts_with("utils::");
    }

#endif

_cold std::string utils::security::observer::trace::format(const utils::security::observer::Trace& trace, utils::security::observer::trace::Cache& cache)
{
    #ifdef UTILS_TRACE_SUPPORTED
        std::vector<utils::security::observer::trace::Frame> frames;
        std::ostringstream oss;
        std::size_t index = 0;
        std::size_t first = 0;

        for (std::size_t i = 0; i < trace.count; ++i) {
            void* frame = trace.frames[i];
            if (!cache.contains(frame)) cache[frame] = resolve_(frame);
            frames.insert(frames.end(), cache[frame].begin(), cache[frame].end());
        }

        // Created through the C API: everything up to its entry is inside the library
        for (std::size_t i = 0; i < frames.size() && first == 0; ++i)
            if (isEntry_(frames[i].function)) first = i + 1;

        for (std::size_t i = first; i < frames.size(); ++i) {
            const auto &[function, place, file] = frames[i];
            if (isLibrary_(function)) continue;
            // The link is in the last column: its sequences don't count in the alignment
            oss << "      #" << ++index << " " << std::left << std::setw(30) << function << " " << utils::iomanip::existing_file_hyperlink(place, file) << std::endl;
            if (function == "main") break;
        }
        return oss.str();
    #else
        (void)trace;
        (void)cache;
        return {};
    #endif
}
