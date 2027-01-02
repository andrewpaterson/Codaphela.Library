# Components

WindowLib's widgets look and behave like IntelliJ IDEA's (JetBrains' Jewel dark theme).  Each is a [`CComponent`]
made with [`OTMalloc`] and given its window, a [`CWindowTheme`] and its own content: a caption, a text, a ticked state.
A widget never takes images or colours of its own; the theme has them, so one theme makes every window of an
application look the same.  [`CJewelTheme::CreateDarkTheme`] makes IntelliJ's; a test puts a theme together from
other images.  How components are sized and placed is in [Layout](layout.md), how they draw in
[Drawing](drawing.md), and how keys, commands and focus reach them in [Input](input.md).

A widget made of parts (a button is a grid of border pieces, a face and a label) is *hit as a whole*: it, not its
parts, has the pointer over it and takes focus ([`CComponent::SetHitAsWhole`]).

## What holds a component

Objects are built attached to the root ([Building attached](../standardlib/objects.md#building-attached)), and a
component is no exception (`RootedBuildPlan.txt`, finished 2026-12-12):

- A component made with a plain [`OTMalloc`] is held by its window from its `Init` until a parent takes it
  ([`CComponent::AddComponent`] calls [`CWindow::Placed`]), so one built in a local and added later is built attached.
  The window lets go of those still unplaced at the end of each pass, after the input and after the tick
  ([`CWindow::ReleaseUnplaced`]); one removed from its parent ([`CComponent::LetGo`]) is held again until then, so a
  component moved from one parent to another stays attached on the way.
- A component that its holder made attached ([`OTMallocHeld`] into a field, [`OTMallocHeldIn`] into a collection) isn't
  held by its window too, nor a menu let go of by its closing popup ([`CMenuContainer::IsKeptWhenLetGo`]): what owns
  it keeps it.
- Menus are made held by what keeps them: [`CMenuBar::CreateMenu`] makes a bar's menu in its item,
  [`CMenuContainer::AddSubMenu`] a sub menu in its item, [`CComponent::CreateContextMenu`] a context menu in its
  component.  A menu made first and given to [`CMenuBar::AddMenu`] or [`CComponent::SetContextMenu`] still works.
- A theme is held by its window for as long as the window lives ([`CWindow::HoldTheme`]; [`CJewelTheme::CreateDarkTheme`]
  does it).  Held only by the components drawn with it, its nearest way to the root would be the nearest of them, and
  every move of that one would work out again the distances of all in it, its fonts and glyphs among them.
- A dialog, a tool window or an application's window, with no other holder, is made with [`OTMallocHeldByRoot`] and
  removed from the root to close it for good.  A file chooser is held by a field of what shows it while it is shown:
  DRGView's tick object posts the call that shows it ([`CWindow::Post`]) and keeps it in its `mpChooser`.

Holding costs the moves.  A component placed after it was built takes its whole subtree further from the root, and
that subtree's distances are worked out again; before, a window built in locals was attached once, at the end, which
is cheap.  On the HCP65 (DRGView, measured against the commit before the plan with the same compiler) making the
window and painting its first frame went from 346M cycles to 386M; making and painting the file chooser from 400M to
378M, and its next tick and closing from 132M to 78M.  The window's extra 40M stays.  Building from the top down, each
container placed before it is filled, didn't help: 418M.

## Labels

A [`CLabel`] is one line of text in one font, or several ([`CLabel::SetMultiLine`]).  It is a [`CCanvas`], not a
bare component, because the text is drawn by a [`CMapsCanvasDraw`], which draws onto a canvas.  Its required size is
the laid out text's width by the font's line height; a desired size set on an axis wins on that axis
([`CLabel::GetDesiredSize`]).  Line feeds in the text are dropped, unless it is multi-line: then each starts a line,
the label is a line high for each, and it doesn't shorten.  New text ([`CLabel::SetText`]) asks for a paint, and a
layout only if the label's size changed or it shortens; the text it has already does nothing.

The text is always drawn at the label's top left.  A label has no alignment of its own: put it in a
[`CFillContainer`] to centre it or right align it, as every other component is placed.

A label is a transparent canvas ([`CCanvas::SetTransparent`]), so the text is drawn over whatever is behind it.
Transparency is opt-in and canvases are opaque by default, because blending a canvas onto what is behind it is slower
than copying it.  A transparent canvas has an 8 bit opacity channel and keeps its colours multiplied by their
opacity, so only canvases with 8 bit colour channels can be transparent; it is cleared before each draw.  What is
behind a transparent canvas must be drawn again whenever the canvas is, or the translucent edges of its text build up
frame after frame; [Drawing](drawing.md) has how partial redraw keeps to that.

## Buttons

A [`CButton`] is a container of parts, not one canvas drawing itself: a [`CImageBorderContainer`], eight border pieces
cut from [`CButtonImages`], laid out by [`CBorderLayoutHelper`] around a face.  The face is filled with the state's
face colour and holds the content, an icon ([`CIconComponent`]) and a caption ([`CLabel`]):

| Content | Placed |
|---|---|
| Caption only, or icon only | Centred on the face. |
| Icon and caption | The icon on the left in a column the icon's width plus a gap ([`TM_ButtonIconGap`]), the caption left aligned beside it. |

The face needs the content's size plus the padding ([`TM_ButtonPaddingX`], [`TM_ButtonPaddingY`]) and stretches with
the button, so a button is never smaller than its caption but can fill a cell.

[`EButtonLook`] chooses the images from the theme: [`BL_Normal`] is the outlined button, [`BL_Small`] the outlined one
on small tiles without a focus ring (normal if the theme has none), [`BL_Flat`] a toolbar's flat button with only a
rounded block under the pointer.

### States and clicks

A button is in one of four [`EButtonState`]s, chosen in this order: [`BS_Pushed`] while pressed with the pointer over
it, [`BS_MouseOver`] while the pointer is over it (or it is highlighted, [`CButton::SetHighlighted`]),
[`BS_Focussed`] while it has focus, else [`BS_Normal`].  A button that doesn't show being pushed
([`CButton::SetShowsPushed`], a menu bar's) keeps the mouse over look while pressed.

A click is a press and a release both over the button; the release goes to the focussed component wherever the pointer
is, so the button checks the pointer is still over it.  Space and enter click a focussed button.  Losing focus (the
window deactivated, say) ends a press.  A click is an event, not a virtual to override: it calls the button's click
event ([`CButton::GetClickEvent`]), and runs its command if it has one ([`CButton::SetCommand`]) and the command can
run.  A button with a command has the command's caption and keys as its tool tip, "Build (Control+Shift+B)"; one with
a caption shows that tip only if the command has keys.

### Default and cancel buttons

A window can have a default button ([`CWindow::SetDefaultButton`]), clicked by enter, and a cancel button
([`CWindow::SetCancelButton`]), clicked by escape.  [`CFocus`] routes them: enter goes to the focussed component if it
wants it ([`CComponent::WantsEnter`]: a button does, a text field, check box and combo box don't), otherwise to the
default button; escape ([`CIC_ClearSelection`]) first closes any open popups, then clicks the cancel button unless the
focussed component wants escape ([`CComponent::WantsEscape`]).  While a normal button is its window's default it is
drawn with the theme's default images, IntelliJ's blue filled button; small and flat buttons have no default look
because the default images' tile size is the normal one's ([`CWindowTheme::GetDefaultButtonImages`]).

### Button images

[`CButtonImages`] holds each state's border as eight cels and a face colour per state (or one for all).  It is an
object buttons share.  Each state's border comes from a strip of eight square tiles, one tile wide, from the top
down: the top, right, bottom and left edges, then the top left, top right, bottom right and bottom left corners
([`EButtonBorderPiece`] is the order the pieces are laid out in).  Every edge has its outside along its top, so the
right, bottom and left edges are turned clockwise by one, two and three quarters.  The edges are stretched along the
button (a stretching [`CImageCanvasDraw`], [`CImageCanvasDraw::Init`]).

Every cel is a whole tile in size, but its transparent borders are cropped ([`CButtonImages::CropCel`]), so a band
that is empty in some states, such as the focus ring's, keeps its space without its empty pixels being blitted.
The corners are transparent outside their curves, so what is behind a button shows round them.

[`CJewelImageGenerator`] draws the Jewel strips at runtime with [`CImageDraw`] instead of loading them: 8 by 8 tiles
with, from the outside in, a two pixel focus ring (empty unless focussed), a one pixel border and the face, with
corners of radius six, four and three, each layer blended over the last.  It also draws the default (blue), small and
flat button strips (7 by 7 tiles), the check box images, chevrons, the close cross, the pin and the file chooser's
icons, so all of them follow the theme's colours.  It was moved into WindowLib from the button test, and the PNG
strips it replaced were deleted; its pixels matched them to within one level in a few focussed-state pixels.

The first images, from the old WindowLib's labels, are kept as test input: `Input/BlueButton/BlueBorder*.png` in
TestWindowLib, one 8 by 64 strip per state in the same layout, converted from BMP to RGBA PNGs with the pixels outside
each corner's curve transparent and its three anti-aliased curve pixels translucent.
[`TestWindowLib/TestBorderLayoutHelper.cpp`] builds buttons from them with [`CBorderLayoutHelper`] directly, with a
plain blue (115, 151, 255) face; their edges stretch through [`CImageCanvasDraw`]'s stretch option rather than a class
of the test's own.

## Form widgets

[`CImageBorderContainer`] is what a button, a text field and a combo box are made of: a border drawn from
[`CButtonImages`] in one state ([`CImageBorderContainer::SetBorderState`]) around a padded face.  A text field and a
combo box use the outlined images: the focus ring while focussed, the mouse over look while the pointer is over them.
[`CImageBorderContainer::RemoveBorder`] leaves only the face, for a field put where there is no room for a border.

### Text field

A [`CTextField`] is one line of editable text.  The text is kept in a [`CTextDocument`] and edited by a single line
[`CTextEditing`] through the same input actions as a [`CTextArea`] ([`CTextEditingInput`]): moving and selecting by
character and word; home and end; deleting; cut, copy and paste through the window's [`CClipboard`]; select all; and
undo (Control+Z) and redo (Control+Shift+Z), with typing grouped until a pause.  Line breaks pasted or set become
spaces.

The text is a [`CLabel`] over a transparent canvas drawn by [`CTextMarksCanvasDraw`], which draws the selection's
block; the caret's place is kept there too, but the window draws it, blinking, over what it paints
([`CTextField::GetCaretRect`]).  When the text is wider than the field it scrolls sideways to keep the caret in view.
The selection is hidden while the field hasn't focus.  A press places the caret at the nearest gap between
characters, a drag selects from there and a shift press selects from the caret.  The field doesn't want enter, so
enter clicks the dialog's OK.  Its width is a number of the font's average characters ([`CTextField::SetColumns`]),
not its text's, unless a desired width is set.  Its change event is [`CTextField::GetChangeEvent`].

### Check box

A [`CCheckBox`] is a grid of the box (a [`CIconComponent`]) and a caption.  Pressing and releasing over it, or space,
toggles it and calls its change event.  Its box keeps its focus ring while the pointer is over it, so unlike a
button's, focus and the pointer show together: [`ECheckBoxState`] has [`CBS_Normal`], [`CBS_MouseOver`],
[`CBS_Focussed`] and [`CBS_FocussedMouseOver`], and [`CCheckBoxImages`] a cel for each, ticked and not.

A check box or a button can be made one that can't be used ([`CCheckBox::SetEnabled`], [`CButton::SetEnabled`]): its
caption takes the font of a menu's disabled items, nothing toggles or clicks it, and it can't have focus.

### Combo box

A [`CComboBox`] shows the chosen item and a chevron, and opens its list below itself.  The list is a
[`CMenuContainer`] in a popup as wide as the combo box, so it looks like the other menus, with the theme's combo menu
style (a narrower icon column, [`TM_ComboMenuIconWidth`], so the text lines up with the combo box's).  Pressing opens
or closes the list, space opens it, escape closes it, and up and down choose the item before or after while it is
closed.  Choosing another item calls the selection event ([`CComboBox::GetSelectionEvent`]).  It is as wide as its
widest item plus the chevron.  Made narrower, the chevron still shows and the chosen item's text is shortened with an
ellipsis, as IntelliJ's is: its label stretches across its cell and shortens ([`CLabel::SetShortens`]), cutting the
text at a character, leaving off the spaces before the cut and ending with the font's ellipsis, or "..." in a font
without one.

The combo box doesn't listen to its menu: a menu's item click calls [`CComponent::PopupItemClicked`] on the popup's
owner, found before the popup closes.  So nothing has to remove a listener when the combo box goes, which matters
because [`CBaseObject::Free`] must not touch other objects (objects are freed in chunks, and the menu may already be gone).

## Popups

A [`CPopup`] holds one component over everything else in the window: a menu, a combo box's list, a tool tip, an
auto hide flyout.  [`CWindow::OpenPopup`] makes one at a point with an owner; the window's canvas draws popups
after its container, so they are drawn over it and hit before it.  A popup is the size its content wants, moved back
inside the window if it would cross the right or bottom edge.  [`CWindow::ClosePopup`] closes a popup and every popup
opened after it, top down, then tells each owner ([`CComponent::PopupClosed`]).

A press on a popup or its owner leaves the popups open; a press anywhere else closes them
([`CWindow::ClosePopupsOutside`]).  A popup whose owner is large, like a context menu's page, closes on a press on the
owner too ([`CPopup::SetOwnerPressKeepsOpen`]).  A tool tip's popup lets the pointer through to what is under it
([`CPopup::SetPointerPasses`]).

A popup that stays open ([`CPopup::SetStaysOpen`]), like the HCP65 IDE's class diagram moved aside to work beside,
is closed by its maker.  A press outside it closes only the popups opened over it
([`CWindow::CloseClosablePopups`]).  Escape closes it only while the keys are in it
([`CWindow::CloseEscapedPopups`]); from anywhere else Escape closes the other popups, or goes on to what has the keys.

A popup taller than the window doesn't squash its content.  One that scrolls ([`CPopup::SetScrolls`], as every menu
does) has a [`CScrollPane`] between it and its content, so the content keeps its height and scrolls; one with a
maximum height ([`CPopup::SetMaximumHeight`]) scrolls past that.  A popup that keeps its top ([`CPopup::SetKeepsTop`],
a menu bar's menus) is made shorter rather than moved up when there is too little room below it.  Popup corners are
square, as IntelliJ's are on Linux.

## Menus

| Class | Is |
|---|---|
| [`CMenuBar`] | A row of [`CMenuBarItem`] buttons along the top of a window, each opening a menu below it; at most one open at a time. |
| [`CMenuContainer`] | A menu: a [`CListContainer`] of [`CMenuItem`]s and separators, shown in a popup. |
| [`CMenuItem`] | One row: an icon column, the label, the shortcut (right aligned, in the dim font) and a chevron column if it opens a sub menu. |
| [`CMenuStyle`] | How a bar and its menus look, read from the theme as it is made; shared. |
| [`CContextMenu`] | A component's menu opened by the right button, the Menu key or Shift+F10 ([`CComponent::SetContextMenu`]). |

[`CListContainer`], [`CMenuContainer`] and [`CIconComponent`] were once called CList, CMenu and CImageCelCanvas.

The icon and chevron columns are fixed widths ([`TM_MenuIconWidth`], [`TM_MenuChevronWidth`]) whether an item has an
icon or a chevron or not, so the labels of every item line up down the menu, as IntelliJ's do.  Menus look like
IntelliJ's, in a smaller Inter font with rounded highlights.  The row under the pointer is selected and drawn with a
rounded block inset from the menu's sides ([`CRoundedBoxCanvasDraw`], given to the list by
[`CListContainer::SetHighlightDraws`]), which holds an image draw rather than being a subclass of one; separators stop
short of the sides.  The bar's buttons are flat, with a small rounded block under the pointer.  The Jewel values
([`CJewelTheme::SetMetrics`]) copy IntelliJ 2026's: a 32 pixel icon column, a 24 pixel chevron column, radius 4
highlights inset 6 from the menu's sides.

Behaviour, as IntelliJ's:

- Pressing a bar button opens its menu, or closes it; while one is open, moving over another bar button opens that
  one's menu.  Space, enter and down open it with its first item selected.
- An item with a sub menu opens it to its right when the pointer rests on it, when it is clicked, or with right; left
  closes a sub menu and goes back to its parent.  On a bar's menu, left and right with no sub menu open move to the
  neighbouring bar menus.
- Clicking an item, or enter or space, closes every menu it was opened from, then calls the item's own click event
  ([`CMenuItem::GetClickEvent`]), then the item click event of the first menu
  ([`CMenuContainer::GetItemClickEvent`]) and of its bar if it has one.  An item made from a command
  ([`CMenuContainer::AddItem`] with a [`CCommand`]) runs it and shows its keys.
- A disabled item ([`CMenuItem::SetEnabled`]) is drawn in the dim font and can't be selected or clicked; the keys skip
  it.  The opening event ([`CMenuContainer::GetOpeningEvent`]) is called before the menu is laid out, so items can be
  enabled for what can be done now.  During that event only, [`CMenuContainer::GetOpener`] says what the menu is
  opening for: one menu can serve many owners (every tab of a dock group) without holding any of them.
- An item that is on shows it, as IntelliJ's: one with no icon has a tick in its icon column (the theme's
  [`TI_Tick`]), one with an icon keeps it in a rounded frame of [`TC_MenuHover`], the look of a toolbar button whose
  command is on.  An item made from a command is set from [`CCommand::IsChecked`] as its menu opens, as its enabled
  state is; one made by hand is set with [`CMenuItem::SetChecked`].  The frame is drawn under the icon by its image
  draw ([`CImageCanvasDraw::SetBacking`]).  A group of which one is on ticks that one too: there are no radio items.
- An item can carry a number ([`CMenuItem::SetTag`]) so a handler can tell items apart without matching their text.
- A bar too narrow for its buttons cuts the last ones off at its right edge; the buttons keep their sizes (they sit in
  a [`CFlowContainer`] that continues past the edge).
- A menu taller than the window scrolls; a bar's menu stays below the bar, cut to the space there; the wheel over a
  menu closes its open sub menu.

A window's text menu ([`CWindow::SetTextMenu`]) is a context menu of Cut, Copy, Paste and Select All for whichever text
area or field has the keys, each item enabled as that component can do it.

## Dialogs

Dialogs are real native windows, each with its own loop.  [`CWindow::ShowModal`] shows a window as a dialog over its
owner and returns when it stops: the owner (and, if the owner is a floating tool window, the main window and all its
tool windows) is disabled, gets no keys or pointer and isn't ticked, though it is still drawn; the owner's component
input comes to the dialog until it closes, and then focus goes back to the owner.

**A modal dialog is shown from a posted call, never from an input action** (a key, a click, a menu item) **or a
tick.**  There are two reasons:

- The input isn't re-entrant: reading it while it is being read isn't supported.
- Ticks go on while the platform drags the window's frame, when the calls posted to it wait for the drag's end
  ([Backends](backends.md)).  A dialog shown under the platform's loop would run its own loop inside it.

Code that wants a dialog posts the call to the window's next pass ([`CWindow::Post`]), or adds its command posted
([`CCommandSet::AddPosted`], [Input](input.md#commands)).  [`CFileChooser`], for example, posts New Folder, Delete
and "replace the existing file?" to its dialog's window.

[`CWindow::ShowModal`] says in the log when it is called while its owner, a window the owner floats over, or a tool
window of theirs is handling input or ticking, and shows the dialog all the same.  The HCP65 IDE's checks fail on that
line.  A window counts itself as handling input in its input functions, the native input's and a test's or script's
alike ([`CWindow::IsHandlingInput`]), and as ticking in its tick ([`CWindow::IsInTick`]).  A script's tick, a test's
that drives the window as a person would, says so ([`CWindowTick::IsScript`]) and may show dialogs.

| Class | Is |
|---|---|
| [`CDialog`] | A form in IntelliJ's style: a label and an editor per row, dividers with titles between groups, buttons along the bottom on the right.  Or a body of its own ([`CDialog::SetBody`]). |
| [`CForm`] | The form of rows itself, which a dialog, a tab, a settings page or a window can hold. |
| [`CMessageDialog`] | A message, a line per line feed, and buttons to answer it; optionally a list of items under it that scrolls past [`MESSAGE_DIALOG_MAX_ITEMS`] (10). |
| [`CProgressDialog`] | A line saying what is being done, a [`CProgressBar`] and Cancel, for work done on other threads. |
| [`CFileChooser`] | Open and Save, laid out as Swing's JFileChooser in its Metal look, with IntelliJ's toolbar icons. |

[`CDialog`] and [`CFileChooser`] came to WindowLib from the HCP65 tester.

### CForm

A [`CForm`] is a form of rows in IntelliJ's style wherever it is put.  It is a [`CGridContainer`], made with the
window and an [`SDialogLook`] (the theme, and the dim font for divider titles and dim lines), so it needs no dialog: a
settings page's rows and the HCP65 emulator's controllers' list on its main window are forms too.  Before it there was
no form outside [`CDialog`], so the IDE and the emulator wrote its rules again by hand.  [`CFileChooser`] isn't one:
its list, a row that takes the height, and its gaps of 8 would bend it.

- A row is a label and an editor ([`CForm::AddRow`]): the label in the first column as wide as its text and
  [`TM_DialogLabelGap`] (or the width [`CForm::SetLabelWidth`] gives every first label), the editor in the next column
  taking the rest.  A label of "" makes the column no wider, so the editor sits in the editors' column; no label at
  all puts the editor across the form.
- A row may have more pairs ([`CForm::AddPair`]): pair k's gap, label and editor are columns 3k - 1, 3k and 3k + 1,
  the gap [`TM_DialogLabelGap`] with no setting, so each column of labels lines up down the form.  A pair with no
  label is the row's right part, as wide as it wants (Build Configurations' places, Board Configuration's VIA
  breakouts); it can be put on and taken off ([`CForm::RemovePair`]) while the form is shown.  An editor that doesn't
  stretch keeps its width when a pair with a label follows it, so that pair follows it.
- Rows are [`TM_DialogRowGap`] apart, or a gap the form is given ([`CForm::SetRowGap`]; a settings page's is
  [`SETTINGS_PAGE_ROW_GAP`], which [`CSettingsPage::CreateForm`] gives it).  A divider ([`CForm::AddDivider`]) has
  [`TM_DialogDividerGap`] more above it.
- [`CForm::AddTextField`], [`CForm::AddCheckBox`] and [`CForm::AddComboBox`] make the editor; [`CForm::AddText`] is a
  row that is a line of text in the editors' column (an error line), and [`CForm::CreateLabel`] makes a label like the
  form's, for putting somewhere by hand.
- A row can be hidden ([`CForm::HideRow`], [`CForm::ShowRow`]): its parts and the gap above it come out of the grid,
  so it takes no room; shown again, they go back in their cells.  The gap above a row is there only while a shown row
  is above it; hiding the row that has the focus leaves nothing focussed.  A row is a record the form keeps, not a
  component.
- Rows can be in a section that folds away ([`CForm::AddSection`]): those added after it, up to the next section or
  [`CForm::EndSection`].  Its title is a button across the form with a chevron, pointing down while it is open.  A
  click opens or closes it and calls the section event ([`CForm::GetSectionEvent`]); [`CForm::SetSectionOpen`] does it
  without.  Closed, its rows take no room.  A row hidden stays hidden when its section is opened.
- [`CForm::RemoveAllRows`] empties the form, as if it were new (the next row is row 0), for its rows to be made again;
  its label width and row gap stay.
- The gaps are empty, so what the form is on shows through them.

### CDialog

[`CDialog`] is an object holding its window: make it with [`OTMalloc`] and keep it in the root, or in an object that is,
while it is shown.  It draws with an [`SDialogLook`], made once by its owner.  Its rows are a [`CForm`]
([`CDialog::GetForm`]): [`CDialog::AddTextField`], [`CDialog::AddCheckBox`], [`CDialog::AddComboBox`],
[`CDialog::AddEditor`] and [`CDialog::AddDivider`] are the form's.  [`CDialog::SetBody`] puts a body of the dialog's own
in the form's place.  The form's first editor that can take the focus has it when the dialog is shown, unless
[`CDialog::SetFirstEditor`] or the body says otherwise.

A body's owner lays it out itself, from parts made in the dialog's look: a field ([`CDialog::CreateField`]), a table
([`CDialog::CreateTable`]), a list ([`CDialog::CreateList`]) and the pane that scrolls it
([`CDialog::CreateListPane`]), and a button kept at its cell's left ([`CDialog::CreateButton`]).  A list's selected and
hovered rows are drawn in rounded boxes as wide as the list, or narrower by the inset [`CDialog::CreateList`] is given.
The layouts every list dialog has are made for it too.  [`CDialog::CreateButtonRow`] is a row of two to four buttons,
kept on the row's left.  [`CDialog::CreateAboveButtons`] puts a list or a table over such a row and gives it the height
left.  [`CDialog::CreateAtTop`] keeps a form at the top of the space beside a list.

OK is the default button, Cancel the cancel button.  [`CDialog::SetOKCaption`] renames OK (Open, Refactor), which still
closes the dialog as OK; with NULL there is no OK and no default button, so only what the dialog waits for closes it
([`CDialog::Close`]).  [`CDialog::SetCancelCaption`] renames Cancel, and with NULL there is no Cancel and escape clicks
OK, as in a dialog that only tells something.  [`CDialog::AddExtraButton`] puts a button before OK (Don't Save).
[`CDialog::SetOKEnabled`] and [`CDialog::SetExtraEnabled`] disable a button that can't be used as things are.  The
buttons are at least [`TM_DialogButtonWidth`] wide, wider if a caption needs it.  An approver
([`CDialog::SetApprover`]) can keep OK from closing the dialog, as the file chooser opens a folder typed into it
instead.  [`CDialog::GetClicked`] says which button closed it ("OK" whatever OK's caption).

[`CDialog::Show`] sizes the dialog to its rows (or body) and buttons, no narrower than [`TM_DialogMinWidth`]; the
other overloads take a width, or a width and height.  A dialog can't be resized unless
[`CDialog::SetResizable`] gives it a minimum size.  A shown dialog can be laid out anew: its rows changed (or the form
emptied and made again), then [`CDialog::Fit`] makes it the size [`CDialog::Show`] would give it now, centred where it
was and kept on the screen ([`CWindow::ResizeDialog`]); [`CDialog::Fit(int32)`] keeps a width, for a dialog shown
wider than its rows need.  The HCP65 emulator's Board Configuration dialog does this when another mainboard is
chosen.  Before the dialog is shown [`CDialog::Fit`] does nothing.  In a dialog, tab and shift tab move the focus
round the components that can take it.

A dialog runs its own tick ([`CDialogTick`]); its ticker ([`CDialog::SetTicker`]) is called each tick, outside the
dialog's input, to follow what the dialog waits for.  A dialog shown over it is posted to its window, as from any
tick.

A look made by [`SDialogLook::Init`] has no watcher.  One with a [`CDialogWatcher`] has it told of each dialog made
with the look: [`CDialog::Show`] calls its `WatchDialog` just before the dialog is shown and its `StopWatchingDialog`
once it has closed, so a dialog shown over another comes between the other's two calls.  The HCP65 IDE's script is
its look's watcher, and answers and snapshots the dialogs for its checks; no other program has one.  A dialog is
watched wherever it is made, the keymap page's Add Shortcut and the key giver's question as much as an
application's own.

The watcher is the look's because every dialog already has a look, so every dialog is watched and stopped watching.
Before, the IDE's features each told its script of the dialog they were about to show, 45 of them, and stopped it in
27.  The look has [`SDialogLook::Init`], so a program that fills one in can't leave the watcher unset.

### Message and progress dialogs

[`CMessageDialog`] starts with OK and Cancel; its dialog ([`CMessageDialog::GetDialog`]) renames or removes them and
adds the extra button, as the IDE's Save, Don't Save and Cancel.  It sizes itself to its message, items and buttons.

[`CProgressDialog`] has Cancel and no OK.  While it is shown it calls its ticker ([`CProgressDialog::SetTicker`])
every [`PROGRESS_DIALOG_TICK_MS`] (15) milliseconds, asking for the next tick each time (a window only promises one);
the ticker reads how the work is going on its threads, calls [`CProgressDialog::SetText`] and
[`CProgressDialog::SetProgress`], and calls [`CProgressDialog::Finish`] once the work is done.
[`CProgressDialog::Show`] is true if the work finished and false if Cancel, escape or the close button closed it
first; stopping the work is then the caller's.  LogiCim's KiCad import was its first user.

### File chooser

[`CFileChooser`] has, from the top:

- Look In (Save In when saving), with every drive and the folders down to the one shown;
- a toolbar: Back, Up One Level, Home, Desktop, New Folder, Delete, Refresh and a Show Hidden toggle, each with a tool tip.
  Home and Desktop are there only where [`CFileUtil::HomeDirectory`] and [`CFileUtil::DesktopDirectory`] find one, so
  not on the 65.  The buttons run commands, so on a screen as narrow as the HCP65's those that don't fit are in the
  toolbar's more menu;
- the folder's folders, then its files;
- File Name and Files of Type along the bottom.  The types ([`SFileChooserType`]) are the caller's array, which must
  outlast the chooser.

Selecting a file puts its name in File Name.  A double click or enter opens a folder or chooses a file.  Backspace
goes up a folder, unless File Name has the keys.  Open on a name that is a folder opens the folder, as JFileChooser
does.  Saving adds the chosen type's extension to a name without it, and asks before replacing a file.
[`CFileChooser::SetChoosesFolder`] makes it choose a folder instead.

Back ([`CFileChooser::GoBack`]) shows the folder shown before, passing over one that has since gone.  Up One Level
([`CFileChooser::GoUp`]) opens the folder this one is in.  Both select the folder come from, if it is listed.

Its icons are the theme's, drawn by [`CJewelImageGenerator::CreateFolder`] and the like.  The list's folder and file
icons are the caller's; a caller with no others gives the theme's [`TI_Folder`] and [`TI_File`].

[`TestWindowLib/TestFileChooser.cpp`] drives the chooser's handlers directly; [`TestWindowLib/TestDialog.cpp`] shows
dialogs, message and progress dialogs for real from a test window's tick.

## Toolbars and status bars

Toolbars, status bars and tool tips are WindowLib's, shared by LogiCim and the IDE.

Toolbars and status bars are both [`CBarContainer`]s: components in a row (or a column) in the order they are
appended, each its own size and centred across the bar.  [`CBarContainer::AddStretch`] takes the space left over, so
what is appended after it goes to the far end; without one the space is after the last component.  An end gap stays
after the last component (a filler that moves along as components are appended).  Components go in with
[`CBarContainer::Append`]; the grid's [`CGridContainer::AddComponent`] with one argument deliberately fails, since a
grid needs a cell.

A [`CToolbar`] is a row, or a vertical stripe like IntelliJ's tool window bars, of command buttons
([`CToolbar::AddCommand`]: a flat button with the command's icon, or its caption if it has none) and any other
components, with separator lines.  A command's button runs it and has its caption and keys as its tool tip.
[`CToolbar::Refresh`], called by whoever knows a command changed and after each click of one of its buttons, shows a
command that is on (one with a checked state) highlighted, and one that can't run with its disabled icon if it was
given one.  Its sizes are the [`TM_ToolbarThickness`], [`TM_ToolbarInset`], [`TM_ToolbarSeparatorSpace`] and
[`TM_ToolbarSeparatorLength`] metrics.

A toolbar too short for its buttons overflows as IntelliJ's do.  The buttons keep their size: those that fit stay,
and a more button goes right after them ([`CToolbar::GetMoreButton`]).  It is a double chevron: the theme's
[`TI_MoreDown`] on a vertical toolbar, [`TI_MoreRight`] on a row.

Clicking the more button opens a menu of the hidden buttons' commands ([`CToolbar::GetMoreMenu`]), below the button,
or to its right on a vertical toolbar.  A hidden separator between two hidden commands is a separator in the menu.
The menu's items run their commands and then refresh the toolbar.  They show which of their commands are on, as
every menu's do.  When the toolbar is long enough again, the buttons come back and the more button goes.

The bar does this through [`CBarContainer::SetOverflow`].  It records every appended item
([`CBarContainer::NumItems`], [`CBarContainer::GetItem`]).  It lays out as many as fit with the overflow component
and the end gap ([`CBarContainer::NumShown`]), and asks only for the overflow component's length.  A bar with no
overflow component shrinks every cell in proportion, as a grid does.

A [`CStatusBar`] runs along the bottom of a window as IntelliJ's: fields of text ([`CStatusBar::AddField`], a width in
pixels or -1 for as wide as its text), separator lines a field gap either side ([`CStatusBar::AddSeparator`]), and
the message field ([`CStatusBar::AddMessageField`]), the stretch.  [`CStatusBar::ShowMessage`] shows a message for
a time from now; it asks the window for a tick at the end, and the application's tick calls
[`CStatusBar::UpdateMessage`], which clears it.  Times are passed in, so tests can drive them.  Its sizes are
[`TM_StatusBarHeight`], [`TM_StatusFieldGap`] and [`TM_StatusSeparatorLength`].

## Tool tips

A window shows no tool tips until it is given a [`CToolTips`] ([`CWindow::SetToolTips`]).  When the pointer rests
[`TOOL_TIPS_DELAY`] (700) milliseconds on a component with a tip ([`CComponent::SetToolTip`], or an override of
[`CComponent::GetToolTip`] as [`CButton`]'s), or on one whose nearest parent has one, the tip shows under the pointer
([`TM_ToolTipOffset`]) in a popup the pointer passes through, a line for each of its line feeds.  It goes when the
pointer leaves the component, or when the component's tip changes as the pointer moves over it (a code editor's
annotations each have their own), and the new one is waited for as another component's would be.  A press, a key or
the wheel takes it away until the pointer moves onto another component or another tip.  A component removed from the
window is forgotten ([`CFocus::Forget`] passes it on).  Times are passed in, as for the caret's blink, so the tests
drive them ([`TestWindowLib/TestToolTips.cpp`]).

## More components

| Class | Is |
|---|---|
| [`CListContainer`] | Rows one of which is selected; what menus, combo boxes and lists are made of.  With [`CListContainer::SetMultiSelect`] several can be ([`CListContainer::IsRowSelected`]), Shift and Control with keys and pointer as a list box's, all drawn by one canvas under the rows (so components added later can't go under them). |
| [`CTreeContainer`] | A tree of rows, optionally with columns after the names.  Right opens the selected node and Left closes it; \* opens every closed node in view by one level ([`CTreeContainer::ExpandLevel`]), unless a row is being found by typing, when it is typed.  A node can have a check box ([`CTreeContainer::SetNodeChecked`]); with nested checks ([`CTreeContainer::SetChecksNested`]) one stands for the boxes under it, partly ticked while only some of them are, and ticking it ticks them all, as a Commit window's groups of files do.  A node's name can be struck through ([`CTreeContainer::SetNodeStruck`]): a line across each part in that part's font's colour ([`CFont::GetColour`]), as IntelliJ strikes out a usage excluded from its results.  The first time a node's row is made the tree's showing event ([`CTreeContainer::GetShowingEvent`]) is called, so its owner can give it its parts then ([`CTreeContainer::ClearNodeRanges`]), only for the nodes seen.  A node can have a check box between its chevron and its icon ([`CTreeContainer::SetNodeChecked`]), as Visual Studio's Breakpoints window has: a press on the box, or space on the selected node, ticks or clears it and calls the checked event ([`CTreeContainer::GetCheckedEvent`]); setting it from code doesn't.  A cell can be a check box too ([`CTreeContainer::SetCellChecked`]).  With several selected the selection is the nodes', kept under a closed one.  Rows can be dragged onto one another ([`CTreeContainer::SetRowsDraggable`]). |
| [`CTreeRowDraw`] | What a tree's owner draws in its rows before each node's icon and name ([`CTreeContainer::SetRowDraw`]), as the IDE's git log draws its lines from commit to commit. |
| [`CTreeTable`] | A tree whose rows have columns under captions, as Visual Studio's Locals and Watch.  The last column has what the others leave of its width, or the names' does ([`CTreeTable::SetNamesStretch`]). |
| [`CTable`] | Captions over a scrolling list of rows of cells.  A column with no weight is as wide as its widest cell.  It can scroll sideways, and a cell can be marked: shown as other text in another font, while its own is still what is edited. |
| [`CTabbedContainer`] | Pages under tabs, with a tab side, an overflow menu and tabs that can be dragged off (see [Docking](docking.md)). |
| [`CNumberField`] | A number that is dragged sideways, or clicked to type it.  It may have a range ([`CNumberField::SetRange`]), which a drag across it covers, or only a least value ([`CNumberField::SetMinimum`]), as a length has. |
| [`CCompletionField`] | A text field offering completions in a list under it. |
| [`CKeyCaptureField`] | A field showing the keys pressed in it, for a keymap. |
| [`CColourField`] | A colour chosen by its numbers: red, green, blue, hue, saturation, value and hex. |
| [`CProgressBar`] | A thin bar filling from the left. |
| [`CBusyBar`] | A thin bar with a part of it going from side to side, for work that can't say how far it is.  What shows it moves it from the window's ticks ([`CBusyBar::Advance`]). |
| [`CTagLabel`] | A word or two on a small rounded block of colour, with a gap after it, for a [`CFlowContainer`] of them. |
| [`CChooserPopup`] | A popup list to choose one of, filtered as you type, as IntelliJ's usages popup.  A driven one ([`CChooserPopup::SetDriven`]) leaves the keys with what opened it, which filters it, moves through it and chooses, and can add items while it is open ([`CChooserPopup::ItemsChanged`]): the IDE's code completion.  An item can have a menu, opened beside its row ([`CChooserPopup::SetItemMenu`]): the IDE's branches. |
| [`CInfoPopup`] | A few lines of text by something in the window, as a parameter hint.  It takes no keys and the pointer passes through it; with a maximum height ([`CInfoPopup::SetMaximumHeight`]) more text scrolls ([`CInfoPopup::Scroll`], [`CInfoPopup::ScrollPages`]), and taking the pointer ([`CInfoPopup::SetTakesPointer`]) the wheel scrolls it and a press on it calls its press event with the character pressed. |
| [`CPromptPopup`] | A popup asking for one line of text, as Go to Line. |
| [`CGoToDialog`], [`CFindInFilesDialog`], [`CPasteHistoryDialog`], [`CSettingsDialog`] | IntelliJ's Go to, Find in Files, Paste from History and Settings dialogs. |

## Not done

- [`CButton`] has no disabled state.  A toolbar shows a command that can't run with its disabled icon, if it was given
  one, but a dialog's buttons and icon-less tool buttons can't be greyed.
- A menu can't be opened by pressing on a bar button, dragging to an item and releasing there.
- The HCP65 emulator, tester and WindowInputTester have no toolbars or status bars.
