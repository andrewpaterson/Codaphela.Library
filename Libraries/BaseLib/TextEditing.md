## [`STextUndoChange`]

What happened to a text's undo history, as the view is told it.  [`CTextEditing::UndoChanged`] fills one in and passes
it to [`CTextEditingView::UndoChanged`] each time an edit is kept or a state is loaded.  The ids are those of the
history's states ([`CTextUndo::GetCurrentId`]): no two states of one history have had the same one.  An owner feeds a
[`CUndoLog`] from these, as the HCP65 IDE does to undo across files.

### [`STextUndoChange::eChange`]

What happened, an [`ETextUndoChange`]:

- [`TUC_Kept`]: an edit was kept as a new state, uiIdAfter, after the state uiIdBefore.  So was a state kept for a
  change that isn't the text's ([`CTextEditing::KeepState`]): its text is the text of the state before it.
- [`TUC_Merged`]: an edit was kept as part of the one before, as typing a word is.  The state uiIdBefore was replaced
  and is now uiIdAfter.
- [`TUC_Undone`]: the text went back from state uiIdBefore to uiIdAfter.
- [`TUC_Redone`]: the text went forward from state uiIdBefore to uiIdAfter.

### [`STextUndoChange::uiIdBefore`]

The id of the history's current state before the change.

### [`STextUndoChange::uiIdAfter`]

The id of the history's current state after the change.  [`CTextEditing::UndoTo`] goes back to a state by its id.

## [`CTextEditingView`]

What shows a text being edited: it lays the text out in rows.  A [`CTextEditing`] has one view.  It asks the view
where its rows are, to move the caret up and down, to the ends of wrapped rows and to a point, and it tells the view
when the caret, the selection or the text has changed.  WindowLib's [`CTextArea`] and [`CTextField`] are views, and
TestLib's [`CTestTextEditingView`] is one for tests, with a row a line and an x a character.

A row is a line as it is laid out, so a line that wraps has several.  Rows are numbered from 0.  An x and a y are in
whatever the view measures in; the editing only passes them back.

Where a line wraps, the end of one row and the start of the next are the same position.  The questions that take or
give a bRowEnd say which of the two is meant: true is the end of the row above.

A view with no rows, one with no text laid out yet, answers false from HasRows and is then asked nothing about them
by the caret moves.  [`CTextEditing::GetCaretRow`] and [`CTextEditing::GetCaretX`] ask without checking.

After an edit the view is told TextEdited, with UndoChanged before it if the edit was kept.  It is then the view's to
lay the text out again, paint and show the caret.  MarksChanged and ShowCaret are for moves that left the text as it
was, and an edit in a box calls them too, after TextEdited, as it puts the caret in its place.

### [`CTextEditingView::HasRows`]

Whether the text is laid out in rows, so the other row questions can be asked.

### [`CTextEditingView::NumRows`]

How many rows the text is laid out in.

### [`CTextEditingView::FindRow`]

Returns the row uiPosition is on.

- `bRowEnd`: true for the row above, when the position is the start of a wrapped row.

### [`CTextEditingView::GetRowStart`]

Returns the position of the first character of row uiRow.

### [`CTextEditingView::GetRowEnd`]

Returns the position of the end of row uiRow.

- `pbRowEnd`: set to true if the row ends where its line wraps, so the position is the next row's start too.  End
  goes to such a row's end first and to the line's end second.

### [`CTextEditingView::FindRowAt`]

Returns the row y is in, or the nearest row for a y above the first or below the last.

### [`CTextEditingView::FindPositionInRow`]

Returns the position on row uiRow nearest x: the gap between two characters, or the row's start or end.  An x past the
row's end gives the end.

- `pbRowEnd`: set to true if the position is the row's end where its line wraps.

### [`CTextEditingView::GetPositionX`]

Returns the x of uiPosition, where a caret there is drawn.

- `bRowEnd`: true for the end of the row above, when the position is the start of a wrapped row.

### [`CTextEditingView::ScrollPage`]

Returns the row a page up or down from uiRow, for Page Up and Page Down.  What a page is, and whether the view
scrolls as it answers, is the view's: WindowLib's text area scrolls as far as the row it returns is from uiRow, so
the caret stays where it was in the view.

- `bDown`: true for a page down.

### [`CTextEditingView::MarksChanged`]

Told that the caret or the selection may have changed, the text not: after every move of the caret, when a selection
or a box is cleared, after an edit that changed nothing, and after an undo or a redo to a state with the same text.

### [`CTextEditingView::ShowCaret`]

Told to bring the caret into view, after every move of the caret and after an edit in a box.

### [`CTextEditingView::TextEdited`]

Told that the text was edited: after each edit that changed it, and after an undo or a redo that did.  The caret and
the selection are where the edit left them.

### [`CTextEditingView::UndoChanged`]

Told what happened to the history: an edit kept or merged, before TextEdited for that edit, or a state loaded, after
TextEdited for the load.

- `psChange`: what happened, the editing's own for the length of the call.

## [`STextSelection`]

A caret and where its selection started, MAX_SIZE for nothing selected.  [`CTextEditing`] keeps the selections Extend
Selection grew from in these, to go back to.

### [`STextSelection::uiAnchor`]

The position the selection started at, or [`MAX_SIZE`] if nothing is selected.

### [`STextSelection::uiCaret`]

The caret's position, which is the selection's other end.

## [`STextBox`]

A box (column) selection's corners, each a row and an x of the view.  One corner is where the box started, the
anchor, and the other is where its caret is.  Either can be the upper one or the left one.  The box is the rows from
TopRow to BottomRow, each from Left to Right, and [`CTextEditing::GetBoxRanges`] asks the view which characters that
is on each row.  A box is kept in rows and x, not in positions, because a row may be too short to have a position at
the box's edge.

### [`STextBox::uiAnchorRow`]

The row the box started on.

### [`STextBox::iAnchorX`]

The x the box started at.  [`CTextEditing::BoxSelect`] makes an x below 0 into 0.

### [`STextBox::uiCaretRow`]

The row the box's caret is on.

### [`STextBox::iCaretX`]

The x of the box's caret.  [`CTextEditing::MoveBoxCaret`] makes an x below 0 into 0.  It can be past the end of its
row.

### [`STextBox::Init`]

Sets both corners to row 0 and x 0.

### [`STextBox::TopRow`]

Returns the upper of the two corners' rows.

### [`STextBox::BottomRow`]

Returns the lower of the two corners' rows.

### [`STextBox::NumRows`]

How many rows the box is over, at least one.

### [`STextBox::Left`]

Returns the lesser of the two corners' x.

### [`STextBox::Right`]

Returns the greater of the two corners' x.

### [`STextBox::HasWidth`]

Whether the two corners' x differ.  A box with no width is a caret on every row.

## [`CTextSelectionRanges`]

Adds ranges Extend Selection can grow a selection to, a parse's say.  [`CTextEditing`] finds ranges in the text by
itself (the word, the quotes, the brackets, the line, the comment); a class derived from this one gives it more, once
it is set with [`CTextEditing::SetSelectionRanges`].  The HCP65 IDE's [`CIDEEditorTab`] is one, and adds the syntax
of its parse.

### [`CTextSelectionRanges::AddSelectionRanges`]

Called by [`CTextEditing::FindExtension`] for each Extend Selection, to add ranges to pasDest.  It may add only those
around uiStart to uiEnd or every range it has: the editing uses the smallest that is around the selection and bigger
than it, and passes over the rest, and over any that end past the text.

- `uiStart`: the selection's start, or the caret.
- `uiEnd`: the selection's end, or the caret.
- `pasDest`: the collection to add to, which has the text's own ranges in it already.

## [`CTextEditing`]

The caret, the selection and the edits of a text document, shown by a view.  It is the part of a text editor that
draws nothing: a [`CTextDocument`] has the text, a [`CTextEditingView`] lays it out, and the editing has every move
and every edit as a function.  WindowLib's [`CTextArea`] and [`CTextField`] each have one, and
[`CTextEditingInput`] calls its functions for keys and the pointer, so the two edit alike.

It is set up after its document, as it listens to it, and the history is started last:

```text
cDocument.Init(szText);
cEditing.Init(&cDocument, &cView);
cEditing.ClearUndo();
```

Positions are bytes of the UTF-8 text, and the caret is kept at the starts of characters.  SetCaretPosition and Select
move a position inside a character to its start.  ReplaceRanges and MoveText refuse one inside a code point.
MoveCaret takes any position as it is.

**The caret and the selection.**  There is one caret and one anchor.  The selection is from the anchor to the caret,
either of which can be first, and an anchor of [`MAX_SIZE`], or at the caret, means nothing is selected.  Every move but
a box's goes through MoveCaret.  The editing is one of the document's listeners (DocumentChanged), so its caret and
anchor follow every change to the text, whoever makes it.

**Rows.**  Up, Down, Home, End, the pages and box selections ask the view for rows and x, which is how they work on
wrapped lines and in fonts whose characters differ in width.  With a view that has no rows, Up, Down and the pages
do nothing and Home and End work on the line.

**Edits.**  Every edit runs the same way.  It begins (BeginEdit), which notes the caret and selection for an undo to
put back.  It changes the document through InsertText and RemoveText only.  It ends (EditDone): the text is kept in
the document's history and the view is told what was kept and that the text was edited.  An edit that changed
nothing is dropped.  So each command is one undo, however many changes it made.

**Three kinds of text.**  A text that isn't editable (SetEditable) can be moved through, selected and copied from;
every edit does nothing.  A single line text (SetSingleLine) gets no line feeds: the Enters do nothing, line ends
pasted become spaces and lines don't move.  Code (SetBraceIndent) is indented by its braces as it is typed.

**Extend Selection** grows the selection to the smallest range around it that is bigger: the word, the inside of the
quotes then the quotes too, the inside of the brackets then the brackets too, the line without its indent, whole
lines, a comment, the whole text, and any a [`CTextSelectionRanges`] adds.  Shrink Selection goes back through what it
grew from, until the selection changes in any other way or the text is edited.

**A box selection** is a rectangle of the view ([`STextBox`]): some rows, each from the box's left x to its right x.
While there is a box nothing else is selected and the caret is at the box's caret corner.  Typing, Tab, Backspace,
Delete, Paste and Cut act on every row of it as one edit.  The commands that work on whole lines turn the box into a
selection of its rows' lines first.  Any other move or edit ends it.

The editing has no clipboard.  Cut and Copy append to a string and Paste is given one.

### [`CTextEditing::mpcDocument`]

The document edited, which the editing doesn't own.  Init sets it and adds the editing to its listeners.

### [`CTextEditing::mpcNavigation`]

The document's navigation ([`CTextDocument::GetNavigation`]), which finds characters, words, lines and brackets.

### [`CTextEditing::mpcView`]

The view that shows the text, which the editing doesn't own.

### [`CTextEditing::muiCaret`]

The caret's position.

### [`CTextEditing::muiAnchor`]

The position the selection started at, or [`MAX_SIZE`] for none.  An anchor at the caret also selects nothing.

### [`CTextEditing::mbCaretAtRowEnd`]

Whether a caret at the start of a wrapped row is drawn at the end of the row above instead.  MoveCaret sets it from
what it is given (End and a click at a row's end give true), and a box's move from where the box's caret corner is.
An edit, an undo and a redo clear it.

### [`CTextEditing::miUpDownX`]

The x that Up, Down and the pages try to keep the caret at, or -1 when the next one should start from the caret's
own x.  MoveUpDown sets it at the first of a run of them; every other move, and every edit, sets it back to -1.

### [`CTextEditing::muiTabWidth`]

How many spaces a tab is worth, 4 unless SetTabWidth changes it.  It is used in one place: Back Tab takes up to that
many spaces off the start of a line.

### [`CTextEditing::mbEditable`]

Whether the text can be edited.  Init sets it true and SetEditable changes it.

### [`CTextEditing::mbSingleLine`]

Whether the text is one line, which gets no line feeds.  Init sets it false and SetSingleLine changes it.

### [`CTextEditing::mbEdited`]

Whether the document has changed since the edit began.  BeginEdit clears it, DocumentChanged sets it, and EditDone
reads it to keep the edit or drop it.

### [`CTextEditing::mpcSelectionRanges`]

What adds more ranges for Extend Selection, or NULL for none.  The editing doesn't own it.

### [`CTextEditing::masShrinks`]

The selections Extend Selection grew from, the last one last, for Shrink Selection to go back through.  It is
emptied when the text changes and when a selection that wasn't Extend's or Shrink's is extended or shrunk.

### [`CTextEditing::msExtended`]

The caret and anchor as Extend Selection or Shrink Selection last left them.  The selections in masShrinks are only
good while the selection is still this one (IsExtended).

### [`CTextEditing::mbBox`]

Whether a box is selected.  BoxSelect and StartBox set it; MoveCaret, Reset, ClearSelection, EndBox and any change
to the document that isn't the box's own clear it.

### [`CTextEditing::msBox`]

The box's two corners, which mean something only while mbBox is true.

### [`CTextEditing::mbBoxEditing`]

Whether the box's own edit is changing the document.  ReplaceBoxRanges sets it round its changes so DocumentChanged
doesn't end the box, as it does for any other change.

### [`CTextEditing::mbBraceIndent`]

Whether the text is code, indented by its braces: Enter, EndEnter and a `}` typed then indent by them.

### [`CTextEditing::mszLineComment`]

What comments a line out, `//` say, or NULL for a text with no such mark.  The pointer is kept, not a copy.

### [`CTextEditing::mszBlockOpen`]

What opens a comment in a line, `/*` say, or NULL for none.  The pointer is kept, not a copy.

### [`CTextEditing::mszBlockClose`]

What closes a comment in a line, `*/` say, or NULL for none.  The pointer is kept, not a copy.

### [`CTextEditing::Init`]

Initialises the editing for pcDocument, shown by pcView, and adds it to the document's listeners.  The caret is at the
start with nothing selected, the text is editable, not single line and not code, has no comment marks, and the tab
width is 4.  It doesn't start the history, which starts by itself with the text as it is before the first edit, or at
a ClearUndo.

### [`CTextEditing::Kill`]

Removes the editing from the document's listeners and frees its kept selections.  The document and the view are not
freed.  Kill it before its document.

### [`CTextEditing::Reset`]

Puts the caret at the start with nothing selected and no box, as for a text just set
([`CTextDocument::SetText`]).  The view isn't told, and the history isn't touched.

### [`CTextEditing::SetEditable`]

Sets whether the text can be edited, sets the document to keep a history or not to match
([`CTextDocument::SetUndoable`]), and clears the history, whichever way it is set.

### [`CTextEditing::IsEditable`]

Whether the text can be edited.

### [`CTextEditing::SetTabWidth`]

Sets how many spaces a tab is worth, at least 1.  Only Back Tab uses it; how wide a tab is drawn is the view's.

### [`CTextEditing::GetTabWidth`]

Returns how many spaces a tab is worth.

### [`CTextEditing::SetSingleLine`]

Sets whether the text is one line.  It changes nothing in the text: line feeds already in it stay.

### [`CTextEditing::IsSingleLine`]

Whether the text is one line.

### [`CTextEditing::SetBraceIndent`]

Sets whether the text is code, indented by its braces.

### [`CTextEditing::IsBraceIndent`]

Whether the text is code, indented by its braces.

### [`CTextEditing::SetComments`]

Sets what the text's comments are written with.  Without a line mark CommentLines does nothing, and without both
block marks ToggleBlockComment does nothing.  The pointers are kept and not copied, so they are literals or strings
that outlive the editing.

- `szLine`: what comments a line out, or NULL.
- `szBlockOpen`: what opens a comment in a line, or NULL.
- `szBlockClose`: what closes it, or NULL.

### [`CTextEditing::GetNavigation`]

Returns the document's navigation, for a caller to find words and lines in the text.

### [`CTextEditing::GetView`]

Returns the view.  WindowLib's [`CTextEditingInput`] asks it for rows when it starts and drags a box.

### [`CTextEditing::GetCaretPosition`]

Returns the caret's position.

### [`CTextEditing::GetAnchorPosition`]

Returns the position the selection started at, or the caret's if nothing is selected.

### [`CTextEditing::GetCaretRow`]

Returns the row of the view the caret is on.  It asks the view without checking that it has rows.

### [`CTextEditing::GetCaretX`]

Returns the x of the caret in the view.  It asks the view without checking that it has rows.

### [`CTextEditing::SetCaretPosition`]

Moves the caret to uiPosition, or to the end of the text if that is past it, and drops the selection.  A position
inside a character is moved to that character's start ([`CTextNavigation::FindCharacterStart`]).

### [`CTextEditing::MoveCaret`]

Moves the caret to uiPosition.  Every move but a box selection's ends here.  It ends a box, then either starts a
selection at the old caret if there is none (bSelect) or drops the selection, sets the caret, and tells the view that
the marks changed and to show the caret.  The position isn't checked.

- `bSelect`: true to select from the anchor, or from where the caret was, to uiPosition.
- `bRowEnd`: true to draw a caret at a wrapped row's start at the end of the row above.
- `bKeepUpDown`: true to keep the x that Up and Down are holding; only they pass it.

### [`CTextEditing::IsSelected`]

Whether anything is selected: there is an anchor and it isn't at the caret.  A box doesn't count.

### [`CTextEditing::GetSelection`]

Gives the selection's two ends in order, whichever of the anchor and the caret is first.

- `puiStart`: set to the selection's start, or the caret if nothing is selected.
- `puiEnd`: set to the selection's end, or the caret if nothing is selected.
- Returns: false if nothing is selected.

### [`CTextEditing::AnchorSelection`]

Sets the anchor to the caret, unless there is an anchor already.  MoveCaret calls it to select, and WindowLib's input
calls it for a shift press of the pointer.

### [`CTextEditing::Select`]

Selects from uiStart to uiEnd, with the anchor at uiStart and the caret at uiEnd.  Positions past the end of the text
are put at its end, and one inside a character at that character's start.  The same start and end select nothing and
put the caret there.

### [`CTextEditing::FindPositionAt`]

Finds the position nearest the point x, y in the view, where a press of the pointer puts the caret: on the row y is
in, or the nearest row, the gap between characters nearest x.

- `puiPosition`: set to the position, or 0 if the view has no rows.
- `pbRowEnd`: set to true if it is a wrapped row's end.
- Returns: false if the view has no rows.

### [`CTextEditing::FindCharacterAt`]

Finds the character under the point x, y in the view, which a double click wants: the character x is over, not the
gap nearest it.  It takes the nearest gap and steps back a character if that gap is to the right of x.

- `puiPosition`: set to the character's position; to the nearest gap when it returns false.
- Returns: false if x is past the row's end or the view has no rows.

### [`CTextEditing::IsSelectedAt`]

Whether the character under the point x, y is in the selection, so a press there is on the selection.  The gap after
the selection's last character isn't.  WindowLib's input asks it to start dragging the selected text.

### [`CTextEditing::MoveCaretTo`]

Moves the caret to the position nearest the point x, y (FindPositionAt).

- `bSelect`: true to select to there.
- Returns: false if the view has no rows, in which case the caret goes to the start of the text.

### [`CTextEditing::Up`]

Moves the caret to the row above, as near as that row goes to the x the first Up or Down of a run started from.
From the first row it goes to the start of the text.

### [`CTextEditing::Down`]

Moves the caret to the row below, as near as that row goes to the x the first Up or Down of a run started from.
From the last row it goes to the end of the text.

### [`CTextEditing::Left`]

Moves the caret one character left and drops the selection.  With a selection it still moves from the caret, not to
the selection's start.

### [`CTextEditing::Right`]

Moves the caret one character right and drops the selection.

### [`CTextEditing::WordLeft`]

Moves the caret to the start of the word, or of the spaces, before it ([`CTextNavigation::FindWordLeft`]).

### [`CTextEditing::WordRight`]

Moves the caret to the end of the word, or of the spaces, after it ([`CTextNavigation::FindWordRight`]).

### [`CTextEditing::Home`]

Moves the caret home (MoveHome): to the start of a wrapped row, then to the line's first character that isn't a
space or tab, then to the line's start, and back.

### [`CTextEditing::End`]

Moves the caret to the end of a wrapped row, then to the end of the line (MoveEnd).

### [`CTextEditing::DocumentHome`]

Moves the caret to the start of the text.

### [`CTextEditing::DocumentEnd`]

Moves the caret to the end of the text.

### [`CTextEditing::PageUp`]

Moves the caret up to the row the view says is a page away ([`CTextEditingView::ScrollPage`]), keeping its x as Up
does.  From the first row it doesn't move.

### [`CTextEditing::PageDown`]

Moves the caret down to the row the view says is a page away, keeping its x as Down does.  From the last row it
doesn't move.

### [`CTextEditing::SelectUp`]

Moves the caret as Up does, selecting from the anchor, or from where the caret was if nothing is selected.

### [`CTextEditing::SelectDown`]

Moves the caret as Down does, selecting to where it goes.

### [`CTextEditing::SelectLeft`]

Moves the caret one character left, selecting to where it goes.

### [`CTextEditing::SelectRight`]

Moves the caret one character right, selecting to where it goes.

### [`CTextEditing::SelectWordLeft`]

Moves the caret as WordLeft does, selecting to where it goes.

### [`CTextEditing::SelectWordRight`]

Moves the caret as WordRight does, selecting to where it goes.

### [`CTextEditing::SelectHome`]

Moves the caret as Home does, selecting to where it goes.

### [`CTextEditing::SelectEnd`]

Moves the caret as End does, selecting to where it goes.

### [`CTextEditing::SelectDocumentHome`]

Selects from the anchor, or the caret, to the start of the text.

### [`CTextEditing::SelectDocumentEnd`]

Selects from the anchor, or the caret, to the end of the text.

### [`CTextEditing::SelectPageUp`]

Moves the caret as PageUp does, selecting to where it goes.

### [`CTextEditing::SelectPageDown`]

Moves the caret as PageDown does, selecting to where it goes.

### [`CTextEditing::ExtendSelection`]

Grows the selection, or the caret, to the smallest range around it that is bigger (FindExtension).  The selection it
grew from is added to masShrinks for ShrinkSelection, after those are emptied if the selection isn't the one Extend
or Shrink last left.  If no range is bigger, as when all the text is selected, nothing changes.  The new selection
has its caret at its end.

### [`CTextEditing::ShrinkSelection`]

Puts the selection back to what the last ExtendSelection grew it from, caret and anchor as they were.  It does
nothing but forget the kept selections if the selection has changed in any other way since, or there is nothing to
go back to.  An edit of the text forgets them too.

### [`CTextEditing::MatchingBracket`]

Moves the caret to the partner of a bracket beside it: of the bracket it is before or, if that isn't one with a
partner, of the bracket it is after.  Beside no such bracket it goes to the bracket that closes the nearest pair
around it.  The caret is put before the bracket it goes to, so the same again goes back.  With no bracket beside it
and none around it, nothing happens.  The selection is dropped.

### [`CTextEditing::BlockStart`]

Moves the caret to before the `{` of the block it is in ([`CTextNavigation::FindBlockAround`]).  From just before a
block's `{` the block is the one around it, so the same again goes out a block.  In no block, nothing happens.

### [`CTextEditing::BlockEnd`]

Moves the caret to after the `}` of the block it is in.  From just after a block's `}` the block is the one around it,
so the same again goes out a block.  In no block, nothing happens.

### [`CTextEditing::SelectBlockStart`]

Moves the caret as BlockStart does, selecting to where it goes.

### [`CTextEditing::SelectBlockEnd`]

Moves the caret as BlockEnd does, selecting to where it goes.

### [`CTextEditing::SetSelectionRanges`]

Sets what adds more ranges for Extend Selection to grow to, or NULL for none.  The editing keeps the pointer and
doesn't own it, so it is set back to NULL before what it points at goes, as the IDE's editor tab does.

### [`CTextEditing::BoxSelect`]

Selects a box from row uiAnchorRow at x iAnchorX to row uiCaretRow at x iCaretX, with the caret at the second
corner.  A row past the last is the last, and an x below 0 is 0.  The view is told the marks changed and to show the
caret.  It does nothing if the view has no rows.

### [`CTextEditing::BoxSelectUp`]

Moves the box's caret corner a row up, unless it is on the first row.  Without a box one starts first (StartBox).

### [`CTextEditing::BoxSelectDown`]

Moves the box's caret corner a row down, unless it is on the last row.  Without a box one starts first.

### [`CTextEditing::BoxSelectLeft`]

Moves the box's caret corner one character left along its row, not past the row's start.  Without a box one starts
first.

### [`CTextEditing::BoxSelectRight`]

Moves the box's caret corner one character right along its row, not past the row's end.  Without a box one starts
first.

### [`CTextEditing::BoxSelectHome`]

Moves the box's caret corner to the x of its row's start.  Without a box one starts first.

### [`CTextEditing::BoxSelectEnd`]

Moves the box's caret corner to the x of its row's end.  Without a box one starts first.

### [`CTextEditing::MoveBoxCaret`]

Moves the box's caret corner to row uiRow at x, as a drag of the pointer does, and puts the caret there.  A row past
the last is the last and an x below 0 is 0; an x past the row's end is kept, so a box can be wider than its rows.
Without a box one starts first, from the caret or the selection (StartBox).  It does nothing if the view has no rows.

### [`CTextEditing::IsBox`]

Whether a box is selected.

### [`CTextEditing::GetBox`]

Returns the box's corners, which mean something only while IsBox is true.  WindowLib's text area reads them as it
paints its marks.

### [`CTextEditing::GetBoxRanges`]

Adds to pasDest a range for each of the box's rows, top to bottom: from the position the view gives for the box's
left x on that row to the one it gives for the right x.  A row that doesn't reach the left edge has an empty range at
its end, and a box with no width has an empty range on every row.  It adds nothing if there is no box.

- `pasDest`: an initialised collection, added to and not emptied first.

### [`CTextEditing::SelectAll`]

Selects the whole text, with the caret at its end.

### [`CTextEditing::ClearSelection`]

Drops the selection and any box, leaving the caret where it is, and tells the view the marks changed.

### [`CTextEditing::Printable`]

Types the byte c.  With a selection it replaces it; without one it is put in at the caret, or with bInsert false it
replaces the character after the caret, unless the caret is at the end of a line.  In code a `}` typed first on its
line is then moved under the line of the `{` it closes (AlignClosingBrace).  In a box it goes on every row instead
(TypeInBox).

It tells the history that the edit is a character typed ([`CTextUndo::Typed`]), which is what lets a run of typing
be one undo.  A character typed in a box isn't told so, and is an undo each.

It takes one byte: a character of several bytes typed a byte at a time is an edit a byte, and the text isn't UTF-8
between them.

- `c`: the byte to type.
- `bInsert`: false to type over the character after the caret.

### [`CTextEditing::Tab`]

Types a tab character: it replaces the selection or goes in at the caret.  If the selection has a line feed in it, even
that of a single line, a tab is put at the start of each of its lines that has anything on it instead, and the selection
stays over them (IndentLines).  In a box a tab goes on every row.  A tab isn't told to the history as typing, so each is
an undo.

- `bInsert`: not used; a tab never types over.

### [`CTextEditing::BackTab`]

Takes a tab, or up to a tab's width of spaces, off the start of each line the selection is over, or of the caret's
line (OutdentLines).  A box becomes a selection of its lines first.

### [`CTextEditing::Enter`]

Puts in a line feed and the indent of the line it is typed on, in place of the selection if there is one, and leaves
the caret after the indent.  The indent is the spaces and tabs the line starts with, as far as the caret, or the
selection's start.

In code, if the last thing before the caret on its line is a `{`, the new line has a tab more.  If a `}` then follows
the caret, with only spaces and tabs between, they are taken out and the `}` is put on a line of its own after the new
one, at the first line's indent.

It does nothing in a single line text.  It ends a box.  It writes a line feed alone, so in a text whose lines end
with a carriage return and a line feed the line ends are then mixed.

### [`CTextEditing::HomeEnter`]

Starts a new line above the caret's line, with that line's indent, and puts the caret at its end.  The selection is
dropped, not replaced.  It does nothing in a single line text.

### [`CTextEditing::EndEnter`]

Starts a new line below the caret's line, with that line's indent, and puts the caret at its end.  In code the new
line has a tab more if the line above ends with a `{`.  The selection is dropped, not replaced.  It does nothing in a
single line text.

### [`CTextEditing::Delete`]

Takes out the selection, or without one the character after the caret.  A carriage return and its line feed go
together.  In a box it works on every row (DeleteInBox).  At the end of the text nothing changes and nothing is kept.

### [`CTextEditing::Backspace`]

Takes out the selection, or without one the character before the caret.  In a box it works on every row
(DeleteInBox).  At the start of the text nothing changes and nothing is kept.

### [`CTextEditing::DeleteWordRemainingRight`]

Takes out the selection, or without one the text from the caret to the end of the word or spaces after it
([`CTextNavigation::FindWordRight`]).  It ends a box.

### [`CTextEditing::DeleteWordRemainingLeft`]

Takes out the selection, or without one the text from the start of the word or spaces before the caret to the caret
([`CTextNavigation::FindWordLeft`]).  It ends a box.

### [`CTextEditing::DeleteLine`]

Takes out the lines the selection is over, or the caret's line, with the line feed that ends them.  The last line of
the text has none, so it takes the line feed before it.  The caret is left on the line that is now in their place,
as many characters along as it was on its own line, or at that line's end if it is shorter.  A box becomes a
selection of its lines first.

### [`CTextEditing::Duplicate`]

Copies the selection in front of itself, so the second copy is the one left selected.  Without a selection it copies
the caret's line above itself, and the caret stays with the lower copy; a single line text's line isn't copied.  A
box becomes a selection of its lines first.

### [`CTextEditing::MoveLines`]

Moves the lines the selection is over, or the caret's line, one line down or up: the line beside them is taken out
and put back on their other side, and the caret and the anchor go with the lines.  Nothing moves past the first or
the last line, nor in a single line text.  A box becomes a selection of its lines first.

- `bDown`: true to move them down, false up.

### [`CTextEditing::CommentLines`]

Comments out, or uncomments, the lines the selection is over, or the caret's line, with the line mark given to
SetComments.  Lines with nothing but spaces on them are left alone.

To comment, the mark is put on each line at the same count of characters from its start: that of the least indented
of them, so the marks line up.  To uncomment, the mark is taken off each line that has it straight after its indent.
The selection stays over the lines.

It does nothing without a line mark.  A box becomes a selection of its lines first.

- `bComment`: true to comment the lines out, false to uncomment them.

### [`CTextEditing::ToggleBlockComment`]

Puts the block marks given to SetComments round the selection, or takes them off.  If the selection starts with the
opening mark and ends with the closing one they are taken off; otherwise they are put in at its two ends.  Either
way what was selected, with any marks put in, stays selected, so the same again undoes it.  With nothing selected the
two marks are put in at the caret and the caret is left between them.

It does nothing unless both block marks are set.  It ends a box.

### [`CTextEditing::Cut`]

Appends the selection to pszDest and takes it out.  With nothing selected it cuts the caret's line instead
(CutLine), except in a single line text, where it cuts nothing as that would take the whole text.  In a box it
appends the rows' ranges, joined by line feeds, and takes each out.  In a text that isn't editable it only appends
what it would have cut.

When nothing is cut, or the text isn't editable, the edit it began is never ended.  Nothing comes of that: the next
edit begins its own.

- `pszDest`: an initialised string, appended to.

### [`CTextEditing::CutLine`]

Appends the caret's line, with the line feed that ends it, to pszDest and takes it out.  The caret is left as many
characters along the line that moves up into its place.  With a selection it cuts the selection, as Cut does, and a
box becomes a selection of its lines first.  In a text that isn't editable it only appends the line.

- `pszDest`: an initialised string, appended to.

### [`CTextEditing::Copy`]

Appends the selection to pszDest, or a box's rows' ranges joined by line feeds.  With nothing selected it appends
nothing.

- `pszDest`: an initialised string, appended to.

### [`CTextEditing::Paste`]

Puts szSource in place of the selection, or in at the caret, and leaves the caret after it.  Its line ends are made
insertable first (MakeInsertable).  In a box it is pasted on the box's rows (PasteInBox).  NULL or an empty string
does nothing and leaves a selection as it is.

### [`CTextEditing::PasteBlock`]

Pastes szSource as a column, as the rows a box copied go back in.  Its first line goes in at the caret, in place of
the selection if there is one, and each line after it at the same count of characters along the next line down.  A
line too short to reach that column is filled out with spaces, and lines are added after the text's last for the
rows past it.  The caret is left after the last line's text.  It is one edit.

In a box, or in a single line text, it pastes as Paste does.  The column is a count of characters and a tab counts
one, so in lines indented with tabs and with spaces the rows don't land under each other on the screen.

- `szSource`: the lines, parted by line ends; one line feed at its very end is not a line.

### [`CTextEditing::ReplaceRanges`]

Replaces each of several ranges of the text, as one edit that one undo puts back.  The ranges must be in order, not
overlap and not go past the end of the text; they may touch, and an empty one puts text in.  The texts go in as
they are given: their line ends aren't made insertable.  A box ends as the text changes.

- With szText alone, every range becomes szText: a rename's places in a file, say.
- With paszTexts alone, each range becomes the text at its index.  It returns false unless there is a text for each
  range.
- With both, paszTexts is used unless it is NULL, and then szText.  The other two forms call this one.  It doesn't
  check how many texts there are, so there must be one for each range.

It returns false, and changes nothing, if the text isn't editable, there are no ranges, the ranges aren't as they must
be, or one starts or ends inside a code point, as the text left wouldn't be UTF-8
([`CTextNavigation::IsInsideCodePoint`]).

- `asRanges`: the ranges, in order.
- `uiNumRanges`: how many there are.
- Returns: true if the ranges were replaced.

### [`CTextEditing::MoveText`]

Moves the text from uiStart to uiEnd to uiTo, or copies it there, as one edit.  The text is left selected where it
now is, with the caret at its end, as a dropped drag leaves it.  WindowLib's input calls it when selected text is
dropped.

- `uiTo`: where it goes, a position in the text as it is before the move.
- `bCopy`: true to leave the text where it was as well.
- Returns: false, with nothing changed, if the text isn't editable, the range is empty or past the end, uiTo is past
  the end, uiTo is inside the range or at either end of it, or one of the three is inside a code point.

### [`CTextEditing::ReplaceText`]

Replaces all of the text with szText, its line ends made insertable, as one edit, and puts the caret at the end.  If
the text is the same already it only moves the caret, and nothing is kept.  NULL is an empty text.  WindowLib's text
field sets its text with it.

### [`CTextEditing::MakeInsertable`]

Changes pszText's line ends to those the editing puts in.  A carriage return with a line feed becomes a line feed,
and a carriage return alone becomes one too.  For a single line text all three become a space each.  Paste,
PasteBlock, PasteInBox and ReplaceText call it on what they are given.

### [`CTextEditing::Undo`]

Takes the text back to the state before the current one, with the caret and selection as they were before the edit
undone (LoadUndo).

- Returns: false if there is nothing to undo, or the text keeps no history.

### [`CTextEditing::Redo`]

Takes the text forward to the state after the current one, with the caret and selection as they were after the edit
redone.

- Returns: false if there is nothing to redo, or the text keeps no history.

### [`CTextEditing::UndoTo`]

Takes the text to the state with the id uiId, back or forward, over as many states as are between.  An owner that
keeps ids from [`STextUndoChange`] goes back to one this way, as the IDE's undo across files does.

- Returns: false if the history has no state with that id, or it is the current one.

### [`CTextEditing::GetUndoCaret`]

Says where the next undo, or redo, would put the caret, without doing it.  WindowLib's text area uses it to show a
change that is out of view before undoing it.

- `bRedo`: true for the next redo.
- `puiCaret`: set to the position, kept inside the text as it is now.
- Returns: false if there is nothing to undo or redo.

### [`CTextEditing::ClearUndo`]

Forgets the history and starts it again with the text, the caret and the selection as they are now
([`CTextDocument::ClearUndo`]).  It is called after the text is set, or Undo would bring the old text back.

### [`CTextEditing::KeepState`]

Keeps the text, the caret and the selection as they are as a new state of the history, though nothing changed the
text ([`CTextDocument::KeepState`]).  It is for a change of something the view's owner holds beside the text, such as
which changes of a merge have been taken.  The owner makes that change and calls this; an undo then goes back over the
state alone, and the owner, told of it as of any other, puts its own things back.

It begins an edit first (BeginEdit), which starts a history that hasn't been started, so the state before has an id.
It then tells the view [`TUC_Kept`] with the history's current id from before and after, as KeepEdit does for an
edit.  The view isn't told that the text was edited, and the document's change count stays as it is.

An undo or a redo over the state changes no text.  LoadUndo still puts the caret and the selection back as they were
when it was kept, and tells the view [`TUC_Undone`] or [`TUC_Redone`] with the ids.

- Returns: false if no state was kept: the document keeps no history, or an undo or a redo is being loaded.

### [`CTextEditing::DocumentChanged`]

Keeps the caret and the anchor in step with a change to the document, whoever made it.  For text put in, a position
at or after where it went moves on by its length, so text typed at the caret pushes the caret along.  For text taken
out, a position at or after its end moves back by its length, and one inside it goes to where it was.

It also notes that the document changed (mbEdited), forgets the selections Shrink Selection would go back to, and
ends a box unless the change is the box's own edit.  It doesn't tell the view.

### [`CTextEditing::MoveUpDown`]

Moves the caret a row or a page of rows up or down ([`ETextEditingMove`]).  The first of a run notes the caret's x;
each then goes to the position nearest that x on the row it lands on, so a run through short rows comes back to the
same x.  From the first row a row up goes to the start of the text, and from the last a row down to its end; a page
from either doesn't move.  It does nothing if the view has no rows.

- `eMove`: [`TEM_RowUp`], [`TEM_RowDown`], [`TEM_PageUp`] or [`TEM_PageDown`].
- `bSelect`: true to select to where the caret goes.

### [`CTextEditing::MoveHome`]

Moves the caret to the start of its row, of the line's text or of the line, whichever comes next.  On a wrapped row that
isn't its line's first it goes to the row's start, if it isn't there already.  Otherwise it goes to the line's first
character that isn't a space or tab, or from there to the line's start, so a second Home goes between the two.

- `bSelect`: true to select to where the caret goes.

### [`CTextEditing::MoveEnd`]

Moves the caret to the end of its row if the row ends where the line wraps and the caret isn't there already, drawn
at the row's end.  Otherwise it goes to the end of the line.

- `bSelect`: true to select to where the caret goes.

### [`CTextEditing::FindExtension`]

Finds the range Extend Selection grows uiStart to uiEnd to.  It gathers the text's own ranges (AddTextRanges) and
those the selection ranges add, and takes the smallest that starts at or before uiStart, ends at or after uiEnd, is
longer, and doesn't end past the text.

- `psDest`: set to the range found.
- Returns: false if no range is bigger, as when the whole text is selected.

### [`CTextEditing::MoveToBlock`]

Moves the caret to before the `{` of the block it is in, or to after its `}`.  It does nothing if the caret is in no
block.

- `bEnd`: true for the block's end.
- `bSelect`: true to select to where the caret goes.

### [`CTextEditing::AddTextRanges`]

Adds to pasDest the ranges the text itself has around uiStart to uiEnd, for FindExtension to choose from:

- the word it is in ([`CTextNavigation::FindWordOver`]);
- the inside of the quotes around it, and the quotes with it;
- the inside of the brackets around it, and the brackets with it;
- its first line from the indent to the line's end;
- its whole lines, from the first's start to after the last's line feed (a selection that ends at a line's start
  ends on the line before);
- the comment it is in;
- the whole text.

Some of these may not be around the range or bigger than it; FindExtension passes over those.

### [`CTextEditing::GetAnchorAndCaret`]

Sets psDest to the caret and the anchor, the anchor [`MAX_SIZE`] if nothing is selected.

### [`CTextEditing::IsExtended`]

Whether the caret and the anchor are still as Extend Selection or Shrink Selection last left them, so the selections
kept to shrink to are still good.

### [`CTextEditing::StartBox`]

Makes sure there is a box whose caret corner can be moved.  If there is one it is kept.  Otherwise a box starts with
its caret corner at the caret and its anchor corner at the selection's anchor, or at the caret too if nothing is
selected.

- Returns: false, with no box made, if the view has no rows.

### [`CTextEditing::MoveBoxCorner`]

Moves the box's caret corner as eMove says ([`ETextBoxMove`]), starting a box first if there is none, and puts the
caret at the position nearest it.  It does nothing if the view has no rows.

A row up or down stops at the first and the last row and keeps the corner's x, which can be past the new row's end.
Left and Right step by a character from the position nearest the corner's x, and don't go past the row's ends.

- `eMove`: [`TBM_RowUp`], [`TBM_RowDown`], [`TBM_Left`], [`TBM_Right`], [`TBM_RowStart`] or [`TBM_RowEnd`].

### [`CTextEditing::PlaceBoxCaret`]

Puts the caret at the position nearest the box's caret corner, drops the anchor, and tells the view that the marks
changed and to show the caret.

### [`CTextEditing::EndBox`]

Ends the box, if there is one, and tells the view the marks changed.  The caret stays where it is, at the box's
caret corner.  The edits that work at the caret alone call it first.

### [`CTextEditing::SelectBoxLines`]

Turns the box into a selection of its rows' whole lines, from the start of the top row's line to after the line
feed of the bottom row's.  The edits that work on lines call it first.  It does nothing without a box or in a text
that isn't editable.

### [`CTextEditing::IsBoxRowReached`]

Whether row uiRow has a position at the box's left edge, so what is typed in the box goes there and not at the row's
end.  It asks the view for the position nearest the left x and whether that position's x is the left x exactly.

This is a trap: a row long enough, but with no gap between characters at exactly that x, counts as not reaching.
That happens where characters differ in width.  Backspace and Delete in a box with no width then leave that row
alone.

### [`CTextEditing::FindBoxReferenceRow`]

Finds the row whose edit says where the box goes after it: the caret corner's row if it reaches the box's left edge,
else the first row from the top that does, else the caret corner's row.

- Returns: the row, counted from the box's top row.

### [`CTextEditing::TypeInBox`]

Replaces each of the box's rows' ranges with szText, as one edit (ReplaceBoxRanges).  An empty string takes the
ranges out.

### [`CTextEditing::DeleteInBox`]

Deletes in the box, as one edit.  A box with width has each row's range taken out.  A box with no width is a caret
on every row: the character before it, or after it, is taken out on each row that reaches the box (IsBoxRowReached),
never past the row's start or end, so lines aren't joined.

- `bBackwards`: true for Backspace, false for Delete.

### [`CTextEditing::PasteInBox`]

Pastes szSource in the box, as one edit, its line ends made insertable first.  If it has as many lines as the box
has rows, one line goes on each row; a line feed at its very end isn't counted.  Otherwise all of it goes on every
row.  In a single line text all of it always goes on every row.  NULL or an empty string does nothing.

### [`CTextEditing::CopyBox`]

Appends each of the box's rows' ranges to pszDest, a line feed between one row's and the next.

### [`CTextEditing::ReplaceBoxRanges`]

Replaces each of the box's rows' ranges with its text, as one edit that one undo puts back.  The box is then left
with no width, at the x after the text put in on the reference row (FindBoxReferenceRow).  If any of the text has a
line feed in it the rows no longer line up, so the box ends, with the caret after the last row's text.  It does
nothing in a text that isn't editable.

- `pasRanges`: the rows' ranges, top to bottom.
- `paszTexts`: a text for each row, or NULL.
- `szText`: the text for every row when paszTexts is NULL.

### [`CTextEditing::InsertText`]

Puts szText into the document at uiPosition.  With RemoveText it is how every edit changes the text.  It first begins
the edit in the history if none is begun ([`CTextDocument::StartEdit`]); every command of this class has begun one by
then.  An empty string does nothing.

### [`CTextEditing::RemoveText`]

Takes the bytes from uiStart up to uiEnd out of the document, first beginning the edit in the history if none is
begun.  An end that isn't after the start does nothing.

### [`CTextEditing::ReplaceSelection`]

Takes out the selection, if there is one, and puts szText in at the caret.  The caret follows the text put in, so it
is left after it, with nothing selected.

### [`CTextEditing::ReplaceEachRange`]

Replaces each range with its text, working from the last range to the first so that each range is still where it
was when its turn comes.  It is called inside an edit, by ReplaceRanges and ReplaceBoxRanges.

- `asRanges`: the ranges, in order and not overlapping.
- `uiNumRanges`: how many there are.
- `paszTexts`: a text for each range, or NULL.
- `szText`: the text for every range when paszTexts is NULL.

### [`CTextEditing::DeleteSelection`]

Takes the selection out of the text and drops the anchor.

- Returns: false if nothing was selected.

### [`CTextEditing::FindLines`]

Adds to pauiLineStarts the start of each line from uiStart's line to uiEnd's.  The line uiEnd is on isn't added if
uiEnd is at its very start, unless it is uiStart's line too: a selection that ends at the start of a line doesn't
take that line.

### [`CTextEditing::IndentLines`]

Puts a tab at the start of each line from uiStart's to uiEnd's (FindLines) that has anything on it.  A selection
that started at the very start of its first line still starts there after (KeepSelectionStart).

### [`CTextEditing::OutdentLines`]

Takes a tab off the start of each line from uiStart's to uiEnd's (FindLines), or, on a line that starts with spaces,
up to a tab's width of them.

### [`CTextEditing::AppendIndent`]

Appends to pszDest the spaces and tabs that the line uiPosition is on starts with, as far as uiPosition and no
further.  It is the indent a new line started from there gets.

### [`CTextEditing::IsBraceBefore`]

Whether the last thing before uiPosition on its line, spaces and tabs aside, is a `{`, so that what follows is a
level deeper.  It is always false unless the text is code (SetBraceIndent).

### [`CTextEditing::AlignClosingBrace`]

Moves a `}` just typed under the line of the `{` it closes.  It looks at the character before the caret; if it is the
first thing on its line and has a `{` that opens it ([`CTextNavigation::FindOpeningBracket`]), the line's indent is
replaced with the indent of the `{`'s line and the caret is put back after the `}`.  A `}` that closes nothing, or
that has something before it on its line, is left where it is.

### [`CTextEditing::FindLinesSelected`]

Finds the whole lines the selection is over, or the caret's line.  A selection that ends at the very start of a
line doesn't take that line.

- `puiStart`: set to the first line's start.
- `puiEnd`: set to the last line's end, before its line feed.

### [`CTextEditing::KeepSelectionStart`]

Puts the selection's start back at uiStart, after text put in at the start of its first line has pushed it along.
It sets the anchor if the anchor was the start, else the caret; a caret with no selection is left where it is.

- `uiStart`: where the selection started before the edit.
- `bAnchorFirst`: whether the anchor was before the caret then.

### [`CTextEditing::BeginEdit`]

Begins an edit: clears mbEdited and has the document note the caret and the anchor as they are now, for an undo of
the edit to put back ([`CTextDocument::BeginEdit`]).  It then clears an anchor that is at the caret, which selects
nothing, so that an edit that moves only the caret doesn't make it a selection.

### [`CTextEditing::BeginEditIfEditable`]

Begins an edit as BeginEdit does, and returns whether the text is editable.  An edit command calls it first and
does nothing more if it answers false.

### [`CTextEditing::EditDone`]

Ends an edit.  If the document changed it keeps the edit (KeepEdit), clears
mbCaretAtRowEnd and the x Up and Down hold, and tells the view the text was edited.  If the document didn't change
it drops the edit from the history ([`CTextUndo::DropEdit`]) and tells the view only that the marks may have changed.

### [`CTextEditing::KeepEdit`]

Ends the edit in the document, which counts the change and keeps the text in the history with the caret and the
anchor as they are now ([`CTextDocument::EndEdit`]).  It then tells the view what was kept: [`TUC_Kept`] for a new
state or [`TUC_Merged`] for typing that went on the state before, each with the history's current id from before
and after.  Nothing is told for the history's first state or for a load.

### [`CTextEditing::LoadUndo`]

Changes the text to state uiIndex of the history, for Undo, Redo and UndoTo.  It has the document load the state
([`CTextDocument::Load`]), puts the caret and the anchor where the state says, ends a box, and has the document count
the change ([`CTextDocument::EndEdit`]).  It then tells the history the load is done ([`CTextUndo::Loaded`]), and the
view that the text was edited and [`TUC_Undone`] or [`TUC_Redone`].  The load is over before the view is told, so an
edit the view makes in its TextEdited is kept, as a state after the one loaded.

If the state's text is the same as the text now, the view is told MarksChanged in place of TextEdited, and the change
isn't counted.

- Returns: false, with nothing changed, if the document keeps no history or the index isn't a state other than the
  current one.

### [`CTextEditing::UndoChanged`]

Fills in an [`STextUndoChange`] with eChange and the two ids and passes it to the view's
[`CTextEditingView::UndoChanged`].
