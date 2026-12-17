/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/09/2026 by @author Tsukini

File Name:
##  @file ArgParser.hpp

File Description:
##  Declaration of the ArgParser class for arguments handling
\**************************************************************/

#ifndef ARGPARSER_H
    #define ARGPARSER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include "../exception/basic/ErrorException.hpp"    // utils::exception::ErrorException
    #include "../security/observer/Observer.hpp"        // utils::security::observer::Observer
    #include "../exception/ExceptionDefine.hpp"         // utils::exception::* (Type)
    #include "../attribute/Attribute.hpp"               // _cold, _hot, _nodiscard, _unused
    #include "ArgParserType.hpp"                        // utils::arguments::* (Type)
    #include <unordered_map>                            // std::unordered_map
    #include <functional>                               // std::function
    #include <optional>                                 // std::optional
    #include <vector>                                   // std::vector
    #include <string>                                   // std::string
    #include <tuple>                                    // std::tuple

namespace utils::arguments { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

class ArgParser;

/* default hooks (parsing = only check) */
void defaultHelpHook(const utils::arguments::ArgParser& parser);
_nodiscard std::optional<std::string> defaultBoolParsingHook(const std::string& option);      // Parse boolean (0, 1, fase, true)
_nodiscard std::optional<std::string> defaultInt32ParsingHook(const std::string& option);     // Parse std::int32_t
_nodiscard std::optional<std::string> defaultSizetParsingHook(const std::string& option);     // Parse std::size_t
_nodiscard std::optional<std::string> defaultDoubleParsingHook(const std::string& option);    // Parse double
_nodiscard std::optional<std::string> defaultFileParsingHook(const std::string& option);      // Check for file reading (only!)
_nodiscard std::optional<std::string> defaultDirectoryParsingHook(const std::string& option); // Check for directory reading (only!)
_nodiscard std::optional<std::string> defaultWritableParsingHook(const std::string& option);  // Check if the path/file is readable & writable (only!)
_hot _nodiscard inline std::optional<std::string> defaultTrueParsingHook(_unused const std::string&) {return std::nullopt;};

//----------------------------------------------------------------//
/* CLASS */

class ArgParser: private utils::security::observer::Observer<"ArgParser"> {
    private:
        bool _help = true; // Enable/Disable -h default overwrite
        std::string _binary = "[None]";
        std::string _description = "...";
        std::unordered_map<std::string, utils::arguments::Usage> _usages;
        std::unordered_map<std::string, utils::arguments::Option> _options;
        std::unordered_map<std::string, utils::arguments::Flag> _flags; // Multiple flag with the same name will result in possible inverted result
        std::function<void(const utils::arguments::ArgParser& parser)> _helpHook;

        // ---------- Pre-Function -------- //
        /* sub parsing */
        _nodiscard bool parseFlags_(utils::arguments::ParsedUsageFull& usagesFull, const std::vector<std::string>& argv, std::size_t& i, bool& alreadyFailed, const bool failsafe = false) const;
        _nodiscard bool parseOption_(utils::arguments::ParsedUsageFull& usagesFull, const std::vector<std::string>& argv, const std::size_t i, bool& alreadyFailed, const bool failsafe = false) const;
        void parseEnvironement_(utils::arguments::ParsedUsageFull& usagesFull) const noexcept;

    public:
        // ---------- Pre-Function -------- //
        void help(void) const; // Help display (using hook)

        /* parsing */
        // Allways ignore the first argument, return a list of flag's found
        _nodiscard utils::arguments::ParsedUsages parse(const int argc, const char* const argv[], const bool failsafe = false) const;
        _nodiscard utils::arguments::ParsedUsages parse(const std::vector<std::string>& argv, const bool failsafe = false) const;

        /* setup */
        void removeUsage(const std::string& id);
        void removeUsages(const std::vector<std::string>& ids);
        void removeOption(const std::string& id);
        void removeOptions(const std::vector<std::string>& ids);
        void removeFlag(const std::string& id);
        void removeFlags(const std::vector<std::string>& ids);

        // ------------ Function ---------- //
        /* setup */
        _cold inline void setDefaultUsage(void) {this->_usages["default"] = utils::arguments::Usage{"default", false, {}, "Default usage with all flag(s) & option(s)"};};
        template<bool force = false> // Can't override an exiting one by default, throw of error
        _cold void setUsage(const std::string& id, const std::string& name, const bool ordered, const std::vector<std::pair<std::string, bool>>& ids, const std::string& description = "[None]")
        {
            if constexpr (!force) {
                if (this->_usages.contains(id)) _unlikely
                    throw utils::exception::ErrorException(utils::exception::InternalCode::Override, std::string("An option with this id is already defined: ") + id);
            }
            this->_usages[id] = utils::arguments::Usage{name, ordered, ids, description};
        };
        _cold inline void resetUsages(void) {this->_usages.clear();};
        template<bool force = false> // Can't override an exiting one by default, throw of error
        _cold void setOption(const std::string& id, const std::string& name, std::function<std::optional<std::string>(const std::string&)> check, const std::string& description = "[None]")
        {
            if constexpr (!force) {
                if (this->_options.contains(id) || this->_flags.contains(id)) _unlikely
                    throw utils::exception::ErrorException(utils::exception::InternalCode::Override, std::string("An option/flag with this id is already defined: ") + id);
            }
            this->_options[id] = utils::arguments::Option{name, false, check, description};
        };
        template<bool force = false> // Can't override an exiting one by default, throw of error
        _cold void setOption(const std::string& id, const std::string& name, const std::string& description = "[None]")
        {
            if constexpr (!force) {
                if (this->_options.contains(id) || this->_flags.contains(id)) _unlikely
                    throw utils::exception::ErrorException(utils::exception::InternalCode::Override, std::string("An option/flag with this id is already defined: ") + id);
            }
            this->_options[id] = utils::arguments::Option{name, true, utils::arguments::defaultTrueParsingHook, description};
        };
        _cold inline void resetOptions(void) {this->_options.clear();};
        template<bool force = false> // Can't override an exiting one by default, throw of error
        _cold void setFlag(const std::string& id, const std::tuple<std::string, std::string, std::string, std::string>& flag, const std::vector<std::tuple<std::string, bool, std::function<std::optional<std::string>(const std::string&)>>>& options, const std::string& description = "[None]", const bool unlimited = false, const bool ignore_case = false)
        {
            if constexpr (!force) {
                if (this->_flags.contains(id) || this->_options.contains(id)) _unlikely
                    throw utils::exception::ErrorException(utils::exception::InternalCode::Override, std::string("A flag/option with this id is already defined: ") + id);
            }
            if (unlimited && options.empty()) _unlikely {
                throw utils::exception::ErrorException(utils::exception::InternalCode::FlagOption, "An unlimited flag must have at least one option: " + id);
            }
            this->_flags[id] = utils::arguments::Flag{flag, {unlimited, ignore_case}, options, description};
        };
        _cold inline void resetFlags(void) {this->_flags.clear();};

        /* hook handling */
        _cold inline void setHelpHook(std::function<void(const utils::arguments::ArgParser& parser)> hook) {this->_helpHook = hook;};
        _cold inline void resetHelpHook(void)                                                              {this->_helpHook = utils::arguments::defaultHelpHook;};

        /* setter */
        _cold inline void disableHelp(void)                              {this->_help = false;};
        _cold inline void setBinary(const std::string& binary)           {this->_binary = binary;};
        _cold inline void setDescription(const std::string& description) {this->_description = description;};

        /* getter */
        _cold _nodiscard inline const std::string& getBinary(void) const _lifetimebound      {return this->_binary;};
        _cold _nodiscard inline const std::string& getDescription(void) const _lifetimebound {return this->_description;};
        _cold _nodiscard inline const std::unordered_map<std::string, utils::arguments::Usage>& getUsages(void) const _lifetimebound   {return this->_usages;};
        _cold _nodiscard inline const std::unordered_map<std::string, utils::arguments::Option>& getOptions(void) const _lifetimebound {return this->_options;};
        _cold _nodiscard inline const std::unordered_map<std::string, utils::arguments::Flag>& getFlags(void) const _lifetimebound     {return this->_flags;};

        // ------------ Operator ---------- //
        ArgParser& operator=(const ArgParser& other) = delete;
        ArgParser& operator=(ArgParser&& other) = delete;

        // ---------- Constructor --------- //
        ArgParser(const std::string& binary = "[None]", const std::string& description = "...");
        ArgParser(const ArgParser& other) = delete;
        ArgParser(ArgParser&& other) = delete;

        // ----------- Destructor --------- //
        virtual ~ArgParser() = default;
};

} // namespace end
#endif /* ARGPARSER_H */
