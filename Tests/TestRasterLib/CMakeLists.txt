# Linux build of TestRasterLib (BaseLib + TestLib + StandardLib + SupportLib +
# RasterLib + RenderLib + RasterRenderLib + TestRasterLib).
#
# Builds 32-bit (-m32, needs g++-multilib) by default.  Add -DBASELIB_64=ON
# for a 64-bit build, in its own build directory:
#
#   cmake -S CommonLibraries/Tests/TestRasterLib -B build/TestRasterLib64 -DBASELIB_64=ON
#
#   cmake -S CommonLibraries/Tests/TestRasterLib -B build/TestRasterLib -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/TestRasterLib
#   ctest --test-dir build/TestRasterLib -V
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# Add -DBASELIB_SIZE16=ON (32-bit only) to check RenderLib with the W65C816's size model on the host: size is 16 bits
# and lsize 32.  The tests that need arrays of more than 64KB are left out of that build (TestRasterLib.cpp).
#
# The targets are read from TestRasterLib.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step when the
# solution or a project changes.  Test directories can contain .cpp files that are test data, so never glob *.cpp to
# find sources.

cmake_minimum_required(VERSION 3.24)
project(TestRasterLib CXX)


include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

codaphela_options("${COMMON_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/TestRasterLib.sln" TESTS TestRasterLib)
