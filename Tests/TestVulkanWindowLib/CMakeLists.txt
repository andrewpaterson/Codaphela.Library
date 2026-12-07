# Linux build of TestVulkanWindowLib (BaseLib + TestLib + StandardLib + SupportLib +
# InputLib + WindowLib + WinRefLib + VulkanLib + VulkanWindowLib + TestVulkanWindowLib).
#
# Needs Vulkan's headers (libvulkan-dev).  VulkanLib loads libvulkan.so.1 while
# it runs, so nothing links against it, and the tests say so and test nothing
# without a device that has Vulkan 1.3.
#
# Builds 32-bit (-m32, needs g++-multilib) by default.  Add -DBASELIB_64=ON
# for a 64-bit build, in its own build directory:
#
#   cmake -S CommonLibraries/Tests/TestVulkanWindowLib -B build/TestVulkanWindowLib64 -DBASELIB_64=ON
#
#   cmake -S CommonLibraries/Tests/TestVulkanWindowLib -B build/TestVulkanWindowLib -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/TestVulkanWindowLib
#   ctest --test-dir build/TestVulkanWindowLib -V
#
# Add -DBASELIB_ASAN=ON for AddressSanitizer and LeakSanitizer.
#
# The targets are read from TestVulkanWindowLib.sln (codaphela_solution): the libraries its GCC-x64 rows build, each one's
# sources from its .vcxproj, so Visual Studio stays the source of truth.  Building re-runs the configure step when the
# solution or a project changes.  Test directories can contain .cpp files that are test data, so never glob *.cpp to
# find sources.

cmake_minimum_required(VERSION 3.24)
project(TestVulkanWindowLib CXX)


include("${CMAKE_CURRENT_SOURCE_DIR}/../../../CommonLibraries/CMake/Codaphela.cmake")

find_path(VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS "$ENV{VULKAN_SDK}/include" REQUIRED)
codaphela_options("${COMMON_DIR}" "${VULKAN_INCLUDE_DIR}")

codaphela_solution("${CMAKE_CURRENT_SOURCE_DIR}/TestVulkanWindowLib.sln" TESTS TestVulkanWindowLib)
