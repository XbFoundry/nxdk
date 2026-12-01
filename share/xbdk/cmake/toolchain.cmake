# Installed at <package prefix>/share/xbdk/cmake/toolchain.cmake.
get_filename_component(_xbdk_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." REALPATH)
set(XBDK_BUILD_ROOT "${CMAKE_BINARY_DIR}/.xbdk" CACHE PATH "Writable XBDK build root")
cmake_path(ABSOLUTE_PATH XBDK_BUILD_ROOT BASE_DIRECTORY "${CMAKE_BINARY_DIR}" NORMALIZE)
get_filename_component(XBDK_BUILD_ROOT "${XBDK_BUILD_ROOT}" REALPATH)
cmake_path(IS_PREFIX _xbdk_prefix "${XBDK_BUILD_ROOT}" NORMALIZE _xbdk_inside_prefix)
if(_xbdk_inside_prefix)
    message(FATAL_ERROR "Choose an XBDK_BUILD_ROOT outside the installed package prefix.")
endif()
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES XBDK_BUILD_ROOT XBDK_MSYS2_ROOT)
list(REMOVE_DUPLICATES CMAKE_TRY_COMPILE_PLATFORM_VARIABLES)

include("${CMAKE_CURRENT_LIST_DIR}/host-tools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/workspace.cmake")
_xbdk_select_host_tools()
set(ENV{PATH} "${_xbdk_host_path}")
if(CMAKE_HOST_WIN32)
    set(ENV{MSYSTEM} UCRT64)
endif()
_xbdk_prepare_workspace("${_xbdk_prefix}")

set(ENV{NXDK_DIR} "${_xbdk_sdk}")
include("${_xbdk_sdk}/share/toolchain-nxdk.cmake")

# Native host executables also let IDEs query the target compiler directly.
find_program(_xbdk_cc NAMES clang REQUIRED)
find_program(_xbdk_cxx NAMES clang++ REQUIRED)
find_program(_xbdk_lld NAMES lld REQUIRED)
find_program(CMAKE_AR NAMES llvm-ar REQUIRED)
find_program(CMAKE_RANLIB NAMES llvm-ranlib REQUIRED)
set(CMAKE_C_COMPILER "${_xbdk_cc}")
set(CMAKE_CXX_COMPILER "${_xbdk_cxx}")
set(CMAKE_C_COMPILER_TARGET i386-pc-win32)
set(CMAKE_CXX_COMPILER_TARGET "${CMAKE_C_COMPILER_TARGET}")
set(CMAKE_C_COMPILER_AR "${CMAKE_AR}")
set(CMAKE_CXX_COMPILER_AR "${CMAKE_AR}")
set(CMAKE_C_COMPILER_RANLIB "${CMAKE_RANLIB}")
set(CMAKE_CXX_COMPILER_RANLIB "${CMAKE_RANLIB}")

# Keep the Xbox ABI flags in sync with bin/nxdk-cc and bin/nxdk-cxx.
string(CONCAT CMAKE_C_FLAGS_INIT
    "--target=${CMAKE_C_COMPILER_TARGET} -march=pentium3 -ffreestanding -nostdlib -fno-builtin "
    "-Wno-builtin-macro-redefined -DNXDK -D__STDC__=1 -U__STDC_NO_THREADS__")
set(CMAKE_CXX_FLAGS_INIT "${CMAKE_C_FLAGS_INIT} -fno-exceptions")
foreach(language IN ITEMS C CXX)
    string(CONCAT CMAKE_${language}_LINK_EXECUTABLE
        "\"${CMAKE_COMMAND}\" -E env \"NXDK_LLD=${_xbdk_lld}\" "
        "\"${_xbdk_host_shell}\" \"${_xbdk_sdk}/bin/nxdk-link\" "
        "<CMAKE_${language}_LINK_FLAGS> <LINK_FLAGS> <OBJECTS> -out:<TARGET> <LINK_LIBRARIES>")
endforeach()

if(CMAKE_HOST_WIN32 AND CMAKE_GENERATOR STREQUAL "Unix Makefiles")
    set(CMAKE_MAKE_PROGRAM "${_xbdk_host_make}" CACHE FILEPATH "MSYS2 make for the Xbox build")
endif()
list(PREPEND CMAKE_FIND_ROOT_PATH "${_xbdk_prefix}")
list(APPEND CMAKE_PREFIX_PATH "${_xbdk_prefix}")
list(REMOVE_DUPLICATES CMAKE_FIND_ROOT_PATH)
list(REMOVE_DUPLICATES CMAKE_PREFIX_PATH)

# The wrapper builds colon-separated pkgconf paths, including under native Windows CMake.
set(_xbdk_shell_sdk "${_xbdk_sdk}")
set(_xbdk_shell_prefix "${_xbdk_prefix}")
if(CMAKE_HOST_WIN32)
    foreach(path IN ITEMS _xbdk_shell_sdk _xbdk_shell_prefix)
        string(REGEX REPLACE "^([a-zA-Z]):/" "/\\1/" "${path}" "${${path}}")
    endforeach()
endif()
set(ENV{NXDK_DIR} "${_xbdk_shell_sdk}")
set(ENV{XBOX_PACKAGE_PREFIX} "${_xbdk_shell_prefix}")
set(PKG_CONFIG_EXECUTABLE "${_xbdk_host_shell}" CACHE FILEPATH "Shell for the Xbox pkg-config wrapper" FORCE)
set(PKG_CONFIG_ARGN "${_xbdk_sdk}/bin/nxdk-pkg-config" CACHE STRING "Xbox pkg-config wrapper" FORCE)
