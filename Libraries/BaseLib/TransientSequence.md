## [`CTransientSequence`]

Hands out indices from memory only, starting again each run.  It is the sequence of a program that keeps its objects
in no store: [`ObjectsInit(void)`] gives [`CObjects`] the global one, [`gcTransientSequence`], with no data
connection.  Nothing is written, so the indices mean nothing after the program ends.

[`TransientSequenceInit`] and [`TransientSequenceKill`] initialise and kill the global one.  It has no end and isn't
thread safe.

### [`CTransientSequence::moiNext`]

The index GetNext hands out next.

### [`CTransientSequence::Init`]

Sets the next index to [`FIRST_O_INDEX`].

### [`CTransientSequence::Kill`]

Sets the next index to [`INVALID_O_INDEX`].  GetNext doesn't check for it: a killed sequence returns it and counts on
from there.

### [`CTransientSequence::GetNext`]

Returns the next index and adds one to it.

### [`CTransientSequence::PeekNext`]

Returns the index GetNext would return, without adding one.
