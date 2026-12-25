## [`CSequenceConnection`]

Something that hands out new indices, one at a time.  [`CObjects`] is given one beside its data connection
([`ObjectsInit(CDataConnection*, CSequenceConnection*)`]) and asks it for the index of each object it makes.

BaseLib has two classes that implement it: [`CSequence`], which keeps its place in a file so that a store's indices are
never handed out twice, and [`CTransientSequence`], which counts in memory for a program with no store.  StandardLib has
others ([`CEvolverFile`], [`CObjectsWorkerSequence`]).

### [`CSequenceConnection::GetNext`]

Returns a new index and moves on, so the next call returns another.

- Returns: the index, or [`INVALID_O_INDEX`] if the sequence has none left to give.

### [`CSequenceConnection::PeekNext`]

Returns the index GetNext would return, without moving on.  [`CLayeredConnection::AddReadOnly`] reads a layer's with
it to start its own sequence above it.
