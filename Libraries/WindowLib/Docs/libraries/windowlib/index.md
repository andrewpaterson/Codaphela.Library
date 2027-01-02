# WindowLib

WindowLib is the project's windowing toolkit: windows; a tree of components laid out by containers; widgets in the
style of IntelliJ IDEA's new UI; input, focus and commands; popups and menus; Visual Studio style docking; dialogs;
and a sound mixer.  The HCP65 IDE, LogiCim, the HCP65 emulator and HCP65-Sculpt are built on it.

WindowLib draws every pixel itself, into images it owns, never with the platform's drawing: in software, or on the
graphics device with Vulkan.  The host's window system is only asked for a window to present those pixels in, its
input, a clipboard and a cursor, through a small set of native classes that a backend library implements for each
platform.  So a window looks the same on every platform, and a test can run a
window off screen and compare its frames pixel for pixel.

## Pages

| Page | Covers |
|---|---|
| [Layout](layout.md) | sizes, containers, the grid, alignment, clipping, scroll panes and lists |
| [Components](components.md) | the widgets: labels, buttons, form widgets, popups, menus, dialogs, toolbars and tool tips |
| [Docking](docking.md) | tool windows and documents docked, tabbed, floated and auto hidden |
| [Text Area](text-area.md) | the text editor component |
| [Diff View](diff-view.md) | two texts side by side with their differences |
| [Merge View](merge-view.md) | three texts merged, the result in the middle, each change taken or left |
| [Rich View](rich-view.md) | a formatted page, read only, as the Markdown preview shows it |
| [Drawing and Speed](drawing.md) | canvases, painting, partial redraw |
| [Input, Focus, Keys and the Clipboard](input.md) | the window's input, focus, commands and their keys, the keymap file, and the clipboard and its history |
| [Playing Sound](sound.md) | the mixer and its voices: volume, pan, pitch, pausing and fading, and the host's sound outputs |
| [Backends](backends.md) | Windows, X11, the off-screen reference and Vulkan |

## Window

A [`CWindow`] is the root of a tree of components.  It holds:

- its native window, made by the [`CNativeWindowFactory`] it was given;
- its canvas ([`CWindow::GetCanvas`]), which covers the client area, draws the window's background with the
  [`CCanvasDraw`] given to [`CWindow::Init`], and holds the window's one container ([`CWindow::SetContainer`]) and,
  over it, any open popups ([`CPopup`], opened with [`CWindow::OpenPopup`]);
- its focus ([`CFocus`]): which component has the keys, which has the pointer over it, and drags;
- a [`CWindowTick`], called each pass of the window's loop with the time since the last.

[`CWindow::Show`] runs the loop: each pass executes the native window's events, gives the input to the components,
lays the window out and paints it if anything changed, then ticks it.  Between passes the window sleeps until there
are events or something is due, unless it is continuous ([`CWindow::SetContinuous`]), as a game or an emulator is.
A dialog ([`CDialog`]) holds a window of its own, shown with [`CWindow::ShowModal`] over its owner.

## Components and containers

Everything in a window is a [`CComponent`]: it has a parent and children; the area it was laid out in
([`CComponent::GetActualBounds`]); a desired size and an alignment; the input actions it takes
([`CComponent::AddInputAction`]); and optionally a context menu, a tool tip and a pointer shape.  Components are
StandardLib objects: made with [`OTMalloc`], held by [`Ptr`], and freed when nothing points at them.

The UI is transient: it is built by code each time the program runs, and never saved.  Every one of WindowLib's classes
is transient through its top class ([`CComponent::Class`] and the other top classes' call [`CBaseObject::Transient`]),
and so are each program's own UI classes.  What the UI makes of classes that may be saved (a map's images, a font's
faces, a sound) is transient too, as each is made with its maker's lifetime ([`CBaseObject::Lifetime`]).  What it
loads from XML, such as a command set's keys or a dock layout, is kept as that XML, not as objects.  A window is added
to the root's transient set, and a program's database objects to its saved one.  StandardLib's
[Transient objects](../standardlib/objects.md#transient-objects) has the rules.

A [`CContainer`] is a component that places its children.  It works out the size its children need (its required
size), and is laid out into an area in which it lays them out in turn.  The kinds of container are on the
[Layout](layout.md) page: the fill (one area for all), the flow (rows that wrap), the grid (columns and rows with
weights), and the scroll pane.  Most widgets are containers themselves, put together from smaller parts: a
[`CButton`] is a [`CImageBorderContainer`], a grid of border pieces round a face; a [`CListContainer`] is a grid with
a row for each item, and menus, trees and tables are lists.

## Canvases

A [`CCanvas`] is a component with pixels of its own: its native canvas, an image it is drawn into.  What it draws
is a [`CCanvasDraw`], called with the canvas whenever the canvas has to be drawn again: [`CClearCanvasDraw`] fills it
with a colour, [`CImageCanvasDraw`] blits an image cel, [`CMapsCanvasDraw`] draws text from a font's glyphs, and
widgets add their own.  The text components, [`CLabel`] and [`CTextArea`], are canvases.

A paint draws what changed into the canvases that changed, then copies each canvas into the window's canvas, back to
front, and the native window presents the result.  A canvas can be transparent ([`CCanvas::SetTransparent`]), and is
then blended over what is behind it.  How this is kept quick, drawing again only the damaged parts of a window, is
on the [Drawing and Speed](drawing.md) page.

## Themes

How widgets look comes from a [`CWindowTheme`]: every colour ([`EThemeColour`]), every size in pixels
([`EThemeMetric`]), every icon ([`EThemeImage`]), and the images and styles of buttons, check boxes, menus and
scroll bars.  A widget is given the theme when it is made and reads what it needs from it; it has no colours or
sizes of its own, neither as `#define`s nor kept from an earlier read.  [`CJewelTheme::CreateDarkTheme`] makes
IntelliJ IDEA's dark (Jewel) theme, its images drawn at runtime rather than loaded, and only [`CJewelTheme`] knows
Jewel's colours; a test can put a theme together from other images.

A window doesn't own its theme: one theme can serve the widgets of many windows, and each widget keeps the theme it
was made with.  A theme has no working defaults.  Whoever makes it sets every colour, size and image its widgets use,
and reading one that was never set logs an error, so the tests set up what they use through [`CJewelTheme`] or a test
theme of their own.

A theme doesn't change under the widgets that use it: it is set up before they are made, and
[`CWindowTheme::Changed`] only tells its listeners, such as an application that remakes its widgets.

## Input

The native window's input arrives as events in the window's client space.  [`CComponentInput`] turns keys, buttons
and the wheel into commands ([`EComponentInputCommand`]) and characters, through keymaps.  The window's focus gives
each to the focussed component, or the one under the pointer, which runs the input actions added for it.  What no
component takes goes to the application's commands ([`CCommandSet`], set with [`CWindow::SetCommands`]), which menus
and toolbar buttons are made from too.  See [Input, Focus, Keys and the Clipboard](input.md).

## Native backends

The native classes are a [`CNativeWindowFactory`] and what it makes: a [`CNativeWindow`], a [`CNativeCanvas`] per
canvas and a [`CNativeClipboard`].  There are three backends:

| Backend | Library | What for |
|---|---|---|
| [`CWinGDIWindowFactory`] | WinGdiLib | Windows, with GDI and raw input. |
| X11 ([`X11Lib/X11WindowFactory.h`]) | X11Lib | Linux. |
| [`CWinRefWindowFactory`] | WinRefLib | Windows drawn off screen on a reference screen of its own, ticked and painted continuously, each frame optionally saved as an image: what the tests use. |

VulkanWindowLib puts each of the three on canvases drawn with Vulkan; the programs' windows use it unless given
`-gdi`.

Sound works the same way: a window given a [`CNativeSoundFactory`] has a [`CSoundMixer`] mixing on its own thread,
played by [`CWinWaveoutSoundFactory`] on Windows or PulseAudio ([`PulseAudioLib/PulseAudioSoundFactory.h`]) on
Linux.  See [Playing Sound](sound.md).
