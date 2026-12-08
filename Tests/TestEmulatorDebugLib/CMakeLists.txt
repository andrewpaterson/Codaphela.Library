# Linux build of TestEmulatorDebugLib (BaseLib + TestLib + StandardLib + ThreadLib +
# MicroprocessorLib + AssemblerLib + EmulatorDebugLib + TestEmulatorDebugLib, which also compiles
# TestMicroprocessorLib's Test65C64Context.cpp).
#
# Builds 32-bit (-m32, needs g++-multilib) by default.  Add -DBASELIB_64=ON
# for a 64-bit build, in its own build directory:
#
#   cmake -S CommonLibraries/Tests/TestEmulatorDebugLib -B build/TestEmulatorDebugLib64 -DBASELIB_64=ON
#
#   cmake -S CommonLibraries/Tests/TestEmulatorDebugLib -B build/TestEmulatorDebugLib -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/TestEmulatorDebugLib
#   ctest --test-dir build/TestEmulatorDebugLib -V
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from TestEmulatorDebugLib.sln (codaphela_solution): the libraries its GCC-x64 rows build, each
# one's sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step
# when the solution or a project changes.  Test directories can contain .cpp files that are test data, so never glob
# *.cpp to find sources.

cmake_minimum_required(VERSION 3.24)
project(TestEmulatorDebugLib CXX)


include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

# Assembler65Lib (the profile counter) is in the HCP65 repository, beside CommonLibraries.
set(HCP65_LIBRARIES_DIR "${CODAPHELA_ROOT}/HCP65/Libraries")

codaphela_options("${COMMON_DIR}" "${HCP65_LIBRARIES_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/TestEmulatorDebugLib.sln" TESTS TestEmulatorDebugLib)
