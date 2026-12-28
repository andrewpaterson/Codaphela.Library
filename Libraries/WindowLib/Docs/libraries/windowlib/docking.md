# Docking

WindowLib has Visual Studio's docking: movable, sizable panes that can be tabs in a group, split beside other groups,
floated in windows of their own, collapsed to tabs on the main window's edges, or hidden, and dragged between all of
these with docking guides showing where they would go.  The layout is written to and read from an XML file.  It looks
like IntelliJ IDEA's Islands theme.  The HCP65 IDE and LogiCim use it: their tool windows and editors are panes.

The plan this was built from, `Docking.txt`, is in the history up to commit 7ec3c7d5d.

## Words

| Word | Means |
|---|---|
| Pane | One dockable thing ([`CDockPane`]): a component (its content), an ID unique in the manager, a title and an icon.  A tool pane ([`DPK_Tool`]: Solution Explorer, Build) or a document pane ([`DPK_Document`]: an editor's file, a diff). |
| Group | Panes shown as tabs, one at a time ([`CDockGroup`]).  A tool group has a title bar and its tabs along the bottom, none while it holds one pane; a document group has its tabs along the top and no title bar. |
| Split | Two or more nodes side by side or one above the other, with a sash between each pair ([`CDockSplit`]). |
| Document well | The one place documents live in the main window ([`CDocumentWell`]), with its own tree of splits and document groups.  Tool panes dock around it.  It is always there, even empty. |
| Dock area | The root of one window's tree ([`CDockArea`]) and, in the main window, the four auto hide strips. |
| Floating | A pane or a whole group in a window of its own ([`CDockFloatingWindow`]), which holds a dock area of its own, so panes can be docked together in it. |
| Auto hide | A pane collapsed to a tab on one of the main window's edges ([`CAutoHideStrip`]); resting on or pressing the tab slides it out ([`CAutoHideFlyout`]). |
| Hidden | A closed tool pane.  It keeps where it was and how, so showing it again puts it back: docked, floating or auto hidden. |

[`EDockPaneState`] is a pane's state: [`DPS_Docked`], [`DPS_Floating`], [`DPS_AutoHidden`], [`DPS_Hidden`].

## Using it

An application keeps one [`CDockManager`] (it is an object, held from the root), puts its dock area
([`CDockManager::GetArea`]) in its window, under its menu bar and toolbar say, adds its panes and listens for what
happens to them:

```{.cpp .no-check}
pManager = OTMalloc<CDockManager>(pWindow, pTheme, pTurnedFont);
sPlace.BesideWell(DS_Left, 300);
pManager->AddPane("SolutionExplorer", "Solution Explorer", pIcon, pTree, DPK_Tool, &sPlace);
pManager->SetListener(&cListener);
pManager->LoadLayout("Project.layout.user");
```

[`CDockManager::AddPane`] takes the pane's default place ([`SDockPlace`]): beside the document well on a side with a
size ([`SDockPlace::BesideWell`]), in the group of another pane ([`SDockPlace::WithPane`]), beside another pane's group on a side
([`SDockPlace::BesidePane`]), in the well
([`SDockPlace::InWell`], documents only) or hidden.  The turned font, made with [`FT_Clockwise`], writes the left and right auto hide
tabs top to bottom ([`CTurnedLabel`]); without one they are upright.

Everything that moves panes goes through the manager, so the panes' menus, title bars, tabs, drags, the layout file
and the application all do the same things:

| Call | Does |
|---|---|
| [`CDockManager::Show`] | Puts the pane back where it was (docked, slid out, or its floating window raised) and selects its tab. |
| [`CDockManager::Activate`] | Shows it and gives it the keys. |
| [`CDockManager::Hide`] | Hides a tool; it remembers where it was.  A document is closed. |
| [`CDockManager::Close`] | Closes a document if the listener lets it, or hides a tool. |
| [`CDockManager::CloseMultiple`] | IntelliJ's Close All, Close Others, Close Unmodified, Close Tabs to the Left and Right. |
| [`CDockManager::Float`], [`CDockManager::FloatGroup`] | Floats a pane, or a whole group, where it last floated. |
| [`CDockManager::Dock`] | Docks a pane back where it was. |
| [`CDockManager::AutoHide`], [`CDockManager::AutoHideGroup`] | Collapses a pane, or a group, to the edge of the main area nearest its group. |
| [`CDockManager::DockPaneAt`] | Docks at a target ([`SDockTarget`]): an area's edge, beside or into a group, beside or into the well.  A tool at a target in the well is refused and stays where it was. |
| [`CDockManager::SetLocked`], [`CDockManager::SetGroupLocked`] | Locks a pane, or a group's panes, in their places: pulls and double clicks don't undock them ([Locking](#locking)). |
| [`CDockManager::SaveLayout`], [`CDockManager::LoadLayout`] | Writes and reads the layout file. |
| [`CDockManager::ResetLayout`] | Every pane back to its default place; floating windows close. |

The listener ([`CDockManagerListener`]) hears that a document is about to close (and can keep it, for unsaved
changes), that a pane closed, that the active pane or the document in front changed and that the layout changed (to
save it later).  It is asked whether a document is modified (for Close Unmodified), and to make a pane that a layout
names but that isn't added ([`CDockManagerListener::CreatePane`]).

## Inside

[`CDockManager`] is a facade.  What docking shares is in a [`CDockState`] the manager holds: the main window, the dock
area and its well, every pane, the floating windows, the next group ID, the listener, and the parts that do the work:

| Part | Does |
|---|---|
| [`CDockTree`] | Edits the trees: docks a node at a target or beside another, takes one out, and keeps them tidy. |
| [`CDockRestorer`] | Records where a docked pane was as it leaves and puts it back there. |
| [`CDockMover`] | Moves panes and groups between docked, floating and auto hidden; makes and places floating windows. |
| [`CDockFocus`] | Keeps the active pane and document, following the focus, and opens and closes the flyout. |
| [`CDockDrag`] | Drags, with [`CDockGuides`] and [`CDockDragTracker`]. |
| [`CDockLayoutWriter`], [`CDockLayoutReader`] | The layout file. |

The parts hold the state, not each other, and there are no friend classes.  A pane keeps its own place: its state,
group, default place, restore record, floating rectangle and auto hide side and size.

A pane's content is a child of whichever group, flyout or floating window shows it; it is never in two places.  When
a pane moves to another window its content moves with [`CComponent::MoveToWindow`], which also moves what the content
points to that belongs to the old window but isn't in its tree (pages of tabs not shown, menus, scroll bars).  A
component's context menu is held by its [`CContextMenu`], which isn't a component, so the walk doesn't reach it: the
menu moves to its component's window when it opens instead ([`CContextMenu::Open`]), which also serves one menu shared
by components in several windows.

### Trees and sizes

A dock area's root is a node ([`CDockNode`]): a split, a group or the document well.  A node's dock
size is what it wants along its parent split, in pixels.  In a split holding the document well, the
node with the well takes whatever the others leave, so when the main window grows or shrinks the
tool groups keep their sizes and the documents get the change.  In a split without the well every
node shares the space by its size, one without a size (it was split before it was ever laid out)
taking what the others leave.  No node is made smaller than [`DOCK_MINIMUM_SIZE`] (40) while there
is room.

A split is never left with one node (it is replaced by that node) nor holds a split of its own direction (that is
merged into it); [`CDockTree::Tidy`] keeps them so after every edit, and the layout reader does the same as it reads.

Sashes resize live, rather than with a bar that resizes on release as Visual Studio's does: each pointer move lays
the tree out again, which is cheap because layout is cached.  A sash moves the space between its two neighbours
only, and every node's dock size becomes its laid out size, so the others don't move.

### Groups and tabs

A group reuses [`CTabbedContainer`], which has what docking needed: tabs along the bottom
([`CTabbedContainer::SetTabSide`]), no tab strip while there is one tab, a drag event when a tab is pulled a few
pixels, a close request event the group answers, and an overflow menu.  Tabs that don't fit a document group's bar go
to the overflow menu, and a selected tab that doesn't fit moves to the front.  The group maps panes to tabs by page,
because the tabbed container moves tabs itself.

A tool group's [`CDockTitleBar`] shows the selected pane's title, highlighted while the active pane is in the group,
and four buttons: the padlock ([Locking](#locking)), the window position menu's chevron, the pin (auto hide) and the
close cross (hide).  The title is shortened with an ellipsis rather than drawn over the buttons in a narrow group.  A
document group has its padlock at its tab bar's right instead.

The window position menu ([`EDockMenuItem`]) has Float, Dock, Auto Hide and Hide for a tool; Float, Dock, Close and
the Close Multiple sub menu for a document.  The same menu is every tab's context menu.  A group has one menu for its
documents' tabs and one for its tools' (a floating document group can hold tools); the pane it acts on is
the menu's opener ([`CMenuContainer::GetOpener`]), valid only while the menu opens, so the menu holds no tab alive.
Items are told apart by tag, not text.  [`CDockManagerListener::DocumentMenuCreated`] lets the application add its own items
to the documents' menu.

Titles and icons follow the pane ([`CDockPane::SetTitle`]), so a renamed file's tab and title change with it.

### Activation and keys

Clicking in a pane, or focusing a component in it, makes it the active pane ([`CDockManager::WatchFocus`] follows the
focus in the manager's windows).  The active tool group's title bar is highlighted (IntelliJ blue in the Jewel
theme, [`TC_DockActiveTitleBar`]) and the active document's tab is drawn selected.  Shift+Escape
([`CIC_HideToolWindow`]) hides the active tool and Control+F4 ([`CIC_CloseDocument`]) closes the active document; the
dock area and the flyout take them.

### Dragging

A tab or title bar pulled [`DOCK_DRAG_DISTANCE`] (6) pixels floats what it pulls straight away, as Visual Studio does,
and every drag is then of a floating window ([`CDockManager::BeginPaneDrag`], [`CDockManager::BeginGroupDrag`],
[`CDockManager::BeginFloatingDrag`]).  A [`CDockDragTracker`], outside any window's tree, takes the rest of the drag
from the tab or title bar that started it ([`CFocus::HandOverDrag`]), so the drag survives the tab being taken off its
group.  The window follows the pointer, held where it was grabbed, and the window under the pointer shows its guides:

- an edge marker in the middle of each of the dock area's edges, to dock along that whole edge;
- a compass over the group under the pointer: its centre tabs into the group, its arrows dock beside it;
- over the document well a second ring of arrows: the inner ones split the document group, the outer ones dock beside
  the whole well;
- a group's title bar and tabs are its centre guide too;
- a translucent preview ([`TC_DockPreview`]) of where the guide under the pointer would put what is dragged, at the
  size it would have.

A document can only go into the document well, or float: over tool groups its compass has no targets.  A tool never
goes into the well, as in IntelliJ: over the well, or a group in it, its only guides dock it beside the whole well
([`CDockGuides::AddCompassFor`]).  A tool in the well would take the well's space once its last document closed, and
the next document opened would join it.  Anywhere else a tool can go.  Dropping on a guide docks there; dropping anywhere else leaves the window floating where it is.  Holding
Control keeps the guides away, to float over a dock area without docking.  Escape puts a torn off pane back where it
was.  Double clicking a docked group's title bar or a document tab floats it; double clicking a floating window's title
docks it back where it was last docked ([`CDockManager::DockFloating`]).

The guides are drawn in the dock area's window, which the floating window being dragged would cover.  So while guides
show, the dragged window shrinks to its title, [`DOCK_DRAG_SMALL_WIDTH`] (200) wide, beside the pointer, and has its
size back when it is away from them or let go there.  The other ways were a translucent dragged window, which needs a
compositor on Linux, and guides in top-level windows of their own.  The guides are drawn in code
([`CDockGuides::DrawGuides`]) in the theme's [`TC_DockGuide`] colours, at the sizes of the [`TM_DockGuideSize`]
metrics.

### Locking

A sash is only [`TM_DockSashSize`] (5) pixels wide, and the title bar or tab bar of the group beside it starts where
it ends, so a press meant for the sash can land there and pull a pane off.  A padlock locks a group's panes in their
places to stop that ([`CDockPane::SetLocked`]):

- a tool group's is on its title bar, before the window position menu's chevron
  ([`CDockGroup::LockButtonPressed`]);
- a document group's is at its tab bar's right, before the overflow chevron ([`CDockGroup::TabLockPressed`],
  [`CTabbedContainer::SetBarEnd`]), and locks its documents and any tools among them.

While a pane is docked and locked:

- pulling its tab doesn't float it, nor does double clicking the tab;
- pulling or double clicking its group's title bar doesn't float the group, if any of the group's panes is locked.

What is chosen on purpose still moves a locked pane: the window position menu's Float and Auto Hide, the pin, and the manager's calls.  Closing a document or hiding a tool isn't stopped either.  A locked pane
keeps its lock wherever it goes; floating or auto hidden it can be moved as any other, and docked again it is held
again.

The padlock is closed while any of the group's panes is locked; pressing it then unlocks them all, and otherwise locks
them all.  A pane put in a locked group is locked with it, so a file opened among locked documents, or a tool docked
into a locked group, is held as the others are; an empty group has no lock to pass on.  A pane is locked per pane, not
per group, because groups are made and taken apart as panes move, while a pane's lock is kept in the layout file
([`CDockLayoutWriter::WriteRestore`], `Locked="true"`).  The groups a layout makes don't pass a lock on
([`CDockState::IsReadingLayout`]): each pane has the lock the file gives it.  Panes start unlocked.

### Floating windows

A floating window is a tool window ([`CWindow::ShowOwned`]): it stays over the main window, has no task bar button,
closes with it, and is run by the main window's loop.  It has no platform frame: WindowLib draws its border, which
resizes it ([`CDockEdge`], with the pointer's resize shapes), and, unless it holds a single tool group whose title bar
does the job, a title bar that moves it, docks it back on a double click and closes it.  A frame moved by the window
manager would be a drag WindowLib never sees, so it couldn't show the guides; drawing the frame works the same on X11
and Windows.

The main window's component input follows whichever of its windows is active ([`CWindow::ClaimInput`]).  A dialog
shown over a floating window disables the main window and all its tool windows.

A floating window is made at the screen rectangle its pane last floated at, or where its group was, the size it had
docked, and kept on the screen when the screen's area is known ([`CDockMover::KeepOnScreen`]).

### Auto hide

[`CDockManager::AutoHide`] takes a pane, or with [`CDockManager::AutoHideGroup`] a whole group, to the strip on the
main area's edge nearest its group (a group touching two edges goes to the one it runs along).  A strip shows while it
has tabs.  Resting the pointer on a tab or pressing it slides the pane out over the dock area as a flyout: a popup with
a title bar (pin and close) and an edge on its inner side that resizes it.  The flyout slides back when the keys go
somewhere outside it or there is a press outside it.  The pin docks it back.

### Restoring

When a docked pane leaves its group, to float, to auto hide or to be hidden, it records ([`SDockRestore`]):

1. the group's ID and its tab's index (every group has an ID unique in the manager, written to the file);
2. a neighbour: another pane in that group, or failing that a pane beside the group, and the side;
3. its default place.

Putting it back tries them in order: the group if it still exists; else beside or with the neighbour, if the
neighbour is docked; else, if the neighbour isn't docked either, where the neighbour would go back to, followed up to
[`DOCK_RESTORE_DEPTH`] (4) neighbours; else the default place.  A pane beside the document well records the well as its
neighbour ([`DOCK_WELL_NEIGHBOUR`]), and one beside a node holding the well and more records that
([`DOCK_AROUND_WELL_NEIGHBOUR`]); restoring climbs from the neighbour to the node in a split of the same direction and
docks beside that ([`CDockTree::ClimbToSplit`]).  A floating group docked back gives up its own ID so its panes go
back to their group, rather than each making one.

A pane beside a group that is hidden too takes the group's whole place, and the group's panes then go back beside it,
as large as they were ([`CDockRestorer::RestoreBesideHidden`]).  So two panes one over the other, both hidden, are as
they were once both are shown, whichever is first.

A pane being hidden also records what it was ([`CDockRestorer::RecordState`]): docked, floating, or auto hidden.  A
floating one records its window's rectangle and another pane of that window as its floating neighbour.  Showing a
hidden pane ([`CDockManager::Show`]) puts it back so ([`CDockRestorer::Reopen`]): docked as above; floating, as a tab
of its floating neighbour's group if that pane is floating, else in a window of its own at its rectangle; or on its
auto hide edge's strip, slid out, as IntelliJ IDEA's tool windows keep their mode.  Panes of one floating window,
hidden and shown again, share one window again.  Dock always docks.

## Layout file

The layout is XML, written with [`CXMLWriter`] and read through [`CXMLFile`] and [`CMarkupTag`], as Visual Studio keeps
a project's per user settings beside it.  The application chooses the file; the HCP65 IDE keeps
`<workspace>.layout.user` beside its workspace file (or solution or project), never committed.  A layout isn't kept
with [`CObject`] Save and Load: the UI's objects are transient and never saved
([Components and containers](index.md#components-and-containers)).

```xml
<DockLayout Version="1" NextGroup="6">
  <MainWindow X="40" Y="30" Width="1600" Height="1000">
    <Split Direction="Horizontal">
      <Group ID="1" Kind="Tool" Size="300" Selected="SolutionExplorer">
        <Pane ID="SolutionExplorer"/>
      </Group>
      <DocumentWell>
        <Group ID="2" Kind="Document" Selected="Document:Main.cpp">
          <Pane ID="Document:Main.cpp"/>
        </Group>
      </DocumentWell>
    </Split>
    <AutoHide Side="Right">
      <Pane ID="Claude"/>
    </AutoHide>
  </MainWindow>
  <FloatingWindow X="1700" Y="100" Width="400" Height="600">
    <Group ID="5" Kind="Tool" Selected="Registers">
      <Pane ID="Registers"/>
    </Group>
  </FloatingWindow>
  <Panes>
    <Pane ID="Output" State="Hidden" RestoreGroup="1" RestoreIndex="1" RestoreNeighbour="SolutionExplorer"
          RestoreSide="Centre"/>
  </Panes>
</DockLayout>
```

It has only layout:

- windows, splits, sizes and groups;
- which panes are where, and which are selected;
- auto hidden panes;
- in `<Panes>`, every pane's state, where it goes back to, where it last floated, and its auto hide edge and size.  A
  hidden pane's `RestoreState` is what it was when it was hidden (`Floating` or `AutoHidden`, left out for docked),
  and its `RestoreFloatNeighbour` a pane of the floating window it was in.  `Locked="true"` is a locked pane.

A node's size is its dock size along its parent split, left out when 0.  Positions are screen pixels of client areas.
The comment at the top of [`DockLayoutFile.cpp`] is the format's reference.

It has no pane's contents (an editor's caret, a tree's expansion).  An application that wants those writes them
itself, or adds tags of its own at the end of `<DockLayout>`.  The listener's
[`CDockManagerListener::LayoutWriting`] writes them, and [`CDockManagerListener::LayoutRead`] is given the root after
a layout is read and placed.  [`WriteDockRestore`] and [`ReadDockRestore`] write and read a restore place as a pane's
attributes, for an application that keeps its own.

Panes are named by ID.  Reading one that isn't added asks the listener to make it (the IDE opens the file for
`Document:<path>`), so documents are in the layout file and reopened by the application, as Visual Studio reopens a
solution's files.  If the listener doesn't, the pane is dropped and the layout around it closes up.  Panes added
but not in the file go to their default places.  A tool the file puts in the well, from a layout saved when tools
could dock there, is left out of it and goes back where it remembers being around it, or to its default place
([`CDockLayoutReader::ReadGroupPanes`]).

A file that doesn't read, or is of a later version than the reader knows, changes nothing, and the reader returns
false.  The main window's rectangle is applied whether the layout is read before the window is shown or after (a
solution opened in a window already shown).  The main window and the floating windows are kept on the screen when
its area is known.

## Corner panes

A [`CCornerContainer`] is for a window with one thing filling it and a few small ones over it, such as a game's view
with its map.  It needs no [`CDockManager`]:

```{.cpp .no-check}
pCorners = OTMalloc<CCornerContainer>(pWindow, pTheme, pView);
pMapPane = OTMalloc<CCornerPane>(pWindow, pTheme, "Map", pMap, false);
pMapPane->SetContentSize(208, 192);
pCorners->AddPane(pMapPane, CRN_BottomRight);
pWindow->SetContainer(pCorners);
```

A [`CCornerPane`] has a frame, a [`CDockTitleBar`] with a close cross if it's asked for, and its content.  Each corner
([`EPaneCorner`]) has a row of them, from the corner along the top or the bottom, [`TM_DockIslandMargin`] from the edges
and from one another:

- Pulling its title moves it with the pointer, with a preview ([`TC_DockPreview`]) of where it would go.  Over another
  pane's left or right third that's beside it on that side, and over its middle they change places.  Anywhere else it's
  the corner of the quarter that the pointer's in, or the end of the row that's there.  Letting go puts it there, and
  Escape puts it back.  [`CCornerContainer::MovePaneBeside`], [`CCornerContainer::SwapPanes`] and
  [`CCornerContainer::MovePane`] do the same.
- Its two sides away from the corner, and where they meet, resize it ([`CDockEdge`]), and push the rest of its row along.
- It keeps the size it was given when there isn't room for it, and has it back when there is.  Where the two rows along
  an edge are too wide together the widest panes are narrowed first, so they never overlap.
- The close cross hides it ([`CCornerPane::SetShown`]) and fires [`CCornerPane::GetClosedEvent`].  A hidden pane keeps
  its place in its row, and the others close up meanwhile.

Panes have heights of their own, in a row too, unless they share them ([`CCornerPane::SetSharesHeight`]).  Those that do are
as high as one another along the top, and along the bottom, from both its corners.  The two edges' heights are separate, so
resizing one at the bottom leaves those at the top alone.  One that's moved to the other edge gets the height that's shared
there, which the preview shows, or keeps its own if none there shares.

[`CCornerContainer::GetMovedEvent`] and [`CCornerPane::GetResizedEvent`] tell the application of what the user did.
Where the panes are isn't kept from one run to the next.

[`CDockDragTracker`] serves both kinds of drag: it tells a [`CDockDragOwner`], which [`CDockDrag`] and the corner
container each are, that the pointer moved, dropped or cancelled.

## Look

Docking looks like IntelliJ IDEA's Islands theme (its default since 2025.3):

- Each group, the empty document well and an auto hide flyout is an island with a background of its own
  ([`TC_DockIsland`], the editor's colour).
- An island's corners are rounded ([`TM_DockIslandRadius`], 10 as IntelliJ's) by a [`CRoundedCorners`] laid over it.
  It fills what lies outside each quarter circle with the dock area's background and takes no clicks.
- The area's background ([`TC_DockBackground`], the toolbar's grey in the Jewel theme) shows between the islands.  The
  sashes are its colour ([`TC_DockSash`], [`TM_DockSashSize`] 5, IntelliJ's gap), and the main area keeps a margin of
  it round its tree, inside the auto hide strips ([`TM_DockIslandMargin`]).
- Inactive title bars are the island's colour; the active one is highlighted blue, though IntelliJ's islands have no
  highlighted header.
- The code editor's gutter is the editor's colour ([`TC_Gutter`]), so the editor's island is one colour to its edge.
- A [`CSplitContainer`] inside a pane has its own sash ([`TC_SplitSash`], [`TM_SplitSashSize`]), so it isn't a gap,
  unless it's given docking's ([`CSplitContainer::SetSash`]), as the four views of a scene are ([`CSceneViews`]).
- Floating windows have no margin; a floated group's corners are rounded inside the window's frame.

Every colour and size is the window theme's ([`CWindowTheme::GetColour`] with the `TC_Dock` colours,
[`CWindowTheme::GetMetric`] with the `TM_Dock` metrics).

## Tests

[`TestWindowLib/TestDocking.cpp`] drives the API, compares the layout files written, and feeds drags in as pointer
events: defaults; hide, float and auto hide; drags onto every kind of guide; the shrunk window over guides; splits
merged; menus; keys; a dialog over a floating window; moving content between windows; the layout file; Close Multiple;
docking a floated group back; locking; and the islands' gaps and corners (with partial redraw verified).  Its tests set the
island margin to 0 so older position checks hold, except the islands test.  Real drags were checked on 2026-11-08 in
the HCP65 IDE under Xephyr driven by XTest, with no window manager: tearing off tabs and title bars; the floating
window following the pointer out of the main window and back; drops on edge markers, compass arms and centres, and
outside the main window; Escape; Control; live sash drags; the floating border; auto hide; and double clicks.

[`TestWindowLib/TestCornerContainer.cpp`] does the same for corner panes: their places, rows, drags, sizes, closing and
partial redraw.

## Not done

- A floating window keeps its docked size (cut to the screen when the screen's area is known), so one floated from a
  wide group is wide.
- [`CComponent::MoveToWindow`] finds what to move by a heuristic: it walks the content's pointers for components of
  the old window outside its tree, which could move too much or miss something.
- The order the manager, panes and windows are freed in isn't settled.
- The menu bar's colour (#27282E) differs from the toolbar's and the dock area's, unlike IntelliJ's Islands.
- Floating windows have no island margin.
- The flyout appears at once; Visual Studio slides it out.
- Not planned: Ctrl+Tab's window switcher, pinned tabs, the preview tab, tab colours by project; more than one main
  window or document well; saved named layouts (the file format allows them later).
