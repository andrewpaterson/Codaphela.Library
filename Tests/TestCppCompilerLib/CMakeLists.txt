# Linux build of TestCppCompilerLib (BaseLib + TestLib + StandardLib + ThreadLib + AssemblerLib + CppCompilerLib +
# TestCppCompilerLib): the compiler's front end and IR.  The tests that compile, assemble and run 65 code are HCP65's
# TestCppCompiler65Lib.
#
# Builds 32-bit (-m32, needs g++-multilib) by default.  Add -DBASELIB_64=ON
# for a 64-bit build, in its own build directory:
#
#   cmake -S CommonLibraries/Tests/TestCppCompilerLib -B build/TestCppCompilerLib64 -DBASELIB_64=ON
#
#   cmake -S CommonLibraries/Tests/TestCppCompilerLib -B build/TestCppCompilerLib -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/TestCppCompilerLib
#   ctest --test-dir build/TestCppCompilerLib -V
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from TestCppCompilerLib.sln (codaphela_solution): the libraries its GCC-x64 rows build, each
# one's sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step
# when the solution or a project changes.  Test directories can contain .cpp files that are test data, so never glob
# *.cpp to find sources.

cmake_minimum_required(VERSION 3.24)
project(TestCppCompilerLib CXX)


include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

set(TESTCPPCOMPILERLIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/TestCppCompilerLib")

codaphela_options("${COMMON_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/TestCppCompilerLib.sln" TESTS TestCppCompilerLib)

# TestUnit1.cpp and TestUnit2.cpp are also input to TestProject.cpp, which checks
# what they include: their functions only need to compile.
set_source_files_properties(
	"${TESTCPPCOMPILERLIB_DIR}/TestUnit1.cpp"
	"${TESTCPPCOMPILERLIB_DIR}/TestUnit2.cpp"
	PROPERTIES COMPILE_OPTIONS -Wno-unused-but-set-variable)
