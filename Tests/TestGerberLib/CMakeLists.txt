# Linux build of TestGerberLib (BaseLib + TestLib + StandardLib + SupportLib +
# GerberLib + TestGerberLib).
#
# Builds 32-bit (-m32, needs g++-multilib) by default.  Add -DBASELIB_64=ON
# for a 64-bit build, in its own build directory:
#
#   cmake -S CommonLibraries/Tests/TestGerberLib -B build/TestGerberLib64 -DBASELIB_64=ON
#
#   cmake -S CommonLibraries/Tests/TestGerberLib -B build/TestGerberLib -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/TestGerberLib
#   ctest --test-dir build/TestGerberLib -V
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from TestGerberLib.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step when the
# solution or a project changes.  Test directories can contain .cpp files that are test data, so never glob *.cpp to
# find sources.

cmake_minimum_required(VERSION 3.24)
project(TestGerberLib CXX)


include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

codaphela_options("${COMMON_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/TestGerberLib.sln" TESTS TestGerberLib)
