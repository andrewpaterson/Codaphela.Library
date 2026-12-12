# Linux build of DRGShrink (BaseLib + StandardLib + SupportLib + the tool), the same way as the test projects'.
#
#   cmake -S CommonLibraries/Tools/DRGShrink -B build/DRGShrink -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/DRGShrink
#
# The targets are read from DRGShrink.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step when the
# solution or a project changes.

cmake_minimum_required(VERSION 3.24)
project(DRGShrink CXX)


include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

codaphela_options("${COMMON_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/DRGShrink.sln" PROGRAMS DRGShrink)
