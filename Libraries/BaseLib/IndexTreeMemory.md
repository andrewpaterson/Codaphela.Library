## [`SIndexTreeMemoryUnsafeIterator`]

Where a walk of a CIndexTreeMemory is, as a pointer to its node.  The forms of [`CIndexTreeMemory::StartIteration`]
and [`CIndexTreeMemory::Iterate`] that take one hand back a pointer to each key's data inside the tree and copy
nothing, and a step reads only a few pointers.

It is unsafe because it points into the tree: a key put or removed between two steps can move or free the node it
points at, and the next step then reads freed memory.  Use it for a walk during which the tree doesn't change;
[`SIndexTreeMemoryIterator`] is the iterator that survives changes.  It owns nothing, so it has no Init and no Kill.

### [`SIndexTreeMemoryUnsafeIterator::pcNode`]

The node of the key the walk gave last, or the root before the first step.  [`CIndexTreeMemory::StartIteration`] sets
it to the root and [`CIndexTreeMemory::StepNext`] moves it.

### [`SIndexTreeMemoryUnsafeIterator::iIndex`]

The byte value of the slot of pcNode that the walk looks in next.  [`CIndexTreeMemory::StepNext`] sets it to a node's
first slot when it enters the node, and counts it up as the node's children are finished.

## [`SIndexTreeMemoryIterator`]

Where a walk of a CIndexTreeMemory is, as the last key it gave.  Each step finds that key's node again from the root,
so it doesn't matter that nodes moved between steps: keys may be put and removed during the walk.  A step costs one
look-up more than [`SIndexTreeMemoryUnsafeIterator`]'s, and the key and the data are copied to the caller's buffers.

The key is kept in acKey.  Its first [`INDEX_TREE_ITERATOR_KEY_SIZE`] bytes (16) are inside the iterator and a longer
key is allocated.  The walk frees it when it ends ([`CIndexTreeMemory::Iterate`] returns false).  A walk stopped
before its end must call Kill, or a long key leaks; Kill does no harm after the end.

Any key can be removed during the walk, the one it has just given too.  A key put during the walk may or may not be
given: the code doesn't promise either.

### [`SIndexTreeMemoryIterator::acKey`]

The key the walk gave last, its bytes in the order the caller put them.  [`CIndexTreeMemory::SetIteratorKey`] sets it
at each step.  It is a [`CArrayTemplateEmbedded`], which is why IsLive can ask it whether it is initialised.

### [`SIndexTreeMemoryIterator::iKeyLength`]

How many bytes the key in acKey has.

### [`SIndexTreeMemoryIterator::iIndex`]

The byte value of the slot the walk looks in next, in the node of the key in acKey.  It is kept between steps as
[`SIndexTreeMemoryUnsafeIterator::iIndex`] is, and copied to and from one at each step.

### [`SIndexTreeMemoryIterator::Init`]

Initialises acKey empty and sets iKeyLength and iIndex to 0.  [`CIndexTreeMemory::StartIteration`] calls it; an
iterator that might be killed before a walk starts needs it first.

### [`SIndexTreeMemoryIterator::Kill`]

Frees acKey's allocation, if the key grew past the bytes inside the iterator, and sets iKeyLength to 0.  IsLive is
false after it, so a further [`CIndexTreeMemory::Iterate`] returns false.  It can be called more than once.

### [`SIndexTreeMemoryIterator::IsLive`]

Whether the walk hasn't ended and hasn't been killed: whether acKey is initialised.

## [`SIndexIOElement`]

A key's sizes and a pointer, given to the callback that writes or reads data.  [`CIndexTreeMemory::WriteElement`] and
[`CIndexTreeMemory::ReadElement`] fill one in on the stack and pass its address as the pvData of
[`CDataIO::WriteData`] or [`CDataIO::ReadData`]; the callback casts it back.

What pvData points at differs between the two.  Writing, it is the key's data in the tree.  Reading, it is the key:
there is no data yet, so the callback puts the key itself and reads the data into what the Put returned
([`CIndexTreeMemory::ReadData`] is the plain case).

### [`SIndexIOElement::iKeySize`]

How many bytes the key has.  Only a reading callback needs it, to put the key.

### [`SIndexIOElement::iValueSize`]

Writing, the size of the key's data in the tree.  Reading, the size the file gives, which is what
[`CIndexTreeDataSize::AdjustDataSize`] returned when the file was written.

### [`SIndexIOElement::pvData`]

Writing, a pointer to the key's data in the tree.  Reading, a pointer to the key's bytes, in a buffer on
[`CIndexTreeMemory::ReadElement`]'s stack.

### [`SIndexIOElement::Init`]

Sets the three fields from its parameters.

## [`CIndexTreeDataSize`]

Says how many bytes a CIndexTreeMemory key's data takes in a file.  It is an interface of one function.  The tree
writes each key's data size in front of its data, and asks this what size to write.

It exists for owners whose data in the tree isn't what goes in the file.  [`CIndexBlock`] keeps an [`SIndexBlockNode`]
in the tree, which points at a value allocated elsewhere; its [`CDataIO`] writes the value, so its AdjustDataSize
returns the value's size.  A tree given no other is its own CIndexTreeDataSize and returns the size unchanged
([`CIndexTreeMemory::AdjustDataSize`]), as StandardLib's [`CIndexUnknown`] does.

### [`CIndexTreeDataSize::AdjustDataSize`]

Returns how many bytes the data at pvValue takes in a file.  [`CIndexTreeMemory::WriteElement`] calls it once for each
key.

- `pvValue`: the key's data in the tree.
- `iValueSize`: the size of that data in the tree.
- Returns: the size written in front of the data, which the reading callback is then given
  ([`SIndexIOElement::iValueSize`]).

## [`CIndexTreeMemory`]

A trie in memory, a node for each byte of a key: for prefix look-ups only.  It maps keys, which are any bytes, to
data, which is any bytes; a copy of the data is kept in the key's node.  [`CIndexTree`] says what an index tree is and
has the settings this tree shares with the tree on disk.  This class has the nodes ([`CIndexTreeNodeMemory`]), Put,
Get and Remove, the walks, and the tree's file.

**What it is for.**  A look-up reads one node for each byte of the key and compares nothing, and the tree answers
what a hash map can't: GetLongestPartial finds the longest key that starts a text, and a walk gives the keys in byte
order.  It suits keys that share long beginnings, which share their first nodes.  It takes far more memory than a
hash map: each byte of a key that isn't shared is a node, each node its own allocation, and the root alone has 256
slots.  For look-ups by whole key use a hash map.

**Who uses it.**  [`CIndexBlock`] and its typed forms wrap one.  [`CIndexTreeMemoryAccess`] puts typed keys and
values over one, and [`CIndexTreeMemoryIterator`] walks one for it.  [`CIndexTreeWriter`] writes one out as the files
of a [`CIndexTreeFile`].  StandardLib's [`CIndexUnknown`] and [`CNamedIndexedObjects`] each hold one.

**How it is driven.**  Init it, or Read it from a file (never both: Read initialises it).  Then Put, Get, Remove,
HasKey and the walks, in any order.  Kill frees every node.

**Nodes move.**  A node's slots cover only the byte values from its lowest child to its highest, and its data is
inside it, so a node is reallocated when a child is added outside that range, when its range shrinks, and when its
data changes size.  A pointer into the tree (the one Put returns, those of FindAll and of the unsafe walk) is good
only until the next Put or Remove.  The root is the exception: it always has 256 slots, never moves and never has
data, so the empty key can't be put.

**Order.**  A walk, FindAll and Write give a key before the longer keys that begin with it, and otherwise the keys in
the order of their bytes.  In a tree whose keys are walked backwards ([`IKR_Yes`]) read "end" for "begin": the order
is by the keys' last bytes first, and GetLongestPartial finds the longest key that the text ends with.

**The callbacks.**  All three are optional:

- mpcDataFree ([`CDataFree`]) is called before the tree drops a key's data, so that an owner whose data points at
  something can free it.
- mpcDataIO ([`CDataIO`]) writes and reads one key's data in a file.
- mpcDataSize ([`CIndexTreeDataSize`]) says what size to write for it.

A tree given no IO and size callbacks is its own, and writes the data's bytes as they are.

**The data orderer.**  A tree given a [`CIndexTreeDataOrderer`] tells it of each key put, got, checked and removed.
The walks, GetKey and GetDataSize count as gets, so walking or writing a tree changes an order kept by last access.

**Limits.**  A key has 1 to miMaxKeySize bytes and its data 1 to miMaxDataSize, which default to [`MAX_KEY_SIZE`] and
[`MAX_DATA_SIZE`].  Kill, FindAll, ByteSize, the counts, ValidateIndexTree and Print call themselves once for each
byte of a key, so the longest key is also how deep the stack goes.

### [`CIndexTreeMemory::mpcRoot`]

The root node, which stands for no bytes read: its slot for a byte holds the node of the keys that start with that
byte.  AllocateRoot makes it with all 256 slots in Init, and Kill frees it and sets this to NULL.  _Init sets it to
NULL, which the walks read as nothing to walk.

### [`CIndexTreeMemory::miSize`]

How many keys the tree has.  Put adds one for a key that had no data, Remove takes one off, and ValidateSize checks
it against a count of the nodes that have data.

### [`CIndexTreeMemory::mpcDataFree`]

The callback told of each key's data before the tree drops it, or NULL.  Remove, a Put over a key that has data, and
Kill call its [`CDataFree::FreeData`] with a pointer to the data in the node.  The tree frees the node's memory
itself: the callback is for what the data points at.

### [`CIndexTreeMemory::mpcDataIO`]

The callback that writes and reads one key's data in a file.  Init sets it to the tree itself when it is given no
other.  WriteElement and ReadElement call it with an [`SIndexIOElement`].

### [`CIndexTreeMemory::mpcDataSize`]

The callback that says how many bytes a key's data takes in a file.  Init sets it to the tree itself when it is given
no other.  WriteElement calls its [`CIndexTreeDataSize::AdjustDataSize`].

### [`CIndexTreeMemory::_Init`]

Sets the tree's fields to NULL and 0 and its key order to [`IKR_Unknown`] ([`CIndexTree::_Init`]), allocating
nothing.  It is for a tree that will be read from a file, or that might be asked to walk before it is initialised.
[`CIndexUnknown::_Init`] calls it.

### [`CIndexTreeMemory::Init`]

Initialises the base with the settings ([`CIndexTree::Init`]), allocates the root, sets the key count to 0 and keeps
the callbacks.  Every form passes on to the longest, with these values for what it isn't given:

- the mallocator: [`gcSystemAllocator`], which Kill then leaves alone;
- the key order: [`IKR_No`], keys walked from their first byte;
- the sizes: [`MAX_DATA_SIZE`] and [`MAX_KEY_SIZE`];
- the orderer: none;
- pcDataIO and pcDataSize: the tree itself; pcDataFree: NULL.

The form that takes pcConfig reads the mallocator, key order, sizes and orderer from it, or, given NULL, uses the
values above.

Init on a tree that is already initialised leaks its nodes.

- `cMalloc`: the mallocator for the nodes, and whether Kill kills and frees it.
- `eKeyReverse`: [`IKR_Yes`] to walk keys from their last byte, [`IKR_No`] from their first.
- `iMaxDataSize`: the most bytes a key's data may have.  More than [`MAX_DATA_SIZE`] is logged as an error and cut
  to it ([`CIndexTree::Init`]).
- `iMaxKeySize`: the most bytes a key may have.  More than [`MAX_KEY_SIZE`] is logged as an error and cut to it.
- `cDataOrderer`: the orderer, and whether Kill kills and frees it.
- `pcDataIO`: the callback that writes and reads a key's data.
- `pcDataSize`: the callback that says the data's size in a file.
- `pcDataFree`: the callback told before data is dropped, or NULL.

### [`CIndexTreeMemory::Kill`]

Frees every node (RecurseKill), calling the data free callback for each key's data first.  It then kills the base
([`CIndexTree::Kill`]), which kills and frees the mallocator and the orderer if the tree was given them to own, and
sets this class's fields to NULL and 0.  The orderer isn't told of the keys going.

### [`CIndexTreeMemory::ReInit`]

Empties the tree: frees its nodes, calling the data free callback for each that holds data, and makes a new root.  The
mallocator, the orderer, the settings and the callbacks stay as they are, and the orderer forgets the nodes it had
([`CIndexTreeDataOrderer::Empty`]).  [`CIndexUnknown::ReInit`] calls it.

### [`CIndexTreeMemory::Get`]

Finds the key's node and copies the key's data to pvDestData.  It tells the orderer of the get.

- `puiKey`: the key; NULL finds nothing.
- `iKeySize`: its length in bytes; 0 finds nothing.
- `pvDestData`: where the data is copied, or NULL to copy nothing.
- `puiDataSize`: set to the data's whole size, if it isn't NULL.
- `uiMaxDataSize`: the most bytes to copy.  0 means no limit: all the data is copied.
- Returns: false if the key isn't in the tree, and nothing is then set.

### [`CIndexTreeMemory::GetLongestPartial`]

Copies the data of the longest key in the tree that puiKey begins with, which may be puiKey itself.  It walks puiKey's
bytes as Get does, remembers the last node with data that it passed, and stops where the tree has no node for the
next byte.  In a tree walked backwards ([`IKR_Yes`]) it is the longest key that puiKey ends with.  The parameters are
Get's, and the orderer is told of a get of the key found.

- Returns: false if puiKey begins with no key in the tree, or, in a tree walked backwards, ends with none.

### [`CIndexTreeMemory::Put`]

Puts a copy of the data under the key, replacing the data the key had.  It checks the sizes
([`CIndexTree::ValidatePut`], which logs an error for a key or data that is empty or too long), makes the nodes the
key needs that aren't there (GetOrAllocateKey), and resizes the key's node to hold the new data, calling the data
free callback on data being replaced (SetNodeData).  It tells the orderer of a new key, and of the put.

The pointer it returns is to the data inside the node.  It is good until the next Put or Remove, either of which can
move the node.

- `puiKey`: the key.  It isn't checked for NULL.
- `iKeySize`: its length; 0 returns NULL.
- `pvData`: the data to copy, or NULL to fill the node's data with zeros, for a caller that writes it through the
  pointer returned.
- `iDataSize`: the data's size; 0 returns NULL.
- Returns: a pointer to the key's data in the tree; NULL, with the tree as it was, if a size is refused or memory runs
  out.

### [`CIndexTreeMemory::Remove`]

Removes a key.  The public form walks the key to its node and passes it to the protected form, which does the work:

1. It tells the orderer, calls the data free callback on the data, and reallocates the node without its data.
2. It then goes up from the node (RemoveEmptyNodes).  A node left with no data and no children is freed and its slot
   in its parent cleared ([`CIndexTreeNodeMemory::ClearAndUncontain`]); a parent whose slot range shrank is
   reallocated smaller.  It stops at the first node that still has data or a child.  The root's slot is only cleared:
   the root keeps its 256 slots.
3. It takes one off the key count.

- Returns: false if the key is NULL or empty or has no data in the tree.

### [`CIndexTreeMemory::HasKey`]

Whether the key has data in the tree.  It tells the orderer the key was checked
([`CIndexTree::HasKeyReorderData`]).  A key that is only the beginning of longer keys has a node and no data, and
isn't in the tree.

### [`CIndexTreeMemory::GetDataSize`]

Returns the size of the key's data, or 0 if the key isn't in the tree or is only the beginning of longer keys.  It
tells the orderer of a get if the key has data.

### [`CIndexTreeMemory::FindAll`]

Adds a pointer to each key's data to papvElements, in the tree's order (RecurseFindAll).  The pointers are into the
nodes, so they are good until the next Put or Remove.  The orderer isn't told.  Only TestBaseLib calls it.

### [`CIndexTreeMemory::GetKey`]

Copies to puiDestKey the key that the data at pvData is under.  It steps back from the data to its node
([`CIndexTree::GetNodeForData`]), tells the orderer of a get, and reads the key off the node's parents (GetNodeKey).

- `pvData`: a pointer to a key's data in this tree, as Put, FindAll or the unsafe walk gave it.  Nothing checks that
  it is one.  NULL returns 0.
- `puiDestKey`: where the key is copied, with a zero after it if there is room.
- `iDestKeySize`: the size of that buffer.  A shorter buffer gets a part of the key: see GetNodeKey for which part.
- Returns: the key's whole length.

### [`CIndexTreeMemory::NumElements`]

How many keys the tree has (miSize).

### [`CIndexTreeMemory::SetDataFreeCallback`]

Sets mpcDataFree.  The header's comment says it is for testing, but [`CIndexBlock::SetDataFreeCallback`] passes on
to it, and [`CIndexUnknown::Init`] calls it to give itself to the tree it has just initialised.

### [`CIndexTreeMemory::SetDataIOCallback`]

Sets mpcDataIO and mpcDataSize.  The header's comment says it is for testing; [`CIndexUnknown::Init`] calls it.

### [`CIndexTreeMemory::StartIteration`]

Starts a walk of the keys in the tree's order and gives the first key.  There are three forms, and each has an Iterate
with the same parameters that gives the next key.

The form that takes an [`SIndexTreeMemoryIterator`] is the safe one.  It initialises the iterator, takes the first
step with an unsafe iterator of its own, keeps the key in the iterator (SetIteratorKey), and copies the key and data
out.  It kills the iterator if the tree has no keys.

The two forms that take an [`SIndexTreeMemoryUnsafeIterator`] set it to the root and its first slot and call the
matching Iterate.  One gives the key and a pointer to the data; the other gives only the pointer.  Where the safe
form has pvData and uiMaxDataSize they have ppvData, which is set to a pointer to the data in the tree if it isn't
NULL.

All return false for a tree that was never initialised or has been killed (mpcRoot is NULL).

- `psIterator`: the walk's place, which the caller keeps and passes to Iterate.
- `puiKey`: where the key is copied, or NULL.  A zero is written after it if there is room.
- `piKeySize`: set to the key's whole length, if it isn't NULL.
- `iMaxKeySize`: the size of puiKey's buffer.  The safe form reads 0 as no limit and copies the whole key and a zero.
  The unsafe form copies a part of a key that doesn't fit: see GetNodeKey for which part.
- `pvData`: in the safe form, where the data is copied, or NULL.
- `puiDataSize`: set to the data's whole size, if it isn't NULL.
- `uiMaxDataSize`: in the safe form, the most bytes of data to copy.  Here 0 copies nothing, unlike Get's.
- Returns: false if the tree has no keys.

### [`CIndexTreeMemory::Iterate`]

Gives the next key of a walk that StartIteration started.  The parameters are StartIteration's.

The safe form returns false at once if the iterator isn't live.  It finds the node of the key it gave last, or the
place where that was if the key has been removed (GetIteratorNode, a look-up at every step), steps on from it with an
unsafe iterator of its own, and keeps and copies out the new key.  At the end it kills the iterator, which frees a
long key.

The unsafe forms call StepNext, then set the caller's data pointer, data size and key from the node the iterator is
now at, and tell the orderer of a get.  They read psIterator's node without checking it: a Put or Remove since the
last step may have moved or freed it.

- Returns: false when there are no more keys.

### [`CIndexTreeMemory::ByteSize`]

Returns how many bytes the tree's nodes take: the sum of each node's size with its data and slots
(RecurseByteSize).  It leaves out the tree object and what the mallocator adds to each allocation.  Print and
TestBaseLib call it.

### [`CIndexTreeMemory::Write`]

Writes the tree to a file: the header (WriteIndexTreeHeader), then every key (WriteElements).  The file is:

1. The settings, as [`CIndexTreeConfig::Write`] writes them: the mallocator, the key order, the two size limits and
   the orderer.
2. The number of keys.
3. For each key, in the tree's order: the key's length, the data's size as mpcDataSize gives it, the key's bytes,
   then whatever mpcDataIO writes for the data.

- Returns: false if a write failed or the keys written weren't as many as miSize.

### [`CIndexTreeMemory::Read`]

Reads a tree that Write wrote, into a tree that isn't initialised: it initialises the tree from the settings in the
file (ReadIndexTreeHeader), then reads and puts each key (ReadElements).  A tree already initialised leaks its nodes.
The form with one parameter makes the tree its own callbacks, with no data free callback.

When it fails, the tree holds nothing and needn't be killed.

- Returns: false if the settings, the key count or a key couldn't be read.

### [`CIndexTreeMemory::WriteConfig`]

Writes the tree's settings: it makes a [`CIndexTreeMemoryConfig`] on the stack from the mallocator, key order, size
limits and orderer, and writes it ([`CIndexTreeConfig::Write`]).  The sizes are cast to int on the way.

- Returns: false if a write failed.

### [`CIndexTreeMemory::ReadConfig`]

Reads a [`CIndexTreeMemoryConfig`] from the file and initialises the tree with its settings and the three callbacks
given.  The tree isn't touched if the settings can't be read.  The mallocator and the orderer are made as the file
names them ([`CIndexTreeConfig::Read`]).

- Returns: false if the settings couldn't be read.

### [`CIndexTreeMemory::WriteElement`]

Writes one key: its length, the data's size as mpcDataSize's AdjustDataSize returns it, the key's bytes, and then the
data through mpcDataIO's WriteData, which is passed an [`SIndexIOElement`] pointing at the data.

- `iDataSize`: the size of the data in the tree, which the callback is given; the size written is the adjusted one.
- Returns: false if a write failed.

### [`CIndexTreeMemory::ReadElement`]

Reads one key: its length, its data's size and its bytes, and then calls mpcDataIO's ReadData with an
[`SIndexIOElement`] pointing at the key.  The callback puts the key and reads the data.

The key's bytes go in a buffer of [`MAX_KEY_SIZE`] on the stack, so the key's size is checked against the tree's limit
first ([`CIndexTree::ValidateKeySize`]).  The data's size is left to the callback, which may keep the data outside the
tree, as [`CIndexBlock::ReadData`] does, where the tree's limit doesn't hold.

- Returns: false if a read failed or the callback returned false, or, logging an error, if the key is empty or longer
  than the tree takes.

### [`CIndexTreeMemory::WriteIndexTreeHeader`]

Writes the settings (WriteConfig) and then the number of keys.  Write calls it.  [`CIndexUnknown`] calls it apart
from WriteElements, so that [`CIndexObject::Save`] can write this header and then each key in a form of its own.

- Returns: false if pcFileWriter is NULL or a write failed.

### [`CIndexTreeMemory::ReadIndexTreeHeader`]

Reads the settings and initialises the tree with them (ReadConfig), then reads the number of keys.  The form with one
parameter makes the tree its own callbacks.

- Returns: the number of keys to read with ReadElements, or [`ARRAY_ELEMENT_NOT_FOUND`] if the settings or the count
  couldn't be read, when the tree holds nothing.

### [`CIndexTreeMemory::WriteElements`]

Walks the tree with an unsafe iterator and writes each key (WriteElement).  It reads each key back from its data
(GetKey) into [`MAX_KEY_SIZE`] bytes on the stack, which is as long as a key can be.

- Returns: false if a write failed or the keys walked weren't as many as miSize.

### [`CIndexTreeMemory::ReadElements`]

Reads iCount keys (ReadElement) and stops at the first that fails, leaving the tree initialised with the keys before
it.

- `iCount`: the number ReadIndexTreeHeader returned.
- Returns: false if a key couldn't be read.

### [`CIndexTreeMemory::WriteData`]

Writes a key's data as its bytes: the tree as its own [`CDataIO`].  pvData is the [`SIndexIOElement`] WriteElement
made.

- Returns: false if the write failed.

### [`CIndexTreeMemory::ReadData`]

Puts a key and reads its data's bytes from the file into the node: the tree as its own [`CDataIO`].  pvData is the
[`SIndexIOElement`] ReadElement made, which points at the key.  The Put checks the two sizes the file gave against the
tree's limits.

- Returns: false if the Put returned NULL, as it does for a data size of 0, or the read failed.

### [`CIndexTreeMemory::ValidateIndexTree`]

Checks the whole tree.  It runs all four checks even after one fails: ValidateLimits, ValidateNodeTree, ValidateSize
and ValidateParentIndex.  Each but ValidateSize logs an error for the first fault it finds.  The tests call it after
changes; [`CIndexBlock::ValidateIndexTree`] and [`CIndexTreeMemoryAccess::ValidateIndex`] pass on to it.

- Returns: whether every check passed.

### [`CIndexTreeMemory::GetRoot`]

Returns mpcRoot.  [`CIndexTreeWriter::Write`] starts its own walk of the nodes from it.

### [`CIndexTreeMemory::CountListSize`]

Returns how many slots the tree's nodes have between them (RecurseCountListSize), the empty ones among them.  Only a
test calls it.

### [`CIndexTreeMemory::NonNullElements`]

Returns how many nodes have data, counted by visiting every node (RecurseNonNullElements).  In a sound tree it is
NumElements.  [`CIndexUnknown::NonNullElements`] calls it.

### [`CIndexTreeMemory::Print`]

Appends a picture of the tree to pszDest.  The first line is a title padded with `=` to about 530 characters.  Then
comes the root's line, and for each key, in the tree's order, a line with the key and a line for each node on the way
to it (PrintChildren).

- `bShowFlags`: adds each node's flags to its line.
- `bShowSize`: adds the tree's ByteSize to the title and each node's size to its line.

### [`CIndexTreeMemory::Dump`]

Prints the tree, with flags and sizes, to the program's output (Print, then [`CChars::DumpKill`]).

### [`CIndexTreeMemory::GetNode`]

Returns the node the key leads to, whether or not it has data.  It starts at the root and takes the slot of each of
the key's bytes, in the tree's key order ([`CIndexTree::StartKey`], [`CIndexTree::LoopKey`]).

- Returns: NULL if the key is NULL or empty, or the tree has no node for one of its bytes.

### [`CIndexTreeMemory::GetNodeFromLongestPartialKey`]

Returns the last node with data on the key's path: it walks as GetNode does, but stops without failing where the tree
has no node for the next byte.  GetLongestPartial calls it.

- Returns: NULL if the key is NULL or empty or no node on its path has data.

### [`CIndexTreeMemory::GetNodeForData`]

Returns the node whose data is at pvData, by stepping back over the data head and the node object
([`CIndexTree::GetNodeForData`]).  Nothing checks that pvData is a node's data.

### [`CIndexTreeMemory::GetNodeKeySize`]

Returns the length of pcNode's key: how many parents it has up to the root.  A NULL node, or one of another tree,
never reaches this tree's root and crashes.

### [`CIndexTreeMemory::GetNodeKey`]

Copies pcNode's key to puiDestKey.  It goes up from the node to the root taking each node's byte
([`CIndexTreeNode::GetIndexInParent`]), which gives the key last byte first in a tree walked forwards, so it then
reverses what it copied.  It writes a zero after the key if the buffer has room.

This is a trap: a buffer shorter than the key gets the key's last bytes in a tree walked forwards ([`IKR_No`]) and
its first bytes in one walked backwards ([`IKR_Yes`]).  Compare the length returned with iDestKeySize to know.

- Returns: the key's whole length; 0 if pcNode is NULL, or, with an error logged, if the tree's key order is
  [`IKR_Unknown`].

### [`CIndexTreeMemory::GetNodeDataSize`]

Returns the size of pcNode's data, or 0 if it has none.

### [`CIndexTreeMemory::GetNodeData`]

Copies a node's data out.  There are two forms.

The form that returns a size is the one the base declares, which the orderer's walk and the safe walk call: it copies
as much of the data as iDestDataSize allows, with 0 copying nothing, and returns the data's whole size, or 0 if the
node has none.

The form that returns a bool is Get's and GetLongestPartial's second half: for a node with data it tells the orderer
of a get, sets uiDataSize and what puiDataSize points at to the data's size, and copies up to uiMaxDataSize bytes to
pvDestData, with 0 meaning all of it.

- Returns: for the second form, false if pcNode is NULL or has no data.

### [`CIndexTreeMemory::RecurseKill`]

Frees pcNode and every node under it, children first, calling the data free callback for each node that has data.

### [`CIndexTreeMemory::AllocateRoot`]

Allocates a node with 256 slots and no data and initialises it with no parent and every slot NULL.

- Returns: the node; NULL if it couldn't be allocated, when the tree has no root: every Put and Get then returns NULL.

### [`CIndexTreeMemory::AllocateNode`]

Allocates a node with no slots and no data and initialises it as the child of pcParent at uiIndexInParent
([`CIndexTreeNodeMemory::Init`]).  It doesn't put the node in the parent's slot: SetOldWithCurrent does.

- Returns: the node, or NULL if it couldn't be allocated.

### [`CIndexTreeMemory::Remove(CIndexTreeNodeMemory*)`]

The protected form of Remove, described there: removes the data of pcCurrent and frees the nodes left empty.

- Returns: false if pcCurrent has no data.

### [`CIndexTreeMemory::ReallocateNodeForIndex`]

Makes pcNode's slot range include uiIndex.  If it already does, it returns pcNode.  Otherwise it reallocates the node
at the size the wider range needs, moves the slots to their new places ([`CIndexTreeNodeMemory::Contain`]), and
fixes the pointers to the node (RemapNodePointers).

- Returns: the node, which may have moved; NULL, with the node as it was, if memory ran out.

### [`CIndexTreeMemory::ReallocateNodeForLargerData`]

Reallocates pcNode with room for uiDataSize bytes of data, calls the data free callback on the data it had
(FreeNodeData), then sets the data ([`CIndexTreeNode::SetData`], which
moves the slots up and copies pvData, or zeros if it is NULL) and fixes the pointers to the node.

- Returns: the node, which may have moved; NULL, with the node and its data as they were, if memory ran out.

### [`CIndexTreeMemory::ReallocateNodeForSmallerData`]

Sets pcNode's data to the smaller size first, which moves the slots down, then reallocates the node at the size it
now needs and fixes the pointers to it.  Remove calls it with a size of 0 to take a node's data away.

- Returns: the node, which may have moved.  If the mallocator can't make it smaller it stays where it is, in a larger
  block than it needs.

### [`CIndexTreeMemory::ReallocateNodeForRemove`]

Reallocates pcNode at uiNewNodeSize and fixes the pointers to it.  RemoveEmptyNodes calls it for a parent whose
slot range shrank.

- Returns: the node, which may have moved, or stays where it is if the mallocator can't make it smaller.

### [`CIndexTreeMemory::GetOrAllocateKey`]

Returns the node the key leads to, making each node on the way that isn't there (SetOldWithCurrent for each byte).
Put calls it.

- Returns: the node; NULL if iKeySize is 0 or memory ran out, when it takes away the nodes it had made
  (RemoveEmptyNodes).

### [`CIndexTreeMemory::SetNodeData`]

Sets pcCurrent's data to a copy of pvData, reallocating the node if the size differs from what it has
(ReallocateNodeForLargerData or ReallocateNodeForSmallerData).  Before it writes over data the node has, the data free
callback is called on it (FreeNodeData).

- Returns: the node, which may have moved; NULL, with the node as it was, if memory ran out.

### [`CIndexTreeMemory::RemoveEmptyNodes`]

Frees pcNode if it has no data and no children, and then each node above it that this leaves with neither, taking each
out of its parent's slots.  It shrinks a parent whose slot range got smaller (ReallocateNodeForRemove), but not the
root, and never frees the root.  Remove calls it, and Put and GetOrAllocateKey when memory runs out, to take away the
nodes they made.

### [`CIndexTreeMemory::FreeNodeData`]

Calls the data free callback, if the tree has one, on pcNode's data, if it has any.  It doesn't change the node.

### [`CIndexTreeMemory::RemapNodePointers`]

Fixes what pointed at a node that a reallocation moved from pcOldNode to pcNode.  It does nothing if the two are the
same.  Otherwise the parent's slot is set to pcNode ([`CIndexTreeNodeMemory::RemapChildNodes`]), each child's parent
is set to it ([`CIndexTreeNodeMemory::SetChildrensParent`]), and, in a tree with an orderer, the orderer's list is
relinked to the data head's new place ([`CIndexTreeNode::RemapDataLinks`]).  mpcRoot isn't among them, as the
root is never reallocated.

### [`CIndexTreeMemory::SetOldWithCurrent`]

Returns pcParent's child for the byte uiIndexInParent, making it if there is none.  To make it, it allocates
the child (AllocateNode), widens the parent's slot range to take the byte (ReallocateNodeForIndex, which may move the
parent) and sets the parent's slot to the child.

- Returns: the child; NULL, with the parent as it was, if memory ran out.

### [`CIndexTreeMemory::RecurseFindAll`]

Adds a pointer to pcNode's data, if it has data, to papvElements, then does the same for each child in slot order.

### [`CIndexTreeMemory::RecurseSize`]

Returns how many nodes have data, among pcNode and those under it.  The form with no parameter counts from the root;
only a test class calls that one.

### [`CIndexTreeMemory::RecurseNumNodes`]

Returns how many nodes there are, counting pcNode and those under it, with data or not.

### [`CIndexTreeMemory::RecurseCountListSize`]

Returns how many slots pcNode and the nodes under it have, or 0 for NULL.

### [`CIndexTreeMemory::RecurseByteSize`]

Returns the bytes pcNode and the nodes under it take ([`CIndexTreeNode::CalculateRequiredNodeSizeForCurrent`] of
each).

### [`CIndexTreeMemory::ValidateLimits`]

Checks every node's slot range (RecurseValidateLimits from the root, with a [`CIndexTreeRecursor`] to name the key
of a bad node).

- Returns: whether every range is sound.

### [`CIndexTreeMemory::RecurseValidateLimits`]

Checks that the node at pcCursor, unless it is the root, has a child in the first slot of its range and in the last:
a range is never wider than its children.  It logs an error naming the node and its key if not, and then checks the
node's children.

- Returns: false at the first fault.

### [`CIndexTreeMemory::ValidateParentIndex`]

Checks every child's link back to its parent (RecurseValidateParentIndex from the root).

- Returns: whether every link is sound.

### [`CIndexTreeMemory::RecurseValidateParentIndex`]

Checks that each child of the node at pcCursor points at that node as its parent and has the byte of the slot it is
in.  It logs an error for the first that doesn't; the two faults have the same message.  It then checks the node's
children.

- Returns: false at the first fault.

### [`CIndexTreeMemory::ValidateNodeTree`]

Checks that every node belongs to this tree (RecurseValidateNodeTree from the root).

- Returns: whether every node does.

### [`CIndexTreeMemory::RecurseValidateNodeTree`]

Checks that the node at pcCursor points at this tree, and that its parents lead to the root within [`MAX_KEY_SIZE`]
steps.  It logs an error if not, and then checks the node's children.

- Returns: false at the first fault.

### [`CIndexTreeMemory::RecurseNonNullElements`]

Returns how many nodes have data, among pcNode and those under it.  It differs from RecurseSize only in how it asks:
by the data pointer, not the flag.

### [`CIndexTreeMemory::NumAllocatedNodes`]

Returns how many nodes the tree has, the root included (RecurseNumNodes).  Only a test class calls it.

### [`CIndexTreeMemory::GetIteratorNode`]

Finds the node a walk goes on from after the key it gave last.  That is the key's node, or, if the key has been
removed and its node freed, the deepest node of its path that is left.

- `piIndex`: set to the slot the path went on through, which is now empty, if the key's node is gone; else left alone.

### [`CIndexTreeMemory::StepNext`]

Moves psIterator to the next node that has data, in the tree's order.  It looks in the slot iIndex of the iterator's
node.  If there is a child it goes down to it, sets iIndex to the child's first slot, and returns true if the child
has data.  If there isn't, it goes on to the next slot; past the node's last slot it goes back up to the parent, at
the slot it came down by ([`CIndexTreeNodeMemory::FindIndex`]), and on from there.

- Returns: false when it comes back up past the root: the walk is over.

### [`CIndexTreeMemory::SetIteratorKey`]

Sets psIterator's key to pcNode's: its length (GetNodeKeySize), the key array resized to that, which allocates for a
key over [`INDEX_TREE_ITERATOR_KEY_SIZE`] bytes, and the bytes (GetNodeKey).

### [`CIndexTreeMemory::ValidateSize`]

Whether miSize is the number of nodes that have data (RecurseSize from the root).  It logs nothing.

### [`CIndexTreeMemory::PrintChildren`]

Appends the root's line (DebugNodeChildren) and then the lines of every key (RecursePrintNodes) to pszDest.

### [`CIndexTreeMemory::DebugNodeChildren`]

Appends one node's line to pszDest: the node's byte, as a character if it is printable and a number if not, `(X)` if
the node has data, an arrow if it has children, then its flags and its size if they are asked for.  The root's line
says root in place of a byte.

- `uiIndexFromParent`: the node's byte, or -1 for the root.

### [`CIndexTreeMemory::RecursePrintNodes`]

Appends, for pcNode if it has data, a line with its key and then a line for each node on the key's path (DebugKey).
It then does the same for each of the node's slots in order.  It does nothing for a NULL pcNode, an empty slot.

### [`CIndexTreeMemory::DebugKey`]

Appends a line for each node on a key's path, from the root down (DebugNode).  It appends `Broken Node!` for each
byte past the place where the path ends.

- `bSkipRoot`: leaves the root's line out.
- `bKeyAlreadyReversed`: walks puiKey from its first byte whatever the tree's key order is.  Its only caller,
  RecursePrintNodes, passes false.

### [`CIndexTreeMemory::DebugNode`]

Appends the line of pcParent's child for the byte uiIndexInParent, if there is one.

- Returns: the child, or NULL.

### [`CIndexTreeMemory::AdjustDataSize`]

Returns iValueSize unchanged: the tree as its own [`CIndexTreeDataSize`], for data that is written as it is.
