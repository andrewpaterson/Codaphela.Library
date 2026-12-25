## [`CLayeredConnection`]

A stack of Codabases seen as one connection, the top one writable.  [`CObjects`] is given it as its [`CDataConnection`]
and sees one store.  The top layer takes every write; the layers below are read-only and are only ever read.  It is for
a game that changes a level it only reads: the level is a read-only layer and the game's changes go in the writable
one.  Only tests make one.

How it is set up:

1. The caller makes the Codabases and sequences, and opens the writable Codabase, since writes need its session.  The
   read-only Codabases are started and never opened.
2. Init is given the writable connection and the writable sequence.
3. AddReadOnly adds each read-only layer, the highest first, with that layer's own sequence.
4. [`ObjectsInit(CDataConnection*, CSequenceConnection*)`] is given the connection and GetSequence.

The connection owns none of them: Kill forgets them, and the caller closes and kills each.

The rules:

- A record is read from the highest layer that holds it.  The same index in two layers means the higher record.
- Writes go to the writable layer.  A record only a lower layer holds is copied up when it is changed: it is
  written to the writable layer whole, with the name it has below, and keeps its index, since records in read-only
  layers that refer to it can't be changed.
- Removing a record that would otherwise be read from a layer below puts a tombstone in the writable layer, so the
  record doesn't come back.  Writing the index again takes the tombstone out.
- Every layer's tombstones count, not only the writable one's.  A search for a record goes down from the top and stops
  at the first layer that holds the record or its tombstone.
- Names need no tombstones.  A record carries its name, so a name found in a layer counts only if that layer is the
  highest holding the name's index; a name of a record that was removed, or copied up, doesn't count where it was.
- New indices come from the writable sequence, which AddReadOnly moves above each read-only layer's own, so a new
  record never hides one below.

A tombstone for index oi is a record of one byte with the index [`TOMBSTONE_O_INDEX`] gives, which is below -1.  A
record's index is never below 0, so the two can't be confused.  A tombstone is seen only in the layer's own store:
through this connection Contains, Get, Set and Remove find nothing at an index below 0, Add and Put refuse one, and no
iteration gives one.

A layer that has tombstones holds a marker too ([`TOMBSTONES_MARKER_O_INDEX`]), written with the first.  Each layer is
asked for it once, as it is added, and a layer without it is never searched for tombstones.  So a stack of layers that
removed nothing costs no more to search than the layers' own records do.

The tombstones are records of the writable layer, so its commit has the writes and the removals together: a crash
leaves both or neither.

It has one index iteration and one name iteration at a time: each keeps which layer it is in here.  Nothing in it is
locked, and the forms that take a [`CChars`] name use it without checking for NULL.

### [`CLayeredConnection::mapcLayers`]

The layers, top first.  Layer 0 is the writable connection; AddReadOnly adds each read-only layer after the last.

### [`CLayeredConnection::mabTombstones`]

Whether each layer has tombstones, in the order of mapcLayers.  AddLayer asks the layer for its marker.  PutTombstone
sets the writable layer's; nothing sets it back, so it may stay true for a layer whose tombstones have gone, which
costs a search and changes no answer.

### [`CLayeredConnection::mpcWritable`]

The writable connection, which is also layer 0.  Every write goes to it.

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

Initialises the connection with pcWritable as its only layer, and both iterations at layer 0.  It asks pcWritable
whether it has tombstones (AddLayer), so pcWritable must be open.

- `pcWritable`: the top layer, which takes the writes and the tombstones.
- `pcSequence`: the sequence that hands out the indices of records added through this connection.

### [`CLayeredConnection::AddReadOnly`]

Adds pcLayer as a read-only layer below the layers already added, and moves the writable sequence up to the layer's
own next index ([`CSequence::AdvanceTo`]), so no record added through this connection takes an index the layer
already uses.

- `pcLayerSequence`: the sequence the layer's records took their indices from.
- Returns: false, logged, if either argument is NULL; false if the writable sequence couldn't be advanced, in which
  case the layer has been added all the same.

### [`CLayeredConnection::Kill`]

Frees the lists of layers and of which have tombstones, and forgets the connections and the sequence.  They belong to
the caller: none is closed or killed here.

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

Adds a new record to the writable layer, and then takes out any tombstone for its index, so a record that was removed
stays removed if the write fails.  A NULL or empty name adds it without one.

- Returns: false, logged, if the index is below 0 or the stack already holds the index or the name; false if the
  writable layer's Add fails or the tombstone can't be removed.

### [`CLayeredConnection::Set`]

Changes the bytes of a record the stack holds, found by its index or its name.  A record of the writable layer is
changed there.  A record of a lower layer is copied up with the new bytes (PutCopyingUp); the forms without a size,
and a size of 0, keep the record's length and read that many bytes from pvData.

- Returns: false if no layer holds the record or the name, or the write fails.

### [`CLayeredConnection::Put`]

Writes the record of index oi to the writable layer whether the stack holds it or not.

The form without a name copies the record up with the name it has below, or adds it without a name if it is new
(PutCopyingUp).  The forms with a name follow [`CNamedIndexedData::Put`]'s rules over all the layers:

- The stack holds the index under that name: its bytes are changed, copying it up if need be.
- The stack holds neither: the record is added to the writable layer under the name, and then any tombstone for its
  index is taken out.
- The name is another record's, or the index exists under another name or none: an error.

A NULL or empty name is the form without a name, where [`CNamedIndexedData::Put`] refuses it for a record that exists.
A size of 0 keeps the length of a record that exists.

- Returns: false, logged, on those errors and for an index below 0; otherwise what the writable layer returns.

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

### [`CLayeredConnection::HasRecord`]

As Contains with an index, but the writable layer's session takes no lock (FindLayerFrom).

### [`CLayeredConnection::Remove`]

Removes a record the stack holds, found by its index or its name.  If a search from the layer below the writable one
would find the record, it first puts a tombstone in the writable layer (PutTombstone); a record that a lower layer has
removed already needs none.  Then it removes the record from the writable layer if that holds it.  In that order a
write that fails leaves the writable layer's record read as before: a layer is asked for a tombstone only when it
doesn't hold the record.

- Returns: false if the stack doesn't hold the record, or a write failed.

### [`CLayeredConnection::Flush`]

Flushes the writable connection, and returns what it returns.

### [`CLayeredConnection::CommitSoFar`]

Commits the writable connection, which has the tombstones too, so the writes and the removals reach the disk in one
commit.

- Returns: what the writable connection returns.

### [`CLayeredConnection::StartCommit`]

Starts a commit of the writable connection, as [`CDataConnection::StartCommit`] says.

- Returns: what the writable connection returns.

### [`CLayeredConnection::CommitProgress`]

Returns how far the commit the writable connection started is.

### [`CLayeredConnection::UncommittedBytes`]

Returns what the writable connection returns: nothing waits for the layers below it.

### [`CLayeredConnection::SetWorldState`]

Passes eWorldState to the writable connection, where every change is.

### [`CLayeredConnection::StartIndexIteration`]

Starts going over every record the stack holds, each once, and gives the first.  It starts the writable layer's
iteration and goes on as NextIndex does.

- Returns: the first index, or [`INVALID_O_INDEX`] if the stack holds no records.

### [`CLayeredConnection::IndexIterate`]

Gives the next record of the iteration: the next of the layer the iteration is in, then of each layer below in turn
(NextIndex).

- Returns: the next index, or [`INVALID_O_INDEX`] when every layer is done or a layer's iteration failed
  (HasIterationFailed).

### [`CLayeredConnection::HasIterationFailed`]

Whether the index iteration ended because the iteration of the layer it was in failed: it asks that layer.

### [`CLayeredConnection::NextStoredIndex`]

The next index of the only layer ([`CDataReader::NextStoredIndex`]).  A stack of several gives none and sets the
iterator's bPassedOver: an index can be in more than one of them, or removed by a layer above.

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

Returns the highest layer that holds the record of index oi (FindLayerFrom the writable layer).

- Returns: the layer, or [`ARRAY_ELEMENT_NOT_FOUND`] if none holds it or it was removed.

### [`CLayeredConnection::FindLayerFrom`]

Goes down the layers from uiFirst until one holds the record of index oi or a tombstone for it.  It asks a layer for
the tombstone only when the layer doesn't hold the record.

- `bLock`: whether each layer is asked with Contains, which locks the index in the writable layer's session, or with
  HasRecord, which doesn't.
- Returns: the layer that holds the record; [`ARRAY_ELEMENT_NOT_FOUND`] if a tombstone was found first, if no layer
  has either, or if oi is below 0.

### [`CLayeredConnection::AddLayer`]

Adds pcLayer after the last layer, and asks it whether it holds the marker of a layer with tombstones
(mabTombstones).

### [`CLayeredConnection::HasTombstone`]

Whether layer uiLayer has a tombstone for index oi, asked with Contains (bLock) or HasRecord.  A layer known to have
none isn't asked.

### [`CLayeredConnection::PutTombstone`]

Puts a tombstone for index oi in the writable layer, and the marker first if the layer hasn't got it.  It asks the
layer itself for the marker, not mabTombstones: a session that was dropped takes the marker it wrote with it.

- Returns: false if a write failed.

### [`CLayeredConnection::ClearTombstone`]

Takes the tombstone for index oi out of the writable layer, if there is one.  It is called once a record has been
written there at an index that was removed.  The marker stays.

- Returns: false if the tombstone couldn't be removed.

### [`CLayeredConnection::CheckIndex`]

Checks that oi can be a record's index.  Add and Put call it before they write.

- Returns: false, logged, if oi is below 0.

### [`CLayeredConnection::PutCopyingUp`]

Writes the record of index oi to the writable layer.  If the writable layer holds it, or no layer does, it puts the
bytes without a name and then takes out any tombstone.  If only a lower layer holds it, it reads the record's name from
that layer and puts the bytes under that name, so the copy in the writable layer carries the record's name.

- `uiDataSize`: 0 keeps the length of a record that exists, which it reads from the lower layer.

- Returns: false, logged, if oi is below 0; false if the writable layer's Put fails or the tombstone can't be removed.

### [`CLayeredConnection::NextIndex`]

Finishes a step of the index iteration.  Starting from oi, the result of the present layer's iteration, it passes
over each index that a higher layer holds or that was removed, and each below 0.  When the layer is done it starts
the next layer's iteration, until it has an index whose highest layer is the one it came from.  A layer whose
iteration failed (HasIterationFailed) ends the whole iteration there: the layers below could give its records as they
were before it changed them.  The record's bytes and length are whatever the layer's iteration put in pvData and
piDataSize.

- `oi`: the index the present layer's iteration just gave, or [`INVALID_O_INDEX`] if that layer is done.
- Returns: the index, or [`INVALID_O_INDEX`] when every layer is done or one's iteration failed.

### [`CLayeredConnection::NextName`]

Finishes a step of the name iteration.  Starting from the name in mszIterateName and its index oi, the result of the
present layer's iteration, it passes over each name whose index has a higher layer or was removed, or that the whole
stack doesn't lead to that index by, and when the layer is done it starts the next layer's iteration.  It copies the
name it settles on to szKey and its index to poi.  When every layer is done it makes szKey empty and sets poi to
[`INVALID_O_INDEX`].

- `bExists`: whether the present layer's iteration just gave a name.
- Returns: false when every layer is done.
