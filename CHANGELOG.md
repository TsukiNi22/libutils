# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

| Scope | Content |
| ----- | ------- |
| `In Progress` | Work that hasn't been completed yet (typically listed under [pre-release]) |
| `Added`       | New features, files, or sections introduced in this release |
| `Removed`     | Existing features, files, or sections that have been deleted |
| `Changed`     | Existing features or sections that were modified (behavior, structure, or content) |
| `Fixed`       | Bugs or issues that have been resolved |

> [!NOTE]
> The `(unofficial)` version are sub-version (such has fix typically) that don't have associated tag. The version often includes other sub-versions that weren't documented separately.
> A packaged builded at this version is not guaranteed!

---

## [pre-release] (empty)

## [v5.3.1-pre] - 2026-12-17
### Changed
- The check of the observer mode of a project (`_NoObserver` or not) is the same on every platform: one constructor with a `volatile` pointer, the link error message is unchanged
- `OBSERVER_MODE_KEEP` and the `#ifdef __ELF__` branch of `ObserverMode.hpp` are removed (internal, no API or behavior change)

## [v5.3.0-pre] - 2026-12-17
> [!IMPORTANT]
> The Optimized library (`libutils-op`, `mingw64-libutils-op`) has no observer anymore. Rebuild every project using libutils. C++ code linked to it by hand now needs `-D_NoObserver`.

### Changed
- **[MAJOR]** Observers are removed outside `Debug` and `Asan`: no memory leak report and no creation trace with the Optimized library (`_NoObserver`, given by `utils::utils`)
- **[MAJOR]** C++ code linked by hand to the Optimized `libutils.a` without `-D_NoObserver` fails to link (`libutils_observer_mismatch__library_built_without_observers__add_D_NoObserver`)
- **[MAJOR]** Layout without observers: the observed classes are smaller (`Vector2<int>`: 40 -> 16 bytes), no object can be shared between the two modes
- `utils::cli::Cli`, `utils::arguments::Setting` and `utils::type::Matrix` are not polymorphic without observers: never delete a class derived from one of them through its base
- The destructors of the classes meant to be inherited are explicitly `virtual`, in both modes: `ArgParser`, `Settings`, `Client`, `Server`, `Cluster`, `Middlewares`, `LoadBalancer`, `Scheduler`, `HybridMemory`, `Dup`, `Pipe`, `Poll`, `Process`, `SharedMemory`, `SharedObject`, `BidirectionalLookupTable`, `Freezable`, `Worker`
- Without observers the C `utils_observer_*` functions do nothing: `utils_observer_create` gives an inert handle and `utils_observer_trace_enabled` returns `false` (the same program runs in both modes)

### Fixed
- A `find_package(utils)` project built in another type than `Debug`, `Asan` or `Optimized` (`Release`, none...) was linked with `libutils_asan.a` when the asan package was installed: it now uses the Optimized library

### Added
- CMake option `UTILS_OBSERVER`: `AUTO` (default, observers in `Debug` and `Asan` only), `ON` or `OFF`
- Define `_NoObserver`: `Observer` and `UnsafeObserver` are empty classes
- Link error when a program and the library don't have the same observer mode (`libutils_observer_mismatch__...`)
- Warning domain `MISSING_WARNING` (`OBSERVER_MISSING_WARNING`, part of `_Warning`): the observers are disabled

## [v5.2.1-pre] - 2026-12-16
> [!NOTE]
> First packages of the changes of v5.2.0-pre: its Windows unit tests failed, so it has no release.

### Fixed
- On Windows, the link of `utils::iomanip::existing_file_hyperlink` (exceptions, `utils_iomanip_existing_file_hyperlink` / `_r`) is a valid file URI: `file:///C:/...` with forward slashes, `file://server/share/...` for a UNC path (same output on Linux)

## [v5.2.0-pre] - 2026-12-16
### Changed
- `<utils/utils.hpp>` alone gives the observers, their notifiers and instances, `utils::type::Worker` and `utils::smanip::FixedString` (`_Observer` was only a marker: the headers had to be included directly)
- `utils::arguments::demangle` is a migration (`_migration(6, 0, 0)`, removed around v6.0.0: use `utils::smanip::demangle`)
- The exceptions make the link to their file with `utils::iomanip::existing_file_hyperlink` (same output)
- `ANotifier` holds the creation traces: its size changes, a project inheriting it must be rebuilt

### Added
- Creation trace of the observed instances: the memory leak report shows where each leaked instance was created, `file:line:column` as a clickable link (Linux only, off by default, `UTILS_OBSERVER_TRACE=1` or `utils::security::observer::trace::enable(true)`; needs `-g` and `llvm-symbolizer`, else `module+0xoffset`)
- `utils::security::observer::Trace` and `utils::security::observer::trace` (`Frame`, `Cache`, `enabled`, `enable`, `capture`, `format`), in C `utils_observer_trace_enable` / `utils_observer_trace_enabled`
- `utils::smanip::demangle` (a symbol or a type name, unchanged when it can't be demangled), in C `utils_smanip_demangle` / `utils_smanip_demangle_r`
- `utils::iomanip::existing_file_hyperlink` (a link to the file only when it exists), in C `utils_iomanip_existing_file_hyperlink` / `_r`

## [v5.1.1-pre] - 2026-11-27
### Changed
- `IGpu` (so every gpu handler: `AGpu`, `CudaGpu`, `OpenCLGpu`, `VulkanGpu`, the handler of the C side) and `HybridMemory` carry the `Observer` like the other classes (leak report at the exit)

## [v5.1.0-pre] - 2026-11-27
### Changed
- **[MAJOR]** The declarations of the C API carry `_nodiscard` on every function that returns (not `utils_fail`, `utils_exception_set` and the logs of the verbose): a status, a handle or a value not read is a compiler warning (`(void)call(...)` to ignore it on purpose)
- The C API is `_nothrow` (declarations and definitions: clang wants the same exception specification on both)
- The buffers of the C API are checked by gcc: `_write_only` (the `_r` functions and the outputs), `_read_only` (the data / bytes given with their size), `_read_write` (the carrier of `utils_sos_embed_*`); the strings are `_null_terminated_string_arg`, the file descriptors of the platform `_fd_arg` / `_fd_arg_read` / `_fd_arg_write`, `_restrict` on `readlink`, `accept`, `getsockname`, `getpeername` and `getaddrinfo` (like glibc), `_const` on the math functions
- `utils::platform` is annotated like its C API (descriptors, buffers, strings, `_restrict`)
- The error paths of the library are `_unlikely` (128 `throw`, the error of the emulated `epoll_ctl` on Windows)
- The getters returning a reference to a member are `_lifetimebound` (`ArgParser`, `Pipe`, `Process`)
- The `_nodiscard` of the C++ functions is also on their header declarations (only on the `.cpp` definition, the callers were never warned: `ArgParser::parse`, the casts of `Settings`, `ASocket::recv`...)
- A call of `Process::spawn(void)` / `utils_process_spawn` compiled for Windows is a compiler warning (`_warning`: a fork, it aborts)
- The C headers include `utils/attribute/Attribute.hpp` themselves (`math` and `platform` didn't get the macros)
- Missing attributes added: `_format` of the internal `vformat` of the verbose C API, `_cold` of `~Cli` and `gai_strerrorA`, `_unused` of the Winsock session
- A push that only changes `docs/` no longer runs `Dispatch (CI/CD)` (`Docs - Pages (CD)` publishes it)
- The ccache keys of the workflows include the exception configs (`cmake/config/exceptions/**/*.json`)

### Fixed
- The pure C tests of the C API didn't link in `Asan` mode (no AddressSanitizer runtime at the link)
- The unit tests failed in `Asan` mode: the leaks made on purpose by the leak detection tests are not reported (`tests::tools::ScopedLeak` disables LeakSanitizer for them, a suppression file needs a symbolizer the CI image doesn't have), the GPU tests (drivers not instrumented) and `HybridMemory.RamOverflow` (a failed `operator new` aborts under Asan) are skipped
- `utils_observer_create` leaked its handle when the instance was `NULL` (found by the Asan run)
- The error annotations `Missing binary` / `Missing library` of the workflows were malformed
- The install hint of the pre-commit hook ran the `setup.sh` of ai-utils (xstyle is installed by its own `setup.sh`)

### Added
- New attributes in every C / C++ version (empty when the compiler doesn't support them): `_nothrow`, `_warning(msg)` / `_error(msg)` (a call warns / fails the compilation), `_fd_arg(i)`, `_fd_arg_read(i)`, `_fd_arg_write(i)` (gcc 13+), `_null_terminated_string_arg(i)` (gcc 14+), `_assume_aligned(n)`, `_read_write(ptr, size)`, `_lifetimebound` (clang)
- Documentation: the new attributes (Attribute reference), the attributes of the C API (C API guide) and the compiler warnings they give (Warnings page)
- `Lint (CI)`: `shellcheck`, `actionlint` and `xstyle` (a `major` issue fails) on every push of `main`
- The unit tests also run with the AddressSanitizer in the CI
- `Release - GitHub (CD)`: the GitHub release of a `v*` tag, its notes = the section of the tag in the `CHANGELOG.md`, the packages attached
- `Docs - Pages (CD)`: the built documentation (`docs/` without `docs/site/`) copied on `gh-pages` at each push changing it
- `Build - Packages (CI/CD)` refuses a tag whose version is not `project(... VERSION)` and retries the push on `gh-pages` (rebase, 5 attempts)
- The `make` targets `debug`, `asan`, `optimized`, `tests`, `release`, `package` and `install`

## [v5.0.0] - 2026-11-26
### Changed
- `utils/attribute/Attribute.hpp` is now a redirection: `c++.hpp` for C++ (versions `c++11` / `c++14` / `c++17` / `c++20` / `c++23`, forced with `FORCED_CXX_STANDARD`), `c.h` for C (versions `c99` / `c11` / `c23`, forced with `FORCED_C_STANDARD`), `fallback.hpp` (empty macros) without a GNU compiler
- The macros of the attributes are grouped by purpose (visibility, lifetime, inlining, optimisation, branch prediction, diagnostics, binary layout, memory) and use the `[[gnu::...]]` syntax from C++11 / C23
- `_thread_local`, `_alignas` and the `std::hardware_*_interference_size` fallback moved to `common.hpp` / `common.h`, shared by every version (`_thread_local` is no longer defined by `utils/exception/CApi.h`)
- `_legacy` / `_migration` use the GNU syntax (every C / C++ version)
- `OK` / `KO` moved to `utils/exception/Common.hpp` (C & C++), with `UTILS_OK` / `UTILS_KO` always defined (used inside libutils, `OK` / `KO` only defined if not already defined: `_UTILS_OK_DEFINED` / `_UTILS_KO_DEFINED` when defined by libutils, a warning when already defined with another value)
- The xstyle pre-commit hook skips the external sources of `sos` and `c2dmp-hsm`
- The legacy constructor `SharedMemory(std::uint16_t ownership)` is now a migration (`_migration(6, 0, 0)`, removed around v6.0.0: use the `pid_t` one)
- `copy` / `copy_r` of the C API moved from `utils::exception::c_api` to `utils::smanip::c_api` (`utils/manip/smanip/CApi.hpp`)
- The Windows versions of the POSIX defines, structures & types of `utils::platform` (`Dl_info`, `epoll_event`, `termios`, `socklen_t`, `nfds_t`, `RTLD_*`, `EPOLL*`, ...) moved to the C & C++ compatible `utils/platform/Types.h`
- The handles of the C API of the cli & smanip derive from `utils_handle`
- The documentation (`docs/`) is a searchable bilingual (EN / FR) site built from `docs/site/`: user guide (install, link, exception codes, warnings, C API, Windows, development), concepts (architecture, errors, C API design, communication, platforms), one reference page per section with its C++ API and its C API read from the headers, changelog, CI / CD, licenses, FAQ and glossary; it replaces the single page `docs/index.html` (same address), the project graph `docs/graph.html` is regenerated
- The README documents the C API and the documentation site

### Fixed
- `_noinline` was `[[noinline]]` in C++20 (not a standard attribute, ignored): now `[[gnu::noinline]]`
- `_assume` was `[[assume]]` in C++20 (C++23 only): `__builtin_assume` with clang, `__attribute__((assume))` with gcc >= 13
- `_read_only` / `_write_only` warned with clang (`access` attribute unknown): empty with clang
- C++11 used the empty fallback: it now has its own version (`c++11.hpp`)
- `HybridMemory<bool>::fill` on the gpu didn't compile (the chunk was a `std::vector<bool>`)

### Added
- First C API for the exceptions (`utils/exception/CApi.h` / `CApi.hpp`): a C++ guard around the calls of the C API catches the exceptions, and the thread local `utils_exception` (`utils_exception_status_t`, read in C like `errno`) gives the last exception caught: type, code (`C_API_NO_EXCEPTION`, `C_API_OTHER_EXCEPTION_CODE` for a non-libutils exception), what, info and its location
- C entry points: `include/utils.h` (redirection) and `utils/utils.h` (sections of the C API, same `_Utils` / `_Handling` / `_Attribute` / `_Exception`... defines as `utils.hpp`, `_Warning` / `_NoWarning` for the deprecation warnings), with checks of `__has_include` and of the installed headers
- `utils/version.h` generated by cmake (`__LIBUTILS_VERSION__`, `utils_version`), the C version of `version.hpp`
- Attributes for C (`c99.h`, `c11.h`, `c23.h`): same macros as the C++ ones
- `_restrict` (C and C++): a pointer without alias
- C API of the cli (`utils/cli/CApi.h` / `CApi.hpp`, `_Cli` in `utils/utils.h`): every call of `utils::cli::Cli` through the opaque handle `utils_cli_t` (`utils_cli_create` / `utils_cli_destroy`), the thread of `THREAD` kept in the handle (`utils_cli_join`), parsed / raw commands, prompt / parser / getc hooks and the default ones, every middleware, flags and presets (enums `utils_cli_flag_t` / `utils_cli_flags_t`: `C_API_CLI_FLAG_*`, `C_API_CLI_FLAGS_*`), history and `strcode` (thread local buffer or `_r` with the buffer of the user), `utils_cli_parsed_t` to read / build a `ParsedData`; the functions return `UTILS_OK` / `UTILS_KO` (details in `utils_exception`), the callbacks `UTILS_OK`, `UTILS_KO` (info with `utils_fail`) or `C_API_CLI_EXIT`
- Status of the C API: `exception` (failure of the last call, the only field changed on success) and `origin` (`C_API_EXCEPTION_ORIGIN_*`: internal / external libutils code, `std::exception`, unknown, C side), `C_API_EXCEPTION_TYPE_SYSTEM` for the non-libutils exceptions
- C functions of the status: `utils_exception_clear`, `utils_exception_set` / `utils_fail(code, info)` (filled from C with the emplacement of the call, return `UTILS_KO`), `utils_exception_format` / `utils_exception_format_r` (same output as `formated()`, the status is kept)
- Tools shared by every C API (`utils/exception/CApi.hpp`): `guard` (returns `UTILS_OK` / `UTILS_KO`), `guard_fallback`, `not_null` / `not_null_ref` (emplacement of the caller), `reset_status`, `check_callback` / `throw_callback_error` (error of a C callback as a c++ exception with its info), `handle_base` (a base of any handle: `Freezable`, `Worker`...); every function of the C API goes through the guard (`NULL` handle reported in `utils_exception`)
- `utils_handle`: common base of every handle of the C API (first base, magic of a live handle, RTTI to reach the bases of the object)
- Fixed types of the C API (`utils/type/CApiTypes.h` / `CApiTypes.hpp`): X-macros `C_API_INT_TYPES` (`i8` ... `u64`, `size`), `C_API_FLOAT_TYPES` (`f32`, `f64`, `f128`: `long double`), `C_API_NUMERIC_TYPES`, `C_API_VALUE_TYPES` (+ `bool`, `char`), `C_API_TYPES` (+ `str`: `const char*` copied in a `std::string`), unrolled by each C API for its templates (with a generic version in bytes: data + size)
- C API of the verbose (`utils/verbose/CApi.h`, `_Verbose`): level, printf style logs on stdout or a `FILE*` (locked like the c++ macros), callbacks run with the output locked
- C API of the platform (`utils/platform/CApi.h`, `_Platform`): every POSIX call of `utils::platform` (`utils_platform_*`, same contract: -1 & errno), `utils_platform_dl_info_t` (without `_GNU_SOURCE`)
- C API of the iomanip (`utils/manip/iomanip/CApi.h`, `_IOManip`): every ANSI sequence as a string (static, or thread local with its `_r`), the enums of the colors / styles / chars, the reports of the terminal (cursor, mouse)
- C API of the smanip (`utils/manip/smanip/CApi.h`, `_SManip`): byte strings `utils_string_t`, `format`, codecs (Base64 or of the C side), EETP contents & parser
- C API of the math (`utils/math/CApi.h`, `_Geometry` / `_Trigo`): the math types as C structures, `deg_to_rad` / `rad_to_deg`, `to_look`, `rotate_point_2d` / `rotate_point_3d`
- C API of the custom types (`utils/type/CApi.h`, `_Vector` / `_Matrix` / `_BLT`): vectors 2D / 3D by value (`OVector2` / `OVector3`), matrices (`OMatrix`, each operation as a new handle, `_r` in a given handle or `_assign` in place), bidirectional lookup tables (string <-> string / integers, same type, bytes), `Freezable` / `Worker` of any handle (`utils_freezable_*`, `utils_worker_*`)
- C API of the encapsulation (`utils/encapsulation/CApi.h`, `_Encapsulation`): `Dup`, `Pipe`, `Poll`, `Process` (status, pipes / dups), `SharedObject`, `SharedMemory` (layout / group size / create / forced chosen at runtime, messages read)
- C API of the arguments (`utils/arguments/CApi.h`, `_Arguments`): `ArgParser` (usages, options, flags, checks of the C side & the default ones, help hook, parsed result, introspection) and `Settings` (fixed types, every type of the casts, bytes, auto / runtime cast)
- C API of the network (`utils/network/CApi.h`, `_Network`): TCP sockets & sockets of the C side, `Client`, `Server`, payloads & messages, `is_ip` / `resolve_hostname`
- C API of the security (`utils/security/CApi.h`, `_Encryption` / `_Observer`): AES keys & data, RSA keys (common key), observers of the C side (memory leak report)
- C API of the system (`utils/system/CApi.h`, `_System`): gpu handlers (backends or of the C side), hybrid memories (fixed types & bytes), id handlers (integers), load balancer of `utils_worker_t`, scheduler
- C API of the pool (`utils/pool/CApi.h`, `_Pool`): clusters (fixed types & bytes) & middlewares (`void`, fixed types, bytes)
- C API of the algorithms (`utils/algorithms/CApi.h`, `_C2DMP` / `_SOS`): `utils_c2dmp` (prefix depth, counter & full chosen at runtime) and `utils_sos_embed_*` / `utils_sos_extract_*` (unsigned integers, options at runtime), outside the synced sources
- `utils::exception::format`: the output of `formated()` from its fields (used by `formated()` and the C API)
- Unit tests of the C API (every domain) and a pure C test built in C11 and C23
- New attributes: `_export` / `_import` (symbols of the shared library, `dllexport` / `dllimport` on Windows), `_cleanup`, `_always_inline`, `_flatten`, `_const`, `_pure`, `_unreachable`, `_format`, `_sentinel`, `_malloc`, `_returns_nonnull`
- `docs/site/build.sh`: build of the documentation site (`--check`: links, accessibility, style and search checks)

## [v4.3.1-pre] - 2026-10-19
### Fixed
- `make_shared_gpu` / `make_unique_gpu` didn't build with clang (explicit constructor of the smart pointers in a copy-initialization)

### Added
- Unit tests of the `HybridMemory`: RAM, a custom `IGpu` handler (fake backed by the host) and the real backends (`Cuda`, `OpenCL`, `Vulkan`, skipped when not available)

## [v4.3.0-pre] - 2026-10-19
### Added
- `HybridMemory<T>` (section `_System`): typed memory kept in the GPU memory when available, else in the RAM, with the mode chosen at the construction (`MemoryMode`: `Auto`, `Gpu`, `Ram`, `Cuda`, `OpenCL`, `Vulkan`, `Custom`) and the methods `allocate`, `resize`, `free`, `clear`, `store`, `fetch`, `get`, `set`, `fill`, `toVector`, `join`
- GPU handlers behind the `IGpu` interface (`AGpu` base): `CudaGpu`, `OpenCLGpu` and `VulkanGpu`, loaded at runtime (no build dependency, `Auto` tries CUDA, OpenCL, Vulkan, then the RAM), a custom `IGpu` can be given to `HybridMemory`
- Exceptions `GpuUnavailable`, `GpuAllocation` and `GpuTransfer` in the section `_System`

## v4.2.0 - 2026-10-17
### Changed
- `setup.sh` also handles the Arch based distributions: the signing key is added to the pacman keyring and the `[libutils]` repository to `/etc/pacman.conf` (`SigLevel = Required`)
- The tests use the GoogleTest built for the target in the sysroot when cross compiling (ex: MinGW), else download it

### Fixed
- The licenses were installed in `/usr/share/licenses/` instead of `/usr/share/licenses/libutils/` (`CPACK_PACKAGE_NAME` not set yet at the `install()`)

### Added
- Arch Linux packages (`.pkg.tar.zst`, pacman) built by the `package` / `package_release` targets with the RPM/DEB (CPack External generator, `cmake/package/CPackArch.cmake`, needs `bsdtar`): same names, components, channels (`-pre`) and dependencies, the libraries in `/usr/lib`
- Signed pacman repository `arch/x86_64` on gh-pages (packages and database signed, the 5 last versions of each `-pre` package kept)
- Windows unit tests in the CI: job `build-unit-tests-windows` (`ghcr.io/tsukini22/mingw64-unit-tests`, run with `wine`)

## v4.1.0 - 2026-10-15
### Changed
- The Windows package is no longer a `ZIP` archive: `package` builds RPM/DEB packages installed in the MinGW sysroot (`/usr/x86_64-w64-mingw32/sys-root/mingw` on Fedora, `/usr/x86_64-w64-mingw32` on Debian), found by `find_package(utils)` with the MinGW toolchain
- `package_release` skips the Asan packages when built with the MinGW toolchain
- The installed CMake configuration names the package to install for the build type (`mingw64-libutils-*` with MinGW) and stops with an explicit message for `Asan` with MinGW

### Added
- Windows packages `mingw64-libutils`, `mingw64-libutils-dev` (`-dev-op`, `-dev-db`), `mingw64-libutils-op` and `mingw64-libutils-db` (and their `-pre` versions), built by the `build-packages-windows` job (`ghcr.io/tsukini22/mingw64-ci`) and published in the same repositories as the Linux ones

## v4.0.0 - 2026-10-15
### Added
- **[MAJOR]** Windows support, cross compiled from Linux with MinGW-w64 (`cmake/toolchain/mingw-w64.cmake`, `-DCMAKE_TOOLCHAIN_FILE=...`): every portable section builds for Windows, `ws2_32` is linked by `utils::utils`, the package is a `ZIP` archive
- `utils/platform/Platform.hpp` (included by `utils.hpp`): `UTILS_UNIX` / `UTILS_WINDOWS` / `UTILS_PLATFORM`
- Section `_Platform` (in `_Tools`): the POSIX calls for Unix & Windows in `utils::platform::`, with the **same names and contract** as the system calls (-1 & `errno`, the Winsock errors are translated in `errno`):
  - `utils/platform/Unistd.hpp`: `close` (any fd: CRT, socket, epoll), `read`, `write`, `pipe`, `dup`, `dup2`, `isatty`, `poll` (sockets, console, pipes, files), `getpid`, `readlink` (`/proc/self/exe` on Windows), `strerror` (also the socket errors)
  - `utils/platform/Socket.hpp`: `socket`, `connect`, `bind`, `listen`, `accept`, `recv`, `send`, `setsockopt` (`timeval` timeouts), `getsockname`, `getpeername`, `getaddrinfo`, `freeaddrinfo`, `gai_strerror`, `MSG_NOSIGNAL` (`0` on Windows)
  - `utils/platform/Epoll.hpp`: `epoll_create1`, `epoll_ctl`, `epoll_wait` (emulation over `WSAPoll` on Windows: sockets only, `EPOLLONESHOT` emulated, `EPOLLET` refused), `struct epoll_event` & `EPOLL*` defined on Windows
  - `utils/platform/Dlfcn.hpp`: `dlopen`, `dlsym`, `dlclose`, `dlerror`, `dladdr`, `Dl_info` & `RTLD_*` defined on Windows
  - `utils/platform/Termios.hpp`: `tcgetattr`, `tcsetattr` (console mode on Windows), `struct termios`, `ICANON`, `ECHO`, `ISIG`, `TCSA*` defined on Windows
- `utils::iomanip::enable_ansi()`: enables the virtual terminal mode of the Windows console (nothing to do on Unix)
- Windows implementations, same API as on Unix: `TCPSocket` / `ASocket` & `is_ip` / `resolve_*` (Winsock 2, started on the first use), `Client` / `Server` & `Poll` (epoll emulated over `WSAPoll`), `Process` (`CreateProcess`, `WaitForSingleObject`, `TerminateProcess`, `_execvp`), `SharedMemory` (`CreateFileMapping`, `MapViewOfFile`, named event instead of the futex), `Cli` (console API), `SharedObject` (`LoadLibrary`, `GetProcAddress`, `FreeLibrary`), `Pipe` / `Dup` (CRT `_pipe`, `_dup`, `_dup2`), the `iomanip` reports (CRT `_read`)
- Unit tests of the `utils::platform` calls (`tests/platform/Platform.cpp`, both platforms) and of the Windows ports (`tests/platform/Windows.cpp`, `tests/tools/RawSocket.hpp`), the `Cli`, `SharedMemory` and `Client` / `Server` tests run on both platforms, GoogleTest built from the sources when cross compiling and the tests run with `wine` (`CMAKE_CROSSCOMPILING_EMULATOR`)

### Changed
- **[MAJOR]** Without equivalent on Windows, `FatalException` (`UndefinedCall`): `Process::spawn(void)` (fork) and a `Process::dup` on a fd other than `0`, `1`, `2`
- `SharedMemory::init` opens / maps the memory in the library (`map_` / `unmap_`), the public header doesn't include `<sys/mman.h>` / `<unistd.h>` / `<fcntl.h>` anymore, the default ownership is `utils::platform::getpid()`
- `Process` keeps the `HANDLE` of the child on Windows (`_handle`), `Status::sig` is always `0` on Windows
- `Cli` (Windows): `utils::platform::tcgetattr` / `tcsetattr` on the console, no `SIGTSTP` (ctrl+z is a char), history in `%USERPROFILE%` when `HOME` is not set
- Every system call of the library goes through `utils::platform::` (same code on both platforms): the public headers include `utils/platform/*.hpp` instead of `<unistd.h>`, `<sys/socket.h>`, `<sys/epoll.h>`, `<dlfcn.h>`, `<termios.h>` (no `windows.h` in the public headers on Windows)
- `utils::math::trigo` uses `std::numbers::pi` (`M_PI` is not standard)
- `_hidden` is empty on Windows (no ELF visibility)
- The `clang++` compiler is now really used: `CMAKE_CXX_COMPILER` was set after `project()` (ignored, the default `c++` was used), it's set before unless a toolchain file is given
- `Asan` with MinGW is built like `Debug` (no AddressSanitizer), no `-fno-plt` on Windows
- `CommonRSAKey`: `~` uses `%USERPROFILE%` on Windows when `HOME` is not set (`~\...` accepted)

### Fixed
- The high level `accept()` / `recv()` / `send()` of `ASocket` were hidden by the raw overloads of `TCPSocket` (only usable through an `ISocket&`)
- The unit tests couldn't be linked in `Asan` mode (`unit_tests` wasn't linked with `-fsanitize=address`)

### Removed
- **[MAJOR]** Every migration kept until v4.0.0:
  - `Settings::auto_cast` (-> `autoCast`)
  - `utils::cli::Flags` (-> `utils::cli::flags`)
  - `SharedObject::isloaded` (-> `isLoaded`)
  - `utils::iomanip::setStyle` / `resetStyle` / `readCursorPosition` / `readMouseEvent` / `readAdvancedMouseEvent` (-> `set_style` / `reset_style` / `read_cursor_position` / `read_mouse_event` / `read_advanced_mouse_event`)
  - `utils::security::encryption::keyToString` / `stringToKey` (-> `key_to_string` / `string_to_key`)
  - `utils::smanip::fixed_string` and `utils/manip/smanip/fixed_string.hpp` (-> `utils::smanip::FixedString`, `FixedString.hpp`)
  - `utils::network::socket` (`ISocket`, `ASocket`, `TCPSocket`, `is_ip`, `resolve_hostname`, `resolve_address`) (-> `utils::network`)
  - `utils::concepts::convertible_to` (-> `utils::concepts::ConvertibleTo`)

## v3.0.0 - 2026-10-05
### Changed
- `utils::verbose::verbose` is a `std::atomic<utils::verbose::Verbose>` (was `volatile`): the level can be changed while other threads log
- `iomanip`: `flashing_slow` / `Style::FlashingSlow` is `5` and `flashing_fast` / `Style::FlashingFast` is `6` (were swapped), `strong_reset` / `ResetStyle::Strong` is `22` (`21` is a double underline on most terminals), `flashing_slow_reset` / `ResetStyle::FlashingSlow` is `25` (`26` is not a blink reset)
- `Process::spawn(path, args)` checks the `Dup` before the fork (throws `Dup` in the caller) and builds the arguments before the fork
- `AESKey::encrypt` / `decrypt` and `Base64Codec` throw `OutOfBounds` for data larger than `INT_MAX` bytes (OpenSSL limit)
- The packages: `libutils-dev` requires `openssl-devel` / `libssl-dev` (public headers include OpenSSL), the RPM license is `MIT AND CC-BY-NC-SA-4.0`, `THIRD_PARTY_NOTICES.md` and the algorithms license are installed with the `LICENSE`
- **[MAJOR]** The `EETPParser` framing of the special payloads changed: the `<type>` of `SYN`/`SO` is now in clear before the RSA encrypted data and every `<data>` is encoded with the codec (not compatible with the previous versions)
- **[MAJOR]** The sockets moved from `utils::network::socket` to `utils::network` (`utils::network::socket` is kept with a migration warning until ~v4.0.0)
- `LoadBalancer::kill(n)` doesn't have a default value anymore (ambiguous with `kill()`), new method `size`
- **[MAJOR]** The `EETPParser` AES payloads use a new random iv for each payload, sent with the tag (`<iv><tag>`), the `SO` payload only send the AES key and each `<data>` is preceded by `ETB` (not compatible with the previous versions)
- The observer instances are accessed by `instances::id_handler()` / `instances::notifiers()` (were the global variables `instances::IdHandler` / `instances::Notifiers`)
- `IdHandler::free(bool)` (free all) became `IdHandler::clear(bool)` (`free()` without argument is kept)
- New pure virtual methods `receive` (read once, never wait a full payload) & `discard` (forget the buffers of a fd, `-1` = every fd) in `ISocket`
- `SharedMemory::send(bytes, id, target, ...)` wrapper for an own id now take the target (the old one was unusable)
- `SharedMemory` `Target` with a limit of `0` = every connected reader for a global request
- `read_mouse_event` read the real classic mouse report (`ESC[M` + 3 raw bytes)
- The verbose output lock is a `std::recursive_mutex` and the verbose macros don't declare a named lock anymore
- `rotate_point_3D` use the same convention as `to_look` (y up, forward +z): rotating the forward vector give the look vector
- The `Cli` logic operators `&&` / `||` follow the bash semantics (only the next command is skipped)
- `LoadBalancer::kill` / `kill(n)` only kill the workers not working, `kill<true>` / `kill<true>(n)` also kill the working ones
- `Server` throws `UnknownFd` (was `UnknownId`) for an unknown client fd
- `Settings::cast_float16` out of range throws `OutOfBounds`, `Settings::cast_char16` / `cast_char32` with neither a code point nor a single character throws `InvalidArgument`
- `Cluster::spawn(args...)` (spawn one) requires `T` to be constructible from the arguments
- `Middlewares::addBefore` / `addAfter` take a `const` reference (temporaries allowed)
- `CustomException(type, info)` require the info (ambiguous with the other constructor)
- Public names aligned on the naming convention, the old names are kept with a migration warning until ~v4.0.0: `Settings::auto_cast` -> `autoCast`, `utils::cli::Flags` -> `utils::cli::flags`, `SharedObject::isloaded` -> `isLoaded`, `iomanip::setStyle` / `resetStyle` / `readCursorPosition` / `readMouseEvent` / `readAdvancedMouseEvent` -> `set_style` / `reset_style` / `read_cursor_position` / `read_mouse_event` / `read_advanced_mouse_event`, `encryption::keyToString` / `stringToKey` -> `key_to_string` / `string_to_key`, `smanip::fixed_string` -> `FixedString` (`FixedString.hpp`, `fixed_string.hpp` kept)
- `concepts::convertible_to` renamed `ConvertibleTo` (the old concept is kept until ~v4.0.0 without warning: a concept can't be deprecated)
- `Process::replace` and `FatalException::display` are marked `_noreturn`

### Fixed
- **[MAJOR]** `Process::spawn(path, args)`: an exception thrown in the child before `execvp` (failed `Dup`) went back to the caller's code, the child kept running a copy of the program
- `Server::join` / `Client::join`: `stop` / `kill` from another thread closed the epoll fd while it was waited on (the fd number could be reused under the wait), it's now closed by the last `join` leaving
- `SharedMemory`: the release of a slot had no release ordering (data race on the slot metadata between a reader and the next writer, visible on weak memory models)
- `SharedMemory::close` never woke up the `join` calls (blocked forever) and reset the state without the lock
- `<cctype>` functions called with a negative `char` (UB) in `Cli` (input), `Settings` and the `ArgParser` hooks (non-ASCII input)
- `AESKey` / `Base64Codec` silently truncated the size of data larger than `INT_MAX` bytes
- The exception header generator wrote tabs in the restriction comments
- Conversion warnings (`-Wsign-conversion`, `-Wshorten-64-to-32`) in `src/`
- **[MAJOR]** The `EETPParser` handshake was always failing: the `<type>` of `SYN`/`SO` was encrypted with the data while `parse` read it before decrypting
- The last `<data>` of a payload wasn't decoded by `EETPParser::parse`
- The raw AES key/iv sent by `EETPParser` (`SO`) could contain the `ETB` separator and break the splitting
- `EETPParser` accepted unencrypted default payloads and tried to encrypt without AES key (key exchange not done)
- `RSAKey` can now encrypt data of any size (encrypted block by block), the OAEP padding limited the data to ~214 bytes (`Data too big to be encrypted`)
- **[MAJOR]** The reader thread of `SharedMemory` was often never awaken: `futex_wake` was waking only one waiter (`UINT32_MAX` given as an `int` = -1), the `close` could also hang forever on the join
- The reader thread of `SharedMemory` missed the requests sent while it was starting
- `SharedMemory::send` without `failsafe` never searched an empty slot (always `OutOfMemory`)
- A global request of `SharedMemory` could be read twice by the same reader and kept it counted as a reader (hang of the slot reset)
- `SharedMemory::close` unmapped only the size of a slot instead of the whole mapping
- `Process::is` on a process already waited/killed was calling `kill(-1, 0)` (always true)
- `Process::spawn` reported a failed `fork` with the `Kill` code instead of `Fork`
- `ASocket::setPayloadSeparator(char)` stored `std::to_string(c)` (`'\n'` -> `"10"`)
- `ASocket::recvAll(fd)` checked the buffer of the socket own fd, on the server side only the first payload of each reception was returned
- The unsigned casts of `Settings` refused the `+` sign accepted by `auto_cast` (`"+42"`)
- The `Char16`/`Char32` casts of `Settings` only accepted a code point number, not the single character detected by `auto_cast` (`"é"`)
- A flag refused by one usage of the `ArgParser` threw an error even if another usage accepted it
- The `default` usage of the `ArgParser` didn't allow any flag (documented as allowing all the flags & options)
- `ArgParser::setFlag` only checked the `unlimited` flag without option when forced
- Out of bounds read on an ordered usage of the `ArgParser`
- The default `Int32` parsing hook refused the negative numbers
- **[MAJOR]** Every `Cli` parsed command with a limited arguments number was failing (`Not enough arguments`), built-in commands included
- A callback exception caught by the `Cli` (`CATCH`) gave the code `255` instead of `130`
- **[MAJOR]** `LoadBalancer` couldn't be instantiated (`std::optional<T&>`, unknown `setStatus`, ambiguous constructors), the class was reworked
- A lifespan of `0` (infinite) killed the unused workers instantly and a limit of `0` (infinite) refused every spawn
- The internal threads of `LoadBalancer` were using members after their destruction
- `Scheduler::cancel(id)` was canceling every task and then always throwing `UnknownId`
- The id of a canceled task could be freed twice by the `Scheduler`
- The tasks of the `Scheduler` were joined after the destruction of the members they use
- `IdHandler::use` refused every id not distributed yet (inverted check)
- `IdHandler` never removed a forced id from the used ones when freed (also on free all)
- **[MAJOR]** `BidirectionalLookupTable` couldn't be constructed (`Freezable` had no default constructor)
- `BidirectionalLookupTable` could only be edited once frozen (inverted check)
- A forced override or a removal of `BidirectionalLookupTable` kept a dangling reverse link
- `BidirectionalLookupTable::removeElement` was `noexcept` while it can throw
- `operator!=` of `Vector3` & `OVector3` compared `z` with `==` instead of `!=`
- The `reset` keyword documented for `smanip::format` was missing
- The `verbose` unit tests were depending on the verbose mode left by the previous tests
- **[MAJOR]** `AESKey` read out of the buffers with a key/iv/tag of a wrong size (a received tag shorter than 16 bytes), the sizes are now checked and the iv length is given to GCM
- **[MAJOR]** `EETPParser` reused the same AES key & iv for every payload in both directions (GCM nonce reuse), the constructor accepted a null codec / a type size of 0, an empty `<data>` was lost
- **[MAJOR]** An object deriving from an observer (`Base64Codec`, `RSAKey`, ...) with a static storage could be built before the observer instances (crash before `main`)
- **[MAJOR]** Sending to a closed peer raised `SIGPIPE` and killed the process (`TCPSocket`)
- **[MAJOR]** `Server::listen` / `Client::listen` blocked on a partial payload, `listen(fd)` spun forever while another client had unread data, `Server::flush()` used a removed client (use after free), `listen(fd)` re-created a removed client
- **[MAJOR]** The buffers of a closed connection were given to the next connection using the same fd number
- **[MAJOR]** The `Process` destructor threw in the child (`std::terminate`), the moved-from `Process` killed the moved child
- **[MAJOR]** `SharedMemory::send(id, ...)` kept its lock while waiting a free slot (deadlock with the reader thread), the interleaved layout misaligned the metadata (atomics), the reader thread could lose a wakeup
- **[MAJOR]** `ArgParser` read out of bounds/invalid iterators: option before a flag in an unordered or 'default' usage, ordered usage with reversed flags, empty argument after an unlimited flag
- **[MAJOR]** `Cli` deadlocks: a command editing the commands, a hook using the cli (hooks called with the lock), a middleware editing its middlewares; an exception escaping the `THREAD` mode (`std::terminate`), a failing prompt looping forever
- `CustomException()` / `CustomException(type)` didn't compile (ambiguous constructors)
- `WarningException` with an external code & an info was created as a `None` exception
- `_NoWarning` (utils.hpp) defined `BACKWARD_COMPATIBILITY_WARNING` instead of `NO_BACKWARD_COMPATIBILITY_WARNING`
- A verbose call inside a verbose `*Fn` macro deadlocked
- `readMouseEvent` blocked (waited a newline never sent by the terminal) and couldn't parse the real classic report
- `Base64Codec::decode` didn't remove the padding with trailing whitespace (`"QQ==\n"` -> `"A\0"`)
- `ASocket`: overflow `0` (documented unlimited) refused every payload, the raw mode (empty separator) returned `""` without reading then looped forever in `recvAll`, `getaddrinfo` result leaked on error
- `TCPSocket::connect` / `listen` left the socket open on error (the next start was `Up` on a not connected socket)
- `Client` / `Server`: `stop` / `kill` from another thread closed the fds under a `listen` / `join` (double close), `epfd` leaked on a failed start, an error on the server socket threw `UnknownId` instead of crashing the server
- `Pipe` / `SharedObject` move assignment leaked the previous fds / library, `Poll::close` kept the registered fds
- `SharedMemory`: `readable(LastOnly)` was handled like `NonZeroOnly`, `read` checked the data before taking the lock (race) and `read(id)` could dereference `end()`, an id was leaked when the send failed, `close` kept the 'last' state
- `ArgParser`: an out of order flag in an ordered usage was silently dropped, the 'mandatory before' rule was applied to unordered usages, a duplicated flag didn't consume its option(s), a flag without short name matched every short argument, the environment variables search stopped at the first missing one and a throwing hook terminated the program
- `ArgParser` hooks: `defaultFileParsingHook` / `defaultDirectoryParsingHook` threw a `filesystem_error` (name too long, ...), `defaultWritableParsingHook` crashed on an empty path and opened then removed a fifo / followed a dangling symlink
- `Settings::auto_cast` threw on float64 out of range values (`1e-400`, denormals, `1e99999`) and never ended on a long string (path regex backtracking), `cast_float16` had no range check
- `Cli`: `getHistory` used the wrong lock and the history was written without lock, `start` pushed the inputs before the running check (race, inputs kept on failure), the destructor didn't stop a running thread and restored the default signal handlers instead of the previous ones, the default getc hook replayed the last char forever on EOF, auto completion without command replaced the input by `[None]`, a middleware failure gave the code 255/130 instead of 3
- `Middlewares` called the middlewares with the lock (deadlock when a middleware edit the middlewares), `clear` without lock, the assignments could deadlock (lock order)
- `Cluster::spawn(n, args...)` built the elements after the first from moved-from arguments, `spawn(n)` of a type not constructible from an integer didn't compile
- `IdHandler`: a freed forced id above the counter was given twice, the overflow wasn't checked while skipping the forced ids (0 & duplicates given), `free(id)` was ambiguous for an integer literal, `preview` ignored the forced ids and aborted on overflow (`IdOverflow` is now an error, only `allocate` is fatal)
- `Scheduler::clear` read the finished tasks without the lock, a task canceling itself joined its own thread (`std::terminate`)
- `LoadBalancer::kill` destroyed the working workers (dangling reference given by `getWorker`)
- `Vector2` / `Vector3` `dot` & `cross` truncated to the vector type (common type now), `normalize` of a zero vector divided by zero (SIGFPE for integers), the reverse operators of `OVector2` / `OVector3` returned a vector of the scalar type, `Vector3` / `OVector3` bitwise operators between vectors didn't compile
- `rotate_point_3D` and `to_look` used different axis conventions for the same orientation
- Unit tests: classes with the same name & different definitions in 3 test files (ODR), misaligned reference on a packed `epoll_event`

### Added
- `include/utils/algorithms/LICENSE.md` (CC BY-NC-SA 4.0 of `c2dmp-hsm` & `s.o.s`) and `THIRD_PARTY_NOTICES.md`: the MIT license of libutils doesn't apply to the dependencies
- Unit tests: `Process` (dup errors, `replace`), `SharedMemory` (close/join, layout helpers), `Client` / `Server` (stop/kill during `join`, no fd leak), key tools / `AKey` / `IKey`, `ANotifier`, `Cli` hooks (on a pseudo-terminal), `ArgParser` help/remove, `Settings` forced casts & non-ASCII input, every `iomanip` sequence, `Middlewares<void, void>`, `BidirectionalLookupTable::removeElements`, `CFrame`, `verbose::locked`
- Attribute macro `_noreturn` (`[[noreturn]]`)
- Unit tests for all the sections (`exception`, `concepts`, `manip`, `math`, `arguments`, `cli`, `network`, `encapsulation`, `system`, `pool`, `type`, `security`, `algorithms`)
- Regression unit tests for every bug fixed by the audit
- New exception code `UnknownFd` (`network`)

### Removed
- `utils::iomanip::format` (migration of `utils::smanip::format` until v3.0.0)

## v2.14.0 - 2026-09-27
### Added
- Add a new custom type `Matrix` and it's light version `OMatrix` in the `type` section

## v2.13.22 - 2026-09-24 (unofficial)
### Fixed
- **[MAJOR]** Missing exception constructor for `ExternalCode`
- Multiple many fix on `ArgParser` handling/check that where invalid or craching
- Error during cleaning of metadata on `SharedMemory` slot, added a status for reset process
- Missing constructor/operator on `SharedObject` to allow std::move
- Invalid awake for last enable during join of `SharedMemory` and invalid ptr initialized during `init` call
- The internal thread of `SharedMemory` was trying to read uninitialized data
- In `SharedMemory`, fix the permission of the memory opened has a 'client' and add the closing missing check
- `SharedMemory` size init check (was always failling in normal mode) and forgot to reset counter on slot metadata after reading

### Added
- Add missing option to select a target to send on `SharedMemory`
- Add missing default hook to check directory for `ArgParser`
- Add auto ownership generation and join implementation (forgot) for `SharedMemory` and last filter mode for read
- Warning for `_legacy` or `_migration(major, minor, fix)` on attribute
- Warning/Macro for depreacated/soon removed support
- Method to replace the actual process using `Process` (other `exec*` except for `execvp` are not supported for now)

## [v2.13.6-pre] - 2026-09-14
### Changed
- Change the size setup for `SharedMemory` on 'client' side, it's auto now

### Added
- Cmake support of versionning requirement using `find_package`
- Methods `contains` for the `Settings` handler
- Features for the `ArgParser` to handle raw text options

## [v2.13.2] - 2026-09-06
### Changed
- Change the ways the usages match are returned (sorted from more match to least) in the `ArgParser`

## [v2.13.1-pre] - 2026-09-06
### Added 
- Features for the `ArgParser` to handle environement variables
- Add of encapsulation for `Poll` (epoll is used internaly)

## [v2.12.2-pre] - 2026-09-05
### Changed
- Change naming policy for normal function/tools without class <name>(<Name>)* -> <name>(_<name>)*
- Switch `vector` sub-section to `type` section

### Added
- Add the encapsulation class for `SharedMemory` (handle multiple writer & reader with multiple mode for layout optimisation)

## [v2.11.0-pre] - 2026-08-20
### Changed
- Remove some sub-section part like the sub-section `middleware`
- Add new method to the `IdHandler` to preview ids and allow other actions (free all, const arg, ...)
- Single type for legacy of class moved to the `type` section like the `Worker` or other class like `BidirectionalLookupTable`

### Added
- Class legacy for freeze handling `Freezable`

## [v2.10.1-pre] - 2026-08-20
### Changed
- Artifact retention period changed to 1 day
- `IdHandler` switched section from `security` to `system` and new method added to preview ids and allow other actions (free all, const arg, ...)

### Added
- A `Scheduler` for task, cancel/schedule/overview
- A class to handle load balancing for worker `LoadBalancer`
- `Process` encapsulation method to check if it's running
- Unsigned math type: U<type>

### Fixed
- Change the `EETPParser` encoding of base64, it's was missing for the internal data sended

## [v2.9.2] - 2026-08-20
### Fixed
- **[MAJOR]** invalid namespace `utils::exceptionutils::exception` -> `utils::exception`

## [v2.9.0-pre] - 2026-08-20
### Added
- Unit tests for multiple sections (not all sections are covered, only: `security`, `verbose`)
- Documentation using github wiki (some sections might be missing or not finished)
- Add of a cluster class to handle groups of entity (new section `pool`)
- New class to encapsulation the shared object usage (new section `encapsulation`)
- Process encapsulation (Pipe **OK**, Dup **OK**, Process **OK**)

### Changed
- Rework the warning, now all are desactivated and can be activated/desactivated such has global/group/solo
- `vector` section moved to `math/vector`
- `middleware` section moved to `pool/middleware`

### Fixed
- The `math` section is now avaible on the `utils.hpp` include

## [v2.3.3] - 2026-08-16
### Added
- A parser class to handle formating and parsing of the network communication
- Network/Manip (Codec **OK**, Key **OK**, Parser **OK**, Socket **OK**, Client **OK**, Server **OK**, Testing **OK**)

### Fixed
- Fix 2etp parser with wrong framing
- Remove 

## v2.3.2 - 2026-08-16 (unofficial)
### Added
- Add custom output for verbose macro (mutex lock standart output -> global ouput)

### Fixed
- Multiple fix/testing for the network handling that will be on the official release for `v2.3.x`

## [v2.2.0] - 2026-08-01
### Changed
- **[MAJOR]** Rework the whole `observer` system
- The section `warning` became `security`

## [v2.1.0] - 2026-07-29
### Added
- Support for `.deb` along the existing `.rpm`
- Setup script that support any distro `fedora-like` & `debian-like`
- Rework of the file dispatching between packages (headers, cmake, ...)

## [v2.0.0] - 2026-07-28
### Changed
- **[MAJOR]** Change the way the lib is use, from file copy to `dnf` package handled
- The `write` section became the `manip` section with 2 sub-section `iomanip` & `smanip`
- All attribute where fixed to be used with other include `<name>` -> `_<name>`
- All exception are writted on cerr (was on cout before)

### Added
- `s.o.s` Algorithm
- Add the codec class to handle encoding/decoding of string
- Add of a fatal exception that can't be catch
- Better exception handling (link to the file, module name detection, ...)

### Removed
- Auto sync with cpp_project_template

## [v1.0.0] - 2026-07-17
### Added
- Initial version of the utils library with multiple tools (see [README-1.0.0](https://github.com/TsukiNi22/libutils/blob/v1.0.0/README.md) for more details)

[pre-release]: https://github.com/TsukiNi22/libutils/compare/v5.3.0-pre...HEAD
[v5.3.0-pre]: https://github.com/TsukiNi22/libutils/compare/v5.2.1-pre...v5.3.0-pre
[v5.2.1-pre]: https://github.com/TsukiNi22/libutils/compare/v5.2.0-pre...v5.2.1-pre
[v5.2.0-pre]: https://github.com/TsukiNi22/libutils/compare/v5.1.1-pre...v5.2.0-pre
[v5.1.1-pre]: https://github.com/TsukiNi22/libutils/compare/v5.1.0-pre...v5.1.1-pre
[v5.1.0-pre]: https://github.com/TsukiNi22/libutils/compare/v5.0.0...v5.1.0-pre
[v5.0.0]: https://github.com/TsukiNi22/libutils/compare/v4.3.1-pre...v5.0.0
[v4.3.1-pre]: https://github.com/TsukiNi22/libutils/compare/v4.3.0-pre...v4.3.1-pre
[v4.3.0-pre]: https://github.com/TsukiNi22/libutils/compare/v4.2.0...v4.3.0-pre
[v4.2.0]: https://github.com/TsukiNi22/libutils/compare/v4.1.0...v4.2.0
[v4.1.0]: https://github.com/TsukiNi22/libutils/compare/v4.0.0...v4.1.0
[v4.0.0]: https://github.com/TsukiNi22/libutils/compare/v3.0.0...v4.0.0
[v3.0.0]: https://github.com/TsukiNi22/libutils/compare/v2.13.6-pre...v3.0.0
[v2.13.6-pre]: https://github.com/TsukiNi22/libutils/compare/v2.13.2...v2.13.6-pre
[v2.13.2]: https://github.com/TsukiNi22/libutils/compare/v2.13.1-pre...v2.13.2
[v2.13.1-pre]: https://github.com/TsukiNi22/libutils/compare/v2.12.2-pre...v2.13.1-pre
[v2.12.2-pre]: https://github.com/TsukiNi22/libutils/compare/v2.11.0-pre...v2.12.2-pre
[v2.11.0-pre]: https://github.com/TsukiNi22/libutils/compare/v2.10.1-pre...v2.11.0-pre
[v2.10.1-pre]: https://github.com/TsukiNi22/libutils/compare/v2.9.2...v2.10.1-pre
[v2.9.2]: https://github.com/TsukiNi22/libutils/compare/v2.9.0-pre...v2.9.2
[v2.9.0-pre]: https://github.com/TsukiNi22/libutils/compare/v2.3.3-release...v2.9.0-pre
[v2.3.3]: https://github.com/TsukiNi22/libutils/compare/v2.2.0...v2.3.3-release
[v2.2.0]: https://github.com/TsukiNi22/libutils/compare/v2.1.0...v2.2.0
[v2.1.0]: https://github.com/TsukiNi22/libutils/compare/v2.0.0...v2.1.0
[v2.0.0]: https://github.com/TsukiNi22/libutils/compare/v1.0.0...v2.0.0
[v1.0.0]: https://github.com/TsukiNi22/libutils/releases/tag/v1.0.0

---
