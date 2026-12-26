## [`SMapIterator`]

Where a walk of a CMapBlock, or of a map over it, has got to.  It declares nothing of its own: it is an
[`SArraySortedIterator`], whose iArrayBlock says which of the map's arrays the walk is in, the sorted array first
and then each holding array, and whose iIndex is the place in that array.  [`CMapBlock::StartIteration`] sets it
and [`CMapBlock::Iterate`] moves it on; [`CMapBlock::GetNode(SMapIterator*)`] gives the node it is at.  The caller
declares one on the stack for each walk and needn't initialise it.

## [`CMapBlock`]

The sorted map under the CMap classes: keys and values of any size.  A key is a run of bytes, up to [`MAX_KEY_SIZE`] of
them (4 KB, or 260 bytes on the W65C816).  A value is a run of bytes of any size.  Each Put gives both sizes.  Put
copies the key into a node, one allocation from the map's allocator made of an [`SMNode`] header, the key's bytes and
room for the value, and adds a pointer to the node to a [`CArrayBlockSorted`].  The map owns the nodes: Remove and Kill
free them.

Keys are ordered one of two ways, chosen by Init:

- Without a key compare the array compares two nodes with [`CompareMNodeKey`]: the keys' bytes, as [`MemCmp`]
  orders them.  That finds equal keys, but a struct's padding is compared too, and on a little-endian host an
  integer's bytes don't sort as the number does.
- With one, the array compares two nodes with [`CompareMNode`], which calls the first node's compare on the two
  keys.  [`CMapStringBlock`] gives a string compare, [`CMapIntTemplate`] [`CompareInt`], [`CMapLongTemplate`]
  [`CompareLong`].

The sorted array takes adds in bulk.  A new node's pointer goes into one of four holding arrays of 256, each kept
sorted, and the holding arrays are merged into the sorted array when the last fills.  A look-up searches the sorted
array and then each holding array, so it costs up to five binary searches, each compare a call through a function
pointer.  A walk (StartIteration, Iterate) goes through the sorted array and then each holding array: it is in the
keys' order only while every key is in one array, which Pack, Sort and Write make so.

A pointer to a key or a value points into its node, which doesn't move.  It lasts until the key is removed or put
again: a map that overwrites frees the old node and makes a new one.

Two callbacks change what is done with a node, and both are handed the node, an [`SMNode`] pointer, not the value:

- A [`CDataFree`] (SetDataFreeCallback) is called as each node is freed, for values that own something.
- A [`CDataIO`] (SetDataIOCallback) writes and reads each node's key and value.  The map is its own by default,
  writing the bytes; StandardLib's [`CMapStringUnknown`] and [`CMapUnknownUnknown`] give themselves, to save the
  objects their values point at.

Almost nothing uses it bare: a write transaction's [`CWriteSet`] keeps its records in one by [`OIndex`].  The typed
maps derive from it, [`CMapTemplateTemplate`] (and through it [`CMapPrimitiveTemplate`], [`CMapIntTemplate`],
[`CMapLongTemplate`] and [`CMapPtrPtr`]) and [`CMapStringBlock`] (and through it [`CMapStringTemplate`] and
[`CMapStringInt`]); [`CMapMapAccess`] and [`CMapIndexAccess`] wrap one in typed calls.  The Collection Choice page
lists it as a part, and a sorted map as right only where the keys are walked in order: any other new map is a hash map
([`CHashMapTemplate`]), which makes no allocation for an entry and compares no keys to find one.

The file doesn't keep whether Put overwrites or how keys are compared: Read is told the compare, and makes a map that
overwrites.

### [`CMapBlock::mapArray`]

The sorted array and its holding arrays.  Its elements are pointers to the nodes, compared through the nodes as the
class says.

### [`CMapBlock::miLargestKeySize`]

The size of the largest key a node has been allocated for since Init, Kill or Read.  AllocateNode sets it; nothing
reads it.

### [`CMapBlock::mbOverwrite`]

Whether Put replaces a key the map has (true) or refuses it (false).  Init sets it and ReInit keeps it; the file
doesn't hold it, so Read sets it to true, as an Init that isn't told does.

### [`CMapBlock::mpcDataFree`]

What is told of each node as it is freed, or NULL for nothing.  Init sets it to NULL; SetDataFreeCallback and Read
set it.

### [`CMapBlock::mpcDataIO`]

What writes and reads each node's key and value: the map itself unless SetDataIOCallback or Read sets another.

### [`CMapBlock::mfKeyCompare`]

The function comparing two keys, or NULL for a map that compares its keys' bytes.  AllocateNode copies it into each
node, and GetNode into the stand-in node it searches with, because the array's compare, [`CompareMNode`], is given
only nodes and calls the first one's.

### [`CMapBlock::_Init`]

Sets the fields to nothing: no allocator, no key compare, no data free callback, not overwriting, the map as its
own writer and reader, and the array's fields empty ([`CArrayBlockSorted::_Init`]).  It allocates nothing.
[`CChunkFile::_Init`] calls it for its map of chunk names.

### [`CMapBlock::Init`]

Initialises the map empty, with four holding arrays of 256 pointers, no data free callback and itself as the writer
and reader of its nodes.  The forms without pcMalloc allocate from [`gcSystemAllocator`].  The forms without
fKeyCompare compare keys by their bytes ([`CompareMNodeKey`]); those with one compare them with it, through
[`CompareMNode`].  The last form is the one the others call, and is given both.

- `pcMalloc`: the allocator for the nodes and the arrays.
- `fKeyCompare`: compares two keys' bytes, each given as a pointer to a key; kept in every node.
- `fNodeCompare`: the array's compare, given two pointers to node pointers: [`CompareMNode`] to use fKeyCompare,
  [`CompareMNodeKey`] to compare the keys' bytes.
- `bOverwrite`: whether Put replaces a key the map has; if not, Put logs an error and keeps the old value.

### [`CMapBlock::Kill`]

Frees every node, in the sorted array and the holding arrays as they are, telling the data free callback of each
first (FreeNode); then kills the array and forgets the allocator.  It doesn't merge the holding arrays first, on
purpose: merging compares keys, and a key compare may read what a key points to, which may already be gone.

### [`CMapBlock::ReInit`]

Empties the map: kills it and initialises it again with the same allocator, key compare, array compare, overwrite and
callbacks.  [`CWriteSet::ClearResources`] empties its map of locks this way.

### [`CMapBlock::Get`]

Finds the value of the iKeySize bytes at pvKey (GetNode).  The longer form also gives the value's size.

- `ppvData`: gets the value where the map holds it; may be NULL.
- `piDataSize`: gets the value's size; may be NULL.
- Returns: the short form, the value where the map holds it, or NULL if the map hasn't the key; the long form, whether
  the map has the key, the outputs left as they were if not.

### [`CMapBlock::GetNode(const void*, size)`]

Finds the node of the iKeySize bytes at pvKey.  It builds a stand-in node on the stack, a header with the key
copied after it, and asks the array for the element equal to it ([`CArrayBlockSorted::Get`]).  So each look-up
copies the key, and takes [`MAX_KEY_SIZE`] bytes of stack and more.

- Returns: the node, or NULL if the map hasn't the key or the key is longer than MAX_KEY_SIZE, when an error is
  logged.

### [`CMapBlock::GetNode(SMapIterator*)`]

Returns the node a walk is at ([`CArrayBlockSorted::GetIterated`]), or NULL if the walk has gone past the end of
its array.  [`CMapUnknownUnknown`] changes the key or the value of the entry its walk is at through it.

### [`CMapBlock::Put(const void*, size, size)`]

Makes a node for the iKeySize bytes at pvKey with room for iDataSize bytes of value, left uninitialised for the caller
to fill, and adds it to the array.  If the map already has the key, one that overwrites puts the new node in the old
one's place and frees the old one, so a pointer to the old value is dead; if the new node couldn't be allocated the old
one stays.  A map that doesn't overwrite logs an error and returns NULL.

A new key is looked up twice: once to see whether the map has it, and once to find its place.

- Returns: the room for the value; NULL if the key is longer than [`MAX_KEY_SIZE`] (an error is logged), there already
  in a map that doesn't overwrite, or the node couldn't be allocated or added to the array.

### [`CMapBlock::Put(const void*, size, const void*, size)`]

Puts the key in the map with a copy of iDataSize bytes of pvData, as the other Put does.  If pvData is NULL the
value is left uninitialised.  pvKey and pvData may point at the key and the value the map holds.

- Returns: false where the other Put returns NULL.

### [`CMapBlock::Remove`]

Finds the node of the iKeySize bytes at pvKey, takes its pointer out of the array and frees it, telling the data
free callback first (FreeNode).

- Returns: false if the map hadn't the key.

### [`CMapBlock::DataSize`]

Returns the size of the value of the iKeySize bytes at pvKey, or 0 if the map hasn't the key.  A value of no bytes
and a missing key look the same: HasKey tells them apart.

### [`CMapBlock::HasKey`]

Whether the map has the iKeySize bytes at pvKey as a key (GetNode).  A key longer than [`MAX_KEY_SIZE`] logs an
error and is false.

### [`CMapBlock::NumElements`]

How many keys the map holds, in the sorted array and the holding arrays together.

### [`CMapBlock::GetSortedSize`]

How many keys are in the sorted array.  It counts them all only after a merge (Pack, Sort, Write or
WriteMapBlockHeader): [`CMapObject::Save`] loops to it with GetInSorted.

### [`CMapBlock::GetHoldingSize`]

How many keys are in the holding arrays, waiting to be merged.

### [`CMapBlock::GetArray`]

Returns the sorted array, for the tests that look inside the map.

### [`CMapBlock::SetDataFreeCallback`]

Sets what is told of each node as it is freed, by Remove, by a Put that overwrites and by Kill; NULL for nothing.
It is called after Init, which clears it.  The callback is handed the node, and reaches the key and the value with
GetKey and GetValue or RemapKeyAndData; the map frees the node itself afterwards.

### [`CMapBlock::SetDataIOCallback`]

Sets what writes and reads each node's key and value in place of the map's own WriteData and ReadData.  It is called
after Init, which sets the map itself.

### [`CMapBlock::StartIteration`]

Starts a walk at the map's first node and hands back its key and value where the map holds them.  Each output may
be NULL.  The walk goes through the sorted array and then each holding array ([`CArrayBlockSorted::StartIteration`]).

- `psIterator`: gets where the walk is, for Iterate.
- `ppvKey`: gets the key's bytes; no terminator is added to them.
- `piKeySize`: gets the key's size.
- `ppvData`: gets the value.
- `piDataSize`: gets the value's size.
- Returns: false if the map is empty, the outputs left as they were.

### [`CMapBlock::Iterate`]

Moves a walk on to the next node and hands back its key and value, as StartIteration does.  A Put or a Remove
during a walk can make it miss or repeat keys ([`CArrayBlockSorted::Iterate`]).

- Returns: false when there are no more keys, the outputs left as they were.

### [`CMapBlock::Write`]

Writes the map: its header (WriteMapBlockHeader), which first merges the holding arrays into the sorted array, then
each node in the keys' order (WriteMapBlockElements).  The map is left merged.  The file holds neither the key
compare nor whether Put overwrites.

- Returns: false if a write failed.

### [`CMapBlock::Read(CFileReader*, CLifeInit<CMallocator>*)`]

Reads a map Write wrote, as a map that compares its keys' bytes ([`CompareMNodeKey`]), reading the nodes itself, with
no data free callback.  The map must not be initialised: Read initialises it.  Only its tests call it.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read.

### [`CMapBlock::Read(CFileReader*, DataCompare, CLifeInit<CMallocator>*)`]

Reads a map Write wrote, its keys compared by fKeyCompare, or by their bytes if it is NULL, reading the nodes itself,
with no data free callback.  The map must not be initialised: Read initialises it.  [`CMapIntTemplate::Read`] and
[`CMapLongTemplate::Read`] call it with their compares.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read.

### [`CMapBlock::Read(CFileReader*, DataCompare, CDataIO*, CDataFree*, CLifeInit<CMallocator>*)`]
### [`CMapBlock::Read(CFileReader*, DataCompare, CDataIO*, CDataFree*, size, size, CLifeInit<CMallocator>*)`]

Reads a map Write wrote: its header (ReadMapBlockHeader), then its nodes (ReadMapBlockElements).  The map must not
be initialised: Read initialises it.  Whether Put overwrites isn't in the file, so Read sets it to true.

- `pcFileReader`: the file.
- `fKeyCompare`: compares two keys, or NULL to compare their bytes; it must be the order the map was written in, since
  the nodes aren't sorted again.
- `pcDataIO`: reads each node's key and value.
- `pcDataFree`: told of each node as it is freed, or NULL.
- `uiKeySize`, `uiValueSize`: the bytes each key and each value must have, as ReadSizes takes them.  A map of a type
  gives its types' sizes, as what uses a value takes it to have that many bytes.  The shorter forms take any.
- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read, or a size was refused.  The map holds nothing then and needn't be
  killed.

### [`CMapBlock::WriteMapBlockHeader`]

Merges the holding arrays into the sorted array, then writes the allocator's name ([`WriteMallocator`]), the array's
settings ([`CArrayBlockSorted::WriteHeader`]) and the sorted array's own header, which has the number of nodes.  The
element size it writes is [`ARRAY_FILE_POINTER_SIZE`], not a pointer's own size, so the file is the same from 32 and
64 bit builds.  [`CMapUnknownUnknown`] calls it and WriteMapBlockElements apart, to put its own flags first.

- Returns: false if a write failed, or, with an error logged, if there is no memory to merge them.

### [`CMapBlock::ReadMapBlockHeader`]

Reads what WriteMapBlockHeader wrote and initialises the map from it: the allocator named ([`ReadMallocator`]), the
array with its compare ([`CompareMNode`], or [`CompareMNodeKey`] without a key compare), and the number of nodes that
follow, with no nodes in the map yet and no room made for them.  Then it sets the callbacks and the key compare, and
that Put overwrites, which the file doesn't hold.  The nodes are then read by ReadMapBlockElements, or put one by one
with PutInSorted, as [`CMapObject::Load`] does.

- `fKeyCompare`: compares two keys, or NULL to compare the keys' bytes.
- `pcDataIO`: reads each node's key and value.
- `pcDataFree`: told of each node as it is freed, or NULL.
- `puiNumElements`: gets how many nodes the file says it has.  A damaged file can say any number.
- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the allocator isn't known, a read failed, or the sizes the header gives can't be a map's.  The map
  holds nothing then.

### [`CMapBlock::WriteMapBlockElements`]

Writes every node of the sorted array in order: its key's and value's sizes (WriteSizes), then its key and value
through the map's writer ([`CDataIO::WriteData`]).  It writes only the sorted array, so the holding arrays must have
been merged, as WriteMapBlockHeader does.

- Returns: false if a write failed.

### [`CMapBlock::ReadMapBlockElements`]

Reads uiNumElements nodes, adding each to the end of the sorted array: its sizes and a new node for them (ReadSizes),
then its key and value through the map's reader ([`CDataIO::ReadData`]).  The array grows as the nodes are read, so a
file that says it has more than it has costs no more memory than those it has.  It doesn't sort: the nodes are
taken to be in order, as written.  [`CMapUnknownUnknown::Load`] sorts afterwards (Sort): its keys are pointers to
the objects its reader has just loaded.

If it fails part way it kills the map, so the map holds nothing and needn't be killed.  The node it
failed on is freed without telling the free callback, as its key and value aren't there.

- Returns: false if a read or an allocation failed.

### [`CMapBlock::ByteSize`]

Returns how many bytes the map has allocated: the sorted array and its holding arrays ([`CArrayBlockSorted::ByteSize`])
and every node, its header, key and value.  It walks the whole map.

### [`CMapBlock::Dump`]

Prints how many pointers each holding array and the sorted array hold ([`CArrayBlockSorted::Dump`]).  It prints no
keys or values.

### [`CMapBlock::Pack`]

Merges the holding arrays into the sorted array, so that a walk is in the keys' order and GetSortedSize counts every
key.  [`CPropertiesFile::Write`] packs its map before it walks it.

### [`CMapBlock::WriteSizes`]

Writes the key's and the value's sizes of the node at iIndex of the sorted array.

- Returns: the node, or NULL if a write failed or iIndex is past the end.

### [`CMapBlock::ReadSizes`]

Reads a key's and a value's sizes and allocates a node for them (AllocateNode).  It doesn't put the node in the map.

- `uiKeySize`, `uiValueSize`: the bytes each must have.  [`MAP_ANY_SIZE`] takes the file's.  [`MAP_POINTER_SIZE`]
  takes 4 or 8, a pointer's size in the build that wrote the file, and gives the node this build's.
- Returns: the node, its key and value still to be read; NULL if a read or the allocation failed, a size isn't what it
  must be, or the sizes are so large that the node's would wrap round.

### [`CMapBlock::GetValue`]

Returns where psNode's value is: after its header and its key.

### [`CMapBlock::GetKey`]

Returns where psNode's key is: straight after its header.

### [`CMapBlock::RemapKeyAndData`]

Works out where psNode's key and value are.  It is static, so a callback with only a node can call it.

- `ppvKey`: gets the key, straight after the header.
- `ppvData`: gets the value, after the key.

### [`CMapBlock::Sort`]

Sorts the sorted array and each holding array again, then merges the holding arrays in
([`CArrayBlockSorted::Sort`]).  It is for a map whose keys' order has changed under it: after keys are changed in
place ([`CMapUnknownUnknown::SetKey`]) or read from a file in another order.

- Returns: how many nodes were merged from the holding arrays.

### [`CMapBlock::IsSorted`]

Whether the sorted array and each holding array is in its compare's order ([`CArrayBlockSorted::IsSorted`]).  It
doesn't say whether the holding arrays are empty.

### [`CMapBlock::AllocateNode`]

Allocates a node for a key of iKeySize bytes and a value of iDataSize: a header and that many bytes, from the map's
allocator.  It sets the header's sizes and key compare and leaves the key and the value uninitialised.  It doesn't
add the node to the array.

- Returns: the node, or NULL if the allocation failed.

### [`CMapBlock::FreeNode`]

Tells the data free callback of psNode, if there is one, then frees the node.  It doesn't take the node's pointer
out of the array: Remove does that first, and Kill kills the array after.

### [`CMapBlock::GetInSorted`]

Hands back where the key and the value of the node at iIndex of the sorted array are.  Nodes still in the holding
arrays aren't counted: merge first.  [`CMapObject::Save`] writes its map's keys and values through it.

- `ppvKey`: gets the key; it must not be NULL.
- `ppvData`: gets the value; it must not be NULL.
- Returns: false if iIndex is past the sorted array.

### [`CMapBlock::PutInSorted`]

Allocates a node for a key of uiKeySize bytes and a value of uiValueSize, puts it at iIndex of the sorted array, and
hands back where its key and value go, for the caller to fill.  An iIndex just past the last place adds one; at any
other the node takes the place of the one there, which is freed.  It is for loading a map whose header has been
read, node by node in the keys' order ([`CMapTemplateTemplate::PutInSorted`]): the order isn't checked.

- Returns: false if iIndex is further past the sorted array, or there isn't the memory.

### [`CMapBlock::RemoveInSorted`]

Removes and frees the node at iIndex of the sorted array.  [`CMapObject::Load`] takes out with it an entry it has just
put in with PutInSorted, whose key it finds it can't have.

- Returns: false if iIndex is past the sorted array.

### [`CMapBlock::InsertHoldingIntoSorted`]

Merges the holding arrays into the sorted array ([`CArrayBlockSorted::InsertHoldingIntoSorted`]).  Pack and
WriteMapBlockHeader call it.

### [`CMapBlock::GetIterated`]

Hands back the key and the value of the node a walk has reached, for StartIteration and Iterate.

- `ppsNode`: the walk's place in the map's array, NULL at its end.
- Returns: false if ppsNode is NULL, the outputs left as they were.

### [`CMapBlock::CheckTextValues`]

Checks that every value in the map is a text that ends in its zero ([`StrFills`]), and kills the map if one isn't.  The
maps to text call it after they read a file: [`CMapStringString::Read`] and [`CMapIntString::Read`].

- Returns: whether every value is; false if the map was killed.

### [`CMapBlock::PrivatePut`]

Does both Puts' work.  It fills the new node before it frees the old one, so pvKey and pvData may point into that.

- `pvData`: the value to copy; NULL leaves it uninitialised.
- Returns: the room for the value in the new node, or NULL as Put says.

### [`CMapBlock::WriteData`]

Writes the key and then the value of the node pvData, as many bytes as its sizes say.  It is the map's own writer,
which WriteMapBlockElements calls unless another was set.

- `pvData`: the node, not the value.
- Returns: false if a write failed.

### [`CMapBlock::ReadData`]

Reads the key and then the value of the node pvData, as many bytes as its sizes say.  It is the map's own reader,
which ReadMapBlockElements calls unless another was set.

- `pvData`: the node, its sizes already set.
- Returns: false if a read failed.
