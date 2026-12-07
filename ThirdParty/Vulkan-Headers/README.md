# Vulkan-Headers

Khronos's Vulkan C headers, which VulkanLib, VulkanWindowLib and the programs on them are built with, so a build
needs no Vulkan SDK on Windows and no `libvulkan-dev` on Linux (WindowLib's `Vulkan.txt`, Q20).  Running needs only a
driver: VulkanLib loads the loader (`vulkan-1.dll`, `libvulkan.so.1`) when the program runs.  A project adds this
folder's `include` to its include path and includes `<vulkan/vulkan.h>`.

| Files | Are | From |
|---|---|---|
| `include/vulkan/*.h`, `include/vk_video/*.h` | Third-party | Khronos's [Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers), version 1.4.363 (`VK_HEADER_VERSION`), the C headers as LunarG's Vulkan SDK 1.4.363.1 for Windows installs them (`Include/vulkan`, `Include/vk_video`, but `vk_enum_string_helper.h`, which is Vulkan-Utility-Libraries'), their line endings made LF.  Apache-2.0 OR MIT, as each says. |
| `LICENSE.md` | Third-party | The MIT licence, chosen of the two, with Khronos's copyright, as Vulkan-Headers' `LICENSES/MIT.txt`. |
