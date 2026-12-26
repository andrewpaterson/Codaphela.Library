## [`SIndexTreeFileUnsafeIterator`]

Where an unsafe walk of a CIndexTreeFile is: a node in memory and a slot.  [`CIndexTreeFile::StartUnsafeIteration`]
sets it and [`CIndexTreeFile::UnsafeIterate`] moves it on.  It is unsafe because it holds a pointer to a node: a put,
a removal or an eviction between two steps can free or move that node, and the next step then reads freed memory.
It owns nothing and needs no Kill.  The tree's own safe walk uses one for each step, and tests use it directly.

### [`SIndexTreeFileUnsafeIterator::pcNode`]

The node the walk is at: the node of the key last given, or the root before the first.

### [`SIndexTreeFileUnsafeIterator::iIndex`]

The slot of pcNode the walk tries next.

### [`SIndexTreeFileUnsafeIterator::bPassedOver`]

Whether the walk came to a node that couldn't be read.  It logs the error and goes on without that node and those
below it.

## [`SIndexTreeFileIterator`]

Where a walk of a CIndexTreeFile is, kept as a key so the tree can change.  [`CIndexTreeFile::StartIteration`] and
[`CIndexTreeFile::Iterate`] keep the key of the last entry they gave in it, and find that key's node again at each
step, so nodes may be read, evicted and moved between steps.  The Codabase's walks of its records and names are
these ([`CNamedIndexedData::StartIndexIteration`], [`CNamedIndexes::StartIteration`]).

The key is held in an array with 16 bytes of its own, which allocates only for a longer key.  A walk that reaches
its end frees it; a walk stopped early must be ended with Kill.

The key the walk is at can be removed: the walk goes on after where it was.

### [`SIndexTreeFileIterator::acKey`]

The key of the entry last given.

### [`SIndexTreeFileIterator::iKeyLength`]

The length in bytes of the key of the entry last given.

### [`SIndexTreeFileIterator::iIndex`]

The slot of that key's node the walk tries next.

### [`SIndexTreeFileIterator::bPassedOver`]

Whether the walk came to a node that couldn't be read, and so didn't give every key: it logs the error and goes on
without that node and those below it.  It keeps its value when the walk ends and after Kill; the start of a walk
clears it.

### [`SIndexTreeFileIterator::Init`]

Makes the key empty.  [`CIndexTreeFile::StartIteration`] calls it, so a caller needs it only for an iterator that
might be killed before a walk starts.

### [`SIndexTreeFileIterator::Kill`]

Frees the key.  It is for a walk stopped before its end, and may be called more than once.

### [`SIndexTreeFileIterator::IsLive`]

Whether the iterator holds a key's array: true from Init, or the start of a walk, until the walk ends or Kill.
[`CIndexTreeFile::Iterate`] returns false at once for one that doesn't.

### [`SIndexTreeFileIterator::HasGivenAll`]

Whether the walk came to its end and passed no node over, so it gave every key that was in the tree.  The end is known
by the key's array, which only the end of a walk or Kill frees: ask it before Kill.

## [`CIndexTreeFile`]

An index tree on disk: nodes read as needed, written through durable files.  It is the trie [`CIndexTree`]
describes, from a key of bytes to that key's data, with each node ([`CIndexTreeNodeFile`]) a record in a file.  The
root is always in memory.  Any other node is read when a call first needs it and then stays in memory until it is
evicted, so a tree that is only read still grows.  [`CIndexTreeEvicting`] holds one of these and evicts its nodes to
keep the memory near a limit: it is what the Codabase uses, for its records' descriptors and for its names.
[`CIndexTreeFileAccess`] and [`CIndexTreeWriter`] use this class by itself.

**Files.**  The tree's files are in its subdirectory of a [`CDurableFileController`]'s directories, so they change
only inside the controller's Begin and End.  If the controller has a backup directory, each file has a backup in the
same subdirectory of that, with `_` before its name:

| File | Holds |
|---|---|
| `<size>_<number>.IDAT` | The nodes' records, in a file for each record size ([`CIndexedFiles`]) |
| `Index.IDX` | The list of those files |
| `Root.IDX` | The place of the root's record: a [`CFileDataIndex`] |

A node's record holds its data and the places of its children's records.  A node whose size changes moves to the
file for its new size, so its parent's record must be written again too, and so on up while places change.

**Order of use.**  Begin the controller, Init the tree, use it, Flush it, End the
controller, Kill the tree.  Init fails if the controller hasn't begun, and Kill refuses while it has.

**When changes are written.**  Put and Remove only mark the nodes they change, and Flush, or the eviction of a marked
node, writes them.  The marks are four flags on a node ([`CIndexTreeNode::muiFlags`]):

- Dirty node: the node has changes to write.
- Deleted node: the node's key has been removed and the removal isn't written.  The data is still in the node, but
  the tree answers as if it were gone (HasData).
- Dirty path and deleted path: some node at or under this one is dirty or deleted, which is how Flush finds them
  from the root without reading the tree.

**Keys and data.**  A key is 1 to the tree's longest key in bytes, and its data 1 byte to the tree's most data.
With [`IKR_Yes`] a key's bytes are walked last first, so keys that end alike share nodes.  The data is kept in
memory as given; the [`CIndexTreeFileDataCallback`] given to Init converts it to and from its form in the record.

### [`CIndexTreeFile::mpcRoot`]

The root node.  It is in memory from Init to Kill, has no key, and always keeps all 256 slots.

### [`CIndexTreeFile::mcIndexFiles`]

The files of the nodes' records, one for each record size, and their list.

### [`CIndexTreeFile::mpcDurableFileControl`]

The controller the tree's files belong to.  It isn't owned; Kill sets it to NULL.

### [`CIndexTreeFile::mcRootIndex`]

The durable file `Root.IDX`, which holds the place of the root's record.  Init initialises it.

### [`CIndexTreeFile::mcMalloc`]

The mallocator the nodes are allocated with: a [`CCountingAllocator`] over the mallocator given to Init, so the
tree knows how much memory its nodes take (GetUserMemorySize, GetSystemMemorySize).

### [`CIndexTreeFile::mpcPassThruMallocLife`]

The mallocator given to Init, which mcMalloc allocates from.

### [`CIndexTreeFile::mcPassThruMallocLife`]

The life of the mallocator given to Init: Kill kills the mallocator through it if the tree was given it to own.

### [`CIndexTreeFile::mpcDataCallback`]

The callback that converts a key's data between memory and a record.  It isn't owned.

### [`CIndexTreeFile::mpcDiagnosticCallback`]

A test's hook, told of each Put, Get, Remove, flush and eviction of a key, or NULL.  It isn't owned.

### [`CIndexTreeFile::muiNumUnread`]

How many times ReadNode couldn't read a node that a slot of its parent says is there.  Init clears it, ReadNode adds to
it, and NumUnread returns it.

### [`CIndexTreeFile::mbRemovalFailed`]

Whether a removed node was freed without its record being emptied, so that the files still hold the key.  Init clears
it, FreeRemovedNodes sets it, and the Flush of the whole tree then fails, however long after: an eviction can have
written the removal ([`CIndexTreeEvicting::PotentiallyEvict`]).

### [`CIndexTreeFile::Init`]

Initialises the tree over szSubDirectory of the controller's directories: it makes mcRootIndex over `Root.IDX`, reads
the list of record files and then the root, or makes and writes an empty root if the directory has none (InitRoot).
The eight forms differ in what they leave to defaults: the data callback ([`CIndexTreeFileDefaultDataCallback`], which
copies the bytes), the mallocator (the system's), the most data ([`MAX_DATA_SIZE`]), the longest key
([`MAX_KEY_SIZE`]) and the data orderer (none).  The form that takes only the two sizes makes a tree whose keys
aren't reversed.

- `pcDurableFileControl`: the controller; it must have begun.
- `szSubDirectory`: the tree's directory under the controller's, or NULL for the controller's own.
- `pcWriterCallback`: the data callback.
- `cMalloc`: the mallocator for the nodes.
- `eKeyReverse`: [`IKR_Yes`] to walk keys last byte first.
- `iMaxDataSize`: the most data a key may have, [`MAX_DATA_SIZE`] at most.
- `iMaxKeySize`: the longest key, [`MAX_KEY_SIZE`] at most.
- `cDataOrderer`: the orderer told of each use of a key, for eviction by age or use.
- Returns: false, logging an error, if the controller hasn't begun, a size is over its limit or there is no memory for
  the path of a file; false if the list or
  the root can't be read.  Every member is set all the same, so Kill the tree.

### [`CIndexTreeFile::Kill`]

Frees the tree's memory and files (PrivateKill).  It refuses, logging an error and freeing nothing, if the
controller is still begun or if the tree has changes that aren't written (IsFlushed).

### [`CIndexTreeFile::Discard`]

Frees the tree's memory and files as Kill does, but without the check for unwritten changes, which are lost.  It is
for a tree whose files are about to be deleted ([`CIndexTreeEvicting::Discard`]).  It still refuses while the
controller is begun.

### [`CIndexTreeFile::ReInit`]

Logs "Not yet implemented" and does nothing.  Nothing calls it.

### [`CIndexTreeFile::Get`]

Copies the data of a key.  It reads the nodes on the key's path that aren't in memory, tells the data orderer the
key was read and tells the diagnostic callback.

- `puiKey`: the key's bytes.
- `iKeySize`: their number.
- `pvObject`: where the data goes; NULL to get only its size.
- `piDataSize`: set to the data's whole size, if not NULL.
- `uiMaxDataSize`: the most bytes copied; 0 for all.
- Returns: false if the key is empty, isn't in the tree, or has been removed and the removal not yet written.

### [`CIndexTreeFile::Put`]

Sets a key's data, adding the key if it isn't there.

1. It checks the sizes against the tree's limits ([`CIndexTree::ValidatePut`]).
2. It walks the key from the root, reading the nodes that are on disk and making those that are missing
   (AllocateKey).
3. It copies the data into the key's node, which is reallocated if the size differs (SetNodeData).
4. It marks the node dirty and its path to the root, and unmarks a removal waiting on the key (DirtySetPaths).
5. It tells the data orderer, of a new entry if the key had no data, and the diagnostic callback.

- `pvObject`: the data; it is copied.
- `iDataSize`: its size in bytes.
- Returns: false if a size is 0 or over the tree's limit, a node on the key's path couldn't be read, or the node
  couldn't be reallocated.

### [`CIndexTreeFile::Remove`]

Removes a key.  It tells the data orderer and the diagnostic callback, then only marks
the node deleted (RemoveWaitForFlush): its data and memory stay until Flush or its eviction.

- Returns: false if the key is empty, isn't in the tree, has no data or has been removed already.

### [`CIndexTreeFile::HasKey`]

Whether the key is in the tree with data.  It reads the key's path from disk if it must, and tells the data
orderer the key was asked for.

### [`CIndexTreeFile::GetDataSize`]

Returns the size in bytes of a key's data, or 0 if the key isn't in the tree.  It counts as a read of the key for
the data orderer.

### [`CIndexTreeFile::Flush`]

Writes changes that are waiting.

- `Flush()` writes the removals (FlushDeleted) and then the changed nodes (FlushDirty) of the whole tree.
- `Flush(puiKey, iKeySize)` writes one key's node, if it is in memory.
- `Flush(ppcCurrent)`, protected, writes one node.  A deleted node is freed (FreeRemovedNodes), the
  first node left is written with its path (WriteBackPath), and `*ppcCurrent` is set to NULL.  A dirty node
  is written with its path.  A node that is neither is left alone.

- Returns: false if a write failed or a removed node couldn't be freed; for the whole tree, that is ever since Init
  (mbRemovalFailed); for one key or node, also if the key's node isn't in memory or the node is both deleted and dirty.

### [`CIndexTreeFile::StartIteration`]

Starts a walk of the keys that have data, in the order of the tree's slots, and gives the first.  The walk reads
each node it passes into memory, and counts as a read of each key for the data orderer.

- `psIterator`: the walk's place; it is initialised here.
- `puiKey`: gets the key's first iMaxKeySize bytes, and a zero after them if there is room; NULL not to get it.
- `piKeySize`: set to the key's whole length, if not NULL.
- `iMaxKeySize`: the most bytes of key copied; 0 for the whole key and the zero after it, whatever room puiKey has.
- `pvData`: gets the data; NULL not to get it.
- `piDataSize`: set to the data's whole size, if not NULL.
- `iMaxDataSize`: the most bytes of data copied; 0 for all.
- Returns: false if the tree has no keys; the iterator is then killed.

### [`CIndexTreeFile::Iterate`]

Gives the next key of a walk, with StartIteration's parameters.  It finds the node of the key last given by that
key and steps on from it, or from where it was if it has been removed (GetIteratorNode).

- Returns: false at the end; the iterator is then killed.

### [`CIndexTreeFile::GetIteratorNode`]

Finds the node a walk goes on from after the key it gave last.  That is the key's node, or, if the key has been
removed and its node freed, the deepest node of its path that is left.

- `piIndex`: set to the slot the path went on through, which is now empty, if the key's node is gone; else left alone.

### [`CIndexTreeFile::StartUnsafeIteration`]

Starts a walk that keeps a pointer to its node ([`SIndexTreeFileUnsafeIterator`]) and gives the first key with
data.  The tree mustn't be changed, nor a node evicted, while the walk goes on.  The form without a key gives only
the data.

- `puiKey`: gets the key; NULL not to get it.  If the key is longer than iMaxKeySize, a tree whose keys aren't
  reversed gives the key's last bytes, not its first (GetNodeKey).
- `ppvData`: set to the data in the node itself, not a copy.
- `piDataSize`: set to the data's size.
- Returns: false if the tree has no keys.

### [`CIndexTreeFile::UnsafeIterate`]

Gives the next key of an unsafe walk, with StartUnsafeIteration's parameters, and tells the data orderer the key
was read.

- Returns: false at the end.

### [`CIndexTreeFile::Evict`]

Frees a key's node from memory, leaving it on disk.  The public form finds the node by its key among the nodes in
memory; the protected form takes the node.

1. A node with a child in memory can't be evicted (CanEvict).
2. The node's changes are written first (Flush).  A node whose removal was waiting
   is gone after that, and Evict returns true.
3. The diagnostic callback is told, and the node is freed with the ancestors that held nothing else in memory
   (EvictNode).

- Returns: false if the key is empty or its node isn't in memory, the node isn't its parent's
  ([`CIndexTreeNodeFile::ValidateParent`]) or has a child in memory, or a write failed.

### [`CIndexTreeFile::SetDiagnosticCallback`]

Sets the diagnostic callback; NULL for none.

### [`CIndexTreeFile::IsFlushed`]

Whether nothing waits to be written: true if no node in memory has a dirty or deleted flag.

### [`CIndexTreeFile::ValidateIndexTree`]

Runs the tree's six checks, all of them even after one fails: ValidateMagic, ValidateLimits, ValidateParentIndex,
ValidateTransientFlags, ValidateFileIndexes and ValidateKeys.  The public form reads the whole tree into memory to
check it.  It is for tests, and for a tree with nothing waiting to be written: a tree with unwritten changes fails
the flag and file checks.

- `bReadNodes`: true to check every node, reading those on disk; false to check only the nodes in memory.
- Returns: false, with each failure logged, if a check failed.

### [`CIndexTreeFile::ValidateParentIndex`]

Checks that each child in memory points back at its parent, knows its slot in it, and is the node that slot points
at.  The public form reads the whole tree.

- Returns: false, logging the node, at the first that doesn't.

### [`CIndexTreeFile::NumElements`]

Returns the number of keys with data.  It counts them by walking the whole tree, reading every node on disk into
memory, where they stay.

### [`CIndexTreeFile::HasDiagnosticCallback`]

Whether a diagnostic callback is set.

### [`CIndexTreeFile::NumUnread`]

Returns how many times since Init a node that is there couldn't be read, from a damaged file or for want of memory
(muiNumUnread).  Get, HasKey and Remove answer false for a key below such a node, as for one that isn't in the tree: a
caller that must tell the two apart asks this before and after.

### [`CIndexTreeFile::GetController`]

Returns the controller given to Init.

### [`CIndexTreeFile::Print`]

Appends a heading and then every node in memory to pszDest (PrintChildren), for debugging.

- `bShowFlags`: true to show each node's flags.
- `bShowSize`: true to show the tree's memory in the heading, and each node's size in bytes.

### [`CIndexTreeFile::Dump`]

Prints what Print makes, with flags and sizes.

### [`CIndexTreeFile::PutNewNode`]

Puts pcNode, a node just made, in the slot uiIndexInParent of pcParent, and marks it dirty, and pcParent too if it has
that slot.  Both ParentPuts end with it.

- `pcNode`: the node, or NULL if it couldn't be made, when nothing is done.
- Returns: pcNode.

### [`CIndexTreeFile::ParentPut`]

Makes a new node in memory at an empty slot of pcParent, and marks it and pcParent dirty.  [`CIndexTreeWriter`] builds
a whole tree with it.  One form makes a node with slots from uiFirstIndex to uiLastIndex, the other a node with none.

- Returns: the node; NULL if it couldn't be allocated, or, logging an error, if the slot already holds a child or is
  outside the parent's range.

### [`CIndexTreeFile::GetRoot`]

Returns the root node.

### [`CIndexTreeFile::GetNode`]

Returns the node a key ends at, with data or without, reading each node on the path that is on disk.

- Returns: the node; NULL if the key is empty or NULL, or no such node exists.

### [`CIndexTreeFile::GetMemoryNode`]

Returns the node a key ends at, with data or without, if every node on its path is in memory.  It reads nothing.

- Returns: the node; NULL if any node on the path isn't in memory.

### [`CIndexTreeFile::GetNodeKeySize`]

Returns the length of a node's key: the number of nodes from it up to the root.

### [`CIndexTreeFile::GetNodeKey`]

Copies a node's key, as the caller of Put gave it, by walking from the node up to the root
([`CIndexTree::GetNodeKeyBelow`]).  A zero follows the key if there is room.

If the key is longer than iDestKeySize, the bytes copied are those nearest the node.  In a tree whose keys aren't
reversed they are the key's last bytes, not its first: a scratch program asked for 3 bytes of the key `ABCDEF` and
got `DEF`.

- Returns: the key's whole length; 0 for a NULL node or a tree whose key order isn't set.

### [`CIndexTreeFile::GetNodeDataSize`]

Returns the size of a node's data, 0 for a node with none or one whose removal is waiting.

### [`CIndexTreeFile::GetNodeData`]

Copies a node's data to pvDestData, at most iDestDataSize bytes (0 for all).

- Returns: the data's whole size; 0, copying nothing, for a node with none or one whose removal is waiting.

### [`CIndexTreeFile::GetNodesKeys`]

Returns the keys of the nodes in apvNodes as a list in one block from `#!text malloc`, which the caller frees.
FlushDeleted uses it to keep the keys of the nodes it is about to free.

- Returns: the list; NULL if there was no memory for it.

### [`CIndexTreeFile::GetNodesStringKeys`]

Returns the keys of the nodes in apvNodes as a list of strings, in one block from `#!text malloc`, which the caller
frees.  Only a test calls it.

- Returns: the list; NULL if there was no memory for it.

### [`CIndexTreeFile::GetNodeKeysSize`]

Returns the lengths of the keys of the nodes in apvNodes, added up.

### [`CIndexTreeFile::MakeNodesKeys`]

Makes a list of the keys of the nodes in apvNodes, in the same order, as a LIST: one block from malloc, which the
caller frees.  GetNodesKeys calls it for a [`CListTemplateMinimal`] of characters and GetNodesStringKeys for a
[`CListCharsMinimal`], which ends each key with a zero.

- Returns: the list; NULL if there was no memory for it.

### [`CIndexTreeFile::ValidateKey`]

Walks a key's path, reading its nodes, and checks that each is there and is on disk as it is in memory
(ValidateNodeOnDisk).  Only tests call it.

- Returns: false, logging the key and how deep, at the first node that is missing or differs, and for an empty string.

### [`CIndexTreeFile::ByteSize`]

Returns the memory every node of the tree needs, added up.  It reads the whole tree to do it.  Only tests call it.

### [`CIndexTreeFile::GetUserMemorySize`]

Returns the bytes the tree has asked its mallocator for and not freed.

### [`CIndexTreeFile::GetSystemMemorySize`]

Returns the bytes those blocks take with the mallocator's headers.  [`CIndexTreeEvicting`] compares this with its
cutoff.

### [`CIndexTreeFile::GetIndexFiles`]

Returns the files of the nodes' records.

### [`CIndexTreeFile::GetFiles`]

Adds each record file to papc.  Only a test calls it.

### [`CIndexTreeFile::GetFile`]

Returns the record file numbered iFile, or NULL.

### [`CIndexTreeFile::NumNodes`]

Returns the number of nodes, the root included.  It reads the whole tree into memory to count them.

### [`CIndexTreeFile::NumMemoryNodes`]

Returns the number of nodes in memory, the root included.

### [`CIndexTreeFile::NumMemoryElements`]

Returns the number of keys with data whose nodes are in memory.

### [`CIndexTreeFile::DebugKey`]

Appends a line for each node on a key's path to pszDest, reading the nodes.  A node that can't be read is shown
from its record alone, and the path after it as broken.

- `bSkipRoot`: true to leave the root's line out.
- `bKeyAlreadyReversed`: true if puiKey is in the order the tree walks it.

### [`CIndexTreeFile::PrintChildren`]

Appends the root's line and then every node in memory to pszDest (RecurseDump).

### [`CIndexTreeFile::InitRoot`]

Gets the root.  If `Root.IDX` gives the root's place, it allocates the root, checks that the root's record is the size
of the records in the file it is in, and reads it.  Otherwise the tree is new: it allocates an empty root, writes it
and writes its place to `Root.IDX`.

- Returns: false, logging an error, if the record file the root's place names isn't there, the sizes differ, the read
  fails, or there are record files but no root, which a new root would make look empty, or the root can't be
  allocated; false if the new root can't be written.

### [`CIndexTreeFile::PrivateKill`]

Kills the root file and the record files, forgets the controller, frees every node in memory (RecurseKill), kills
the base, and last kills the mallocator if Init was told that the tree owns it.

### [`CIndexTreeFile::RecurseKill`]

Frees pcNode after its children in memory.  If there is a diagnostic callback, it is told of an eviction for each
node with data.

### [`CIndexTreeFile::ReadNode`]

Returns pcParent's child at slot c, reading it from its record if it isn't in memory (Read).  The form with
bReadNode false is ReadMemoryNode.

- Returns: the child; NULL if the slot is empty or outside the parent's range, and NULL, logging an error and adding
  to muiNumUnread, if the record can't be read or the slot is corrupt.

### [`CIndexTreeFile::Read`]

Reads a child that is on disk into memory: it reads the record, allocates the node from it
(AllocateNodeFromBuffer), gives it its place on disk, points the parent's slot at it, and tells the data orderer of
a new entry if it has data.

- Returns: false, logging an error, if the slot's file number names no file, there is no memory for the record, or it
  can't be read or isn't a node.

### [`CIndexTreeFile::ReadMemoryNode`]

Returns pcParent's child at the slot if it is in memory.

- Returns: the child; NULL if the slot is empty, on disk or corrupt.

### [`CIndexTreeFile::HasMemoryNodes`]

Whether pcNode has a child in memory.

### [`CIndexTreeFile::Write`]

Writes a node's record.  It asks the node how big its record is and builds it
([`CIndexTreeNodeFile::WriteToBuffer`]).  If the node has a record of that size, it is written over.  Otherwise the
record goes to a file for its size ([`CIndexedFiles::WriteNew`]), the old one is deleted, and the node is given its new
place: the caller must then write the parent, whose record names the place.

- Returns: false if there was no memory for the record, it couldn't be built or written, or the old one couldn't be
  deleted.

### [`CIndexTreeFile::Delete`]

Deletes a node's record from its file.

- Returns: true if it was deleted or the node had no record.

### [`CIndexTreeFile::AllocateRoot`]

Allocates a root node with all 256 slots empty.  The form with cFileIndex also gives it its place on disk, for a
root about to be read.

- Returns: the node, or NULL if it couldn't be allocated.

### [`CIndexTreeFile::AllocateNodeSingle`]

Allocates a node with no slots under pcParent, in a block with room for uiDataSize bytes of data.  The node says it
has no data until the data is set.

- Returns: the node, or NULL if it couldn't be allocated.

### [`CIndexTreeFile::AllocateNodeRange`]

Allocates a node under pcParent with empty slots from uiFirstIndex to uiLastIndex and room for uiDataSize bytes.

### [`CIndexTreeFile::AllocateNodeFromBuffer`]

Allocates a node from its record: it reads the data size and the slots' range from the record's start, allocates a
block for them and fills it ([`CIndexTreeNodeFile::InitFromBuffer`]).  The block has room for the data's size in this
build ([`CIndexTreeFileDataCallback::IndexTreeSourceSizeFromFile`]), which needn't be the number in the record.

- Returns: the node; NULL, logging an error, if the record is too short to be one, its last index is before its
  first, the block couldn't be allocated, or InitFromBuffer refused the record.

### [`CIndexTreeFile::ReallocateNodeForContainIndex`]

Grows a node's range of slots to take in uiIndex, the new slots empty.  The node may move: see RemapNodePointers.

- Returns: the node, where it is now; NULL, with the node as it was, if the block couldn't be had.

### [`CIndexTreeFile::ReallocateNodeForLargerData`]

Reallocates a node for more data and copies the data in.

- Returns: the node, where it is now; NULL if the block couldn't be had.

### [`CIndexTreeFile::ReallocateNodeForSmallerData`]

Sets a node's data to fewer bytes and shrinks its block.  NULL and 0 take the data away.

- Returns: the node, where it is now: the block it had, if the mallocator can't make it smaller.

### [`CIndexTreeFile::ReallocateNodeForUncontainIndex`]

Empties slot c of a node and, if c was at an end of the range, shrinks the range and the block.

- Returns: the node, where it is now: the block it had, if the mallocator can't make it smaller.

### [`CIndexTreeFile::AllocateChildNode`]

Returns pcParent's child at a slot, for Put: the child in memory, the child read from disk, or a new node with no
data where there was none.  A slot outside the parent's range first grows the parent, which may move it.

- Returns: the child; NULL if there is no memory, or, logging an error, if it is on disk and can't be read, or the slot
  is corrupt.

### [`CIndexTreeFile::SetNodeData`]

Copies data into a node, reallocating it if the size differs from what it has, and marks it dirty.

- Returns: the node, where it is now; NULL if it couldn't be reallocated.

### [`CIndexTreeFile::AllocateKey`]

Returns the node a key ends at, making each node on its path that isn't there (AllocateChildNode).  For an empty key
that is the root.

- Returns: the node; NULL if one on the path couldn't be read or allocated.  The nodes made before that one stay.

### [`CIndexTreeFile::HasData`]

Whether a node holds a key's data as the tree's users see it: it has data, and isn't a node whose removal is
waiting to be written.

### [`CIndexTreeFile::RemapNodePointers`]

Mends the pointers to a node that a reallocation has moved: its parent's slot for it
([`CIndexTreeNodeFile::RemapChildNodes`]), its children's pointers to their parent and, in a tree with a data orderer,
the orderer's list ([`CIndexTreeNode::RemapDataLinks`]).  It does nothing if the node didn't move.

A node marked deleted still has its data until it is flushed, but the orderer has let go of it, so the list isn't
touched for one (HasData).

### [`CIndexTreeFile::FreeRemovedNodes`]

Takes a node's data away and frees what that leaves empty: while the node has neither data nor children, its slot
in its parent is emptied (shrinking the parent's range, unless the parent is the root), its record is deleted, it
is freed, and the same is asked of the parent.

- Returns: the first node left standing, which the caller must write; NULL if the node had no data or a record
  couldn't be deleted, which it notes (mbRemovalFailed).

### [`CIndexTreeFile::RemoveWaitForFlush`]

Marks a node's key removed (RemoveSetPaths).

- Returns: false if the node has no data or is already marked.

### [`CIndexTreeFile::EvictNode`]

Frees a node from memory and then each ancestor that has no data and no other child in memory, stopping at the root.
Each freed node's slot in its parent is turned back into its place on disk
([`CIndexTreeNodeFile::ConvertToFileNode`]), and a node with data is taken off the data orderer's list.

A node with changes is written before it is freed (WriteBackPath).  Evict has
written the first one, but an ancestor can have changes of its own: FlushDeleted leaves the node above a removed key so.

- Returns: false if a node couldn't be written or its slot couldn't be turned back.  That node stays in memory, as its
  parent still points to it.

### [`CIndexTreeFile::EvictNodeWithoutData`]

Frees one node from memory if it has no data and no child in memory, writing it first if it has changes.  Such a node
is only on the way to keys that are on disk.  Its slot in its parent is turned back into its place on disk.

- Returns: false if the node was kept: it is the root, has data or a child in memory, or couldn't be written.

### [`CIndexTreeFile::EvictPathWithoutData`]

Frees the nodes that a look-up of a key that isn't there read and left: from the last node of the key's path in memory
upwards, each that has no data and no child in memory (EvictNodeWithoutData).  It stops at a node with changes, so it
writes nothing.  [`CIndexTreeEvicting`] calls it after a look-up that finds nothing.

### [`CIndexTreeFile::EvictNodesWithoutData`]

Frees every node in the tree that has no data and nothing in memory below it, writing those with changes.  A removal
leaves such nodes too, and an eviction strategy that goes by the data's order never finds them, so
[`CIndexTreeEvicting::PotentiallyEvict`] calls it when its strategy finds nothing to evict.

### [`CIndexTreeFile::RecurseEvictWithoutData`]

EvictNodesWithoutData's step for a node: those under it first, then the node.

### [`CIndexTreeFile::CanEvict`]

Whether a node may be evicted: it has no child in memory.  It logs an error when it has.

### [`CIndexTreeFile::ClearNodesFlags`]

Clears uiFlags on each node in papNodes and on each of its ancestors, going up while a node has any of them.

### [`CIndexTreeFile::FindWithFlags`]

Adds to papNodes every node that has any of uiAddFlags, searching from the root through the nodes that have any of
uiFollowFlags.  FlushDeleted finds the removed nodes with it, by the deleted path flag.

It looks only at nodes in memory, as a node on disk has none of the flags.

- Returns: false if papNodes couldn't grow, when it has only the nodes found until then.

### [`CIndexTreeFile::RecurseNumElements`]

Counts the keys with data at and under pcNode, reading every node.

### [`CIndexTreeFile::RecurseNumMemoryElements`]

Counts the keys with data at and under pcNode among the nodes in memory.

### [`CIndexTreeFile::CountListSize`]

Returns the number of slots of every node, added up, reading the whole tree.  Nothing calls it.

### [`CIndexTreeFile::RecurseCountListSize`]

Counts the slots at and under pcNode.

### [`CIndexTreeFile::RecurseByteSize`]

Adds up the memory the nodes at and under pcNode need.

### [`CIndexTreeFile::RecurseFindWithFlags`]

FindWithFlags' step for pcNode and the nodes under it.  It does nothing for a NULL pcNode, a slot with no node in
memory.

- Returns: false if papNodes couldn't grow.

### [`CIndexTreeFile::RecurseNumNodes`]

Counts pcNode and the nodes under it, reading each.  It returns 0 for a NULL pcNode, an empty slot.

### [`CIndexTreeFile::RecurseNumMemoryNodes`]

Counts pcNode and the nodes in memory under it.  It returns 0 for a NULL pcNode, a slot with no node in memory.

### [`CIndexTreeFile::ValidateLimits`]

Checks that each node but the root with slots has its first and last slot in use.

- Returns: false, logging the node and key, at the first that doesn't.

### [`CIndexTreeFile::RecurseValidateLimits`]

ValidateLimits' step for the recursor's node and those under it.

### [`CIndexTreeFile::RecurseValidateParentIndex`]

ValidateParentIndex's step for the recursor's node and those under it.

### [`CIndexTreeFile::ValidateTransientFlags`]

Checks that no node has a dirty or deleted flag, as is so when everything has been written.

- Returns: false, logging the node, key and flags, at the first that has.

### [`CIndexTreeFile::RecurseValidateTransientFlags`]

ValidateTransientFlags' step for the recursor's node and those under it.

### [`CIndexTreeFile::ValidateMagic`]

Checks each node's magic number, which a node that has been overwritten doesn't keep.  Freeing a node doesn't clear
it, so a node freed too soon may still pass.

- Returns: false, logging the node and key, at the first without it.

### [`CIndexTreeFile::RecurseValidateMagic`]

ValidateMagic's step for the recursor's node and those under it.

### [`CIndexTreeFile::ValidateFileIndexes`]

Checks that each node but the root has a record on disk.

- Returns: false, logging the node and key, at the first without one.

### [`CIndexTreeFile::RecurseValidateFileIndexes`]

ValidateFileIndexes' step for the recursor's node and those under it.

### [`CIndexTreeFile::ValidateNodeOnDisk`]

Whether pcNode's record on disk is what the node would be written as now.  It is true for a node that is dirty or
deleted, or has no record: it is waiting to be written, so there is nothing to compare.

### [`CIndexTreeFile::ValidateKeys`]

Checks that each node with data is found by Get with its key.  Each Get counts as a read for the data orderer.

- Returns: false, logging the key, at the first that isn't.

### [`CIndexTreeFile::RecurseValidateKeys`]

ValidateKeys' step for the recursor's node and those under it.

### [`CIndexTreeFile::StepNext`]

Moves a walk on to the next node with data.  From the node and slot it is at: if the slot has a child it goes down
to it, and stops there if the child has data; otherwise it tries the next slot, and past the node's last slot goes
up to the parent and on from the node's own slot.

The form for [`SIndexTreeFileIterator`] does the same from the iterator's key and sets the key to the node found.
Nothing calls that form: Iterate does its work with the other.

- Returns: for the unsafe form, false at the end of the tree; for the other, the node, or NULL at the end.

### [`CIndexTreeFile::IsUnread`]

Whether the slot uiIndexInParent of pcParent, which ReadNode has just given no node for, has one that couldn't be read.
StepNext asks it, to set the iterator's bPassedOver.

### [`CIndexTreeFile::SetIteratorKey`]

Sets an iterator's key to pcNode's key, growing the key's array if it must.

### [`CIndexTreeFile::FlushDeleted`]

Writes the removals that are waiting.  It finds the deleted nodes (FindWithFlags), takes copies of their keys, clears
their deleted flags and paths, and for each key frees the node (FreeRemovedNodes), marking the first node left dirty
with its path.  It doesn't write those nodes: FlushDirty does, and [`CIndexTreeEvicting::PotentiallyEvict`], which calls
this alone, leaves them to a later flush or eviction.

- Returns: false if a node couldn't be freed; the rest are still tried.  It is false too, with an error logged and the
  removals still waiting, if there was no memory for the list of the nodes or for their keys.

### [`CIndexTreeFile::FlushDirty`]

Writes every node that has changes, found from the root by the dirty path flag (RecurseFlushDirty).

- Returns: false at the first write that fails.

### [`CIndexTreeFile::RecurseFlushDirty`]

FlushDirty's step.  If pcNode is on a dirty path it first does the same for the node's children in memory, then tells
the diagnostic callback if the node has data, writes the node with its path (WriteBackPath) and clears its dirty
flags.  It does nothing for a NULL pcNode, a slot with no node in memory.

### [`CIndexTreeFile::WriteBackPath`]

Writes a dirty node and then each ancestor that is dirty, stopping at the first that isn't.  When a node's record
moves, its parent is marked dirty, so the writing goes up as far as places change.  It also clears the dirty path flag
of each node written that has no other dirty child, and of the ancestors above the last one written (ClearDirtyPath).

- Returns: false at the first write that fails.  That node keeps its flags, so the next Flush writes it.

### [`CIndexTreeFile::SetDirtyPath`]

Sets the dirty path flag on a dirty node and on each ancestor up to the first that already has it.

- Returns: true.

### [`CIndexTreeFile::SetDeletedPath`]

Sets the deleted path flag on a node and on each ancestor up to the first that already has it.

- Returns: false, logging an error, for a node already marked deleted.

### [`CIndexTreeFile::ClearDeletedPath`]

Clears the deleted path flag on a node and each ancestor, going up until one is deleted itself or has another
child on a deleted path.

### [`CIndexTreeFile::ClearDirtyPath`]

Clears the dirty path flag on a node and each ancestor, going up until one is dirty itself or has another child
on a dirty path.

### [`CIndexTreeFile::RemoveSetPaths`]

Turns a node's marks from changed to removed: it clears the dirty flag and path and sets the deleted path and flag.

### [`CIndexTreeFile::DirtySetPaths`]

Turns a node's marks from removed to changed, for a Put on a key whose removal was waiting: it clears the deleted
flag and path and sets the dirty path and flag.

### [`CIndexTreeFile::RecurseIsFlushed`]

IsFlushed's step: false if pcNode or a node in memory under it has a dirty or deleted flag.  It is true for a NULL
pcNode, a slot with no node in memory.

### [`CIndexTreeFile::ReadRootFileIndex`]

Reads the root's place from `Root.IDX`.

- Returns: the place; one that names no file if the file is empty or can't be read, or, logging an error, isn't one
  place long.

### [`CIndexTreeFile::WriteRootFileIndex`]

Writes the root's place at the start of `Root.IDX`.  Only InitRoot calls it, for a new tree.

- Returns: false if the write failed.

### [`CIndexTreeFile::DebugNode`]

Appends a node's line to pszDest.  One form takes a parent and a slot, reads the child if it is on disk and returns
it, or NULL if there is none; a child that can't be read is shown by the other form, from its record alone.

### [`CIndexTreeFile::DebugNodeChildren`]

Appends a node's line: its slot in its parent, whether it has data, and its children's places.  It shows the node
as it is in memory beside the node as its record has it, on one line marked Both when they agree and on two when
they differ.

### [`CIndexTreeFile::ReadDebugNode`]

Reads a node's record into a [`SIndexTreeDebugNode`] without making a node of it.  If uiFile names no file, or the
record can't be read, it holds only the two numbers.

### [`CIndexTreeFile::PrintChildFileIndexes`]

Appends the places of a node's children as the node in memory has them: `file:record` for each, `o` for a child in
memory that has no record yet and `.` for an empty slot.

### [`CIndexTreeFile::PrintNodeFileIndexes`]

Appends the places of a node's children as the node's record on disk has them, or `Broken` if the record can't be
read, is empty or isn't a node's.

### [`CIndexTreeFile::RecurseDump`]

Appends the path of each node in memory, from pcNode down, that has data or no child in memory, under a heading with
its key (DebugKey).

### [`CIndexTreeFile::DiagnosticFlushCallback`]

Tells the diagnostic callback that a node's key and data are being written.

### [`CIndexTreeFile::DiagnosticEvictCallback`]

Tells the diagnostic callback that a node's key and data are leaving memory.
