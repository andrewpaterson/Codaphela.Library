## [`CTextUndo`]

The undo history of a text being edited: its text after each edit.  The states are kept in a [`CUndoStack`], oldest
first, and one of them is the current one, the text as it is now.  With each state go four positions, in the stack's
marks: the caret and the selection's anchor before the edit that made it, and the caret and the anchor after it.  An
anchor of [`MAX_SIZE`] means nothing was selected.

A [`CTextDocument`] owns one, and [`CTextEditing`] drives it through the document.  It never changes a text: it is
given the text to keep and hands back the text to load.

How an edit is kept:

- BeginEdit notes the caret and the anchor as they are before the edit.
- Typed says the edit is one character typed, and where.
- Keep, when the edit is over, keeps the text with the caret and the anchor after it.  It answers with an
  [`ETextUndoKeep`]: [`TUK_Started`] if the history was empty and the text is now its first state, [`TUK_Pushed`] for
  a new state, [`TUK_Merged`] if typing went on the state of the typing before it, and [`TUK_None`] if nothing was
  kept because a load is under way.
- Changed is told of each place the edit changes, as it changes it.
- DropEdit ends an edit that changed nothing, without keeping anything.
- KeepState keeps the text as a new state though nothing changed it, for a change that isn't the text's: something
  its view holds beside it.

An edit that changes the text in several places, as a rename does, is one state.  Where the places were is kept with
it, so that an undo or a redo changes each of them on its own, and what is anchored to the text between them stays
where it is.

The first state is where the text started, and undo doesn't go past it.  The history has to be started with Clear
and a text: if it is left empty, the first edit's text becomes the first state and that edit can't be undone.

Typing is merged so that a word comes back out in one undo (MergesTyping has the rules).  The pause that ends a run
of typing is 1,000 ms ([`TEXT_UNDO_TYPING_PAUSE`]) unless SetTypingPause changes it, measured with
[`GetDebugTickCount`].

How a state is loaded, for an undo or a redo ([`CTextDocument::Load`] and [`CTextEditing::LoadUndo`] do this):

- FindUndo, FindRedo or FindId gives the index of the state, and CanLoad says whether it can be loaded.
- GetLoadText gives its text and where the caret and anchor go.
- FindPlaces says which parts of the text differ from the state's, so only those are changed.
- Loading moves the history to the state.  Until Loaded is called nothing is kept, so the changes that put the
  loaded text in aren't taken for an edit.

The history keeps 100 states ([`UNDO_STACK_MAXIMUM`]), as its stack is initialised with the default, and drops the
oldest past that.  Each Keep reads and copies the whole text.

### [`CTextUndo::mcStack`]

The states: each a text, with the caret and anchor before its edit in marks 0 and 1 and after it in marks 2 and 3.

### [`CTextUndo::mbEditStarted`]

Whether BeginEdit has noted the caret and anchor for the edit being made.  Keep and DropEdit clear it.

### [`CTextUndo::muiEditCaret`]

The caret before the edit being made, as BeginEdit noted it.  Keep sets it to the caret after the edit if no edit
was begun.

### [`CTextUndo::muiEditAnchor`]

The selection's anchor before the edit being made, noted with muiEditCaret; [`MAX_SIZE`] for no selection.

### [`CTextUndo::mbTyping`]

Whether the edit being made is one character typed.  Typed sets it; Keep and DropEdit clear it.

### [`CTextUndo::mbLastTyping`]

Whether the last edit kept was one character typed.  Keep copies mbTyping into it; Clear and Loaded clear it, so
typing after either starts a new state.

### [`CTextUndo::mcTyped`]

The character typed in the edit being made, set by Typed.

### [`CTextUndo::mcLastTyped`]

The character typed in the last edit kept, copied from mcTyped by Keep.  MergesTyping reads it to end a word at the
first space after it.

### [`CTextUndo::muiTypedAt`]

Where the character of the edit being made was typed: the caret before it, or [`MAX_SIZE`] if it replaced a
selection.  Typed sets it.

### [`CTextUndo::muiTypedEnd`]

The caret after the last edit kept, or after the last load.  Typing merges only if it starts here.

### [`CTextUndo::miTypedTime`]

When the last character typed was kept, in milliseconds from [`GetDebugTickCount`].

### [`CTextUndo::miTypingPause`]

How many milliseconds without a key end a run of typing: a character typed this long after the last one starts a new
state.  Init sets it to 1,000 and SetTypingPause changes it.

### [`CTextUndo::mbLoading`]

Whether a state is being loaded.  Loading sets it and Loaded clears it.  While it is set BeginEdit notes nothing and
Keep keeps nothing.

### [`CTextUndo::masEditing`]

The places the edit being made has changed so far, in order, with something unchanged between each two.  Changed adds
to it; Keep and DropEdit empty it.

### [`CTextUndo::masPlaces`]

The places of the edits kept that changed the text in more than one, each edit's together and in order, under the id
of the state it made.  An edit that changed one place has none here.  KeepPlaces adds to it and Clear empties it.

### [`CTextUndo::Init`]

Initialises the history empty, with the typing pause at 1,000 ms.  It keeps no text: Clear starts the history.

### [`CTextUndo::Kill`]

Frees the stack and its states, and the places kept.

### [`CTextUndo::BeginEdit`]

Notes the caret and the selection's anchor as they are before an edit, for an undo of the edit to put back.  A call
while an edit is already begun replaces what was noted.  It does nothing while a state is being loaded.

- `uiAnchor`: where the selection started, or [`MAX_SIZE`] for none.

### [`CTextUndo::IsEditStarted`]

Whether BeginEdit has been called for the edit being made.  [`CTextDocument::StartEdit`] asks it, to begin an edit
only if none is begun.

### [`CTextUndo::Typed`]

Marks the edit being made as one character typed.  [`CTextEditing::Printable`] calls it before it changes the text,
and Keep then decides whether the edit merges with the one before.

- `c`: the character.
- `uiAt`: the caret where it was typed, or [`MAX_SIZE`] if it replaces a selection, which never merges.

### [`CTextUndo::Changed`]

Notes that the edit being made took bytes out of the text, put bytes in, or both, at one position.
[`CTextDocument::Insert`] and [`CTextDocument::Remove`] call it for every change.  A change that touches or overlaps
places already noted becomes one place with them, and the places after it move along.  It does nothing while a state
is being loaded.

- `uiStart`: where the change is, in the text as it was just before it.
- `uiRemoved`: how many bytes were taken out there.
- `uiInserted`: how many were put in.

### [`CTextUndo::Keep`]

Keeps szText as the state after the edit being made, and ends the edit.  The caret and anchor before the edit are
those BeginEdit noted, or uiCaret and uiAnchor if no edit was begun.

- With no states it pushes the text as the first state and answers [`TUK_Started`].
- If the edit is typing that goes on the typing before (MergesTyping), it replaces the current state with the text
  and answers [`TUK_Merged`].  The merged state keeps the caret and anchor from before its first character.
- Otherwise it pushes a new state, with the places the edit changed (KeepPlaces), and answers [`TUK_Pushed`].  The
  stack drops the states after the current one, which is what ends the redo side.
- While a state is being loaded it keeps nothing and answers [`TUK_None`].

It also remembers what MergesTyping needs for the next edit: whether this one was typing, its character, the caret
after it and, for typing, the time.

- `szText`: the whole text after the edit, copied.
- `uiCaret`: the caret after the edit.
- `uiAnchor`: the anchor after the edit, [`MAX_SIZE`] for no selection.
- Returns: what was kept.

### [`CTextUndo::KeepState`]

Keeps szText as a new state though no edit changed it.  It is for a change that isn't the text's: something the
text's view holds beside it, which an undo to the state before then takes back by itself.

It drops the edit being made (DropEdit) and then keeps the text as Keep does.  With no edit begun, the state's
positions before and after are both uiCaret and uiAnchor.  With no character typed, it never goes on the typing before
it, and typing after it starts a new state.

- With no states it pushes the text as the first state and answers [`TUK_Started`]: there is nothing before it to
  undo to.  [`CTextDocument::KeepState`] starts the history first, so that doesn't happen through a document.
- Otherwise it pushes a new state, the same text as the one before it, and answers [`TUK_Pushed`].  The stack drops
  the states after the current one.
- While a state is being loaded it keeps nothing and answers [`TUK_None`].

Loading the state before or after it finds one place that differs, of no bytes (FindPlaces), so nothing in the text
is changed.

- `szText`: the whole text as it is, copied.
- `uiCaret`: the caret as it is.
- `uiAnchor`: the anchor as it is, [`MAX_SIZE`] for no selection.
- Returns: what was kept.

### [`CTextUndo::DropEdit`]

Ends the edit being made without keeping it: forgets that one was begun, that it was typing and the places it changed.
[`CTextEditing`] calls it for an edit that didn't change the text, and [`CTextDocument::EndEdit`] for a document that
keeps no history.

### [`CTextUndo::Clear`]

Forgets every state and the edit being made.  With a text it then keeps that text as the first state, with uiCaret
and uiAnchor as its positions both before and after; with NULL the history is left empty.

- `szText`: the text the history starts again with, or NULL for none.

### [`CTextUndo::SetTypingPause`]

Sets how long typing must stop, in milliseconds, for the next character to start a new state.  With 0 no typing
merges.  WindowLib's text area and text field pass it on from their owners.

### [`CTextUndo::FindUndo`]

Finds the state an undo goes to: the one before the current one.

- Returns: its index, or [`ARRAY_ELEMENT_NOT_FOUND`] if the current state is the first or there are none.

### [`CTextUndo::FindRedo`]

Finds the state a redo goes to: the one after the current one.

- Returns: its index, or [`ARRAY_ELEMENT_NOT_FOUND`] if the current state is the newest or there are none.

### [`CTextUndo::FindId`]

Finds the state whose id is uiId, as [`CTextEditing::UndoTo`] does to go to it.

- Returns: its index, or [`ARRAY_ELEMENT_NOT_FOUND`] if the history has no state with that id.

### [`CTextUndo::GetCurrentId`]

Returns the id of the current state, or 0 if the history is empty.  No other state of this history has had the id,
and a merged state gets a new one, so an owner can tell whether the text is the one it saved.

### [`CTextUndo::CanLoad`]

Whether the state at uiIndex can be loaded: the index names a state and it isn't the current one.

### [`CTextUndo::IsUndo`]

Whether loading the state at uiIndex is an undo: it is before the current state.  Otherwise it is a redo.

### [`CTextUndo::GetLoadText`]

Returns the text of the state at uiIndex and where the caret and the anchor go when it is loaded.  For an undo they
are those from before the edit that made the state after it, so before the first edit undone.  For a redo they are
those from after the edit that made the state itself.  A caret past the end of the text is put at its end, and an
anchor past the end, or at the caret, becomes [`MAX_SIZE`].

- `uiIndex`: a state CanLoad accepts.
- `puiCaret`: set to the caret.
- `puiAnchor`: set to the anchor, [`MAX_SIZE`] for no selection.
- Returns: the stack's own string ([`CUndoStack::Get`]), good until the history is next used.

### [`CTextUndo::GetLoadCaret`]

Returns where the caret would go if the state at uiIndex were loaded, as GetLoadText gives it but without making the
text and without keeping it inside the text.  [`CTextEditing::GetUndoCaret`] calls it to say where the next undo or
redo is.

### [`CTextUndo::FindPlaces`]

Finds the places where the text differs from the state about to be loaded, in order.  [`CTextDocument::Load`] changes
each of them, the last first.

For the state just before or just after the current one, they are the places the edit between the two changed, if it
changed several (FindKeptPlaces).  For any other state there is one place.  Each is then cut down to what differs in
it (FindDifference), so the one place runs from the first difference to the last.

- `uiIndex`: the state to be loaded.
- `szText`: the text as it is.
- `uiLength`: its length in bytes.
- `szTarget`: the state's text, from GetLoadText.
- `uiTargetLength`: its length in bytes.
- `pasDest`: given the places, each its bytes in szText (uiFrom) and in szTarget (uiTo).

### [`CTextUndo::Loading`]

Moves the history to the state at uiIndex and marks a load as under way.  The caller has the state's text by then
and puts it in next.

### [`CTextUndo::Loaded`]

Ends the load.  It also forgets that the last edit was typing and takes uiCaret as where the last edit ended, so a
character typed next starts a new state.

- `uiCaret`: the caret after the load.

### [`CTextUndo::FindDifference`]

Counts how many bytes szText and szTarget both start with and, of the rest, how many they both end with
([`FindCommonEnds`]), so a caller changes only what is between.  It then moves each count back until neither end stops
inside a UTF-8 character: it steps off continuation bytes of szTarget.  It reads no field of the history.

- `szText`: the text as it is.
- `uiLength`: its length in bytes.
- `szTarget`: the text it is to become.
- `uiTargetLength`: its length in bytes.
- `puiPrefix`: set to how many bytes at the start are the same.
- `puiSuffix`: set to how many bytes at the end are the same.

### [`CTextUndo::MergesTyping`]

Whether the edit being kept goes on the state before it, as typing in one run does.  All of these must hold:

- the current state is the newest, and isn't the first state;
- this edit and the last one kept were each one character typed;
- it was typed where the last edit left the caret, and not over a selection;
- less than the typing pause has passed since the last character typed was kept;
- the character isn't a line feed or a carriage return;
- it isn't a space typed after something that isn't a space, which is where a word ends.

So a word and the spaces before it are one state.

- `iNow`: the time now, in milliseconds.

### [`CTextUndo::KeepPlaces`]

Keeps the places of the edit just kept under its state's id, if there is more than one.  First it drops the places of
states the stack no longer has.  Only Keep calls it, when it pushes a state after another.

### [`CTextUndo::FindKeptPlaces`]

Gives the places kept for the edit between the current state and the one at uiIndex, turned round for an undo.  It
checks that everything outside them is the same in the two texts, so a text that was changed outside an edit isn't
damaged by a load.

- `uiIndex`: the state to be loaded.
- `szText`: the text as it is.
- `uiLength`: its length in bytes.
- `szTarget`: the state's text.
- `uiTargetLength`: its length in bytes.
- `pasDest`: given the places.  When it returns false it may hold some of them, and FindPlaces empties it.
- Returns: false if the state isn't next to the current one, if no places were kept for the edit, or if the texts
  differ outside them.

## [`STextUndoPlace`]

A place an edit changed: its bytes before the edit and after it.  Between two of an edit's places the text is
the same.  [`CTextUndo::FindPlaces`] gives them too, from the text as it is to the text to load.

### [`STextUndoPlace::uiFrom`]

Where the place starts in the text before the edit, in bytes.

### [`STextUndoPlace::uiFromLength`]

How many bytes the place has in the text before the edit; 0 if the edit only put text in.

### [`STextUndoPlace::uiTo`]

Where the place starts in the text after the edit, in bytes.

### [`STextUndoPlace::uiToLength`]

How many bytes the place has in the text after the edit; 0 if the edit only took text out.

### [`STextUndoPlace::uiId`]

The id of the state the edit made ([`CTextUndo::GetCurrentId`]), or 0 while the edit is being made.
