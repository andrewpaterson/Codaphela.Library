# Backends

WindowLib draws every pixel itself, into images in memory, or on the graphics device with Vulkan
([Vulkan](#vulkan)).  What it needs from the platform is small: a window to
present those pixels in, told where the pointer is and when it is activated; the keyboard's and mouse's input; a
clipboard; a pointer shape.  A backend is a library that gives these through WindowLib's native classes.  There is one
for each platform, and one, WinRefLib, that is no platform at all but a screen in memory for the tests and checks.

| Backend | Library | Input through | For |
|---|---|---|---|
| [`CWinGDIWindowFactory`] | WinGdiLib | WinInputLib's [`CWinInput`] (raw input) | Windows. |
| X11 ([`X11Lib/X11WindowFactory.h`]) | X11Lib | X11Lib's input ([`X11Lib/X11Input.h`]), faking raw input | Linux, with plain Xlib. |
| [`CWinRefWindowFactory`] | WinRefLib | [`CWinRefInput`], whose devices are never pressed | Windows on a reference screen in memory: TestWindowLib and the applications' scripted checks. |

VulkanWindowLib puts each of the three on canvases drawn with Vulkan, keeping its windows, input and clipboard; the
programs' windows use it unless given `-gdi` ([Vulkan](#vulkan)).

An application picks one in its `main` and hands it to the same code.  The HCP65 IDE has three mains,
[`HCP65IDE/HCP65IDE_Windows.cpp`] (Windows), [`HCP65IDE/HCP65IDE_Linux.cpp`] (X11) and [`HCP65IDE/HCP65IDERef.cpp`] (the
reference screen, which its checks run), each making its factory and native input and calling the one [`RunIDE`].  The
HCP65 emulator is built the same way.

## Native classes

| Class | Does |
|---|---|
| [`CNativeWindowFactory`] | Makes the other three, allocated with the mallocator it is given ([`NativeFactoryMalloc`]). |
| [`CNativeWindow`] | The platform's window: made and destroyed, its events executed, waited on, presented to. |
| [`CNativeCanvas`] | A canvas's pixels and the drawing calls on them: boxes, pixels, other canvases, cels and images. |
| [`CNativeClipboard`] | The system's clipboard's text, as UTF-8 with line feeds. |

The factory is a StandardLib object, though what it makes isn't: [`CWindow`], [`CCanvas`] and [`CClipboard`] hold it
with a pointer marked `Nes`, so the object system frees it after everything that uses what it made, in whatever
order an application shuts down.  An application makes it with [`OTMalloc`] after the objects are initialised, adds
it to the root while it runs, and lets go of it rather than killing it.

A [`CWindow`] uses its native window like this:

- [`CWindow::Show`]'s loop asks it to wait for events ([`CNativeWindow::WaitForEvents`], if
  [`CNativeWindow::CanWaitForEvents`]) no longer than until something is due, then to execute them
  ([`CNativeWindow::ExecuteNativeWindow`]).  Executing them is when the native window calls the window's input API
  ([Input](input.md#windows-input-api)): the pointer's moves and leaving, activation and deactivation.  The keys
  and buttons go through InputLib instead and are read when the component input updates, later in the same pass.
- A paint draws into the canvases, then presents ([`CNativeWindow::Present`]): the native window is told what changed
  ([`CNativeWindow::SignalPresentArea`], [`CNativeWindow::SignalPresentDamage`]) and puts those pixels on the screen,
  at once or when the platform asks it to.  [`CWindow::PaintNow`] presents straight away
  ([`CNativeWindow::PresentPending`]), for long work that doesn't come back to the loop.
- A dialog's native window is given its owner ([`CNativeWindow::SetOwner`]) and destroyed when it closes; the owner
  is disabled while it is shown ([`CNativeWindow::SetEnabled`]) and ignores the keyboard and pointer.  A tool window
  floating over a window is owned but not modal, and has no frame ([`CNativeWindow::SetTool`]); WindowLib draws it.
  A shown dialog is resized by [`CNativeWindow::ResizeDialog`], which keeps its centre and keeps it on the screen,
  through [`CNativeWindow::SetScreenRectangle`].
- It also sets the pointer's shape ([`CNativeWindow::SetCursor`], [`ENativeCursor`]; [`NC_Hidden`] is none), moves
  and raises the window, asks for it to be made active ([`CNativeWindow::RequestActivate`]), and says where it and
  the screen are.

A software canvas is memory WindowLib owns, 32 bits a pixel laid out B, G, R, X.  That is the layout of a 32 bit Windows
DIB, and what a 24 bit TrueColor X visual with red in 0xFF0000 holds.  Everything is drawn on those pixels directly,
never with the platform's drawing: GDI queues its drawing, and would have to be flushed before every direct write, of
which there are hundreds a frame.  The only thing that reads the pixels is the present.  The image owns the memory,
so whoever holds the image after the canvas is resized or freed still has valid pixels.  The exception is an X11
window's own canvas, whose pixels are in the memory the window shares with the X server ([X11](#x11-x11lib)): nothing
outside the canvas may keep its image.

Nothing else touches a native canvas's pixels:

- A drawer that makes its own pixels borrows the canvas's for an area with [`CCanvas::BeginPixels`], writes every
  pixel of it and gives them back with [`CCanvas::EndPixels`].
- Snapshots, a redraw's check and tests copy the pixels out with [`CCanvas::ReadPixels`].

The software canvases lend their own image ([`CNativeCanvas::BeginPixels`]); a Vulkan canvas lends an image in its
format and uploads the area lent when it is given back ([Vulkan](#vulkan)).  How a window decides what to draw and
present is on [Drawing and Speed](drawing.md).

Keys, buttons and the wheel come through InputLib, not the native window: the application gives its [`CInput`] the
platform's [`CNativeInput`], whose devices are described by WinInputLib's XML.  Every backend gives the same two
devices, WinInputLib's "Standard 104 Button Keyboard" and "Standard 5 Button Mouse" (raw input's), so what a key
means ([`CComponentInput`]) is the same on every platform.

## Windows: WinGdiLib and WinInputLib

[`CWinGDIWindowFactory`] makes [`CWinGDIWindow`]s, [`CWinGDICanvas`]es and [`CWinGDIClipboard`]s.

- A canvas is a DIB's pixels; the window presents them with `SetDIBitsToDevice` when Windows sends `WM_PAINT`, after
  a present has invalidated the area that changed.  Waiting for events is `MsgWaitForMultipleObjectsEx`, on the
  messages and, for a timed wait, a high resolution waitable timer: its own timeout is rounded up to Windows' 15.6 ms
  tick, which held GDI's frames to one in 31 ms ([`CWinGDIWindow::WaitForEventsOnTimer`]).
- Dragging or sizing the frame runs Windows' own loop, from `WM_ENTERSIZEMOVE` to `WM_EXITSIZEMOVE`, and the window's
  loop waits under it.  A timer set for that time runs a pass of the window's loop on each `WM_TIMER`
  ([`CWindow::MoveLoopPass`]), so the window is ticked and painted as its frame moves.  The calls posted to it wait
  for the drag's end, since a dialog shown inside Windows' loop would run its own loop there.  So a dialog is shown
  from a posted call, not a tick ([Components](components.md#dialogs)); one shown from a tick all the same ends the drag
  first ([`CNativeWindow::CancelMove`], `WM_CANCELMODE`).
- The pointer comes from `WM_MOUSEMOVE` ([`CWinGDIWindow::MouseMoved`]), with `TrackMouseEvent` asking for
  `WM_MOUSELEAVE` ([`CWinGDIWindow::MouseLeft`]).  A button press captures the pointer, so a drag goes on outside the
  window, and its release lets go ([`CWinGDIWindow::MouseButton`]); the buttons themselves come through raw input.
- `WM_ACTIVATE` sets the caps and num locks from `GetKeyState` and activates the window
  ([`CWinGDIWindow::Activated`]), or tells it the platform's focus left ([`CWinGDIWindow::Deactivated`]).
- Keys, buttons and the wheel are raw input (`WM_INPUT`).  The window hands each `RAWINPUT` to the factory's raw input
  callback ([`CWinGDIWindowFactory::SetRawInput`]), which is [`WinRawInputCallback`] with [`CWinInput::GetRaw`] as
  its context; [`CWinRawInput`] queues the events and [`CWinInput::Update`] gives them to InputLib.  Without the
  callback `WM_INPUT` is ignored.
- A window with an owner (a dialog or a tool window) is a `WS_POPUP` window owned by its owner's, and its owner is
  disabled while it is shown modally.  Only the main window ends the message loop (`PostQuitMessage`): a dialog
  closing just stops its own, and a `WM_QUIT` a dialog's loop sees is posted again for its owner's.

[`CWinInput`] is a [`CNativeInput`] over raw input for keyboards and mice, DirectInput for joysticks and XInput for
gamepads; `Init(NULL, false)` is enough for keyboards and mice.  Raw input says which device each event came from by
its handle ([`CWinRawInput::GetDetailForHandle`]).  Input injected by a virtual machine, remote desktop or KVM
software has no handle (every event had none when it was first run on Windows, 2026-10-21); such input is given to the
first device of its type.  A computer only used from afar may have no mouse or keyboard plugged in, so that there's no first
one: a standard one is added then ([`CWinRawInput::AddInjectedDevice`]).  Without it every click and key that Sunshine sent
such a computer was lost (2027-01-01), while the pointer, which doesn't come from raw input, still moved.

WinGdiLib and WinInputLib are compiled on Linux with MinGW, compile only (CommonLibraries' `CLAUDE.md` has the
command); they are run on Windows.

## X11: X11Lib

X11Lib is plain Xlib, a simple library, chosen over SDL, GLFW and xcb.  It isn't in any Visual Studio solution; its
`X11Lib.vcxproj` is only there so CMake can read its list of sources.  It is built 64-bit only, as there is no 32-bit
libX11 on the Linux machine, and needs libx11-dev and libxext-dev.  The X headers `#define` `None`, `#!text Bool`,
`True`, `Status` and more, so only X11Lib's `.cpp` files include them, after everything else; its headers forward
declare the X structures and hold X's IDs as [`X11ID`] (`unsigned long`).

[`X11Lib/X11WindowFactory.h`] opens the display (`DISPLAY` unless given another) and every window shares it.  The
factory reads the display's events and gives each to the window it is for, so dialogs and tool windows work as on
Windows; a window shown as a dialog runs the factory's events while its owner's loop waits, so the owner is still
drawn.  Xlib's own error handler would end the process on any error; the factory's logs it instead, as
"X request [n] failed [...]".  A dialog is a transient window of its owner's, typed `_NET_WM_WINDOW_TYPE_DIALOG`
with `_NET_WM_STATE_MODAL`, and centred on its owner's client area; a disabled owner drops its input and its close.
A dialog that can't be resized has its size hints' minimum and maximum set to its size, so resizing it while shown
([`CX11Window::ResizeDialog`]) sets them to the new size first, and asks for `StaticGravity`, so the position given is
the client area's own and the dialog doesn't creep down by its frame each time.

[`X11Lib/X11Window.h`] presents with MIT-SHM where the X server has it: the server reads the pixels from an image in
shared memory, not through the connection.  The window's own canvas is drawn straight onto that memory
([`CX11Window::ShareCanvas`], [`CX11Canvas::IsShared`]), so a present copies nothing; other pixels, a Vulkan window's
that were read back, are copied into it.  The server sends an event when it has read them, and until then they mustn't be
written over, so a window waits for its last present before anything is drawn on its canvas
([`CX11Window::PrepareToDraw`]), or just before its next present if its pixels are copied (its own completion event only,
at most 250 ms, then `XSync` with one warning).  Laying out and preparing the next paint go on meanwhile.  Two shared
images taken in turn would need no wait, but each would lack what the other's paint drew, so partial paints would have to
copy it over.  When the window frees the memory (it is destroyed, or shared memory failed) its canvas goes on with a copy
([`CX11Canvas::KeepPixels`]).
One present at a time also stops a window that paints every tick queueing frames faster than they are shown.  Without
MIT-SHM, if attaching fails, after any MIT-SHM error (shared memory is then off for every window), or with
`SetSharedMemory(false)` on the factory, it presents with `XPutImage` and waits with `XSync`.  The default visual must
be 24 bit TrueColor with red in 0xFF0000.

Input is faked as Windows raw input.  [`X11Lib/X11Input.h`] turns X's key codes into raw input keyboard records,
with Windows' virtual key, make code and E0 and E1 flags.  (With evdev or libinput, X's key code is the Linux input
event code plus 8.)  It turns X's buttons into raw input's mouse button flags and wheel.  So WinInputLib's standard
keyboard and mouse descriptions and [`CComponentInput`] work unchanged.  Raw input gives the numpad's keys as if num
lock were off, and so does the fake.  X merges every keyboard and every mouse into one of each, so there is one of
each.

Game controllers aren't X's.  Each is read from the kernel's event device (`/dev/input/event*`, those with a
gamepad's buttons, opened without blocking).  InputLib's [`CEvdevGamepad`] turns it into XInput's state, so
WinInputLib's standard gamepad describes it as it does a Windows one.  Its buttons and sticks are named "Gamepad A"
and "Gamepad Left Stick Up" on both.  The event devices are readable only by the `input` group, or by the seat's user
where udev gives them.  So a controller the user can't open isn't there, and only those there when the input starts
are found.

Detectable auto repeat makes a held key's repeats presses only, as raw input's are, and InputLib gives a held key one
press (WindowLib repeats keys itself, [Input](input.md#key-repeat)).  The window also gives the input the pointer's
moves as deltas, and on activation reads the locks from XKB.

## Reference screen: WinRefLib

[`CWinRefWindowFactory`] makes windows that show nothing anywhere: they are on a [`CWinRefScreen`] of the factory's
own, stacked in the order they were made or raised, and draw into [`CWinRefCanvas`]es, images drawn with SupportLib's
[`CImageDraw`].  Nothing outside the program sends them events, so a program on the reference screen is driven by its
tests or its script, through the window's input API ([`CWindow::InputKeys`] and the rest) or a keyboard of InputLib's
program input ([`CProgramInput`]), as the IDE's script keyboard is.  [`CWinRefInput`] gives the program the standard
keyboard and mouse a real platform has, never pressed.

- By default the windows are ticked and painted continuously.  [`CWinRefWindowFactory::SetWaitForEvents`] makes them
  sleep until something is due instead, as a real window does, but never longer than 50 ms ([`WIN_REF_MAX_WAIT`]), as
  nothing can wake them.
- Given an image path, each window saves its frames there as PNGs (`Frame<n>`, `DialogFrame<n>`, `ToolFrame<n>`),
  every frame or every [`CWinRefWindowFactory::SetFrameInterval`]'th.  With no path nothing is saved.
- [`CWinRefWindowFactory::SetCheckPresents`] makes each window keep what it shows on the screen, copied from its canvas
  only where a present said it changed, as a real screen would, and checks after each present that what it shows is
  what it drew; mismatches are counted ([`CWinRefScreen::NumMismatches`]).  This is what catches a partial redraw
  that drew something it didn't present.
- [`CWinRefWindowFactory::SetHashPresents`] writes a hash of each present to a file, a line a present: of the areas
  presented, or of the whole screen ([`EWinRefHashArea`]), so two runs can be compared present by present.
- A [`CWinRefCanvas`] poisons the pixels it lends, a check of two colours a pixel apart, so a drawer that reads what
  was beneath or leaves pixels unwritten shows in a test's pictures and redraw checks; anything drawn on it, read
  from it or lent from it while they're lent is not done, and counted
  ([`CWinRefWindowFactory::NumPixelsMisuses`]).
- The clipboard is text the factory keeps ([`CWinRefWindowFactory::GetClipboardText`]), shared by every window it
  makes as a system clipboard would be, and seen by nothing outside the process.  A test can change it behind the
  clipboard's back, as another program would.

The HCP65 IDE on the reference screen ([`HCP65IDE/HCP65IDERef.cpp`]) is set up from its environment:
`HCP65_IDE_VERIFY_PRESENT` checks every present, `HCP65_IDE_PRESENT_HASH=<file>` hashes them
(`HCP65_IDE_PRESENT_HASH_AREA=screen` for the whole screen), `HCP65_IDE_FRAMES=<folder>` and
`HCP65_IDE_FRAME_INTERVAL` save frames, and `HCP65_IDE_CONTINUOUS` paints continuously.  Its screen is 2560 by 1440.

## Clipboard on each backend

| Backend | Clipboard |
|---|---|
| Windows ([`CWinGDIClipboard`]) | `CF_UNICODETEXT`: UTF-8 converted to and from UTF-16, line feeds to and from carriage return and line feed pairs, with BaseLib's [`CUnicodeWriter`].  Text that isn't valid is neither copied nor pasted.  Windows keeps the text after the program has gone. |
| X11 ([`X11Lib/X11Clipboard.h`]) | The display's `CLIPBOARD` selection.  X keeps no copy: the program that copied owns the selection and answers requests for the text, so the factory keeps it, with a hidden window owning the selection, for as long as the factory lives; every window's clipboard shares it, so text copied in a dialog can be pasted after it closes.  Given and taken as `UTF8_STRING`, or `STRING` (Latin-1) for older programs.  While this program owns the selection its own text is read without asking the server, so looking at the clipboard on activation costs nothing. |
| Reference ([`CWinRefClipboard`]) | The factory's text, see above. |

## Sound

Sound is a separate factory, [`CNativeSoundFactory`], given to a window that plays sound: Windows' waveOut
([`CWinWaveoutSoundFactory`]) or PulseAudio on Linux ([`PulseAudioLib/PulseAudioSoundFactory.h`], loaded when the
program runs).

A tracker module plays as a [`CModuleVoice`]: a stream ([`CSoundStreamVoice`]) whose frames SupportLib's [`CModPlayer`]
or [`CXMPlayer`] renders as 16 bit stereo on the mixer's thread ([Sound](../supportlib/sound.md)).  A song that loops
never runs out, so [`CModuleVoice::Fill`] renders only until the stream is halfway between its latency and its most
latency ahead (155 ms by default), not until its buffer comes back short.  The voice holds the song.  A song played once
finishes when the last of what it rendered has been played, and a tail shorter than the latency is played without
waiting for the stream to fill.  [`TestWindowLib/TestSoundMixer.cpp`] checks every frame the mixer writes against the
player's own render, played once and looping, for a MOD and an XM.

## Vulkan

[`Vulkan.txt`] planned Vulkan as WindowLib's renderer; its seven steps were built on 2026-12-07 and
2026-12-08.  The programs' windows are drawn with Vulkan (VulkanWindowLib, below) unless given `-gdi`, and a 3D scene
(VulkanLib, [`VulkanLib/VulkanFrame.h`]) is drawn into its canvas on the device.  Before that, a scene was drawn
offscreen and read back into an image, which a canvas draw blitted onto the window's canvas, which GDI copied to the
screen: measured on 2026-12-07 (Vulkan.txt's Measured), Goober's paint in WindowInputTester took 2.4 ms that way at 1280
by 701, a frame every 17.7 ms.

A window presents all of its client area through one Vulkan swapchain, not a child window per 3D view, which would
cover WindowLib's popups, menus, tool tips and docking guides.  Vulkan is the renderer for every native canvas; the
software backends stay for machines without Vulkan 1.3 and for tests.

Nothing outside a native canvas touches its pixels: a drawer draws its own image, or writes every pixel of an area it
borrows ([`CCanvas::BeginPixels`]), and pixels are read back only for snapshots, redraw checks and tests.  The plan's
first step put that API on the software canvases, and WinRefLib poisons a locked area to catch a drawer that reads or
misses pixels.

VulkanWindowLib holds the native classes on Vulkan, over VulkanLib's device ([`VulkanLib/VulkanDevice.h`]), which a
scene's renderer can share.  Vulkan's headers are Khronos's, copied into `ThirdParty/Vulkan-Headers`, so nothing needs
the Vulkan SDK to build; the loader is opened when the program runs.

- [`VulkanWindowLib/VulkanCanvas.h`]: a native canvas whose pixels are a `B8G8R8A8` image on the device.  Its calls are
  recorded as quads into the painter's command buffer: boxes and pixels a solid quad; images, cels and other canvases a
  textured one; all clipped to the canvas on the CPU.  It draws what [`CWinRefCanvas`] draws, the same integer maths
  in the shader (a sized cel's sample `((2i+1)*full)/(2*dest)`, as SupportLib's sizing blitter) and the same blends:
  boxes and pixels replace, multiplied by their opacity on a transparent canvas; cels blend straight over; a
  transparent canvas is drawn premultiplied over and an opaque one copied; an image is copied.  Maps (a label's or a
  text area's glyphs) are still blitted on the CPU, onto the painter's overlay as onto a transparent canvas, then the
  area is uploaded and drawn premultiplied over.  [`CCanvas::BeginPixels`] lends an image in the canvas's format, and
  [`CCanvas::EndPixels`] uploads the area lent.  Only 8 bit colour channels can be made.
- [`VulkanWindowLib/VulkanCanvasPainter.h`]: the factory's command buffers, pipelines (a solid one and a textured
  one for each blend), staging memory and textures.  Images are uploaded as textures once and again only when their
  change stamp moves ([Change stamps](../supportlib/images.md#change-stamps)).  A texture holds its image weakly
  ([Weak references](../standardlib/weak-references.md)): once the image is freed, at the frame's end or when a new
  texture is wanted, the texture is put by as a spare, and a new image of the same size takes it, so a drawer that makes
  a new image every paint costs an upload, not a new image on the device.  At most 8 spares are kept, each for 120
  submits; the texture of an image still alive but not drawn for 600 submits is destroyed.
  A frame is submitted when the window presents, or when pixels are read or lent, and only reading pixels waits for the
  device.  Up to three frames are in flight ([`VulkanLib/VulkanSubmitter.h`]: a command buffer each, taken again once
  its submit's mark on the submitter's timeline semaphore is passed); what a frame still being drawn uses, the memory
  its pixels were uploaded through ([`VulkanLib/VulkanStaging.h`]) or a canvas's image destroyed, is kept until its
  mark is passed ([`CVulkanDevice::DestroyImageAfter`]).
- [`VulkanWindowLib/VulkanWinGDIWindowFactory.h`]: Windows' windows (WinGdiLib's messages, input and clipboard) on Vulkan
  canvases.  A window presents through a swapchain on its client area ([`VulkanWindowLib/VulkanSwapchain.h`]), made at its
  first present and made again when the window's size changes or the surface says it's out of date: the window's canvas
  is copied into the swapchain's next image and presented (FIFO).  The image is asked for without waiting: when none is
  free (the screen hasn't shown the last ones yet) the present is put off and a timer invalidates the window a frame
  later, so the window's thread never waits for the screen or the device.  Nothing is drawn with GDI, unless the
  swapchain fails (a device that can present, but not to this window: a remote desktop, say): from then on the window's
  canvas is read back and drawn with GDI ([`PaintWinGDIPixels`]).  WindowInputTester, LogiCim, the HCP65 IDE and the
  emulator use it, and GDI's windows when given `-gdi` (the emulator `--gdi`) or if there's no device that can present
  ([`CreateVulkanOrGDIWindowFactory`], in the same header).
- [`VulkanWindowLib/VulkanX11WindowFactory.h`]: X11's windows (X11Lib's events, input and selection) on Vulkan canvases,
  presenting through a swapchain on the window ([`VK_KHR_xlib_surface`]) as on Windows; every present is of the whole
  canvas.  A present put off stays pending, and the factory's wait wakes after [`X11_PRESENT_RETRY_MILLISECONDS`] to try
  it again.  A window whose swapchain fails is read back and put in the window as X11Lib's are
  ([`CX11Window::PutPixels`]).  WindowInputTester, LogiCim, the HCP65 IDE and the emulator use it on Linux, and X11Lib's
  windows when given `-gdi` (the emulator `--gdi`) ([`CreateVulkanOrX11WindowFactory`], in the same header), and
  HCP65IDERef's Vulkan canvases are there too.
- A Vulkan canvas is a target ([`VulkanLib/VulkanTarget.h`]) a 3D scene on the same device draws into: SceneViewLib's
  scene draw finds it as its canvas's native canvas, and the Vulkan renderer records the frame into the painter's command
  buffer, copying the canvas's part into the canvas's image after what the painter recorded before it, so a window with
  a scene is still one submit a frame and nothing waits for the device.  Nothing is read back and there's no cel.
  The Vulkan window factories are device sources ([`VulkanLib/VulkanDeviceSource.h`]): a scene view asks its window's
  factory for its device when it's made, so the scene's renderer is made on that device once, not on one of its own
  first.
- [`VulkanWindowLib/VulkanRefWindowFactory.h`]: WinRefLib's reference windows on Vulkan canvases, so the two can be
  drawn side by side.  TestVulkanWindowLib paints scenes of every kind of draw (boxes, pixels, images, cels sized and
  clipped, transparent children, lent pixels, labels and text areas) in both colour formats the programs use, on both,
  and compares them: they are the same to the bit.  The IDE's reference screen (HCP65IDERef) is on it with
  `HCP65_IDE_VULKAN` set, so the IDE's checks run on Vulkan canvases.  Anything logged as an error fails the suite, so
  a Debug run fails on what the validation layer reports.  It passes on Linux on llvmpipe too.

## Fullscreen

A main window can cover its monitor as a borderless window and go back to the window it was
([`CWindow::SetFullscreen`], [`CWindow::ToggleFullscreen`], [`CWindow::IsFullscreen`]).  The display's mode is never
changed: the window is only made as big as the monitor, so switching is quick, other windows and popups still work, and
nothing is left in a strange mode if the program stops.  A window starts as a window; one asked to be fullscreen before
it is shown is fullscreen when it is.  A dialog or a tool window can't be, and [`CWindow::SetFullscreen`] is false for
one, as it is where the platform can't do it.

There are no standard keys.  A program binds its own to [`CIC_ToggleFullscreen`] (a game binds Alt+Enter with
[`CComponentInput::BindKeys`]); when nothing focussed takes it, [`CFocus::DispatchUnhandledCommand`] toggles the window.

Each backend overrides [`CNativeWindow::SetFullscreen`]:

| Backend | Fullscreen is |
|---|---|
| WinGdiLib | The window's style without its caption and frame (`WS_POPUP`) over the whole of the monitor it is most on, the taskbar covered (`MonitorFromWindow`, `rcMonitor`).  Its style and `WINDOWPLACEMENT` are kept and put back, maximised again if it was.  Alt+Enter's `WM_SYSCHAR` is eaten so Windows doesn't beep at it. |
| X11Lib | EWMH's `_NET_WM_STATE_FULLSCREEN`: a `_NET_WM_STATE` client message to the root window, or the property set before the window is mapped.  The window manager moves and sizes it, and the window is laid out at its `ConfigureNotify`.  Without a window manager that does EWMH nothing happens. |
| WinRefLib | The window covers the reference screen ([`CWinRefWindowFactory::SetScreenArea`]); it returns false if the screen's size isn't known. |

The window is laid out and painted again at its new size.  On Vulkan the swapchain is made again by the next present
([`CVulkanSwapchain::Present`] remakes it when the size changes or it is out of date), so nothing more is needed there.

## Hidden windows

[`CWindow::IsHidden`] is true while none of a window can be seen, so a program that draws all the time can leave its
drawing out.  The window's ticks go on, and what was last painted is presented when it is seen again.  Windows says so
of a window that is minimised, X11 of one that isn't mapped (most window managers unmap a minimised window) and, without
a compositor, of one that is all behind others.

## Testing a backend

- X errors only show in the log: after changing X11Lib, look for "X request" in a run's output.
- The IDE's and LogiCim's checks read the window's canvas, not the screen, so they don't see a present that went
  wrong; X11Lib's presents were checked by reading back the window's pixmap, as a screenshot of the real window
  grabs whatever covers it.
- TestX11Lib shows small windows on the display `DISPLAY` names and reads them back from the server, with shared memory
  and without it, over a resize and after the window is destroyed.  Without a display it tests nothing, and says so.
- Real input on X11 is tried on an isolated X server (Xephyr) driven with XTest, so nothing touches the desktop.
- A reference window ticks every pass of its loop unless its factory waits for events
  ([`CWinRefWindowFactory::SetWaitForEvents`]); a test of something that happens only on an event, a dialog that
  waits for its answer, wants it.

## Not done

- Input and painting on threads of their own, so painting is off the thread that pumps the window's messages: the
  Vulkan plan ([`Vulkan.txt`], finished) left it to a plan of its own, [`WindowThreads.txt`], which is parked: it
  measured first that such a thread couldn't cut the latency from a key to the screen.
- The Vulkan canvases blit maps on the CPU and upload them: glyphs and sprites aren't drawn from textures on the
  device, which would be a new plan.
- X11 text bigger than one X request (INCR transfers) can't be copied or pasted.
- X11Lib is 64-bit only.
- X11Lib's fullscreen hasn't been run on an X server yet; nor has a window that is fullscreen remembered so between
  runs.
- GDI's partial redraw hasn't been checked on Windows ([Drawing](drawing.md)).  The rest of the Windows side
  (docking, dialogs, tool tips, toolbars and status bars) has been used there.
