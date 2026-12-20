## [`CSharedLibrary`]

A library of code loaded while the program runs: a .dll or a .so.  Open loads one by the name the system looks for,
such as "vulkan-1.dll" on Windows or "libvulkan.so.1" on Linux, and GetFunction finds a function in it by name.
[`CVulkanFunctions::Load`] loads Vulkan with one, so a program without Vulkan installed still runs and draws another
way.

Each system's calls:

- Windows: LoadLibraryA, GetProcAddress and FreeLibrary.
- Linux: dlopen, dlsym and dlclose.  It opens with RTLD_NOW, so a library missing something it needs fails to open,
  rather than failing when the function is first called; and with RTLD_LOCAL, so its names aren't used to resolve
  libraries loaded after it.
- An HCP65 program, on the 65C64 or the W65C816, loads no code while it runs: there Open always fails and GetFunction
  returns NULL.

### [`CSharedLibrary::mpvHandle`]

The system's handle for the open library (an HMODULE on Windows, dlopen's handle on Linux), or NULL when none is
open.

### [`CSharedLibrary::Init`]

Initialises it with no library open.

### [`CSharedLibrary::Kill`]

Closes the library, if one is open.

### [`CSharedLibrary::Open`]

Closes the library already open, if there is one, then loads szName.

- `szName`: the name the system looks for, or a path to the file.
- Returns: false if it couldn't be loaded; always false on the HCP65.

### [`CSharedLibrary::Close`]

Closes the library, if one is open (FreeLibrary, dlclose), and forgets its handle.  A function GetFunction returned
mustn't be called after it.

### [`CSharedLibrary::IsOpen`]

Whether a library is open.

### [`CSharedLibrary::GetFunction`]

Returns the address of what the open library calls szName, which the caller casts to the function's type.

- Returns: NULL if the library hasn't got szName, or no library is open.
