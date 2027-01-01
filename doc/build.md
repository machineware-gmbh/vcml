# Build & Installation
This guide will assist in downloading, building, and installing VCML and its dependencies,
as well as setting up the environment so that other projects can locate and use VCML.

## Outline
- [Environment Preparations](#environment-preparations)
- [Dependencies](#dependencies)
- [Easy Build](#easy-build)
- [Expert Build](#expert-build)
    - [Maintaining Multiple Builds](#maintaining-multiple-builds)
- [Windows Build](#windows-build)

## Environment Preparations
1. Download and install CMake:

    [CMake](https://cmake.org/) is used as the build system for VCML. It can be
    installed from the repository of your distribution or ready-to-use executables
    can be downloaded from the CMake [download page](https://cmake.org/download/).

2. Clone the VCML repository and initialize its submodules:

    ```sh
    git clone https://github.com/machineware-gmbh/vcml.git --recursive
    ```
    or, alternatively
    ```sh
    git clone https://github.com/machineware-gmbh/vcml.git
    git submodule update --init
    ```

## Dependencies
VCML requires a SystemC build. Currently, versions >= 2.3.0 are supported. Besides, 
it also uses [LibMWR](https://github.com/machineware-gmbh/mwr). Depending on how
VCML is built, these dependencies will either be downloaded and built by the build
system automatically, or require manual installation, which will be described in the
associated section.

VCML also offers extra optional features that require the separate installation of
additional libraries:
| Feature/Library        | Description  |
|------------------------|--------------|
| Host SocketCAN support | If the host Linux kernel is built with SocketCAN support, VCML can use SocketCAN devices as a backend for exchanging CAN frames between the host and the virtual environment. SocketCAN devices are **not** supported on Windows! |
| Host TAP support       | If the host Linux kernel is built with TAP support, TAP devices can be used as an Ethernet backend. This is significantly faster than SLiRP, but requires elevated privileges on the host for creating the TAP devices. TAP devices are **not** supported on Windows! |
| libslirp               | SLiRP can be used for forwarding Ethernet frames to/from the virtualized environment without the need for elevated rights on the host. |
| libusb                 | VCML can expose host USB devices to the virtual environment with the help of libusb. |
| Lua                    | VCML-based VPs can be configured using Lua scripts. See [here](properties.md#configuration-via-lua-scripting) under section `Configuration via LUA Scripting` for further information. |
| SDL2                   | With SDL2, VCML can create a window that displays graphical output of a Virtual Platform. |
| zlib                   | With zlib, the VNC server of VCML can compress the graphical output it sends to its clients using the ZRLE and Zlib encodings. |

## Easy Build
VCML provides CMake presets that configure, build and install VCML and its dependencies
using GCC or Clang. Available presets are `gcc-debug`, `gcc-release`, `gcc-asan`, `gcc-tsan`,
`gcc-ubsan`, `clang-debug`, `clang-release` and `clang-tidy` (requires CMake 3.25 or newer and Ninja):
```sh
cd <source-dir>
cmake --workflow --preset gcc-debug  # configure, build and install
ctest --preset gcc-debug             # run unit tests
```
After building, the installed library can be found in `<source-dir>/BUILD/<preset>`, while the
build tree is located in `<source-dir>/BUILD/<preset>/.BUILD`. The `clang-tidy`
preset builds a Clang debug version with `clang-tidy` enabled as code linter.

Other CMake projects that use VCML usually build it from source as part of their own build.
To let them find it, set the environment variable `VCML_HOME` to `<source-dir>` (with
initialized submodules), not to the install path. Alternatively, they can link against the
installation, see [Using an installed VCML](#using-an-installed-vcml).

## Expert Build
If an advanced configuration of VCML is desired, such as modifying the installation path
or disabling certain features, VCML must be built manually using `cmake`. This section will
give guidance on how this can be done.

1. *Optional*: Download and build SystemC:

    *Note:*
    If this step is skipped, VCML will automatically download SystemC from
    [`github.com/machineware-gmbh/systemc`](https://github.com/machineware-gmbh/systemc)
    during configuration and set up the build environment accordingly.

    VCML provides a helper script that downloads and builds SystemC from [Accellera](https://accellera.org/).
    After selecting a build directory and version of SystemC, the following script can be run
    from the root directory of VCML:
    ```sh
    ./utils/setup-systemc --prefix /opt/sysc --version 2.3.3 --optimize
    ```
    Here, the script will build SystemC 2.3.3 and install it into `/opt/sysc`.
    It is also possible to build a debug version of SystemC by appending `--debug` to the command.

    After running the script, the `SYSTEMC_HOME` environment variable must be set, so that
    the build system of VCML can find SystemC. The helper script will print the correct value
    at the end of the execution.
    ```sh
    export SYSTEMC_HOME=<PATH_TO_SYSTEMC> # e.g. /opt/sysc/2.3.3
    ```

    *Note:*
    It is also possible to provide a custom SystemC installation by specifying the
    `SYSTEMC_HOME` and `TARGET_ARCH` variables. Versions starting from `2.3.0`
    are supported.

2. *Optional*: Download LibMWR:

    *Note:*
    If this step is skipped, VCML will automatically download
    LibMWR from [`github.com/machineware-gmbh/mwr`](https://github.com/machineware-gmbh/mwr)
    during configuration and set up the build environment accordingly.

    After downloading and extracting [LibMWR](https://github.com/machineware-gmbh/mwr), the
    environment variable `MWR_HOME` must be set so that the build system of VCML can find the
    library. The environment variable must point to the top level source path of LibMWR,
    where the `CMakeLists.txt` is located.

    *Note:*
    It is also possible to provide a custom LibMWR implementation by specifying the
    `MWR_HOME` variable.


3. Choosing directories for building and deployment of VCML:

    ```
    <source-dir>  location of your repo copy,     e.g. /home/jan/vcml
    <build-dir>   location to store object files, e.g. /home/jan/vcml/BUILD
    <install-dir> output directory for binaries,  e.g. /opt/vcml
    ```

4. Configure and build the project using `cmake`:

   During configuration, you must state whether to build the utility programs and
   unit tests:
     * `-DVCML_BUILD_UTILS=[ON|OFF]`: build utility programs (default: `ON`)
     * `-DVCML_BUILD_TESTS=[ON|OFF]`: build unit tests (default: `OFF`)

   Optional dependencies are automatically enabled if found by `cmake` on the
   host build system. To disable their use, `-DVCML_USE_<FEATURE>=OFF` can be passed
   to `cmake` during configuration, where `<FEATURE>` is one of `SDL2`, `SLIRP`, `TAP`,
   `LUA`, `SOCKETCAN`, `USB` or `ZLIB`. More information about the dependencies of VCML
   can be found in the [corresponding section](#dependencies).

   Release and debug build configurations are controlled via the regular
   CMake parameters:
   ```sh
   cmake -B <build-dir> -DCMAKE_INSTALL_PREFIX=<install-dir> -DCMAKE_BUILD_TYPE=RELEASE <source-dir>
   cmake --build <build-dir>
   ```
   If `-DVCML_BUILD_TESTS=ON` is set, all unit tests can be executed with
   `ctest --test-dir <build-dir>`.

   After building, VCML can then be installed into `<install-dir>` with the
   following command:

   ```sh
   cmake --install <build-dir>
   ```
    Depending on the path, writing to the installation directory may require
    elevated rights (e.g. with `sudo`).

After installation, the following new files should be present:
```
<install-dir>/lib/libvcml.a   # library (on release builds)
<install-dir>/lib/libvcmld.a  # library (on debug builds)
<install-dir>/include/vcml.h  # library header
<install-dir>/include/vcml/   # header files
<install-dir>/lib/cmake/      # CMake package (vcml-config.cmake)
<install-dir>/bin/            # utility programs/scripts
```
Other CMake projects that use VCML usually build it from source as part of their own
build instead of linking against `<install-dir>`. The environment should be updated so
that they can find the VCML sources:
```sh
export VCML_HOME=<source-dir>
```

### Using an installed VCML

The installation also contains a CMake package, so a project can link against
`<install-dir>` instead of building VCML from source:
```cmake
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(FindGithubRepo)
include(LinkWhole)

find_package(vcml CONFIG REQUIRED PATHS <install-dir>/lib/cmake)

add_executable(my-vp src/main.cpp)
target_link_whole_archives(my-vp vcml)
```
The package defines the imported targets `vcml` and `vcml-main`. Note that:

- The project needs the [MachineWare CMake modules](https://github.com/machineware-gmbh/cmake)
  on its `CMAKE_MODULE_PATH` and must include `FindGithubRepo` before calling
  `find_package(vcml)`.
- LibMWR and SystemC are not part of the installation. They are located via `MWR_HOME`
  and `SYSTEMC_HOME` as usual and LibMWR is built from source.
- Optional dependencies that VCML was built with (SDL2, libslirp, Lua, libusb, zlib) must also
  be available to the project.
- The requested version must match the installed version exactly.
- An installation holds either the release library (`libvcml.a`) or the debug library
  (`libvcmld.a`), so the build type of the project must match the one VCML was built with.

### Maintaining Multiple Builds

Debug builds (i.e. `-DCMAKE_BUILD_TYPE=DEBUG`) are intended for developers
that use `vcml` to construct a new VP and want to track down bugs.
Note that these builds operate significantly slower than optimized release
builds and should therefore not be used for VPs that are used productively,
e.g. for target software development. To maintain both builds from a single
source repository, try the following:
```sh
git clone https://github.com/machineware-gmbh/vcml.git --recursive && cd vcml
home=$PWD
for type in "DEBUG" "RELEASE"; do
    install="$home/BUILD/$type"
    build="$home/BUILD/$type/BUILD"
    mkdir -p $build && cd $build
    cmake -DCMAKE_BUILD_TYPE=$type -DCMAKE_INSTALL_PREFIX=$install $home
    cmake --build .
    cmake --install .
done
```
Afterwards, the two builds are installed side by side:
* `(...)/vcml/BUILD/DEBUG` holds the debug build and
* `(...)/vcml/BUILD/RELEASE` holds the release build

CMake projects that find VCML via `VCML_HOME` do not use these installations.
They build VCML from source with their own `CMAKE_BUILD_TYPE`, so keep
`VCML_HOME` pointing to the source directory and use separate build
directories in the downstream project instead.


## Windows Build

Windows builds are currently supported using
[Microsoft Visual Studio](https://visualstudio.microsoft.com/).
There are two ways to build `vcml` on Windows:

1. Using CMake presets:
   - Install [Git for Windows](https://git-scm.com/download/win)
   - Launch PowerShell
   - Run `git clone --recursive https://github.com:machineware-gmbh/vcml`
   - Run `cmake --workflow --preset [msvc-debug|msvc-release]`

   Afterwards, the library can be found in `BUILD\[msvc-debug|msvc-release]\`.

2. Using Visual Studio IDE:
   - Launch Visual Studio
   - In the Open Dialog click on `Clone a Repository`
   - Enter `https://github.com/machineware-gmbh/vcml` and click `Clone`
   - Once Visual Studio has cloned the project, double-click on the `vcml` folder
   - Run `Build All` from the build menu.

   CMake parameters such as `SYSTEMC_HOME` can be configured by selecting `CMake Settings
   for vcml` from the project menu. There, in the section `CMake variables and cache`, the
   desired parameters can be added or changed.

3. Using the command line:
   - Install [Git for Windows](https://git-scm.com/download/win)
   - Launch `git-bash` (installed by Git for Windows)
   - Run `git clone --recursive https://github.com:machineware-gmbh/vcml`
   - Run `cmake -B BUILD -G "Visual Studio 17" -DCMAKE_BUILD_TYPE=[DEBUG|RELEASE]`
   - Run `cmake --build BUILD`

----
Documentation February 2025
