## [`CDataReader`]

Reads records by index or name, from one store or a stack of layers.  It is the interface code reads a Codabase
through without knowing which kind of reader it has: a record is a block of bytes kept by a 64 bit index
([`OIndex`]), and some records also have a unique name.  [`CDataConnection`] adds writing.

BaseLib has four classes that implement it:

- [`CCodabase`], which reads the committed store, or through its direct session while one is open.
- [`CReadTransaction`], which reads the store as it was when the transaction began.
- [`CWriteTransaction`], which reads its own changes first and locks what it reads.
- [`CLayeredConnection`], which reads the highest of several readers that holds the record.

StandardLib's [`CEvolverFile`] is another: it holds a store's records in memory while they are evolved.

The functions that can fail return false, or [`INVALID_O_INDEX`] for an index, and say nothing more: "no such
record" and "the transaction has died" look the same here.  A name is a zero terminated string; a NULL or empty name
names nothing.

A reader may be a stack of layers, each a reader of its own.  NumLayers, GetLayer and LayerOf say so, and this class
gives the answers for a reader of one store, which is its only layer.  [`CObjects`] asks them to read each layer's
schema and to know which layer's class numbers a record was written with.

Iteration goes over every index, or every name, the reader holds.  The start function returns the first and the
iterate function each next one, both taking the same [`SIndexTreeFileIterator`].  Only a store walks its tree with
the iterator; the transactions keep their own lists and only initialise it, so each has one index iteration and one
name iteration at a time.

### [`CDataReader::NumLayers`]

Returns 1: a reader of one store is its only layer.  [`CLayeredConnection::NumLayers`] returns how many it stacks.

### [`CDataReader::GetLayer`]

Returns the reader of one layer, which here is this reader itself for layer 0.

- `uiLayer`: the layer, the top one being 0.
- Returns: the layer's reader, or NULL past the last layer.

### [`CDataReader::LayerOf`]

Returns which layer the record of index oi is read from.  Here it asks Contains, so it is 0 for a record the reader
holds.

- Returns: the layer, the top one being 0, or [`ARRAY_ELEMENT_NOT_FOUND`] if no layer holds the record.

### [`CDataReader::Kill`]

Ends the reader and frees what it holds.  Each implementation says what that is.

### [`CDataReader::Get`]

Copies a record's bytes into pvData.  The record is found by its index (oi) or by its name (szName or pszName).

The forms without a size copy the whole record, however long it is: pvData must have room for it.  The forms with
puiDataSize set it to the record's length and copy at most uiMaxDataSize bytes; with a NULL pvData they only give the
length.

- `puiDataSize`: set to the record's whole length, which may be more than was copied.  It may be NULL.
- `uiMaxDataSize`: how many bytes pvData has room for; 0 for no maximum, which copies the whole record.
- Returns: false if the reader holds no such record.

### [`CDataReader::GetName`]

Gives the name of the record of index oi.  The form with pszName appends the name to it; the form with szName copies
it there, cut short to fit uiMaxNameLength chars with their zero.  A record without a name gives an empty name and
returns true.

- `puiNameLength`: set to the name's whole length.  It may be NULL.
- Returns: false if the reader holds no record of that index.

### [`CDataReader::GetIndex`]

Returns the index of the record named szName or pszName.

- Returns: [`INVALID_O_INDEX`] if no record has that name.

### [`CDataReader::Contains`]

Whether the reader holds a record of index oi, or one named szName or pszName.

### [`CDataReader::HasRecord`]

Whether the reader has a record of index oi just now.  It is Contains' answer without Contains' lock, so another
transaction may change it at once.  This one calls Contains, for a reader that locks nothing;
[`CWriteTransaction`], [`CCodabase`] and [`CLayeredConnection`] have their own.  [`CInternalObjectDeserialiser`] asks
it of every pointer it reads to an object that isn't in memory, where a lock for each would cost more than the read.

### [`CDataReader::StartIndexIteration`]

Starts going over every record the reader holds, and gives the first: its index, and its bytes as the sized Get
gives them.

- `psIterator`: the iteration's place, which IndexIterate is given again.
- `pvData`: where the record's bytes are copied, at most iMaxDataSize of them.  An iMaxDataSize of 0 copies
  nothing, unlike the sized Get's, and gives the indices alone; pvData may then be NULL.
- `piDataSize`: set to the record's whole length.  It may be NULL.
- Returns: the first index, or [`INVALID_O_INDEX`] if the reader holds no records.

### [`CDataReader::IndexIterate`]

Gives the next record of the iteration StartIndexIteration began, as that gave the first.

- Returns: the next index, or [`INVALID_O_INDEX`] when there are no more, or when a record can't be read
  (HasIterationFailed).

### [`CDataReader::HasIterationFailed`]

Whether the index iteration ended at a record it couldn't lock or read, and not after the last.  Code that must have
every record asks it once the iteration returns [`INVALID_O_INDEX`].  This one returns false, for a reader that
doesn't tell; [`CReadTransaction`], [`CWriteTransaction`], [`CCodabase`] and [`CLayeredConnection`] have their own.

### [`CDataReader::NextStoredIndex`]

The next index of the committed store.  It is for a program that alone uses the store and has to look at every index:
nothing is locked, listed in memory or read but the index itself, where StartIndexIteration through a session lists
and locks every record.  What a session has changed isn't seen.

- `psIterator`: where the walk is.  Init it ([`SIndexTreeFileIterator::Init`]) before the first call, and Kill it if the
  walk is stopped before its end.
- Returns: [`INVALID_O_INDEX`] at the end.  The iterator's bPassedOver is then false if every index was given.  This one
  gives none and sets bPassedOver, for a reader that can't; [`CCodabase`] has its own.

### [`CDataReader::StartNameIteration`]

Starts going over every name the reader holds, and gives the first: the name and the index of its record.

- `psIterator`: the iteration's place, which NameIterate is given again.
- `szKey`: where the name is copied, with room for [`MAX_KEY_SIZE`] chars and a zero.
- `poi`: set to the index of the name's record, and to [`INVALID_O_INDEX`] when there is no name to give.
- Returns: false if the reader holds no names.

### [`CDataReader::NameIterate`]

Gives the next name of the iteration StartNameIteration began, as that gave the first.

- Returns: false when there are no more.
