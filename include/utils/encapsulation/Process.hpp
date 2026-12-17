/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 14/09/2026 by @author Tsukini

File Name:
##  @file Process.hpp

File Description:
##  Process encapsulation class
\**************************************************************/

#ifndef PROCESS_H
    #define PROCESS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include "../security/observer/Observer.hpp"    // utils::security::observer::Observer
    #include "../attribute/Attribute.hpp"           // _cold, _hot, _nodiscard, _noreturn, _warning, _lifetimebound
    #include "../platform/Platform.hpp"             // UTILS_WINDOWS
    #include "Pipe.hpp"                             // utils::encapsulation::Pipe
    #include "Dup.hpp"                              // utils::encapsulation::Dup
    #include <sys/types.h>                          // pid_t (also on MinGW)
    #include <iterator>                             // std::make_move_iterator
    #include <utility>                              // std::exchange, std::move
    #include <vector>                               // std::vector
    #include <string>                               // std::string

namespace utils::encapsulation { // namespace start
//----------------------------------------------------------------//
/* STRUCT */

struct Status {
    bool unknown = false;
    bool exited = false;
    int code = 0; // exited
    int sig = 0; // killed
};

//----------------------------------------------------------------//
/* CLASS */

class Process: private utils::security::observer::Observer<"Process"> {
    private:
        std::vector<utils::encapsulation::Pipe> _pipes;
        std::vector<utils::encapsulation::Dup> _dups;
        pid_t _pid = -1; // -1 not spawned
        void* _handle = nullptr; // Windows: HANDLE of the child (nullptr on Unix)

    public:
        // ---------- Pre-Function -------- //
        /* process */
        _nodiscard bool is(void) const;
        #ifdef UTILS_WINDOWS
            _nodiscard _warning("Process::spawn(void) is a fork: no equivalent on Windows, it aborts (FatalException UndefinedCall): use spawn(path, args)") pid_t spawn(void);
        #else
            _nodiscard pid_t spawn(void); // fork
        #endif
        _nodiscard pid_t spawn(const std::string& path, const std::vector<std::string>& args); // execvp (Windows: CreateProcess, only the fds 0, 1 & 2 can be dup)
        _noreturn void replace(const std::string& path, const std::vector<std::string>& args); // execvp (Windows: _execvp) (never return: exec or _exit)
        _nodiscard utils::encapsulation::Status wait(void); // waitpid (Windows: WaitForSingleObject, never killed by a signal)
        void kill(void); // -s 9 (Windows: TerminateProcess)

        // ------------ Function ---------- //
        _cold inline void clear(void) {this->_pipes.clear(); this->_dups.clear();}; // clear Pipe/Dup (close fd)

        /* setup */
        _hot inline void pipe(const int read, const int write)                {this->_pipes.emplace_back(read, write);};
        _hot inline void dup(const int origin, const int clone = -1)          {this->_dups.emplace_back(origin, clone);};
        _hot inline void pipe(utils::encapsulation::Pipe& pipe)               {this->_pipes.push_back(std::move(pipe));};
        _hot inline void dup(utils::encapsulation::Dup& dup)                  {this->_dups.push_back(std::move(dup));};
        _hot inline void pipe(std::vector<utils::encapsulation::Pipe>& pipes) {this->_pipes.insert(this->_pipes.end(), std::make_move_iterator(pipes.begin()), std::make_move_iterator(pipes.end())); pipes.clear();};
        _hot inline void dup(std::vector<utils::encapsulation::Dup>& dups)    {this->_dups.insert(this->_dups.end(), std::make_move_iterator(dups.begin()), std::make_move_iterator(dups.end())); dups.clear();};

        /* getter */
        _cold _nodiscard inline std::vector<utils::encapsulation::Pipe>& getPipes(void)             _lifetimebound {return this->_pipes;};
        _cold _nodiscard inline std::vector<utils::encapsulation::Dup>& getDups(void)               _lifetimebound {return this->_dups;};
        _cold _nodiscard inline const std::vector<utils::encapsulation::Pipe>& getPipes(void) const _lifetimebound {return this->_pipes;};
        _cold _nodiscard inline const std::vector<utils::encapsulation::Dup>& getDups(void) const _lifetimebound   {return this->_dups;};
        _cold _nodiscard inline bool isChild(void) const  {return (this->_pid == 0);};
        _cold _nodiscard inline bool isParent(void) const {return (this->_pid != 0);};
        _cold _nodiscard inline pid_t getPid(void) const  {return this->_pid;};

        // ------------ Operator ---------- //
        Process& operator=(const Process& other) = delete;
        Process& operator=(Process&& other)
        {
            if (this == &other) return *this;
            if (this->_pid > 0) {try {this->kill();} catch (...) {}} // the actual child is replaced
            utils::security::observer::Observer<"Process">::operator=(std::move(other));
            this->_pipes = std::move(other._pipes);
            this->_dups = std::move(other._dups);
            this->_pid = std::exchange(other._pid, -1); // the moved-from doesn't own the child
            this->_handle = std::exchange(other._handle, nullptr);
            return *this;
        };

        // ---------- Constructor --------- //
        Process() = default;
        Process(const Process& other) = delete;
        Process(Process&& other): utils::security::observer::Observer<"Process">(std::move(other)), _pipes{std::move(other._pipes)}, _dups{std::move(other._dups)}, _pid{std::exchange(other._pid, -1)}, _handle{std::exchange(other._handle, nullptr)} {};

        // ----------- Destructor --------- //
        virtual ~Process() // only the parent kill the child
        {
            if (this->_pid > 0) {try {this->kill();} catch (...) {}}
            this->clear();
        };
};

} // namespace end
#endif /* PROCESS_H */
