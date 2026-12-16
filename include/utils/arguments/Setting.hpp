/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 20/08/2026 by @author Tsukini

File Name:
##  @file Setting.hpp

File Description:
##  Declaration of the Setting class used in Settings
\**************************************************************/

#ifndef SETTING_H
    #define SETTING_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include "../exception/basic/ErrorException.hpp"    // utils::exception::ErrorException
    #include "../security/observer/Observer.hpp"        // utils::security::observer::Observer
    #include "../exception/ExceptionDefine.hpp"         // utils::exception::* (Type)
    #include "../manip/smanip/demangle.hpp"             // utils::smanip::demangle
    #include "../attribute/Attribute.hpp"               // _cold, _hot, _nodiscard, _unlikely
    #include <type_traits>                              // std::remove_cvref_t
    #include <typeinfo>                                 // typeid
    #include <concepts>                                 // std::same_as
    #include <utility>                                  // std::forward, std::as_const
    #include <string>                                   // std::string
    #include <any>                                      // std::any, std::any_cast

namespace utils::arguments { // namespace start
//----------------------------------------------------------------//
/* CLASS */

class Setting: private utils::security::observer::Observer<"Setting"> {
    private:
        std::any _setting;

    public:
        // ------------ Function ---------- //
        template<typename T>
        _hot _nodiscard const T& get(void) const
        {
            const T* value = std::any_cast<T>(&this->_setting); // single type check, no copy
            if (!value) _unlikely {
                throw utils::exception::ErrorException(utils::exception::InternalCode::BadCast, utils::smanip::demangle(this->_setting.type().name()) + " -> " + utils::smanip::demangle(typeid(T).name()));
            }
            return *value;
        };
        template<typename T>
        _hot _nodiscard inline T& get(void) {return const_cast<T&>(std::as_const(*this).template get<T>());}; // edit in place
        template<typename T>
        _hot _nodiscard inline bool is(void) const {return this->_setting.type() == typeid(T);};
        template<typename T>
        _hot inline void assign(T&& setting) {this->_setting = std::forward<T>(setting);}; // reuse the node (no Observer relink)

        // ------------ Operator ---------- //
        Setting& operator=(const Setting& other) = delete;
        Setting& operator=(Setting&& other) = default;
        template<typename T>
        _hot inline operator T(void) const {return this->template get<T>();};

        // ---------- Constructor --------- //
        template<typename T> requires (!std::same_as<std::remove_cvref_t<T>, utils::arguments::Setting>)
        Setting(T&& setting): _setting{std::forward<T>(setting)} {};
        Setting(const Setting& other) = delete;
        Setting(Setting&& other) = default;

        // ----------- Destructor --------- //
        ~Setting() = default;
};

//----------------------------------------------------------------//
/* MIGRATION */

_cold _nodiscard _migration(6, 0, 0) inline std::string demangle(const char* mangledName) {return utils::smanip::demangle(mangledName);};

} // namespace end
#endif /* SETTING_H */
