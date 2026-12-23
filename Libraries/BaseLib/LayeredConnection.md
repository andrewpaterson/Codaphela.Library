## [`CLayeredConnection`]

A stack of Codabases seen as one connection, the top one writable.  [`CObjects`] is given it as its
[`CDataConnection`] and sees one store.  The top layer takes every write; the layers below are read-only and are
only ever read.  A game uses it to change a level it only reads: the level is a read-only layer and the game's
changes go in the writable one.

How it is set up:

1. The caller makes the Codabases and sequences, and opens the writable Codabase and the one for removals, since
   writes need their sessions.  The read-only Codabases are started and never opened.
2. Init is given the writable connection, the connection for removals and the writable sequence.
3. AddReadOnly adds each read-only layer, the highest first, with that layer's own sequence.
4. [`ObjectsInit(CDataConnection*, CSequenceConnection*)`] is given the connection and GetSequence.

The connection owns none of them: Kill forgets them, and the caller closes and kills each.

The rules:

- A record is read from the highest layer that holds it.  The same index in two layers means the higher record.
- Writes go to the writable layer.  A record only a lower layer holds is copied up when it is changed: it is
  written to the writable layer whole, with the name it has below, and keeps its index, since records in read-only
  layers that refer to it can't be changed.
- Removing a record that a read-only layer holds puts a tombstone, a record of one byte with the same index, in the
  removals connection, so the record doesn't come back from below.  Writing the index again takes the tombstone out.
- Names need no tombstones.  A record carries its name, so a name found in a layer counts only if that layer is the
  highest holding the name's index; a name of a record that was removed, or copied up, doesn't count where it was.
- New indices come from the writable sequence, which AddReadOnly moves above each read-only layer's own, so a new
  record never hides one below.

The removals connection holds a byte for each removed record, so a small Codabase does
([`CCodabaseFactory::CreateSmall`]).

A commit is two commits, the writable layer's and then the removals', so a crash between them can leave the writes
without their removals.

It has one index iteration and one name iteration at a time: each keeps which layer it is in here.  Nothing in it is
locked, and the forms that take a [`CChars`] name use it without checking for NULL.

### [`CLayeredConnection::mapcLayers`]

The layers, top first.  Layer 0 is the writable connection; AddReadOnly adds each read-only layer after the last.

### [`CLayeredConnection::mpcWritable`]

The writable connection, which is also layer 0.  Every write goes to it.

### [`CLayeredConnection::mpcRemoved`]

The removals connection: it holds a one byte record, a tombstone, at the index of each record that was removed
while a read-only layer held it.

### [`CLayeredConnection::mpcSequence`]

The writable sequence, which hands out the indices of records added through this connection.  AddReadOnly advances
it; GetSequence returns it.

### [`CLayeredConnection::miIndexLayer`]

Which layer the index iteration is in.

### [`CLayeredConnection::miNameLayer`]

Which layer the name iteration is in.

### [`CLayeredConnection::mszIterateName`]

The name the name iteration last read from its layer.  NextName checks it against the whole stack before it copies
it out.

### [`CLayeredConnection::Init`]

Initialises the connection with pcWritable as its only layer, and both iterations at layer 0.

- `pcWritable`: the top layer, which takes the writes.
- `pcRemoved`: the connection the tombstones are kept in.
- `pcSequence`: the sequence that hands out the indices of records added through this connection.

### [`CLayeredConnection::AddReadOnly`]

Adds pcLayer as a read-only layer below the layers already added, and moves the writable sequence up to the layer's
own next index ([`CSequence::AdvanceTo`]), so no record added through this connection takes an index the layer
already uses.

- `pcLayerSequence`: the sequence the layer's records took their indices from.
- Returns: false, logged, if either argument is NULL; false if the writable sequence couldn't be advanced, in which
  case the layer has been added all the same.

### [`CLayeredConnection::Kill`]

Frees the list of layers and forgets the connections and the sequence.  They belong to the caller: none is closed
or killed here.

### [`CLayeredConnection::GetSequence`]

Returns the writable sequence, for the caller to give to [`CObjects`] beside the connection.

### [`CLayeredConnection::NumLayers`]

Returns how many layers there are, the writable one included.

### [`CLayeredConnection::GetLayer`]

Returns the reader of layer uiLayer, the writable one being 0.

- Returns: the layer, or NULL past the last.

### [`CLayeredConnection::LayerOf`]

Returns the layer the record of index oi is read from (FindLayer).

- Returns: the layer, the writable one being 0, or [`ARRAY_ELEMENT_NOT_FOUND`] if no layer holds the record or it
  was removed.

### [`CLayeredConnection::Add`]

Adds a new record to the writable layer, taking out a tombstone for its index first.  A NULL or empty name adds it
without one.

- Returns: false, logged, if any layer already holds the index or the name; otherwise what the writable layer
  returns.

### [`CLayeredConnection::Set`]

Changes the bytes of a record the stack holds, found by its index or its name.  A record of the writable layer is
changed there.  A record of a lower layer is copied up with the new bytes (PutCopyingUp); the forms without a size
ask the lower layer for the record's length first.

- Returns: false if no layer holds the record or the name.

### [`CLayeredConnection::Put`]

Writes the record of index oi to the writable layer whether the stack holds it or not.

The form without a name copies the record up with the name it has below, or adds it without a name if it is new
(PutCopyingUp).  The forms with a name follow [`CNamedIndexedData::Put`]'s rules over all the layers:

- The stack holds the index under that name: its bytes are changed, copying it up if need be.
- The stack holds neither: the record is added to the writable layer under the name, and a tombstone for its index
  taken out.
- The name is another record's, or the index exists under another name or none: an error.

A NULL or empty name is the form without a name.

- Returns: false, logged, on those errors; otherwise what the writable layer returns.

### [`CLayeredConnection::Get`]

Copies a record's bytes from the highest layer that holds it.  The forms with a name find the index first
(GetIndex).

- Returns: false if no layer holds the record, or it was removed.

### [`CLayeredConnection::GetName`]

Gives the name the record of index oi has in the highest layer that holds it.

- Returns: false if no layer holds the record, or it was removed.  The form with szName then leaves szName and
  puiNameLength as they were.

### [`CLayeredConnection::GetIndex`]

Returns the index the name leads to.  It asks each layer from the top, and takes a layer's answer only if that
layer is the highest holding that index: a record copied up carries its present name, so a lower layer's name for it
is out of date, and a removed record's name leads nowhere.

- Returns: [`INVALID_O_INDEX`] if the name leads to no record, or is NULL or empty.

### [`CLayeredConnection::Contains`]

Whether the stack holds a record of index oi that hasn't been removed, or a name that leads to one.

### [`CLayeredConnection::Remove`]

Removes a record the stack holds, found by its index or its name.  It removes it from the writable layer if that
holds it, and if any read-only layer holds the index it puts a tombstone in the removals connection.

- Returns: false if the stack doesn't hold the record, or a write failed.

### [`CLayeredConnection::Flush`]

Flushes the writable connection and then the removals connection.

- Returns: false if either failed.

### [`CLayeredConnection::IsWriteThrough`]

Whether the writable layer's store writes each change at once.

### [`CLayeredConnection::CommitSoFar`]

Commits the writable connection and then the removals connection: two commits, so a crash between them can leave
writes on the disk without their removals.  The second is tried even if the first fails.

- Returns: false if either failed.

### [`CLayeredConnection::StartIndexIteration`]

Starts going over every record the stack holds, each once, and gives the first.  It starts the writable layer's
iteration and goes on as NextIndex does.

- Returns: the first index, or [`INVALID_O_INDEX`] if the stack holds no records.

### [`CLayeredConnection::IndexIterate`]

Gives the next record of the iteration: the next of the layer the iteration is in, then of each layer below in turn
(NextIndex).

- Returns: the next index, or [`INVALID_O_INDEX`] when every layer is done.

### [`CLayeredConnection::StartNameIteration`]

Starts going over every name that leads to a record of the stack, each once, and gives the first with its index.
It starts the writable layer's iteration and goes on as NextName does.

- `szKey`: where the name is copied, with room for [`MAX_KEY_SIZE`] chars and a zero.  It may be NULL.
- `poi`: where the index is put.  It may be NULL.
- Returns: false if the stack holds no names.

### [`CLayeredConnection::NameIterate`]

Gives the next name of the iteration and its index: the next of the layer the iteration is in, then of each layer
below in turn (NextName).

- Returns: false when every layer is done.

### [`CLayeredConnection::FindLayer`]

Returns the highest layer that holds the record of index oi.  It asks the writable layer first, which never holds a
removed index; then, unless the index has a tombstone, each read-only layer from the top.

- Returns: the layer, or [`ARRAY_ELEMENT_NOT_FOUND`] if none holds it or it was removed.

### [`CLayeredConnection::IsRemoved`]

Whether the removals connection holds a tombstone for index oi.

### [`CLayeredConnection::ClearRemoved`]

Takes the tombstone for index oi out of the removals connection, if there is one.  It is called before a record is
written to the writable layer at an index that was removed.

- Returns: false if the tombstone couldn't be removed.

### [`CLayeredConnection::HeldBelowWritable`]

Whether any read-only layer holds a record of index oi, removed or not.  Remove asks it to know whether a tombstone
is needed.

### [`CLayeredConnection::PutCopyingUp`]

Writes the record of index oi to the writable layer.  If the writable layer holds it, or no layer does, it takes out
any tombstone and puts the bytes without a name.  If only a lower layer holds it, it reads the record's name from
that layer and puts the bytes under that name, so the copy in the writable layer carries the record's name.

- Returns: what the writable layer's Put returns.

### [`CLayeredConnection::NextIndex`]

Finishes a step of the index iteration.  Starting from oi, the result of the present layer's iteration, it passes
over each index that a higher layer holds or that was removed, and when the layer is done it starts the next layer's
iteration, until it has an index whose highest layer is the one it came from.  The record's bytes and length are
whatever the layer's iteration put in pvData and piDataSize.

- `oi`: the index the present layer's iteration just gave, or [`INVALID_O_INDEX`] if that layer is done.
- Returns: the index, or [`INVALID_O_INDEX`] when every layer is done.

### [`CLayeredConnection::NextName`]

Finishes a step of the name iteration.  Starting from the name in mszIterateName and its index oi, the result of the
present layer's iteration, it passes over each name whose index has a higher layer or was removed, or that the whole
stack doesn't lead to that index by, and when the layer is done it starts the next layer's iteration.  It copies the
name it settles on to szKey and its index to poi.  When every layer is done it makes szKey empty and sets poi to
[`INVALID_O_INDEX`].

- `bExists`: whether the present layer's iteration just gave a name.
- Returns: false when every layer is done.
