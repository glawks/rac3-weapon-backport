# Builds the Windows and macOS mods on Linux with zig. The Windows builds tried in the game were made with this version of it.
#
#   python3 -m pip install ziglang==0.13.0
#   cmake -S . -B build-windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
#         -DCMAKE_TOOLCHAIN_FILE=tools/zig.cmake -DZIG_TARGET=x86_64-windows-gnu
#
# ZIG_TARGET is that, aarch64-macos.11.0 or x86_64-macos.11.0. ZIG_PYTHON is the python that has ziglang, if it is not
# the first python3.
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES ZIG_PYTHON ZIG_TARGET)
if(ZIG_TARGET MATCHES "^([a-z0-9_]+)-windows-gnu$")
  set(CMAKE_SYSTEM_NAME Windows)
elseif(ZIG_TARGET MATCHES "^([a-z0-9_]+)-macos")
  set(CMAKE_SYSTEM_NAME Darwin)
  set(CMAKE_INSTALL_NAME_TOOL true)  # zig writes the names itself
else()
  message(FATAL_ERROR "tools/zig.cmake: ZIG_TARGET '${ZIG_TARGET}' is not one it knows")
endif()
set(CMAKE_SYSTEM_PROCESSOR "${CMAKE_MATCH_1}")
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin" AND CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
  set(CMAKE_SYSTEM_PROCESSOR arm64)  # Apple's name for it
endif()
find_program(ZIG_PYTHON NAMES python3 python REQUIRED)

# CMake wants one program for each tool.
function(zig_tool variable tool)
  set(script "${CMAKE_BINARY_DIR}/zig-${tool}")
  list(JOIN ARGN " " arguments)
  if(NOT EXISTS "${script}")
    file(WRITE "${script}" "#!/bin/sh\nexec \"${ZIG_PYTHON}\" -m ziglang ${tool} ${arguments} \"$@\"\n")
    file(CHMOD "${script}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
  endif()
  set(${variable} "${script}" CACHE FILEPATH "")
endfunction()
zig_tool(CMAKE_C_COMPILER cc -target ${ZIG_TARGET})
zig_tool(CMAKE_CXX_COMPILER c++ -target ${ZIG_TARGET})
zig_tool(CMAKE_AR ar)
zig_tool(CMAKE_RANLIB ranlib)
