## [`CMapStringBlock`]

The sorted map with text keys under CMapStringInt and the like; values any size.  It is a [`CMapBlock`] whose keys are
texts: each call takes a text, and passes it on with its length and terminator as the key's bytes.  The keys are
compared by [`StringCompare`], or by [`StringInsensitiveCompare`] if Init says, so they sort as texts.  Each key and
its value are copied into one node from the map's allocator; a key may be at most [`MAX_KEY_SIZE`] bytes, its
terminator counted.

The typed text maps are over it: [`CMapStringTemplate`] (and through it [`CMapStringInt`] and
[`CMapStringIntAndPointer`]) and [`CMapStringString`].  Some keep it untyped, for values whose size each Put gives:
[`CConstructors`] (an object's constructor by class name), [`CDatasIO`], [`CMainProcessDirector`] and
[`CIRFunction::UniqueName`]'s names.  Collection Choice lists it as a part; a new map with text keys is a
[`CHashMapString`].

An empty key is refused: Put, Remove and HasKey treat "" and NULL as a key the map can't have.  A walk
([`CMapBlock::StartIteration`]) hands back each key as its text with the terminator; it is in the keys' order only
while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

A file the map writes starts with whether its keys are case sensitive, then the CMapBlock: Read takes the compare
from it.  [`CChunkFile`] writes and reads its chunk names this way ([`CChunkFile::WriteChunkNames`],
[`CChunkFile::ReadChunkNames`]), and StandardLib's [`CMapStringUnknown`] its map, its values read and freed through
itself.

### [`CMapStringBlock::Init`]

Initialises the map empty, from [`gcSystemAllocator`] or pcMalloc, its keys compared as CalculateCompareFunc picks.

- `bCaseSensitive`: whether "Name" and "name" are different keys.
- `bOverwrite`: whether Put replaces a key the map has; if not, Put logs an error and keeps the old value.

### [`CMapStringBlock::Kill`]

Frees every node ([`CMapBlock::Kill`]), telling the data free callback of each first if the map has one.

### [`CMapStringBlock::Get`]

Finds szKey's value.  The second form also gives the value's size.

- `puiDataSize`: gets the value's size, or NULL; left as it was if the key isn't there.
- Returns: the value where the map holds it, or NULL if the map hasn't the key or szKey is NULL.  It lasts until the
  key is removed or put again.

### [`CMapStringBlock::Put(const char*, size)`]

Makes a node for szKey with room for uiDataSize bytes left uninitialised, for the caller to fill.  A map Init'd to
overwrite replaces a key it has; one that doesn't logs an error and keeps the old value.

- Returns: the room for the value; NULL if szKey is NULL or empty, too long, there already and the map doesn't
  overwrite, or the node couldn't be allocated.

### [`CMapStringBlock::Put(const char*, const void*, size)`]

Puts szKey in the map with a copy of uiDataSize bytes of pvData, as the other Put does.  If pvData is NULL the value
is left uninitialised.

- Returns: false where the other Put returns NULL.

### [`CMapStringBlock::Remove`]

Removes szKey and frees its node, telling the map's data free callback first if it has one.

- Returns: false if the map hadn't the key, or szKey is NULL or empty.

### [`CMapStringBlock::HasKey`]

Whether the map has szKey; false for NULL or an empty text.

### [`CMapStringBlock::WriteCaseSensitivity`]

Writes whether the keys are compared with case (IsCaseSensitive), as a bool.

- Returns: false if the write failed.

### [`CMapStringBlock::Write`]

Writes whether the keys are compared with case, then the map ([`CMapBlock::Write`]), which first merges its arrays
into one.  It writes the map even if the first write failed.

- Returns: false if either write failed.

### [`CMapStringBlock::ReadCaseSensitivity`]

Reads the bool WriteCaseSensitivity wrote, and returns the compare it means (CalculateCompareFunc).

- Returns: the compare, or NULL if the read failed.

### [`CMapStringBlock::Read(CFileReader*)`]
### [`CMapStringBlock::Read(CFileReader*, CDataIO*, CDataFree*)`]
### [`CMapStringBlock::Read(CFileReader*, CDataIO*, CDataFree*, size)`]

Reads a map Write wrote, its keys compared as they were when it was written.  It initialises the map itself, so the
map mustn't have been Init'd.  The first form reads the values as bytes, and sets no data free callback.  It doesn't
set whether Put overwrites ([`CMapBlock::ReadMapBlockHeader`] leaves it as it was), so it isn't clear what a Put of a
key already there does in a map read into an object never Init'd.

- `pcDataIO`: reads each node's key and value; the first form passes the map itself, which reads their bytes.
- `pcDataFree`: told of each node the map frees, or NULL.
- `uiValueSize`: the bytes each value must have, as [`CMapBlock::ReadSizes`] takes it.  The forms without it take any.
- Returns: false if the file couldn't be read, or a key isn't a text that ends in its zero, which the compares would
  read past.  The map is killed then, and needn't be killed again.

### [`CMapStringBlock::GetKeyForData`]

Finds the key whose value is at pvData, walking every key and comparing each value's address with it.

- `pvData`: a value where the map holds it, as Get or Put returned it.
- Returns: the key's text where the map holds it, or NULL if no value is at pvData or pvData is NULL.

### [`CMapStringBlock::IsCaseSensitive`]

Whether the keys are compared with case: whether the map's key compare is [`StringCompare`].

### [`CMapStringBlock::SetCaseSensitive`]

Sets the key compare the map uses from then on (CalculateCompareFunc).  Only an empty map should be given another:
the keys it holds stay in the old compare's order, and each node keeps the compare it was made with, so a search
afterwards may miss a key the new compare would put elsewhere.  Nothing calls it.

### [`CMapStringBlock::GetKeysAsString`]

Appends every key to pszDest in the walk's order, szSeparator between each two.  It adds to what pszDest holds.
Nothing calls it.

### [`CMapStringBlock::CalculateCompareFunc`]

Returns the key compare for bCaseSensitive: [`StringCompare`] if true, else [`StringInsensitiveCompare`].
