# Text Editing and Undo

BaseLib has the parts of a text editor that draw nothing: the text and where its lines start, moving through it by
characters, words, lines and brackets, the caret, the selection and every edit as a command, and the history that
undo and redo go through.  WindowLib's text area and text field show the text and turn keys and the pointer into
these commands.  Because the editing is here, it is the same in both, and is tested without a window.

The page goes from the text up: the document, positions and their units, navigation, the caret and the selection,
the edits, and a text's history.  The two general undo classes come after: the undo stack the history is kept in,
which LogiCim uses too, and the undo log that puts the edits of many documents in one order, which the HCP65 IDE
uses.

## Parts

| Part | What it is |
|---|---|
| [`CTextDocument`] | The text, where its lines start, its history and how many times it was edited.  It tells its listeners each change. |
| [`CTextNavigation`] | Finds characters, lines, words, brackets, quotes and comments in the document's text. |
| [`CTextEditing`] | The caret, the selection and the edits of one document, shown by one view. |
| [`CTextEditingView`] | What shows the text: it answers the editing's questions about rows and is told what changed. |
| [`CTextUndo`] | The history of one text: the text after each edit, with the caret and selection before and after it. |
| [`CUndoStack`] | States in the order they were saved, and the one the editor has now.  A text's history is kept in one. |
| [`CUndoLog`] | The edits of many documents in the order they were made, in groups. |

A caller sets them up in this order.  The document comes first, as the editing listens to it, and the history is
started last, with the text and the caret as they then are:

```text
cDocument.Init(szText);
cEditing.Init(&cDocument, &cView);
cEditing.ClearUndo();

cEditing.Paste("hello");
cEditing.Undo();

cEditing.Kill();
cDocument.Kill();
```

The document owns its navigation and its history.  It holds neither the editing nor the view, and a listener is
only pointed at, so whoever made them ends them.

## Document

A [`CTextDocument`] keeps the whole text in one buffer, a [`CChars`] of UTF-8, with a zero at its end.  It isn't a
list of lines.  Beside the buffer is an array with the position of the first byte of every line, so finding the
line a position is on is a binary search ([`CTextDocument::FindLine`]) and finding a line's start is one read.

A line ends at a line feed.  A text always has at least one line, and a text that ends with a line feed has an empty
line after it.  Lines are numbered from 0.

[`CTextDocument::GetLineStart`] and [`CTextDocument::GetLineEnd`] give a line's two ends.  The end is the position of
its line feed, or the end of the text for the last line.  A line number past the last gives the end of the text
from both.

### Changing the text

The text is edited in two ways only:

- [`CTextDocument::Insert`] puts a string in at a position.
- [`CTextDocument::Remove`] takes out the bytes from a start up to, but not including, an end.

Each moves the bytes of the buffer after the change, and adds, removes or shifts the line starts after it.  The cost
is the length of the text after the change, not of the whole text.  An insert past the end of the text does nothing.
A remove's end is brought back to the end of the text, and a remove whose start isn't before its end does nothing.
Neither checks that a position is at the start of a character: that is the caller's to do.

After the text and the line starts have changed, the document tells every listener
([`CTextDocumentListener::DocumentChanged`]) with an [`STextDocumentChange`]:

| Field | Holds |
|---|---|
| `eChange` | [`TDC_Inserted`] or [`TDC_Removed`]. |
| `uiStart`, `uiEnd` | The bytes put in, as they are after the edit, or taken out, as they were before it. |
| `uiLine` | The line the start is on. |
| `uiLines` | How many line feeds were put in or taken out. |
| `bLineStart` | Text was put in at the very start of a line, or whole lines were taken out. |

Putting nothing in and taking nothing out change nothing and tell no one.

A listener is how anything that holds positions or line numbers stays in step with the text: the caret, a style
over a range, a mark on a line.  [`CTextDocument::AddListener`] and [`CTextDocument::RemoveListener`] add one and
take it away.  The listeners are told in the order they were added.

### What isn't an edit

[`CTextDocument::SetText`] replaces all of the text and [`CTextDocument::Append`] adds to its end.  They find the
line starts again and do nothing else: no listener is told, nothing goes into the history and the change count
stays as it is.  Append is for a log that grows, which shouldn't keep a history of every line.

So a caller that sets the text has to put right what was anchored to the old one.  WindowLib's text area moves the
caret to the start ([`CTextEditing::Reset`]) and starts the history again ([`CTextEditing::ClearUndo`]).

### Change count

[`CTextDocument::GetChangeCount`] is how many edits have ended: one more for every edit and for every undo and
redo.  An owner keeps the count it last saw to tell whether the text has changed since, as the IDE does to know
whether a file's outline and problems are still those of its text.  It counts edits, not changes of the text: an
edit undone leaves the text as it was and the count two higher.

## Positions, ranges and columns

**A position** is a count of bytes from the start of the UTF-8 text, a [`size`]
([Types and Objects](types.md#sizes-on-every-target)).  Position 0 is before the first byte and the text's length is
after the last.  The editing keeps its positions at the starts of characters.

**A character** is what the caret steps over ([`CTextNavigation::NextPosition`],
[`CTextNavigation::PreviousPosition`]):

- a code point, of one to four bytes;
- code points joined by zero width joiners, as an emoji made of several is: all of them are one character;
- a zero width joiner at a line's start or after another joiner, by itself;
- a carriage return with the line feed after it;
- a byte that doesn't start valid UTF-8, by itself.

Characters can only be found going forward, so the one before a position is found by stepping from the start of its
line.

**A range** is an [`STextRange`]: a start and an end, with the end not part of it.  **A selection** is two
positions, the anchor, where it started, and the caret.  Either can be first.  An anchor of [`MAX_SIZE`] means
nothing is selected, and so does an anchor at the caret.

**A column** is a count of characters from the start of a line ([`CTextNavigation::CountColumns`],
[`CTextNavigation::FindColumn`]).  A tab is one column and so is a character of four bytes.  Columns say nothing
about where a character is drawn.

**A row and an x** are the view's.  A row is a line as it is laid out, so a line that wraps has several, and an x
is in whatever the view measures in.  Up, down, home, end, pages and box selections work in rows and x, which is how
they work on wrapped lines and in fonts whose characters differ in width.

**The tab width** ([`CTextEditing::SetTabWidth`], 4 to start with) is used in one place: Back Tab takes that many
spaces off a line that starts with spaces.  The Tab key always types a tab character.  How wide a tab is drawn is
the view's business.

The parsers' [`STextPosition`], a pointer with a line and a column, is a different thing: it is where a parser has
got to ([Parsers and Markup](parsers-and-markup.md)).  The editor doesn't use it.

## Navigation

A [`CTextNavigation`] is given the document's text once and reads it as it is at each call.  It keeps nothing
else, so it is never out of date.  Positions go in and positions come out.

### Lines

[`CTextNavigation::FindLineStart`] goes back to just after the line feed before a position.
[`CTextNavigation::FindLineEnd`] goes forward to the line feed, or to the carriage return before it, so the end of a
line is where the caret can be typed at.  [`CTextNavigation::FindLineIndent`] is the first character of a line that
isn't a space or a tab.

### Words

A word is a run of letters, digits and underscores.  Every byte that isn't ASCII counts as a letter, so a word in
any script holds together.  A run of spaces is a word of its own, and any other character is a word by itself.

Words are found in three ways, each for one use:

| Function | The word | Used for |
|---|---|---|
| [`CTextNavigation::FindWordLeft`], [`CTextNavigation::FindWordRight`] | The start of the word or spaces before a position, or the end of those after it.  Spaces here include line ends. | Moving and deleting by words. |
| [`CTextNavigation::FindWordAround`] | The word, the run of spaces and tabs, or the single other character at a position.  Nothing at a line's end. | A double click. |
| [`CTextNavigation::FindWordOver`] | The run of letters, digits and underscores a caret or a selection is in or beside.  Nothing among spaces or punctuation. | Extend Selection. |

The last two differ on purpose.  A double click on a space selects the spaces.  Extend Selection from a space finds
no word, so it goes on to the next thing around: the quotes, the brackets or the line.

Because spaces include line ends for the first pair, a move by words from the end of a line crosses the line end
and the next line's indent in one step.

### Brackets, quotes and comments

The brackets are `(`, `[` and `{` and what closes them.

- [`CTextNavigation::FindMatchingBracket`] finds the partner of the bracket at a position, counting the brackets
  between as they nest.  It fails if there is none or if the partner found is of another kind, as in `(a]`.
- [`CTextNavigation::FindBracketsAround`] finds the nearest pair around a range.
- [`CTextNavigation::FindBlockAround`] finds the nearest `{` and `}` around a position.  A position just before a
  `{` is in the block around that one, not in it.
- [`CTextNavigation::FindQuotesAround`] finds the quotes, single or double, around a range.  It pairs the quotes of
  the range's line from the line's start, a backslash escaping the character after it, and never looks past the
  line.
- [`CTextNavigation::FindCommentAround`] finds the comment a range is in: from `//` to the line's end, unless the
  `//` is in quotes, or from `/*` to `*/`.

These read characters, not a language.  A bracket in a string or in a comment is paired like any other.

### Occurrences

[`CTextNavigation::FindOccurrences`] finds the other places a range's text is in the text, byte for byte, from the
start and without overlaps, up to a number the caller gives.  [`CTextNavigation::IsOccurrenceText`] says whether a
range is worth it: on one line and not only spaces.  WindowLib marks a selection's other occurrences with them.

## Caret and selection

A [`CTextEditing`] has one caret and one anchor.  Every move goes through [`CTextEditing::MoveCaret`].  A move that
selects starts a selection at the caret if there is none.  A move that doesn't select drops the selection and still
moves from the caret: Left with a selection goes one character left of the caret, not to the selection's start.

After every move the view is told that the marks changed and to show the caret.

| Move | Where the caret goes |
|---|---|
| Left, Right | One character. |
| Word Left, Word Right | The start of the word or spaces before, the end of those after. |
| Up, Down | The row above or below, as near as the row goes to the x that the first Up or Down started from.  Up from the first row goes to the start of the text and Down from the last to its end. |
| Page Up, Page Down | The row the view says is a page away ([`CTextEditingView::ScrollPage`]).  From the first or last row it doesn't move. |
| Home | The start of a wrapped row; then the line's first character that isn't a space; then the line's start, and back. |
| End | The end of a wrapped row, then the end of the line. |
| Document Home, Document End | The start and the end of the text. |
| Matching Bracket | To just before the partner of the bracket after the caret, or if there is none, of the one before it.  Beside no bracket, to just before the one that closes the nearest pair around it.  The same move again goes to the first bracket. |
| Block Start, Block End | Before the `{` of the block the caret is in, or after its `}`.  The same again goes out a block. |

Each of them but Matching Bracket has a selecting form.  [`CTextEditing::Select`] selects a range with the caret at its
end, [`CTextEditing::SelectAll`] the whole text, and [`CTextEditing::ClearSelection`] nothing.

For the pointer, [`CTextEditing::FindPositionAt`] gives the gap between characters nearest a point, where a press
puts the caret, and [`CTextEditing::FindCharacterAt`] the character under it, which a double click wants.
[`CTextEditing::MoveCaretTo`] moves the caret to a point.

**The caret at a row's end.**  Where a line wraps, the end of one row and the start of the next are the same position.
The editing keeps a flag with the caret that says which of the two it is drawn at.  End sets it, and so does a move to
another row or to a point when the view answers that the position is a row's end.  Every other move, and every edit
that changes the text, clears it.

### Extend Selection

[`CTextEditing::ExtendSelection`] grows the selection to the smallest range around it that is bigger.  The ranges
it chooses from are:

- the word ([`CTextNavigation::FindWordOver`]);
- the inside of the quotes around it, and the quotes with it;
- the inside of the brackets around it, and the brackets with it;
- its line without the indent, and its whole lines with their line feeds;
- the comment it is in;
- the whole text;
- any that a [`CTextSelectionRanges`] adds ([`CTextEditing::SetSelectionRanges`]).  The IDE adds the syntax of its
  parse.

[`CTextEditing::ShrinkSelection`] goes back through the selections it grew from.  They are forgotten as soon as the
selection changes in any other way or the text is edited.

### Box selections

A box selection is a rectangle of the view: the rows between its anchor's row and its caret's, each from the box's
left x to its right x ([`CTextEditing::BoxSelect`], [`STextBox`]).  It needs a view with rows.

[`CTextEditing::GetBoxRanges`] turns the box into one range for each row, by asking the view for the position at each
edge.  A row that doesn't reach the left edge has an empty range at its end.  A box with no width is a caret on every
row.

- Typing, Tab, Backspace, Delete, Paste and Cut act on every row's range, as one edit.
- Copy gives the rows' ranges joined by line feeds.
- Paste puts one line on each row if it is given as many lines as the box has rows, and otherwise all of its text
  on every row.
- The commands that work on whole lines (Back Tab, Delete Line, Duplicate, Move Lines, Comment Lines, Cut Line)
  turn the box into a selection of its rows' lines first.
- After its own edit the box is left with no width, after the text put in.  Text with a line feed in it ends the
  box.
- Any other move or edit ends the box too, and starts from the box's caret corner, where the caret is.  An undo ends
  it and puts the caret where the state has it.

While there is a box nothing else is selected.

## Edits

Every edit runs the same way:

1. It begins ([`CTextEditing::BeginEdit`]): the caret and the selection are noted as they are, for undo to put
   back.
2. It changes the document, only through [`CTextEditing::InsertText`] and [`CTextEditing::RemoveText`].
3. It ends ([`CTextEditing::EditDone`]): the edit is kept in the history, and the view is told what was kept
   ([`CTextEditingView::UndoChanged`]) and that the text was edited ([`CTextEditingView::TextEdited`]).

An edit that changed nothing, such as a Backspace at the start of the text, is dropped at step 3: nothing is kept
and the view is told only that the marks may have moved.

### What an edit does to the caret

The editing is one of the document's listeners, so its caret and anchor follow every change, whoever made it:

- **Text put in**: a position before the place stays.  One at the place or after it moves on by the text's length.
- **Text taken out**: a position at the text's start or before it stays.  One inside the text goes to its start, and
  one at its end or after moves back by its length.

So text typed at the caret pushes the caret along, and text taken out from under a selection's end leaves the end
where the text was.  A command then puts the caret where it wants it, as the table below says.

### Commands

| Command | What it does | The caret after |
|---|---|---|
| [`CTextEditing::Printable`] | One byte replaces the selection, or is put in at the caret.  With insert off it replaces the character after the caret, unless that ends the line. | After it. |
| [`CTextEditing::Tab`] | A tab character replaces the selection, or is put in at the caret.  With a selection over more than one line, a tab goes at the start of each of its lines that has anything on it instead. | After it; the selection stays over its lines. |
| [`CTextEditing::BackTab`] | Takes a tab, or up to a tab's width of spaces, off the start of each selected line, or of the caret's line. | Follows the text. |
| [`CTextEditing::Enter`] | A line feed and the indent of the line it is typed on. | After the indent. |
| [`CTextEditing::HomeEnter`], [`CTextEditing::EndEnter`] | A new line above or below the caret's line, with that line's indent; with [`CTextEditing::SetBraceIndent`] one below a line that ends with a `{` is a tab deeper. | On the new line. |
| [`CTextEditing::Backspace`], [`CTextEditing::Delete`] | Takes out the selection, or the character before or after the caret. | Where the text was. |
| [`CTextEditing::DeleteWordRemainingLeft`], [`CTextEditing::DeleteWordRemainingRight`] | Takes out the selection, or from the caret to the word's start or end. | Where the text was. |
| [`CTextEditing::DeleteLine`] | Takes out the selected lines, or the caret's line, with their line feed.  The last line takes the line feed before it. | At the same column of the line that takes its place. |
| [`CTextEditing::Duplicate`] | Copies the selection in front of itself, or the caret's line above itself. | With the second copy. |
| [`CTextEditing::MoveLines`] | The selected lines, or the caret's line, change places with the line above or below. | Goes with the lines. |
| [`CTextEditing::CommentLines`] | Puts the line comment mark on each selected line, or on the caret's line, if it has anything on it.  The marks all go in the column of the least indented.  Or takes the mark off each line that starts with it, after its indent. | The selection stays over its lines. |
| [`CTextEditing::ToggleBlockComment`] | Puts the block comment marks round the selection, or takes them off if it has them. | The selection stays; with none, between the marks. |
| [`CTextEditing::Cut`], [`CTextEditing::Copy`] | Appends the selection to the caller's string; Cut then takes it out.  Cut with nothing selected cuts the caret's line ([`CTextEditing::CutLine`]). | Where the text was. |
| [`CTextEditing::Paste`] | The text replaces the selection or is put in at the caret. | After it. |
| [`CTextEditing::PasteBlock`] | The text's lines go in as a column: the first at the caret, each one after at the same column of the next line down.  A line too short is filled out with spaces, and lines are added past the text's end. | After the last line's text. |
| [`CTextEditing::ReplaceRanges`] | Each of several ranges, in order and not overlapping, becomes one text or its own text. | Follows the text. |
| [`CTextEditing::MoveText`] | A range is moved, or copied, to another position. | The text is selected where it now is. |
| [`CTextEditing::ReplaceText`] | All of the text becomes another, if it differs. | The end. |

Each is one edit, so one undo takes it back whole: every range of a replace, every row of a box, every line of a
block paste.  The editing has no clipboard.  Cut and Copy fill a string and Paste is given one; WindowLib's
[`CTextEditingInput`] takes them to and from the clipboard.

[`CTextEditing::Printable`] takes one byte.  A character of several bytes reaches the text through Paste or a
replace.

### Line ends

The editing writes line feeds only.  Text that is pasted, or that replaces all of the text, has its line ends made
insertable first ([`CTextEditing::MakeInsertable`]): a carriage return with a line feed becomes a line feed, and a
carriage return alone becomes one too.  The texts of [`CTextEditing::ReplaceRanges`] go in as they are given.

A text set with carriage returns in it keeps them.  Navigation steps over a carriage return and its line feed as
one character, so a step never lands between them, and Delete at such a line's end takes both.  But an Enter there
adds a line feed alone, as [Not done](#not-done) says.

### Settings

Three settings change what the edits do, and a text can have any of them:

- **A text that isn't editable** ([`CTextEditing::SetEditable`]) can still be moved through, selected and copied
  from.  Every edit does nothing, and a Cut copies what it would have cut.  Its document keeps no history.
- **A single line text** ([`CTextEditing::SetSingleLine`]) gets no line feeds.  The Enters do nothing, line ends
  pasted in become spaces, lines don't move, and a Cut with nothing selected cuts nothing, as it would take the
  whole text.
- **Code** ([`CTextEditing::SetBraceIndent`]) is indented by its braces.  Enter typed after a `{`, with only
  spaces or tabs between, starts the new line a tab deeper.  If the next thing after the caret is then a `}`, it goes
  on a line of its own after the new one.  A `}` typed first on its line is moved under the line of the `{` it closes.

The comment marks are the caller's ([`CTextEditing::SetComments`]): what comments a line out and what opens and
closes a comment in a line.  The editing keeps the pointers and not copies, so they are literals.  Without them the
two comment commands do nothing.

## A text's history

The history is a list of states, oldest first.  A state is the text after an edit and four positions: the caret
and the anchor before the edit, and the caret and the anchor after it.  One of the states is the current one, the
text as it is now.

[`CTextEditing::ClearUndo`] starts the history: it forgets what there is and keeps the text as it is as the first
state.  A history that hasn't been started when the first edit begins is started then, with the text from before the
edit.  The first state is where the text started, and undo doesn't go past it.

### Keeping an edit

When an edit ends, [`CTextDocument::EndEdit`] counts the change and [`CTextUndo::Keep`] keeps the text.  What Keep
answers is an [`ETextUndoKeep`]:

| Answer | What was kept | The view is told |
|---|---|---|
| [`TUK_Started`] | The history was empty, so the text is its first state. | nothing |
| [`TUK_Pushed`] | A new state after the current one.  The states that were after it are gone. | [`TUC_Kept`] |
| [`TUK_Merged`] | The current state was replaced: typing went on the typing before it. | [`TUC_Merged`] |
| [`TUK_None`] | Nothing: an undo or a redo is being loaded, or the document keeps no history. | nothing |

The caret before the edit is the one noted when the edit began.  An edit made of several changes notes it once,
before the first ([`CTextDocument::StartEdit`]).

### Typing is one edit

A character typed goes on the state of the character before it, so a word comes back out in one undo and not a
letter at a time.  [`CTextUndo::MergesTyping`] merges only when all of these hold:

- the current state is the newest, and isn't the first state;
- this edit and the one kept before it were both a character typed ([`CTextUndo::Typed`]);
- it was typed where the last one left the caret, and not over a selection;
- less than the typing pause has gone by since the last one, 1,000 ms unless [`CTextUndo::SetTypingPause`] says
  otherwise;
- it isn't a line end, and isn't a space typed after something that isn't a space.

The last rule makes a word and the spaces before it one step.  Typing `ab cd  ef`, Enter and `gh` without a pause
makes five states, undone in turn as `gh`, the new line, two spaces with `ef`, a space with `cd`, and `ab`.

Only [`CTextEditing::Printable`] counts as typing.  A Tab, an Enter, a Backspace and a Delete are each a state: three
Backspaces take three undos.  A merged state keeps the caret from before its first character.

### A state for a change that isn't the text's

An owner sometimes holds something beside the text that the user changes and expects to undo with the text's undo:
which changes of a merge have been taken or ignored, say.  Such a change may alter no text, and an edit that changes
nothing is dropped, so it would have no state to undo.

[`CTextEditing::KeepState`] keeps one for it: the text as it is, as a new state after the current one.  The view is
told [`TUC_Kept`] as for an edit, so the owner can keep its own things under the new state's id.  An undo or a redo
over the state changes no text, puts the caret back, and tells the view [`TUC_Undone`] or [`TUC_Redone`], which is
when the owner puts its things back.

Such a state is like an edit's in every other way: it drops the states after it, counts towards the history's limit,
and has an id of its own.  It differs in three ways:

- It doesn't count as a change of the text ([`CTextDocument::GetChangeCount`]), and the view isn't told the text was
  edited, when it is kept or when it is undone or redone.
- It is never typing: typing before it and after it are two states.
- An owner that compares the current id with the id it saved sees a difference though the text is the same.

### Undo and redo

[`CTextEditing::Undo`] goes to the state before the current one and [`CTextEditing::Redo`] to the one after.
[`CTextEditing::UndoTo`] goes to the state with a given id, forward or back, over as many states as are between.
Each returns false if there is nowhere to go.

Loading a state doesn't replace the text.  [`CTextDocument::Load`] changes only the places where the text and the
state differ ([`CTextUndo::FindPlaces`]), and the listeners are told of those alone, so what is anchored outside them
doesn't move.  A place starts and ends at whole code points, so no listener is told of part of one.

An edit that changed the text in several places, as a rename does, is one state, and the history keeps where they
were.  Undoing or redoing that one edit changes each place on its own, and what is anchored between them stays where
it is.  A load over several states has one place, from the first difference to the last.

The caret and the selection are put back with the text: after an undo, as they were before the first edit undone,
and after a redo, as they were after the last edit redone.  A caret past the end of the text loaded is put at its
end, and an anchor past it is dropped.

A load isn't kept as an edit, but it counts as a change and the view is told the text was edited, and then
[`TUC_Undone`] or [`TUC_Redone`].  A load that changes no text doesn't count as a change: the view is told that the
marks changed and then [`TUC_Undone`] or [`TUC_Redone`], and not that the text was edited.  Typing after a load starts
a new state.

[`CTextEditing::GetUndoCaret`] says where the next undo or redo would put the caret without doing it.  WindowLib
uses it to show a change that is out of view before undoing it.

### What ends the redo side

- A new edit kept while the current state isn't the newest: the states after it are dropped.  A state kept with
  [`CTextEditing::KeepState`] does the same.
- [`CTextEditing::ClearUndo`], which drops them all.
- [`CTextEditing::SetEditable`], which clears the history whichever way it is set.

### Ids

Every state has an id, one higher than the last state made in its history.  After [`MAX_SIZE`] they start again at 1.
A merged state gets a new one, as it is another text.  The view is told each change of the history with the id before
and the id after ([`STextUndoChange`]), and [`CTextEditing::UndoTo`] goes back to one.

The ids have two uses.  An owner that keeps the id of the state it saved can tell when undo comes back to it: the
IDE shows a file as changed while its current id isn't the saved one.  And they let an owner keep an order of
edits across many texts, as the [undo log](#undo-log) does.

### Limits and cost

A history keeps 100 states ([`UNDO_STACK_MAXIMUM`]), so 99 undos.  A hundred and first drops the oldest, and the
second oldest becomes the state that can't be undone past.  Neither the view nor the owner is told.

The limit is in states and not in bytes.  The newest state is kept whole and every older one as how it differs from
the next ([Undo stack](#undo-stack)), so a long run of small edits to a big text takes little more than the edits' own
bytes.  A hundred edits that each replace all of a big text cost a hundred copies of it.

Keeping an edit reads the whole text, to find what it shares with the state before, and copies it.  So every key
typed costs a pass over the text and a copy of it.  An undo makes each state between the newest and the one wanted
in turn, a copy of the text each.

## Undo stack

A [`CUndoStack`] is the list of states with nothing about text editing in it.  A state is a string: the stack
doesn't know what is in it.  [`CTextUndo`] keeps a text in each, and LogiCim's [`CCircuitEditor`] keeps the whole
project, written out as text, after each change to a circuit.

| Call | Does |
|---|---|
| [`CUndoStack::Push`] | Drops the states after the current one, adds the state and makes it current.  Past the maximum the oldest goes. |
| [`CUndoStack::ReplaceCurrent`] | Makes the current state another string with a new id, and drops the states after it. |
| [`CUndoStack::FindUndo`], [`CUndoStack::FindRedo`] | Give the index of the state to go to, or [`ARRAY_ELEMENT_NOT_FOUND`]. |
| [`CUndoStack::Get`] | Makes a state's string. |
| [`CUndoStack::MoveTo`] | Makes a state the current one. |
| [`CUndoStack::FindId`] | Gives the index of the state with an id, if it is still kept. |

The stack never changes its owner's data.  To undo, the owner finds the index, gets the string, loads it into
whatever it edits and then calls MoveTo.

**Differences.**  Only the newest state is kept whole.  Each older one is kept as three things: how many bytes it
starts with that the next state starts with too, how many it ends with that the next ends with, and the bytes
between ([`SUndoSnapshot`]).

```text
newest         "the quick brown fox"                       kept whole
the one before  starts 4, ends 10, between "slow"          is "the slow brown fox"
```

[`CUndoStack::Get`] starts from the newest and works back through the differences to the one asked for.  The string
it returns is the stack's own and is good until the next call.  The oldest state can be dropped without touching
another, as each depends only on those after it.

**Selection only.**  A state can be marked as a change of the selection alone, as LogiCim marks one.  Find Undo
and Find Redo then come in two forms:

- plain, they skip such states: undo goes to the state before the last real change, and redo to the next real
  change, or to the last state if none of the rest is one;
- stepping, they go to the state before or after, whatever it is.

A text's history marks none, as moving the caret isn't a state.

**Marks.**  Each state carries four numbers ([`UNDO_STACK_MARKS`]) for its owner.  [`CTextUndo`] keeps the carets and
anchors in them.  LogiCim leaves them at zero.

## Undo log

Each text has its own history.  A [`CUndoLog`] is what makes one undo of many: it keeps the edits of every
document in the order they were made, so the newest edit anywhere is the next one undone.  The HCP65 IDE has one
for all its open files ([`CIDEEdit`]).

The log only records.  It never touches a document.  Its user does each undo with the document's own history and
tells the log what it did.

### Steps

A step ([`SUndoLogStep`]) is one of four things:

| Step | Holds | Undoing it is |
|---|---|---|
| An edit | The document's name and the ids of its state before and after. | Its history going back to the id before. |
| A rename ([`CUndoLog::Renamed`]) | The old name and the new. | The user's: it renames the file back. |
| A document made ([`CUndoLog::Created`]) | Its name and the one it was made beside. | The user's: it takes the document away and keeps its text in the step, for the redo. |
| A document taken away ([`CUndoLog::Deleted`]) | Its name, the one it was beside and its text. | The user's: it makes the document again from the text. |

A document is known by its name, which in the IDE is its file's name.

### Feeding the log

The log is fed from the view's [`CTextEditingView::UndoChanged`]:

- [`TUC_Kept`] becomes [`CUndoLog::Kept`], a new step.  The document's steps that were undone are dropped, as its
  history has dropped their states.
- [`TUC_Merged`] becomes [`CUndoLog::Merged`]: the document's last step gets the new id after.
- [`TUC_Undone`] and [`TUC_Redone`], from a document's own undo, become [`CUndoLog::Undone`] and
  [`CUndoLog::Redone`], which mark the step and return its group.

[`CUndoLog::RemoveDocument`] forgets a closed document's edits, as its history went with it.
[`CUndoLog::RenameDocument`] keeps a renamed document's edits under its new name.

### Groups

The steps logged between [`CUndoLog::BeginGroup`] and [`CUndoLog::EndGroup`] are one group, of any number of
documents: a rename's edits in twenty files, say.  Groups nest, and the outermost is the group.  A step logged
outside a group is a group of its own.

Undo and redo go by groups:

- [`CUndoLog::FindUndoGroup`] is the group of the newest step not undone.  The user undoes each of its steps that
  isn't undone, newest first, and marks it ([`CUndoLog::MarkUndone`]).
- [`CUndoLog::FindRedoGroup`] is the group of the step undone last.  The user redoes its undone steps, oldest
  first ([`CUndoLog::MarkRedone`]).

A document's own undo of a step returns the step's group for this.  The user then undoes the rest of the group, as
the IDE does, so a group isn't left half undone.

A new edit of one document drops only that document's undone steps.  The undone steps of other documents stay and
can still be redone.

The log keeps 1,000 steps ([`UNDO_LOG_MAXIMUM`]) and drops the oldest past that.

## Who uses it

**WindowLib.**  [`CTextArea`] and [`CTextField`] each have a document and an editing, and are the editing's view: they
lay the text out in rows and answer for them.  [`CTextEditingInput`] gives both the same keys and pointer moves.  The
text area's styles, backgrounds, line gaps and found occurrences are document listeners ([`CTextSpans`],
[`CTextBackgrounds`], [`CTextLineGaps`], [`CTextAreaOccurrences`]).  These are on
[Text Area](../windowlib/text-area.md).

**The HCP65 IDE.**  Each open file is shown in a text area.  [`CIDEEdit`] keeps the undo log, [`CIDEDocumentAnchor`]
is a listener that keeps the places of the navigation history on their text, and [`CIDEEditorTab`] adds its parse's
ranges to Extend Selection.  The IDE's inspections use the navigation's character tests
([`CTextNavigation::IsWordChar`], [`CTextNavigation::IsSpaceOrTab`]) on their own.  Undo across files is on the IDE's
[Editing](../../ide/design/editing.md#undo) page.

**LogiCim.**  [`CCircuitEditor`] keeps its undo in a [`CUndoStack`]
([LogiCim Design](../../logicim/design.md#editor)).

## Tests

All of this is tested in TestBaseLib, without a window.  HCP65's TestBaseLib65 runs the same tests compiled for the
65C64 and the W65C816.

| Test | Checks |
|---|---|
| TestTextDocument | Line starts, what an insert and a remove tell the listeners, set and append, the history through the document, an edit of several places undone and redone, a state kept for a change that isn't the text's, a document that isn't undoable, positions past the end. |
| TestTextNavigation | Characters (two bytes, a joined emoji, a carriage return and line feed, a bad byte), positions inside a character and past the end, lines, words in their three forms, brackets, quotes, comments, occurrences. |
| TestTextEditing | Typing, moving, up and down, selecting, the character under a point, tabs and indents, moving lines, comments, the line commands, undo, moving text, Extend Selection, boxes, block paste, positions inside a character, a history that wasn't started, a text that isn't editable, a single line text, a change made straight to the document, an edit that changes nothing, replacing all of the text, a state kept for a change that isn't the text's. |
| TestTextUndo | What merges as typing, loading a state, the difference between two texts with characters of several bytes, an edit's places, a state kept for a change that isn't the text's. |
| TestUndoStack | The stack's states, its maximum, selection-only states and a state pushed from its own string; and the log: two documents, groups, renames, documents made and taken away, an undo over several states, its maximum.  Both with a maximum of 0. |

The editing's tests use a view from TestLib, [`CTestTextEditingView`], whose rows are the lines and whose characters
are all as wide as each other.  One test, of a box's keys, uses a view that wraps.  Other moves on wrapped rows are
tested by WindowLib's tests of the text area.

No test of BaseLib's checks these: the Matching Bracket and block moves as commands (the navigation under them is
tested, and TestWindowLib runs Matching Bracket through its key), and the typing pause against a real clock.

## Not done

- Only a zero width joiner joins code points into a character.  A letter with a combining accent, the two halves of
  a flag, and an emoji with a skin tone are each two characters: the caret stops between them and a Backspace takes
  half.
- [`CTextEditing::Printable`] takes one byte, and WindowLib's key events carry one.  A character of several bytes
  typed a byte at a time is one edit for each byte, and the text isn't UTF-8 between them.
- [`CTextDocument::SetText`] leaves the history and the caret alone.  Without a ClearUndo after it, Undo brings the
  old text back; without a Reset, the caret can be left past the end of the new text.
- A change made straight to the document, not through the editing, isn't an edit: the change count doesn't move
  and nothing is kept.  The next edit's state holds it, and that edit's undo takes both out.
- In a text whose lines end with a carriage return and a line feed, Enter adds a line feed alone, so the line
  ends are then mixed.  The IDE puts the carriage returns back as it saves a file that had them.
- [`CTextDocument::GetLineEnd`] and [`CTextNavigation::FindLineEnd`] differ on such a line: the document's is the
  line feed, after the carriage return, and the navigation's is before it.
- A row of a box selection counts as reaching the box only if a gap between two of its characters is at exactly
  the box's left x.  With characters of different widths a row long enough can have none there, and a Backspace
  or Delete in a box of no width then passes that row by.
- An edit that takes text out and puts the same text back, as a replace of `a` with `a` does, is kept as a state and
  counted as a change though the text is the same.  Its undo changes no text.
- An unpaired quote earlier on a line ends [`CTextNavigation::FindQuotesAround`]'s search: nothing after the
  apostrophe of `don't` is found.  [`CTextNavigation::FindOccurrences`] can return a place that overlaps the range
  asked about: for the middle two letters of `aaaa` it gives the first two and the last two.
- Brackets and quotes are read without a language.  The `(` of `f(")", x)` is paired with the `)` in the string.
  Quotes are paired a line at a time, so a string over several lines isn't found.
- Every byte that isn't ASCII is a letter, so a dash or a quotation mark that isn't ASCII is part of the word
  beside it.
- Columns count characters and a tab is one.  A block pasted into lines indented with tabs and with spaces goes in
  at the same count of characters, which isn't the same place on the screen.
- The history's limit is 100 states whatever their size, and each edit kept reads and copies the whole text.
  Nothing bounds the memory of a history of big changes.
- A state is a string that ends at its first zero byte, so a stack can't keep data with zeros in it.
