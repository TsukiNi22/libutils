/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 20/07/2026 by @author Tsukini

File Name:
##  @file ANSI.cpp

File Description:
##  Different ANSI method definition
\**************************************************************/

#include "utils/exception/basic/ErrorException.hpp"
#include "utils/exception/ExceptionDefine.hpp"
#include "utils/attribute/Attribute.hpp"
#include "utils/manip/iomanip/Style.hpp"
#include "utils/manip/iomanip/ANSI.hpp"
#include "utils/platform/Platform.hpp"
#include "utils/platform/Unistd.hpp"
#ifdef UTILS_WINDOWS
    #include "../../platform/Windows.hpp"
#endif
#include <initializer_list>
#include <system_error>
#include <filesystem>
#include <stdexcept>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <utility>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <format>
#include <string>

_cold bool utils::iomanip::enable_ansi(void)
{
    #ifdef UTILS_WINDOWS
        bool enabled = true;

        // Output: interpret the sequences
        for (DWORD id: {STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}) {
            HANDLE handle = ::GetStdHandle(id);
            DWORD mode = 0;
            if (handle == INVALID_HANDLE_VALUE || !::GetConsoleMode(handle, &mode)
                || !::SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING | ENABLE_PROCESSED_OUTPUT))
                enabled = false;
        }

        // Input: receive the reports (cursor position, mouse) as sequences
        HANDLE input = ::GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode = 0;
        if (input != INVALID_HANDLE_VALUE && ::GetConsoleMode(input, &mode))
            ::SetConsoleMode(input, mode | ENABLE_VIRTUAL_TERMINAL_INPUT);
        return enabled;
    #else
        return true;
    #endif
}

_hot _nodiscard std::string utils::iomanip::reset_style(std::initializer_list<utils::iomanip::ResetStyle> styles)
{
    std::string codes;

    bool first = true;
    for (const utils::iomanip::ResetStyle& style: styles) {
        if (!first) codes += ";";
        codes += std::to_string(static_cast<std::uint8_t>(style));
        first = false;
    }

    // Empty list -> reset all style
    if (styles.size() == 0)
        codes = "0";

    return std::format("{}[{}m", static_cast<char>(utils::iomanip::Char::ESC), codes);
}

_hot _nodiscard std::string utils::iomanip::set_style(std::initializer_list<utils::iomanip::Style> styles)
{
    std::string codes;

    bool first = true;
    for (const utils::iomanip::Style& style: styles) {
        if (!first) codes += ";";
        codes += std::to_string(static_cast<std::uint8_t>(style));
        first = false;
    }

    return std::format("{}[{}m", static_cast<char>(utils::iomanip::Char::ESC), codes);
}

// Report format -> "ESC[rows;colsR"
_cold _nodiscard std::pair<int, int> utils::iomanip::read_cursor_position(void)
{
    char buffer[32] = {'\0'};
    std::size_t i = 0;

    // Get the answer from the term
    for (; i < sizeof(buffer) - 1; ++i) {
        if (utils::platform::read(STDIN_FILENO, &buffer[i], 1) != 1)
            break;
        if (buffer[i] == 'R')
            break;
    }
    buffer[i] = '\0';

    // Get the values
    int rows = 0, cols = 0;
    if (std::sscanf(buffer, "\x1b[%d;%dR", &rows, &cols) != 2)
        return {-1, -1};
    return {rows, cols};
}

// Report format -> "ESC[M" Cb Cx Cy (3 raw bytes, each value + 32)
_cold _nodiscard utils::iomanip::MouseEvent utils::iomanip::read_mouse_event(void)
{
    utils::iomanip::MouseEvent event;
    char c = '\0';

    // Search the start of the sequence: ESC [ M
    std::string header;
    for (std::size_t i = 0; header != "\x1b[M" && std::cin.get(c) && i < 128; ++i) { // Limitation of 128 char to counter infinite possible loop
        if (c == static_cast<char>(utils::iomanip::Char::ESC)) header = c;
        else if (!header.empty()) header += c;
        if (header.size() > 3) header.clear();
    }
    if (header != "\x1b[M") _unlikely
        throw utils::exception::ErrorException(utils::exception::InternalCode::ANSIMouseEvent, header.empty() ? "No mouse sequence received" : "Invalid classic mouse format");

    // Get the 3 raw bytes: button, x, y
    unsigned char data[3] = {0, 0, 0};
    for (std::size_t i = 0; i < 3; ++i) {
        if (!std::cin.get(c)) _unlikely
            throw utils::exception::ErrorException(utils::exception::InternalCode::ANSIMouseEvent, "Mouse sequence too short");
        data[i] = static_cast<unsigned char>(c);
        if (data[i] < 32) _unlikely
            throw utils::exception::ErrorException(utils::exception::InternalCode::ANSIMouseEvent, "Invalid classic mouse value (each value is sent + 32)");
    }
    int cb = data[0] - 32;
    event.x = data[1] - 32;
    event.y = data[2] - 32;

    // Convert the button value
    switch (cb & 0b11) {
        case 0: event.button = utils::iomanip::MouseButton::Left;        break;
        case 1: event.button = utils::iomanip::MouseButton::Middle;      break;
        case 2: event.button = utils::iomanip::MouseButton::Right;       break;
        case 3: event.button = utils::iomanip::MouseButton::Release;     break;
        default: event.button = utils::iomanip::MouseButton::Unknown;    break;
    }

    return event;
}

// Report format -> "ESC[<b;x;y(M|m)"
_cold _nodiscard utils::iomanip::AdvancedMouseEvent utils::iomanip::read_advanced_mouse_event(void)
{
    utils::iomanip::AdvancedMouseEvent event;
    std::string buffer;
    char c = '\0';

    // Get the input until 'M' or 'm'
    bool started = false;
    for (std::size_t i = 0; std::cin.get(c) && i < 128; ++i) { // Limitation of 128 char to counter infinite possible loop
        if (c == static_cast<char>(utils::iomanip::Char::ESC)) started = true;
        if (started) buffer += c;
        if (started && (c == 'M' || c == 'm')) break;
    }

    // Check the buffer
    if (buffer.empty()) _unlikely
        throw utils::exception::ErrorException(utils::exception::InternalCode::ANSIMouseEvent, "No mouse sequence received");
    if (buffer.size() < 8) _unlikely
        throw utils::exception::ErrorException(utils::exception::InternalCode::ANSIMouseEvent, "Mouse sequence too short");
    if (buffer.find("[<") == std::string::npos) _unlikely
        throw utils::exception::ErrorException(utils::exception::InternalCode::ANSIMouseEvent, "Invalid SGR mouse format");

    // Button status
    event.pressed = (buffer.back() == 'M');

    // Get the start of the data
    std::size_t start = buffer.find('<');

    // Setup the data extraction
    std::stringstream ss(buffer.substr(start + 1));
    std::string token;

    // Get the different data
    int cb = 0;
    try {
        if (!std::getline(ss, token, ';')) _unlikely
            throw std::runtime_error("Missing button field");
        cb = std::stoi(token);
        if (!std::getline(ss, token, ';')) _unlikely
            throw std::runtime_error("Missing X field");
        event.x = std::stoul(token);
        if (!std::getline(ss, token, ';')) _unlikely
            throw std::runtime_error("Missing Y field");
        event.y = std::stoul(token);
    } catch (const std::exception& e) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::ANSIMouseEvent, std::format("{}: {}", "Failed parsing SGR mouse event", e.what()));
    }

    // Convert the button value
    switch (cb & 0b11) {
        case 0: event.button = utils::iomanip::MouseButton::Left;        break;
        case 1: event.button = utils::iomanip::MouseButton::Middle;      break;
        case 2: event.button = utils::iomanip::MouseButton::Right;       break;
        case 3: event.button = utils::iomanip::MouseButton::Release;     break;
        default: event.button = utils::iomanip::MouseButton::Unknown;    break;
    }

    return event;
}

_cold _nodiscard std::string utils::iomanip::existing_file_hyperlink(const std::string& display, const std::string& path)
{
    std::error_code error;

    #ifdef UTILS_WINDOWS
        // Kept as given: libstdc++ puts the current drive in front of "\\server\share" and "\\?\..."
        const bool resolve = !path.starts_with("\\\\") && !path.starts_with("//");
    #else
        constexpr bool resolve = true;
    #endif

    // A relative path is resolved from the current directory
    const std::filesystem::path absolute = resolve ? std::filesystem::absolute(path, error).lexically_normal() : std::filesystem::path(path);
    if (error || !std::filesystem::exists(absolute, error)) return display;
    std::string target = absolute.string();
    #ifdef UTILS_WINDOWS
        // File URI: forward slashes, "/C:/..." for a drive, "server/share/..." for a UNC path
        std::ranges::replace(target, '\\', '/');
        if (target.starts_with("//?/UNC/")) target.erase(0, 8);
        else if (target.starts_with("//?/")) target.erase(0, 3); // extended length: "/C:/..."
        else if (target.starts_with("//")) target.erase(0, 2);
        else target.insert(0, 1, '/');
    #endif
    return utils::iomanip::file_hyperlink(display, target);
}
