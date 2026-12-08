# Linux build of RenderSong (BaseLib + StandardLib + SupportLib + the tool), the same way as the test projects'.
#
#   cmake -S CommonLibraries/Tools/RenderSong -B build/RenderSong -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/RenderSong
#
# The targets are read from RenderSong.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step when the
# solution or a project changes.

cmake_minimum_required(VERSION 3.24)
project(RenderSong CXX)


include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

codaphela_options("${COMMON_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/RenderSong.sln" PROGRAMS RenderSong)
