## [`SUndoSnapshot`]

One saved state of an undo stack, kept as how it differs from the next.  A state is a string: a text for
[`CTextUndo`], a project written out as XML for LogiCim's [`CCircuitEditor`].  With it the snapshot keeps whether the
change that made it only changed the selection, an id, and four numbers for whoever pushed it.

The newest snapshot's state is kept whole, in the stack's [`CUndoStack::mszNewest`], and its uiPrefix, uiSuffix and
szMiddle are empty.  Every other snapshot keeps only what it doesn't share with the snapshot after it: its first
uiPrefix bytes and its last uiSuffix bytes are the next state's, and szMiddle is what it has between them.
[`CUndoStack::SetDifference`] works the three out and [`CUndoStack::Get`] puts a state back together from them.

### [`SUndoSnapshot::szMiddle`]

The bytes of this state between the uiPrefix bytes it starts with and the uiSuffix bytes it ends with.  It is empty
for the newest snapshot, and for a state that is all in the next one's two ends.  [`CUndoStack::Push`] initialises it
and [`CUndoStack::RemoveFrom`] and [`CUndoStack::RemoveFirst`] free it.

### [`SUndoSnapshot::uiPrefix`]

How many bytes this state and the next state both start with.  0 for the newest snapshot.

### [`SUndoSnapshot::uiSuffix`]

How many bytes this state and the next state both end with, counted after the shared start so the two never overlap.
0 for the newest snapshot.

### [`SUndoSnapshot::bSelectionOnly`]

Whether the change that made this state only changed the selection, as [`CUndoStack::Push`] was told.
[`CUndoStack::FindUndo`] and [`CUndoStack::FindRedo`] pass over such snapshots unless they are stepping.
[`CUndoStack::ReplaceCurrent`] leaves it as it was.

### [`SUndoSnapshot::uiId`]

A number no other snapshot of the stack has had ([`CUndoStack::TakeId`]).  [`CUndoStack::Push`]
gives a new snapshot one and [`CUndoStack::ReplaceCurrent`] gives the replaced snapshot a new one.  Ids start at 1, so
0 is never a snapshot's.

### [`SUndoSnapshot::auiMarks`]

Four numbers ([`UNDO_STACK_MARKS`]) kept for whoever pushed the snapshot; the stack never reads them.  [`CTextUndo`]
keeps the caret and the selection's anchor before the edit in the first two and after it in the last two.  LogiCim
passes none, so its are zeros.

## [`CUndoStack`]

The states saved after each change, oldest first, and the current one.  The stack knows nothing about what a state
is: it is a string that ends at its first zero byte, so data with zeros in it can't be kept.  [`CTextUndo`] keeps a
text's history in one, and LogiCim's [`CCircuitEditor`] keeps its whole project, written out as XML, after each change
to a circuit.

How it is driven:

- After each change the owner calls Push with its state.  The snapshots after the current one are dropped (they can't
  be redone any more), the new one is added and becomes the current one.  Past the maximum the oldest is dropped.
- To undo or redo, the owner asks FindUndo or FindRedo for the index to go to, gets that snapshot's state with Get,
  loads it into whatever it edits, and then calls MoveTo.  The stack never changes its owner's data, and MoveTo is
  what makes the snapshot the current one.
- ReplaceCurrent makes the current snapshot another state, for a change that belongs with the one before it, as a
  letter typed belongs with the word.

The first snapshot is where the owner started.  Undo never goes past it, so a stack of the default 100 snapshots
([`UNDO_STACK_MAXIMUM`]) undoes 99 changes.

Only the newest state is kept whole.  Each older one is kept as its difference from the next ([`SUndoSnapshot`]), so a
long history of small changes to a big state costs the changes, not the state.  The cost comes back when a state is
read: Get starts from the newest and makes every state between it and the one asked for, a copy each.

A snapshot can be marked as a change of the selection alone, as LogiCim marks one.  FindUndo and FindRedo pass over
those, or with bStep true go to the snapshot before or after whatever it is.

Each snapshot has an id that no other snapshot of the stack has had.  An owner that keeps the id of the state it
saved can tell when undo or redo comes back to it (FindId, GetCurrentId), and [`CUndoLog`] orders the edits of many
stacks by their ids.

The functions that take an index (Get apart) don't check it.

### [`CUndoStack::masSnapshots`]

The snapshots, oldest first: a queue, so the oldest is dropped from the front without moving the rest.

### [`CUndoStack::mszNewest`]

The newest snapshot's state, whole.  Push and ReplaceCurrent set it, and MakeCurrentNewest sets it to the current
snapshot's state when the newer ones are dropped.

### [`CUndoStack::mszGot`]

The state Get last made.  Get returns its text, so the string a caller holds changes at the next call.

### [`CUndoStack::muiCurrent`]

The index of the current snapshot: the state the owner has now.  Push sets it to the newest, MoveTo to the index it
is given, and RemoveFirst takes one off as the oldest goes.  It is 0 with no snapshots, where it names nothing.

### [`CUndoStack::muiMaximum`]

The most snapshots kept, set by Init.  Push drops the oldest while there are more.

### [`CUndoStack::muiNextId`]

The id the next snapshot gets.  Init sets it to 1, and Push and ReplaceCurrent each take it (TakeId).  Clear doesn't
set it back, so ids aren't used again while the stack lives, unless TakeId comes round to 1.

### [`CUndoStack::Init`]

Initialises the stack with no snapshots, the first id 1.

- `uiMaximum`: the most snapshots to keep, 100 if left out.  0 is taken as 1, which keeps the current state and can
  undo nothing.

### [`CUndoStack::Kill`]

Frees every snapshot and the stack's two strings.

### [`CUndoStack::Clear`]

Removes every snapshot and empties the two strings, leaving the stack as Init left it but for the ids, which go on
from where they were.

### [`CUndoStack::Push`]

Adds a snapshot of szData after the current one and makes it the current one.  The snapshots that were after the
current one are dropped first (MakeCurrentNewest), then the snapshot that was newest is kept as its difference from
szData, and szData is copied as the newest state.  If there are then more snapshots than the maximum the oldest are
dropped.

szData may be a string Get returned: it is copied first, as dropping the later snapshots writes over it.

- `szData`: the state, copied.
- `bSelectionOnly`: true if the change that made it only changed the selection.
- `pauiMarks`: four numbers to keep with it, or NULL for zeros.

### [`CUndoStack::ReplaceCurrent`]

Makes the current snapshot's state szData and gives it a new id, as it is another state.  The snapshots after it are
dropped first, and the snapshot before it is kept again as its difference from szData.  Whether the snapshot only
changed the selection stays as it was.  With no snapshots it pushes szData instead.  [`CTextUndo::Keep`] replaces the
state of a letter typed with the text after the next one this way.

- `szData`: the state, copied.
- `pauiMarks`: four numbers to keep with it, or NULL to keep those it has.

### [`CUndoStack::FindUndo`]

Finds the snapshot an undo goes to, without going there.  With bStep true that is the one before the current one.
With bStep false it looks back from the current snapshot for the last one that wasn't only a change of the selection
and returns the one before that, so an undo takes back a real change and the selection changes after it.

- `bStep`: true to go one snapshot back whatever it is.
- Returns: the index, or [`ARRAY_ELEMENT_NOT_FOUND`] if the current snapshot is the first, there are none, or (not
  stepping) every snapshot after the first only changed the selection.

### [`CUndoStack::FindRedo`]

Finds the snapshot a redo goes to, without going there.  With bStep true that is the one after the current one.  With
bStep false it is the first snapshot after the current one that wasn't only a change of the selection, or the newest
snapshot if all of them were.  The selection changes that follow the one found are not taken with it: the next redo
goes on from there.

- `bStep`: true to go one snapshot forward whatever it is.
- Returns: the index, or [`ARRAY_ELEMENT_NOT_FOUND`] if the current snapshot is the newest or there are none.

### [`CUndoStack::Get`]

Makes the state of the snapshot at uiIndex.  For the newest it returns mszNewest.  For an older one it copies the
newest state into mszGot and works back through the snapshots' differences, making each state from the one after it,
until it has the one asked for.

- `uiIndex`: the snapshot; an index past the newest gives the newest state.
- Returns: the stack's own string, good until the next call of Get, Push or ReplaceCurrent.

### [`CUndoStack::MoveTo`]

Sets the current snapshot to uiIndex.  The owner calls it once it has loaded that snapshot's state.  The index isn't
checked.

### [`CUndoStack::FindId`]

Looks for the snapshot whose id is uiId.

- Returns: its index, or [`ARRAY_ELEMENT_NOT_FOUND`] if no snapshot has that id: it was dropped, replaced, or never
  was one.

### [`CUndoStack::NumSnapshots`]

How many snapshots the stack has.

### [`CUndoStack::GetCurrent`]

Returns the index of the current snapshot, 0 if there are none.

### [`CUndoStack::GetCurrentId`]

Returns the id of the current snapshot, or 0 if there are none.

### [`CUndoStack::GetId`]

Returns the id of the snapshot at uiIndex, which must be one.  LogiCim reads the ids of its snapshots with it to tell
which project file was saved at which state.

### [`CUndoStack::GetMarks`]

Returns the four numbers kept with the snapshot at uiIndex, which must be one.  They are the snapshot's own, so the
caller can change them.

### [`CUndoStack::IsSelectionOnly`]

Whether the snapshot at uiIndex, which must be one, only changed the selection.

### [`CUndoStack::TakeId`]

Returns muiNextId and moves it on by one, or from [`MAX_SIZE`] back to 1, so that no snapshot gets 0.  Where a [`size`]
is 16 bits it comes round after 65,535 edits, and an id kept from before that can then be a later snapshot's.

### [`CUndoStack::MakeCurrentNewest`]

Drops the snapshots after the current one and keeps the current one's state whole, as the newest.  It does nothing if
the current snapshot is the newest already.  Push and ReplaceCurrent call it first, which is how a change made after
an undo ends what could be redone.

### [`CUndoStack::SetDifference`]

Sets psSnapshot to keep szState as its difference from szNext, the state after it.  It counts the bytes the two start
with, then the bytes they end with out of what is left ([`FindCommonEnds`]), and copies what szState has between them
into szMiddle.  It compares bytes, so the two ends can stop inside a UTF-8 character; Get puts the same bytes back, so
that doesn't matter here.

- `psSnapshot`: the snapshot to set.
- `szState`: its state, whole.
- `szNext`: the state of the snapshot after it.

### [`CUndoStack::RemoveFrom`]

Removes the snapshots from uiIndex to the newest, freeing each one's szMiddle.  It does nothing if uiIndex is past the
newest.

### [`CUndoStack::RemoveFirst`]

Removes the oldest snapshot and takes one off muiCurrent, unless that is 0.  No other snapshot changes, as each is
kept as its difference from the one after it, never the one before.

### [`CUndoStack::SetMarks`]

Copies the four numbers at pauiMarks into psSnapshot, or sets its four to 0 if pauiMarks is NULL.
