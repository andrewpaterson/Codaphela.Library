# Merge View

[`CMergeView`] shows a merge of three texts as IntelliJ IDEA's merge tool does: the left and the right, which each
changed a base, either side of the result, which is the base to begin with.  Each change is taken or left with a
press, and the result can be typed into.

The view doesn't merge anything.  StandardLib's merge does ([`CTextMerge`], made by a [`CTextMergeProducer`]:
[Text Diff](../standardlib/text-diff.md#merging-three-texts)); the view owns one, shows it, and makes in the result's
text the edits it gives.

## Layout

[`CMergeView`] is a [`CGridContainer`] of two rows: its toolbar, and a [`CDiffPanes`] of three panes
([`CMergeView::GetPanes`]), the parts a [diff view](diff-view.md#the-panes) is made of:

```text
[ toolbar: previous, next | from left, all, from right | simple |   n changes, n conflicts ]
[ left title     ] [       ] [ result title   ] [       ] [ right title    ]
[ CCodeEditor    ] [divider] [ CCodeEditor    ] [divider] [ CCodeEditor    ]
[   (read only)  ] [       ] [   (editable)   ] [       ] [   (read only)  ]
```

- The panes are [`TMP_Left`], [`TMP_Result`] and [`TMP_Right`] ([`CMergeView::GetEditor`]).  The sides are read only.
  The result is an ordinary editable [`CCodeEditor`] ([`CMergeView::GetResultArea`] is its text area): typing,
  selection, the clipboard and undo, with nothing of the merge in it.
- Each divider is between a side and the result, and is that side's: its shapes join the side's rows to the result's,
  and its marks take or ignore the side.
- The toolbar has previous and next difference (also Shift+F7 and F7, from anywhere in the view), three buttons that
  take the changes that aren't conflicts, Resolve Simple Conflicts, and how many changes and conflicts are left.
  Each button says what it does in its tool tip, and can't be used when it has nothing to do.

The toolbar's icons that a theme hasn't are made by [`CJewelImageGenerator::CreateMergeChevrons`] and
[`CJewelImageGenerator::CreateWand`], in the theme's icon colour.

## Showing a merge

[`CMergeView::ShowTexts`] makes the merge from the three texts and shows it.  Each text is given with its length, and
a missing one as none: a file both sides added has no base, and one a side deleted hasn't that side.

Each pane holds its text's bytes as they are ([`CTextArea::SetText`]).  A carriage return stays in its row, and a
text area's row n is the merge's row n ([`CTextRows`]), so a merge's rows are a pane's rows with no mapping between
them.  The result is given the base, which starts its undo history, and the merge keeps its changes for that first
state ([`CTextMerge::KeepFirstState`]).

Every change is shown ([`CMergeView::ShowChanges`]).  While a side of it is waiting:

- In the side's pane, a band behind its rows there, or a thin line where the side has none
  ([`CDiffPanes::AddBand`]).  The words the side changed in rows it modified are a stronger shade
  ([`CMergeView::ShadeWords`], from [`CTextComparison::CompareWords`]).
- In the result, a band behind its rows there, or a thin line if it is a point.
- On the side's divider, a shape joining its rows in the side to its rows in the result ([`CMergeView::UpdateDivider`]).

What has been dealt with is outlined instead, as IntelliJ's merge tool draws it (its `DiffDrawUtil` paints a resolved
change with no background and a dotted border):

- A side that has been taken or ignored has a dotted line above its rows in its pane and one below them, across the
  text and the line numbers, in place of the band ([`CDiffPanes::AddOutline`]): one line where it has no rows.  Its
  words aren't shaded.
- Its shape on the divider isn't filled, and its two edges are dotted ([`SDiffDividerRows::bDotted`]).
- The result has its band until the change is resolved, which is when neither side is waiting; then it is outlined
  too.

So a conflict with its left taken and its right waiting is outlined on the left and still red in the result and on
the right.  The dotted lines are in the colour of the shape's outline ([`SMergeViewColours::GetOutline`]).

Everything is taken off and put on again from the merge after each thing done, each edit of the result, and each undo
and redo, as a text area's backgrounds don't follow every edit.  Typing in the result changes nothing of the sides, so
only the result's bands and outlines are made again for it.

## Colours

[`SMergeViewColours`] has the colours, given to [`CMergeView::Init`] or taken from the theme
([`SMergeViewColours::Init`]).

| What | Colours |
|---|---|
| A change one side made, or both made alike | The diff view's ([`SDiffViewColours`]), by what the side did: green for rows put in, grey for rows taken out, blue for rows modified. |
| A conflict | Red, in every pane and on both dividers: IntelliJ's dark theme's. |
| The marks | The theme's icon colour ([`TC_Icon`]). |

In the result a change that isn't a conflict has the colour of what the side that changed it did.

The conflict's colours aren't a window theme's ([`EThemeColour`]).  The HCP65's window palette has an entry for each
theme colour, and its theme files a cel for each theme image, so neither list grows for a view that isn't shown
there.

## Taking and ignoring

Beside each side of a change that is still waiting, the side's divider has two marks, level with the change's first
row in the side ([`SDiffDividerMark`]): a chevron at the result's edge, pointing at it, and a cross at the side's
edge.  [`CDiffDividerDraw`] paints them and says which a point is on ([`CDiffDividerDraw::FindMarkAt`]); the view
takes the presses on the divider's canvas ([`CMergeView::DividerPressed`]).

| Press | What it does |
|---|---|
| A chevron | Takes the side ([`CMergeView::TakeChange`]). |
| A cross | Ignores the side ([`CMergeView::IgnoreChange`]). |
| Control with a press on a conflict's chevron | Resolves the conflict using that side: takes it and ignores the other ([`CMergeView::ResolveChangeUsing`]). |
| The right button beside a conflict | Opens a menu with Resolve Using Left and Resolve Using Right ([`CMergeView::GetConflictMenu`]). |

The pointer resting on a mark says what a press there does ([`CMergeView::GetToolTip`]): "Ignore" on a cross,
"Accept" on a chevron, and on a conflict's chevron "Accept (Control+Click: Resolve Using Left)", or Right.  The tip
is the view's own, as a divider is a plain canvas: the window's tool tips ask the view, the nearest parent of the
divider with one, and it answers by the mark under the pointer ([`CDiffDividerDraw::FindMarkAt`]).  Another mark is
another tip, so the wait starts again as the pointer moves from one to the next.

What each does to the change and to the result is the merge's ([`CTextMerge::Take`], [`CTextMerge::Ignore`],
[`CTextMerge::ResolveUsing`]).  A conflict's sides taken one after the other are both kept, the second after the
first.

A divider can have the focus, as a press only reaches a component that can; a press on a mark gives the focus back to
the result.  The menu opens anywhere on a divider; away from a conflict its items can't be used.

### The change at the caret

Four keys do a chevron's or a cross's work without the pointer, from wherever the focus is in the view
([`CMergeView::ChangeAction`]):

| Key | Command | What it does |
|---|---|---|
| Control+Alt+R | [`CIC_AcceptLeftChange`] | Takes the left side ([`CMergeView::TakeChangeAtCaret`]). |
| Control+Alt+A | [`CIC_AcceptRightChange`] | Takes the right side. |
| Control+Alt+Shift+R | [`CIC_IgnoreLeftChange`] | Ignores the left side ([`CMergeView::IgnoreChangeAtCaret`]). |
| Control+Alt+Shift+A | [`CIC_IgnoreRightChange`] | Ignores the right side. |

The first two are IntelliJ's keys for Accept Left Side and Accept Right Side; it has none for ignoring, so the same
keys with Shift do that here.  They are standard commands, so an application whose keys can be changed lists them
with the window's others ([`CEditCommands::AddKeymapCommands`]: Window.AcceptLeftChange and so on).

The change is the first one with that side waiting that the caret is in ([`CMergeView::FindChangeAtCaret`]): its rows
in the pane with the focus hold the caret's row, or, where it has no rows in that pane, the caret is on the row they
would be above.  The pane is the one whose text has the focus, the result if none has.  With the caret in no such
change the key does nothing.

Going to a change puts each pane's caret at the start of the change's first row there
([`CMergeView::PutCaretsOnChange`]), so next difference and then a key deal with the changes one after another.  A
pane showing its caret scrolls itself; the view leaves that scroll out while it is about to scroll to the change
([`CMergeView::PaneScrolled`]).

The toolbar's buttons do the same to many changes at once:

| Button | What it does |
|---|---|
| Apply Non-Conflicting Changes from the Left Side | Takes every change that isn't a conflict that the left made ([`CMergeView::ApplyNonConflicting`]). |
| Apply All Non-Conflicting Changes | Takes them from both sides. |
| Apply Non-Conflicting Changes from the Right Side | Takes those the right made. |
| Resolve Simple Conflicts | Resolves every conflict whose two sides changed different words ([`CMergeView::ResolveSimpleConflicts`], [`CTextMerge::ResolveSimple`]). |

Everything a press or a button does is a public function taking a change's index, so a test or a script does it
without a pointer.

## The result's text

The merge doesn't hold the result's text: it gives the edit to make ([`CTextMergeEdit`]), and the view makes it in
the result's text area as one edit of its history ([`CMergeView::MakeEdit`], through
[`CTextMergeEdit::GetReplacement`] and [`CTextEditing::ReplaceRanges`]).  The bytes go in as they are: nothing takes
the carriage returns out, as pasting does.

A button that acts on many changes makes the merge's edits one after another in a copy of the result's rows, and the
result's text then becomes the copy as one edit ([`CMergeView::ActOnEach`], [`CMergeView::ReplaceResult`]).  So one
undo takes the whole button back.

The view listens to the result's text ([`CTextArea::AddDocumentListener`]) and tells the merge each edit that isn't
its own ([`CTextMerge::Edited`]), so the changes follow what is typed.  An edit the view is making for the merge isn't
told to it: the merge moved its changes when it gave the edit.

## Undo

Undo and redo are the result's own.  The view passes the result's undo event to the merge
([`CMergeView::ResultUndoChanged`], [`CTextMerge::UndoChanged`]), which keeps its changes for each new state and puts
back those of a state gone back to.  A change taken and then undone is waiting again, with its band, its shape and
its marks.

Something that changes no text has no state of its own in a text's history: a side ignored, or a side with no rows
taken where the other put some.  The view keeps one for it ([`CMergeView::ActionDone`],
[`CTextArea::KeepUndoState`]), so an undo takes it back by itself.  It puts the caret on the change's first row in the
result first, as an undo that shows where it will change before it does goes to the caret a state was kept with.

[`CMergeView::IsTouched`] says whether anything has been done since the texts were shown, by the result's undo state:
a side ignored counts, though the text is the same, and undone back to the start nothing has been done.

[`CMergeView::GetChangeEvent`] is called after every change of the result or of what has been done with a change.

## Scrolling

Scrolling any pane scrolls the other two ([`CMergeView::PaneScrolled`]).  The row at the middle of the pane scrolled
is mapped to each of the others ([`CTextMerge::TransferRow`], a side to the other side through the result), which is
scrolled to put that row at its middle, and sideways as far.  The panes tell their own scrolls from the user's
([Diff View](diff-view.md#scrolling-together)).

Showing texts scrolls to the first change, a quarter of the way down each pane.  [`CMergeView::ScrollToChange`] goes to
any change: it puts the panes' carets on it, waits for the next layout and scrolls each pane to its own rows of the
change, as a change with no rows in a pane would otherwise put that pane after it.  [`CMergeView::NextDifference`] and
[`CMergeView::PreviousDifference`] go over the changes that aren't resolved, from the one scrolled to last or, once the
user has scrolled, from the row a quarter of the way down the result.

The dividers' shapes and marks are made again after every layout ([`CMergeView::Layout`]), and so after any scroll:
only those that can be seen are drawn.

## In the IDE

The HCP65 IDE shows a file in conflict in a merge view, in a window over the IDE that its Conflicts dialog opens
([`CIDEMergeTool`]).  It reads the file's three versions from git ([`CGitConflictFile`]), colours the panes as its
editors are, and writes the result when the window is closed with Apply Changes.  Its checks drive the view through
its public functions ([`CIDEMergeTool::ScriptStep`]).  The IDE's
[git design page](../../ide/design/git.md#the-merge-tool) has the rest.

## Tests

[`TestWindowLib/TestMergeView.cpp`]:

- a merge drawn, against an input image: a row put in, a row changed, a row both changed, a conflict and a row taken
  out, with each pane's bands and each divider's shapes and marks checked;
- the same merge with a change taken, the conflict resolved and a change ignored, against an input image: the dotted
  lines in each pane and the dotted shapes, with the two changes still waiting as they were;
- the pointer on a chevron and on a cross, Control with a press on a conflict's chevron, a press away from the
  marks, and a conflict's menu;
- the four keys: on the change shown first, on the change next difference went to, with the caret moved by hand in a
  side's pane and in the result, on a change with no rows in the pane, and with the caret in no change;
- the changes that aren't conflicts applied from each side and from both, each undone in one step, and through the
  toolbar's button;
- simple conflicts resolved in one step, and one typed into left alone;
- a side ignored and that undone; a change taken, the result typed into, undone and redone, with the bands and the
  marks following; a side with carriage returns taken; a state the text area is asked to keep;
- the tool tips of a cross, a chevron and a conflict's chevrons, shown by the window's tool tips, and none away from
  the marks;
- three panes scrolled together, and next and previous difference.

[`TestStandardLib/TestTextMerge.cpp`] covers the merge itself, and [`TestWindowLib/TestDiffPanes.cpp`] the panes.

## Not done

- The result's bands are a text area's backgrounds, and all of them are taken off before the bands are put on again:
  another background put on the result (a search's matches) doesn't stay.
- The dividers' marks don't change under the pointer.
- The keys are for the caret's row only: a selection over several changes doesn't take them all, as IntelliJ's
  does.
- IntelliJ's other toolbar items: how whitespace is compared, how changes are highlighted, Collapse Unchanged
  Fragments and switching scrolling together off.
- The conflict's colours and the toolbar's icons are for the dark theme only.
