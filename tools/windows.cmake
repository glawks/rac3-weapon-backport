# Builds the Windows mod on Linux, with the compiler every build tried in the game was made with:
#
#   python3 -m pip install ziglang==0.13.0
#   cmake -S . -B build-windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DCMAKE_TOOLCHAIN_FILE=tools/windows.cmake
#
# ZIG_PYTHON is the python that has ziglang, if it is not the first python3.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES ZIG_PYTHON)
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
zig_tool(CMAKE_C_COMPILER cc -target x86_64-windows-gnu)
zig_tool(CMAKE_CXX_COMPILER c++ -target x86_64-windows-gnu)
zig_tool(CMAKE_AR ar)
zig_tool(CMAKE_RANLIB ranlib)
