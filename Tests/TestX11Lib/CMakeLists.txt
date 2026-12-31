# Linux build of TestX11Lib (BaseLib + TestLib + StandardLib + SupportLib + InputLib + WindowLib +
# X11Lib + TestX11Lib).  64-bit only, as X11Lib is.
#
# It shows small windows for a moment on the display that DISPLAY names, so run it on a nested one
# (Xephyr :5) to keep them off the desktop.  Without a display it says so and tests nothing.
#
#   cmake -S CommonLibraries/Tests/TestX11Lib -B build/TestX11Lib64Release -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/TestX11Lib64Release
#   ctest --test-dir build/TestX11Lib64Release -V
#
# The targets are read from TestX11Lib.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.

cmake_minimum_required(VERSION 3.24)
project(TestX11Lib CXX)


include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

codaphela_options(ONLY_64 "${COMMON_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/TestX11Lib.sln" TESTS TestX11Lib)
