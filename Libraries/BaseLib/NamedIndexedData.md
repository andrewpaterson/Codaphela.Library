## [`CNamedIndexedData`]

Records kept by index, each with an optional name that finds its index.  It is the Codabase's store: a
[`CCodabase`] holds one and every read and committed write of a record goes through it.  It joins two parts made
over the same [`CDurableFileController`]:

- mcData, a [`CIndexedData`]: the records' bytes, found by [`OIndex`].
- mcNames, a [`CNamedIndexes`]: the names, each giving the [`OIndex`] of its record.

The way back, from an index to its name, is in the record.  Every record is stored as a [`CNamedIndexedHeader`]
(the name's length, the name and a zero) followed by the caller's data, named or not, so a record takes at least 4
bytes more in mcData than the caller gave.  The sizes this class takes and returns are the caller's data alone.
Keeping the name in mcNames and the name in the record agreeing is this class's work; ValidateIdentifiers checks
it.

The three ways to store a record differ in what must be there already:

- Add: neither the index nor the name may exist.  The data may not be empty.
- Set: the record must exist.  Its name can't be changed, and a record can't be given a name later.
- Put: adds or sets.  The form without a name follows the index alone; the forms with a name want the index and
  the name both there, and belonging to each other, or both missing.

A name is unique, isn't empty, and is at most [`MAX_KEY_SIZE`] bytes, the longest key the names' tree takes.

**Names longer than about 2KB are read past the end of a buffer.**  Set, Remove(oi) and both GetNames read the
record's first 2KB into a buffer on the stack and take the name from it, without reading the record again when it
is bigger, as Get and GetWithName do.  A name of 2044 bytes or more runs past the buffer, and the bytes read
beyond it are whatever the stack holds.  This is a bug, and one of memory safety: see each of the four.

The class has no locks and no transactions of its own: [`CCodabase`] serialises the calls and brackets them with
the controller's Begin and End.  Records and names changed are in the caches until Flush, unless the store is
write-through.

### [`CNamedIndexedData::mcData`]

The records by index: each a [`CNamedIndexedHeader`] and the caller's data.

### [`CNamedIndexedData::mcNames`]

The names, each with its record's index.

### [`CNamedIndexedData::Init`]

Initialises the records and then the names over pcController, whose bracket must be open: both read their files.
It returns nothing, so a store whose files can't be read isn't told from one that can.

- `pcController`: the durable files' controller; it is kept, not owned.
- `cIndexConfig`: the records' config: subdirectory, cache sizes, write-through, eviction.
- `cNamedConfig`: the names' config.

### [`CNamedIndexedData::Kill`]

Kills the names and then the records.  It writes nothing: the caller flushes and ends the controller's bracket
first.  The trees under both refuse to be killed, logging an error and freeing nothing, while the bracket is open or
changes are unwritten ([`CIndexTreeFile::Kill`]).

### [`CNamedIndexedData::Add`]

Adds a new record at oi, with a name or without.  The public forms are `Add(oi, pvData, uiDataSize)`, which adds
an unnamed record, and the two that take a name, as a string or a [`CChars`], which log an error for a NULL name.
The private form takes the name's length and does the work:

1. With a name, it adds the name to mcNames ([`CNamedIndexes::Add`]), which fails if the name is empty or taken.
2. It builds the header and data in one block and adds it to mcData.
3. If that fails, it removes the name again.

- `oi`: the new record's index; it mustn't hold a record.
- `szName`: the name, or NULL in the private form for no name.
- `pvData`: the record's data.
- `uiDataSize`: its size in bytes.
- Returns: false, logging an error, if the data is NULL or empty; false if the name or the index is taken.

### [`CNamedIndexedData::Set`]

Replaces the data of a record that exists.  The forms that take a name find the index from it and fail, logging
an error, for a NULL or empty name; a name that isn't there fails silently.  The forms without uiDataSize keep the
record's size, and read that many bytes from pvData.

The private form reads the record's first 2KB for its present name and size, builds a new header and data, and
sets it in mcData.  The name stays: one given must be as long as the record's (only the lengths are compared), and
an unnamed record can't be given one, which logs "Old Name ... may not be different".

This is a bug: for a record whose name is 2044 bytes or more the name is copied from the 2KB buffer, past its end,
and the record is stored again with whatever followed the buffer as the end of its name.

- `uiDataSize`: the new size in bytes; 0 keeps the present size.
- Returns: false if the record doesn't exist or mcData can't set it.

### [`CNamedIndexedData::Put`]

Adds the record or sets it.

- `Put(oi, pvData, uiDataSize)` sets the record at oi if there is one, whatever its name, and otherwise adds an
  unnamed one.
- The forms with a name look for both.  If the index and the name both exist the name must be that record's, and
  the data is set.  If neither exists the record is added with the name; a NULL name adds an unnamed record, and an
  empty one fails.  Anything else is an error, logged: the name belongs to another record or to none while the index
  exists, the index is new and the name taken, or the index exists and no name was given.  So these forms can't set
  an unnamed record, which the form without a name can.

- Returns: false on those errors, or what Add or Set returns.

### [`CNamedIndexedData::Get`]

Copies a record's data, without its header, into pvData.  The forms that take a name find the index in mcNames
first and return false if it isn't there.  The forms without a size copy the whole record: the caller must know
pvData is big enough.

It reads the record into a 2KB buffer on the stack, and if the record is bigger reads it again into a block of the
record's size, so a record of any size is returned whole.

- `puiDataSize`: set to the data's size, if not NULL.
- `pvData`: where the data goes; NULL to get only the size.
- `uiMaxDataSize`: the most bytes copied; 0 for all.
- Returns: false if there is no such record or it can't be read.

### [`CNamedIndexedData::GetWithName`]

Get, with the record's name appended to pszName from the same read: nothing is appended for an unnamed record.
[`CCodabaseVersions::SaveRecord`] keeps a record's old version with it.

- Returns: false if there is no such record or it can't be read; pszName is then as it was.

### [`CNamedIndexedData::GetName`]

Gives the name of the record at oi.  The [`CChars`] form appends it to pszName, nothing for an unnamed record.  The
other copies it to szName with its zero, cut to uiMaxNameLength bytes, and sets puiNameLength to the name's whole
length; when the record isn't there it sets szName to the empty string and the length to 0.

This is a bug: both read only the record's first 2KB, so for a name of 2044 bytes or more they read past the end of
that buffer, and the name returned ends in whatever follows it on the stack.

- Returns: true if the record exists, named or not.

### [`CNamedIndexedData::GetIndex`]

Returns the index of the record named szName, or [`INVALID_O_INDEX`] if there is none.  It asks mcNames alone.

### [`CNamedIndexedData::Contains`]

Whether a record exists: at oi (asking mcData), or with the name (asking mcNames, without looking for the record).

### [`CNamedIndexedData::Remove`]

Removes a record and its name.  By name, it finds the index, removes the name and then the record.  By index, it
reads the record's first 2KB for the name, removes the name if there is one and then the record.

This is a bug: by index, a record whose name is 2044 bytes or more is read past the end of the 2KB buffer, the name
read isn't found in mcNames, and the record isn't removed.  Such a record can be removed only by its name.

- Returns: false if there is no such record or name, or a part couldn't be removed.  If the name went and the
  record then didn't, the record is left without its name in mcNames.

### [`CNamedIndexedData::Size`]

Returns the size in bytes of the data of the record at oi, without its header; 0 if there is none.

### [`CNamedIndexedData::Flush`]

Writes the changed names and records the caches hold to their durable files (still inside the controller's
bracket).  With a write-through store there is nothing to write and it returns true.  `Flush()` is `Flush(false)`.

- `bClearCache`: true also to empty the records' cache.  What it is for isn't settled: a comment in the body asks.
- Returns: false if either part failed; both are tried.

### [`CNamedIndexedData::StartIndexIteration`]

Starts a walk of the records in index order and gives the first.  It reads the record with room for the header,
the longest name and iMaxDataSize bytes, and copies the data out.

- `psIterator`: the walk's place, for IndexIterate.
- `pvData`: where the record's data goes; not written when iMaxDataSize is 0.
- `piDataSize`: set to the data's whole size, if not NULL.
- `iMaxDataSize`: the most bytes copied.  Unlike Get's, 0 copies nothing.
- Returns: the record's index, or [`INVALID_O_INDEX`] if there are no records.

### [`CNamedIndexedData::IndexIterate`]

Gives the next record of a walk StartIndexIteration began, with the same parameters.

- Returns: the record's index, or [`INVALID_O_INDEX`] at the end.

### [`CNamedIndexedData::StartNameIteration`]

Starts a walk of the names and gives the first ([`CNamedIndexes::StartIteration`]).

- `szKey`: where the name goes, with its zero; it needs [`MAX_KEY_SIZE`] + 1 bytes.
- `poi`: set to the name's index.
- Returns: false if there are no names.

### [`CNamedIndexedData::NameIterate`]

Gives the next name of a walk StartNameIteration began.

- Returns: false at the end.

### [`CNamedIndexedData::NumIndices`]

Returns the number of records.

### [`CNamedIndexedData::NumIndicesCached`]

Returns how many records' descriptors are in memory; with iSize, only those whose data is that size
([`CIndexedData::NumIndicesCached`]).

### [`CNamedIndexedData::NumDataCached`]

Returns how many records' bytes are in the data cache; with iSize, only those of that size, which counts the header
too.

### [`CNamedIndexedData::NumNames`]

Returns the number of names.

### [`CNamedIndexedData::NumNamesCached`]

Returns how many names are in memory.

### [`CNamedIndexedData::IsCaching`]

Whether the records have a data cache.  Nothing calls it.

### [`CNamedIndexedData::IsWriteThrough`]

Whether the records are written through to their files as they change, so that Flush has nothing to do.  It asks
mcData alone.

### [`CNamedIndexedData::ValidateIdentifiers`]

Checks that the names and the records agree, both ways.  It walks everything, so it is for tests.

- Returns: false, with the first difference logged, if they don't.

### [`CNamedIndexedData::ValidateNameToOidToName`]

Walks the names and checks that each one's index holds a record whose own name is that name.

- Returns: false, logging "NamedIndexedData corrupt", at the first that doesn't.

### [`CNamedIndexedData::ValidateOidToNameToOid`]

Walks the records and checks that each named one's name gives its index back.

- Returns: false, logging "NamedIndexedData corrupt", at the first that doesn't.

### [`CNamedIndexedData::ValidateConfigInitialised`]

Whether the records' and the names' configs are initialised.  This is a bug: the two answers are joined with or,
so it is true when either is.

### [`CNamedIndexedData::ValidateConfigKilled`]

Whether the two configs have been killed.  It has the same bug: true when either has.

### [`CNamedIndexedData::ValidateCache`]

Checks the records' data cache ([`CIndexedData::ValidateCache`]).

### [`CNamedIndexedData::GetIndiciesSystemMemorySize`]

Returns the bytes of memory the records' descriptor tree holds.

### [`CNamedIndexedData::GetDataSystemMemorySize`]

Returns the bytes of memory the records' data cache holds.  It crashes if the store was made with a data cache of
no bytes ([`CIndexedFilesEvicting::GetSystemMemorySize`] walks a cache that was never initialised).

### [`CNamedIndexedData::GetNamesSystemMemorySize`]

Returns the bytes of memory the names' tree holds.

### [`CNamedIndexedData::Dump`]

Prints the names' tree and then the records' descriptor tree, for debugging.

### [`CNamedIndexedData::MinNameSize`]

Returns the smaller of a name's size and a limit, the limit 0 meaning none.  Nothing calls it.
