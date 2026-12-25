## [`STextDocumentChange`]

An edit of a text document, as its listeners are told it.  [`CTextDocument::Insert`] and [`CTextDocument::Remove`]
each fill one in and pass it to every listener's [`CTextDocumentListener::DocumentChanged`], after the text and the
line starts have changed.  Positions are bytes of the UTF-8 text and lines are numbered from 0.

The start is the same before and after the edit.  For text put in, uiEnd is where that text ends in the text as it
is now.  For text taken out, uiEnd is where it ended in the text as it was: those bytes are gone when the listener is
told.

### [`STextDocumentChange::eChange`]

Which edit it was: [`TDC_Inserted`] for text put in, [`TDC_Removed`] for text taken out.

### [`STextDocumentChange::uiStart`]

The position where text was put in, or of the first byte taken out.

### [`STextDocumentChange::uiEnd`]

The position after the last byte put in, in the text as it is after the edit, or after the last byte taken out, in the
text as it was before.

### [`STextDocumentChange::uiLine`]

The line uiStart is on.

### [`STextDocumentChange::uiLines`]

How many line feeds were put in or taken out, so how many lines the text gained or lost.

### [`STextDocumentChange::bLineStart`]

For text put in: whether it went in at the very start of line uiLine.  For text taken out: whether whole lines went,
the range starting at a line's start and ending at a later line's start.  A listener that keeps something for each
line reads it to tell which lines moved: WindowLib's [`CTextLineGaps`] and [`CTextBackgrounds`] do.

### [`STextDocumentChange::Length`]

Returns how many bytes were put in or taken out: uiEnd less uiStart.

### [`STextDocumentChange::LastLine`]

Returns uiLine plus uiLines: the line uiEnd is on, in the text as it is now for text put in and as it was for text
taken out.

## [`CTextDocumentListener`]

Told each edit of a text document, after the text and its lines changed.  It is how anything that holds positions or
line numbers stays in step with the text.  A class derives from it, writes DocumentChanged and is added with
[`CTextDocument::AddListener`]; the document only points at it and never frees it.

[`CTextEditing`] is one, for the caret and the selection.  In WindowLib what a text area keeps beside its text are:
styles ([`CTextSpans`]), backgrounds ([`CTextBackgrounds`]), gaps below lines ([`CTextLineGaps`]) and marked occurrences
([`CTextAreaOccurrences`]).  [`CMergeView`] is one to tell its merge of the edits to the result.

A listener is told of [`CTextDocument::Insert`] and [`CTextDocument::Remove`] only.  [`CTextDocument::SetText`] and
[`CTextDocument::Append`] tell no one.

### [`CTextDocumentListener::DocumentChanged`]

Called by the document for each edit, with what changed.  The text and the line starts are already the new ones, so
the listener can read the document.  An undo or a redo arrives as a removal and then an insertion of the part that
differs.

- `psChange`: the edit, the document's own for the length of the call.

## [`CTextDocument`]

A UTF-8 text being edited: its lines, its undo history and its listeners.  WindowLib's [`CTextArea`] and
[`CTextField`] each have one, with a [`CTextEditing`] that makes the edits.

The whole text is one buffer, a [`CChars`], not a list of lines.  Beside it is a collection of the position of the
first byte of every line, so finding a line's start is one read and finding the line a position is on is a binary
search (FindLine).  A line ends at a line feed.  A text always has at least one line, and a text that ends with a
line feed has an empty line after it.

The text is edited in two ways only, Insert and Remove.  Each moves the buffer's bytes after the change, puts the
line starts right, and then tells every listener ([`CTextDocumentListener`]) what changed, in the order they were
added.  An Insert past the end of the text does nothing, and a Remove stops at the end.

SetText and Append are not edits.  They find the line starts again and do nothing else: no listener is told, the
history is left as it is and the change count doesn't move.  So a caller that sets the text puts right what was
anchored to the old one, as [`CTextArea`] does with [`CTextEditing::Reset`] and [`CTextEditing::ClearUndo`].

The history is a [`CTextUndo`], which the document owns and its editor drives through it:

- BeginEdit (or StartEdit) notes the caret and the selection's anchor before an edit.
- The editor makes the edit's changes with Insert and Remove.
- EndEdit counts the change and keeps the text in the history with the caret and anchor after it.
- KeepState keeps the text as a state of the history when something else changed, not the text.
- Load changes the text to a state of the history, for an undo or a redo, changing only the parts that differ, each
  in its own place, so the listeners move as little as they can.

A change made with Insert or Remove outside an edit is not counted or kept by itself: the next edit's state holds
it.  A document that isn't undoable (SetUndoable) keeps no history.

The history starts by itself, with the text as it is before the first edit (BeginEdit, KeepState).  A caller that sets
the text later clears the history with ClearUndo, or an undo would bring the old text back.

### [`CTextDocument::mszText`]

The text, UTF-8 with a zero at its end.

### [`CTextDocument::mauiLineStarts`]

The position of the first byte of each line, in order.  There is always at least one, 0.  Insert and Remove keep it
right as they go; SetText and Append find the starts again (FindLineStarts).

### [`CTextDocument::mcNavigation`]

The navigation over mszText, which finds characters, lines and words in it ([`CTextNavigation`]).  Init points it at
the text and GetNavigation returns it.

### [`CTextDocument::mcUndo`]

The history: the text after each edit.

### [`CTextDocument::mbUndoable`]

Whether edits are kept in the history.  Init sets it true and SetUndoable changes it.  While it is false EndEdit
keeps nothing, CanUndo and CanRedo are false and Load does nothing.

### [`CTextDocument::muiChangeCount`]

How many times EndEdit has been called.  Init sets it to 0.

### [`CTextDocument::mapcListeners`]

The listeners, in the order they were added.  The document points at them and doesn't free them.

### [`CTextDocument::Init`]

Initialises the document with a copy of szText, finds its line starts, and initialises the navigation and an empty
history.  The document is undoable, has no listeners and a change count of 0.  The history isn't started: the first
BeginEdit or KeepState starts it, or ClearUndo.

- `szText`: the text, or NULL for an empty one.

### [`CTextDocument::Kill`]

Frees the collection of listeners, the history, the line starts and the text.  The listeners themselves are not told
and not freed.

### [`CTextDocument::AddListener`]

Adds pcListener at the end of the listeners, to be told every edit from now on.  It isn't checked for being there
already: added twice, it is told twice.

### [`CTextDocument::RemoveListener`]

Removes pcListener from the listeners, keeping the others in their order.  It does nothing if it isn't one.

### [`CTextDocument::SetText`]

Replaces all of the text with a copy of szText and finds the line starts again.  It is not an edit: no listener is
told, the history keeps its states of the old text and the change count stays.  A caret kept by a [`CTextEditing`] is
left where it was, which can be past the end of the new text.

- `szText`: the new text, or NULL for an empty one.

### [`CTextDocument::Append`]

Adds szText to the end of the text and finds the line starts from where it was added.  It is not an edit either: no
listener is told and nothing is kept, so what is anchored to the text stays where it is, even at its end.  It is for a
text that grows, a log say, which shouldn't keep a history of every line; WindowLib's text area appends through it.
NULL adds nothing.

### [`CTextDocument::Insert`]

Puts szText into the text at uiPosition.  The starts of the lines after the position's line move on by the text's
length, a start is added for each line feed in it, and then every listener is told with a [`TDC_Inserted`] change.  An
empty string changes nothing and tells no one.

- `uiPosition`: where the text goes; one past the end of the text changes nothing and tells no one.

### [`CTextDocument::Remove`]

Takes out the bytes from uiStart up to, but not including, uiEnd.  The starts of the lines that began in the range
are removed, those after it move back by its length, and then every listener is told with a [`TDC_Removed`] change.
A range whose end isn't after its start changes nothing and tells no one.  An end past the text's is the text's.

### [`CTextDocument::Text`]

Returns the text, which ends with a zero.  The pointer is good until the text next changes.

### [`CTextDocument::Length`]

Returns the text's length in bytes, the zero at its end not counted.

### [`CTextDocument::GetChangeCount`]

Returns how many edits have ended: one more for every edit and for every undo and redo that changed the text.  An
owner keeps the count it last saw to tell whether the text has changed since, as the IDE does to know whether a
file's outline is still that of its text.  It counts edits, not texts: an edit undone leaves the text as it was and
the count two higher.

### [`CTextDocument::GetNavigation`]

Returns the document's navigation, for finding characters, lines, words and brackets in its text.

### [`CTextDocument::NumLines`]

How many lines the text has, at least one.

### [`CTextDocument::GetLineStart`]

Returns the position of the first byte of line uiLine, or the end of the text for a line number past the last.

### [`CTextDocument::GetLineEnd`]

Returns where line uiLine ends: the position of its line feed, or the end of the text for the last line and any
number past it.  On a line that ends with a carriage return and a line feed that is after the carriage return;
[`CTextNavigation::FindLineEnd`] gives the position before it.

### [`CTextDocument::FindLine`]

Returns the number of the line uiPosition is on: the last line that starts at or before it, found by a binary search
of the line starts.  A position past the end of the text gives the last line.

### [`CTextDocument::SetUndoable`]

Sets whether edits are kept in the history.  It only sets the flag: the states already kept stay, so the caller
clears the history after changing it, as [`CTextEditing::SetEditable`] does.

### [`CTextDocument::IsUndoable`]

Whether edits are kept in the history.

### [`CTextDocument::GetUndo`]

Returns the history, for the editor to say an edit is typing ([`CTextUndo::Typed`]), to ask for ids and to end a load
([`CTextUndo::Loaded`]).

### [`CTextDocument::BeginEdit`]

Begins an edit in the history with the caret and the selection's anchor as they are before it
([`CTextUndo::BeginEdit`]).  A second call replaces what the first noted.  In an undoable document whose history
hasn't been started it starts it first (ClearUndo), so that the first edit can be undone.

- `uiAnchor`: where the selection started, or [`MAX_SIZE`] for none.

### [`CTextDocument::StartEdit`]

Begins an edit as BeginEdit does, unless one has been begun already.  [`CTextEditing`] calls it before every change
it makes, so an edit made of several changes keeps the caret from before the first.

### [`CTextDocument::EndEdit`]

Ends an edit: adds one to the change count and keeps the text in the history with the caret and anchor after the
edit ([`CTextUndo::Keep`]).  A document that isn't undoable drops the edit instead.  It counts the change whether or
not the text changed; [`CTextEditing`] only calls it when it did.  It also ends the changes Load made, which count but
aren't kept.

- `uiCaret`: the caret after the edit.
- `uiAnchor`: the anchor after the edit, [`MAX_SIZE`] for no selection.
- Returns: what the history kept; [`TUK_None`] for a document that isn't undoable and for a load.

### [`CTextDocument::KeepState`]

Keeps the text as it is as a new state of the history ([`CTextUndo::KeepState`]).  It is for a change that isn't the
text's: something the text's view holds beside it, which an undo to the state before then takes back by itself.

In an undoable document whose history hasn't been started it starts it first (ClearUndo), so that there is a state
before to undo to.  A document that isn't undoable keeps nothing, and drops an edit that was begun.

It doesn't add to the change count.  The text hasn't changed, and the count is how an owner tells that it has: what
was worked out for the text as it was is still right.  The listeners are told nothing.

- `uiCaret`: the caret as it is.
- `uiAnchor`: the anchor as it is, [`MAX_SIZE`] for no selection.
- Returns: [`TUK_Pushed`] for the state kept; [`TUK_None`] for a document that isn't undoable and for a load.

### [`CTextDocument::ClearUndo`]

Forgets the history and starts it again with the text as it is, uiCaret and uiAnchor its positions.  A document that
isn't undoable is left with an empty history.

### [`CTextDocument::CanUndo`]

Whether there is a state to undo to: the document is undoable and the current state isn't the history's first.

### [`CTextDocument::CanRedo`]

Whether there is a state to redo to: the document is undoable and the current state isn't the history's newest.

### [`CTextDocument::Load`]

Changes the text to state uiIndex of the history, for an undo or a redo.  It asks the history for the places where the
text and the state differ ([`CTextUndo::FindPlaces`]) and moves the history to the state ([`CTextUndo::Loading`]).
Then, from the last place to the first, it takes out what is there and puts in the state's.  The listeners are told of
those places alone, each a removal and an insertion, so what is anchored outside them doesn't move.

The caller finishes the load: it puts the caret and anchor back, calls EndEdit, and then the history's
[`CTextUndo::Loaded`].  Until Loaded is called the history keeps no edit.  [`CTextEditing::LoadUndo`] does all of
this.

- `uiIndex`: the state, from [`CTextUndo::FindUndo`], [`CTextUndo::FindRedo`] or [`CTextUndo::FindId`].
- `puiCaret`: set to where the caret goes.
- `puiAnchor`: set to where the selection's anchor goes, [`MAX_SIZE`] for none.
- Returns: false, with nothing changed, if the document isn't undoable or the index isn't a state other than the
  current one.

### [`CTextDocument::FindLineStarts`]

Finds the line starts from uiFrom to the end of the text.  It removes the starts after uiFrom, makes sure line 0's is
there, and adds one after each line feed from uiFrom on.  The starts at or before uiFrom are taken to be right.

### [`CTextDocument::Changed`]

Calls DocumentChanged on every listener, in the order they were added, with psChange.
