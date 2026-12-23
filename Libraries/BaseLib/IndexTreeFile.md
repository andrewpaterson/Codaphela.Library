## [`SIndexTreeFileUnsafeIterator`]

Where an unsafe walk of a CIndexTreeFile is: a node in memory and a slot.  [`CIndexTreeFile::StartUnsafeIteration`]
sets it and [`CIndexTreeFile::UnsafeIterate`] moves it on.  It is unsafe because it holds a pointer to a node: a put,
a removal or an eviction between two steps can free or move that node, and the next step then reads freed memory.
It owns nothing and needs no Kill.  The tree's own safe walk uses one for each step, and tests use it directly.

### [`SIndexTreeFileUnsafeIterator::pcNode`]

The node the walk is at: the node of the key last given, or the root before the first.

### [`SIndexTreeFileUnsafeIterator::iIndex`]

The slot of pcNode the walk tries next.

## [`SIndexTreeFileIterator`]

Where a walk of a CIndexTreeFile is, kept as a key so the tree can change.  [`CIndexTreeFile::StartIteration`] and
[`CIndexTreeFile::Iterate`] keep the key of the last entry they gave in it, and find that key's node again at each
step, so nodes may be read, evicted and moved between steps.  The Codabase's walks of its records and names are
these ([`CNamedIndexedData::StartIndexIteration`], [`CNamedIndexes::StartIteration`]).

The key is held in an array with 16 bytes of its own, which allocates only for a longer key.  A walk that reaches
its end frees it; a walk stopped early must be ended with Kill.

Removing the key the walk is at can end the walk early: see [`CIndexTreeFile::Iterate`].

### [`SIndexTreeFileIterator::acKey`]

The key of the entry last given.

### [`SIndexTreeFileIterator::iKeyLength`]

That key's length in bytes.

### [`SIndexTreeFileIterator::iIndex`]

The slot of that key's node the walk tries next.

### [`SIndexTreeFileIterator::Init`]

Makes the key empty.  [`CIndexTreeFile::StartIteration`] calls it, so a caller needs it only for an iterator that
might be killed before a walk starts.

### [`SIndexTreeFileIterator::Kill`]

Frees the key.  It is for a walk stopped before its end, and may be called more than once.

### [`SIndexTreeFileIterator::IsLive`]

Whether the iterator holds a key's array: true from Init, or the start of a walk, until the walk ends or Kill.
[`CIndexTreeFile::Iterate`] returns false at once for one that doesn't.

## [`CIndexTreeFile`]

An index tree on disk: nodes read as needed, written through durable files.  It is the trie [`CIndexTree`]
describes, from a key of bytes to that key's data, with each node ([`CIndexTreeNodeFile`]) a record in a file.  The
root is always in memory.  Any other node is read when a call first needs it and then stays in memory until it is
evicted, so a tree that is only read still grows.  [`CIndexTreeEvicting`] derives from this class to evict nodes
and keep the memory near a limit: it is what the Codabase uses, for its records' descriptors and for its names.
[`CIndexTreeFileAccess`] and the tests use this class as it is.

**Files.**  The tree's files are in its subdirectory of a [`CDurableFileController`]'s directories, so they change
only inside the controller's Begin and End and each has a backup beside it with `_` before its name:

| File | Holds |
|---|---|
| `<size>_<number>.IDAT` | The nodes' records, in a file for each record size ([`CIndexedFiles`]) |
| `Index.IDX` | The list of those files |
| `Root.IDX` | The place of the root's record: a [`CFileDataIndex`] |

A node's record holds its data and the places of its children's records.  A node whose size changes moves to the
file for its new size, so its parent's record must be written again too, and so on up while places change.

**Order of use.**  Begin the controller, Init the tree, use it, Flush it if it isn't write-through, End the
controller, Kill the tree.  Init fails if the controller hasn't begun, and Kill refuses while it has.

**Write-through** ([`EIndexWriteThrough`], given to Init).  With [`IWT_Yes`] each Put and Remove writes the
changed nodes to the files at once.  With [`IWT_No`] they are only marked, and Flush, or the eviction of a marked
node, writes them.  The marks are four flags on a node ([`CIndexTreeNode::muiFlags`]):

- Dirty node: the node has changes to write.
- Deleted node: the node's key has been removed and the removal isn't written.  The data is still in the node, but
  the tree answers as if it were gone (HasData).
- Dirty path and deleted path: some node at or under this one is dirty or deleted, which is how Flush finds them
  from the root without reading the tree.

**Keys and data.**  A key is 1 to the tree's longest key in bytes, and its data 1 byte to the tree's most data.
With [`IKR_Yes`] a key's bytes are walked last first, so keys that end alike share nodes.  The data is kept in
memory as given; the [`CIndexTreeFileDataCallback`] given to Init converts it to and from its form in the record.

**Three bugs, and one in its writer.**

- Put doesn't refuse an empty key.  It puts the data on the root, whose record then moves to another file, and
  nothing writes the root's new place to `Root.IDX`.  A scratch program put two keys and an empty key in a
  write-through tree, ended the controller and opened the tree again: it had no keys.
- A node that moves in memory isn't reported to the tree's data orderer (RemapNodePointers), so the orderer's list
  goes on pointing at the freed block.  An evicting tree chooses what to evict from that list, and the Codabase's
  trees are made with one ([`CCodabaseFactory`]): its names' tree is open to this when one name starts with
  another.  This is a bug of memory safety.
- Put doesn't check that every node on the key's path could be read: after one that can't, it calls through a NULL
  pointer (AllocateKey).
- ParentPut takes a node's data size as 8 bits: see [`CIndexTreeWriter`].

### [`CIndexTreeFile::mpcRoot`]

The root node.  It is in memory from Init to Kill, has no key, and always keeps all 256 slots.

### [`CIndexTreeFile::mcIndexFiles`]

The files of the nodes' records, one for each record size, and their list.

### [`CIndexTreeFile::mpcDurableFileControl`]

The controller the tree's files belong to.  It isn't owned; Kill sets it to NULL.

### [`CIndexTreeFile::meWriteThrough`]

Whether changes are written at once ([`IWT_Yes`]) or wait for Flush ([`IWT_No`]).  With [`IWT_Unknown`] the
functions that write log an error and fail.

### [`CIndexTreeFile::mcRootIndex`]

The durable file `Root.IDX`, which holds the place of the root's record.  Init initialises it.

### [`CIndexTreeFile::mcMalloc`]

The mallocator the nodes are allocated with: a [`CCountingAllocator`] over the mallocator given to Init, so the
tree knows how much memory its nodes take (GetUserMemorySize, GetSystemMemorySize).

### [`CIndexTreeFile::mpcPassThruMallocLife`]

The mallocator given to Init, which mcMalloc allocates from.

### [`CIndexTreeFile::mcPassThruMallocLife`]

That mallocator's life: Kill kills the mallocator through it if the tree was given it to own.

### [`CIndexTreeFile::mpcDataCallback`]

The callback that converts a key's data between memory and a record.  It isn't owned.

### [`CIndexTreeFile::mpcDiagnosticCallback`]

A test's hook, told of each Put, Get, Remove, flush and eviction of a key, or NULL.  It isn't owned.

### [`CIndexTreeFile::Init`]

Initialises the tree over szSubDirectory of the controller's directories: it makes mcRootIndex over `Root.IDX`, reads
the list of record files and then the root, or makes and writes an empty root if the directory has none (InitRoot).
The eight forms differ in what they leave to defaults: the data callback ([`CIndexTreeFileDefaultDataCallback`], which
copies the bytes), the mallocator (the system's), the most data ([`MAX_DATA_SIZE`]), the longest key
([`MAX_KEY_SIZE`]) and the data orderer (none).  The form that takes only the two sizes makes a write-through tree
whose keys aren't reversed.

- `pcDurableFileControl`: the controller; it must have begun.
- `szSubDirectory`: the tree's directory under the controller's, or NULL for the controller's own.
- `pcWriterCallback`: the data callback.
- `cMalloc`: the mallocator for the nodes.
- `eWriteThrough`: [`IWT_Yes`] or [`IWT_No`].
- `eKeyReverse`: [`IKR_Yes`] to walk keys last byte first.
- `iMaxDataSize`: the most data a key may have.
- `iMaxKeySize`: the longest key.
- `cDataOrderer`: the orderer told of each use of a key, for eviction by age or use.
- Returns: false, logging an error, if the controller hasn't begun; false if the list or the root can't be read.
  The tree is then partly initialised and nothing has been killed.

### [`CIndexTreeFile::Kill`]

Frees the tree's memory and files (PrivateKill).  It refuses, logging an error and freeing nothing, if the
controller is still begun or if the tree has changes that aren't written (IsFlushed).

### [`CIndexTreeFile::Discard`]

Kill without the check for unwritten changes, which are lost.  It is for a tree whose files are about to be
deleted ([`CIndexTreeEvicting::Discard`]).  It still refuses while the controller is begun.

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
4. A write-through tree writes the node and each ancestor whose record changed (WriteBackPathWriteThrough).  Any
   other marks the node dirty and its path to the root, and unmarks a removal waiting on the key (DirtySetPaths).
5. It tells the data orderer, of a new entry if the key had no data, and the diagnostic callback.

An empty key is a bug (see the class).  Data of no bytes isn't refused either: it leaves the key's node in the
tree, written to its file, with no data, where HasKey doesn't find it and nothing removes it.

- `pvObject`: the data; it is copied.
- `iDataSize`: its size in bytes.
- Returns: false if a size is over the tree's limit, the node couldn't be reallocated or a write failed.

### [`CIndexTreeFile::Remove`]

Removes a key.  It tells the data orderer and the diagnostic callback, then a write-through tree frees the node,
with each ancestor left with neither data nor children, and writes the first node left (RemoveWriteThrough,
WriteBackPathWriteThrough).  Any other tree only marks the node deleted (RemoveWaitForFlush): its data and memory
stay until Flush or its eviction.

A second Remove of a key whose removal isn't written returns false, but tells the data orderer and the diagnostic
callback of a removal before it finds that out.

- Returns: false if the key is empty, isn't in the tree or has no data, or a write failed.

### [`CIndexTreeFile::HasKey`]

Whether the key is in the tree with data.  It reads the key's path from disk if it must, and tells the data
orderer the key was asked for.

### [`CIndexTreeFile::GetDataSize`]

Returns the size in bytes of a key's data, or 0 if the key isn't in the tree.  It counts as a read of the key for
the data orderer.

### [`CIndexTreeFile::Flush`]

Writes changes that are waiting.  A write-through tree has none: every form logs an error and returns false.

- `Flush()` writes the removals (FlushDeleted) and then the changed nodes (FlushDirty) of the whole tree.
- `Flush(puiKey, iKeySize)` writes one key's node, if it is in memory.
- `Flush(ppcCurrent)`, protected, writes one node.  A deleted node is freed as RemoveWriteThrough frees it, the
  first node left is written with its path (WriteBackPathCaching), and `*ppcCurrent` is set to NULL.  A dirty node
  is written with its path.  A node that is neither is left alone.

- Returns: false if a write failed, the key's node isn't in memory, or a node is both deleted and dirty.

### [`CIndexTreeFile::StartIteration`]

Starts a walk of the keys that have data, in the order of the tree's slots, and gives the first.  The walk reads
each node it passes into memory, and counts as a read of each key for the data orderer.

- `psIterator`: the walk's place; it is initialised here.
- `puiKey`: gets the key's first iMaxKeySize bytes, and a zero after them if there is room; NULL not to get it.
- `piKeySize`: set to the key's whole length, if not NULL.
- `pvData`: gets the data; NULL not to get it.
- `piDataSize`: set to the data's whole size, if not NULL.
- `iMaxDataSize`: the most bytes of data copied; 0 for all.
- Returns: false if the tree has no keys; the iterator is then killed.

### [`CIndexTreeFile::Iterate`]

Gives the next key of a walk, with StartIteration's parameters.  It finds the node of the key last given by that
key (GetNode) and steps on from it.

If that node is no longer in the tree the walk ends there, though keys remain.  That happens in a write-through
tree when the key last given is removed and its node had no children: a scratch program that removed each key as
the walk gave it got two keys of three.

- Returns: false at the end, or when the walk can't go on; the iterator is then killed.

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
2. If the tree isn't write-through the node's changes are written first (Flush).  A node whose removal was waiting
   is gone after that, and Evict returns true.
3. The diagnostic callback is told, and the node is freed with the ancestors that held nothing else in memory
   (EvictNode).

- Returns: false if the key is empty or its node isn't in memory, the node isn't its parent's
  ([`CIndexTreeNodeFile::ValidateParent`]) or has a child in memory, or a write failed.

### [`CIndexTreeFile::SetDiagnosticCallback`]

Sets the diagnostic callback; NULL for none.

### [`CIndexTreeFile::IsFlushed`]

Whether nothing waits to be written: true for a write-through tree, and otherwise true if no node in memory has a
dirty or deleted flag.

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

RecurseValidateParentIndex walks each node's children twice, so the time doubles with each byte of key: measured on
four keys of 20 bytes, 0.76 seconds against 30 microseconds for ValidateMagic.

- Returns: false, logging the node, at the first that doesn't.

### [`CIndexTreeFile::NumElements`]

Returns the number of keys with data.  It counts them by walking the whole tree, reading every node on disk into
memory, where they stay.

### [`CIndexTreeFile::IsWriteThrough`]

Whether the tree writes each change at once.  It logs an error and returns false for [`IWT_Unknown`].

### [`CIndexTreeFile::HasDiagnosticCallback`]

Whether a diagnostic callback is set.

### [`CIndexTreeFile::GetController`]

Returns the controller given to Init.

### [`CIndexTreeFile::Print`]

Appends a heading with the tree's memory and then every node in memory to pszDest (PrintChildren), for debugging.

- `bShowFlags`: true to show each node's flags.
- `bShowSize`: true to show each node's size in bytes.

### [`CIndexTreeFile::Dump`]

Prints what Print makes, with flags and sizes.

### [`CIndexTreeFile::SetWriteThrough`]

Changes the write-through mode after Init.  Only a test calls it.

### [`CIndexTreeFile::ParentPut`]

Makes a new node in memory at an empty slot of pcParent, marks it dirty, and marks the parent dirty if the slot's
change needs writing.  [`CIndexTreeWriter`] builds a whole tree with it.  One form makes a node with slots from
uiFirstIndex to uiLastIndex, the other a node with none.

This is a bug: uiDataSize is a uint8, so a node for 256 bytes of data or more is allocated too small.

- Returns: the node; NULL, logging an error, if the slot already holds a child.

### [`CIndexTreeFile::GetRoot`]

Returns the root node.

### [`CIndexTreeFile::GetNode`]

Returns the node a key ends at, with data or without, reading each node on the path that is on disk.

- Returns: the node; NULL if the key is empty or NULL, or no such node exists.

### [`CIndexTreeFile::GetMemoryNode`]

GetNode among the nodes in memory only: it reads nothing.

- Returns: the node; NULL if any node on the path isn't in memory.

### [`CIndexTreeFile::GetNodeForData`]

Returns the node a data pointer belongs to, by stepping back over the node's header.  Nothing calls it.

### [`CIndexTreeFile::GetNodeKeySize`]

Returns the length of a node's key: the number of nodes from it up to the root.

### [`CIndexTreeFile::GetNodeKey`]

Copies a node's key, as the caller of Put gave it, by walking from the node up to the root.  A zero follows the key
if there is room.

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

Returns the keys of the nodes in apvNodes as a list in one block from #!text malloc, which the caller frees.
FlushDeleted uses it to keep the keys of the nodes it is about to free.

### [`CIndexTreeFile::GetNodesStringKeys`]

The same as a list of strings.  Only a test calls it.

### [`CIndexTreeFile::GetNodeKeysSize`]

Returns the lengths of the keys of the nodes in apvNodes, added up.

### [`CIndexTreeFile::ValidateKey`]

Walks a key's path, reading its nodes.  It checks nothing: the two strings it compares at each node are always
empty, so it returns true for any key that isn't empty, in the tree or not.  Only a test calls it.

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

Returns the number of keys with data whose nodes are in memory; with iSize, only those whose data is that size.

### [`CIndexTreeFile::DebugKey`]

Appends a line for each node on a key's path to pszDest, reading the nodes.  A node that can't be read is shown
from its record alone, and the path after it as broken.

- `bSkipRoot`: true to leave the root's line out.
- `bKeyAlreadyReversed`: true if puiKey is in the order the tree walks it.

### [`CIndexTreeFile::PrintChildren`]

Appends the root's line and then every node in memory to pszDest (RecurseDump).

### [`CIndexTreeFile::InitRoot`]

Gets the root.  If `Root.IDX` gives the root's place, it allocates the root, checks that the root's record is the size
of the slots of the file it is in, and reads it.  Otherwise the tree is new: it allocates an empty root, writes it and
writes its place to `Root.IDX`.

- Returns: false, logging an error, if the record file the root's place names isn't there, the sizes differ or the
  read fails; false if the new root can't be written.

### [`CIndexTreeFile::PrivateKill`]

Kills the mallocator's life, the root file and the record files, forgets the controller, frees every node in
memory (RecurseKill) and kills the base.  The mallocator's life is killed before the nodes are freed, which matters
only for a mallocator the tree owns.

### [`CIndexTreeFile::RecurseKill`]

Frees pcNode after its children in memory.  If there is a diagnostic callback, it is told of an eviction for each
node with data.

### [`CIndexTreeFile::ReadNode`]

Returns pcParent's child at slot c, reading it from its record if it isn't in memory (Read).  The form with
bReadNode false is ReadMemoryNode.

- Returns: the child; NULL if the slot is empty or outside the parent's range, and NULL, logging an error, if the
  record can't be read or the slot is corrupt.

### [`CIndexTreeFile::Read`]

Reads a child that is on disk into memory: it reads the record, allocates the node from it
(AllocateNodeFromBuffer), gives it its place on disk, points the parent's slot at it, and tells the data orderer of
a new entry if it has data.  It doesn't check that the slot's file number names a file.

- Returns: false, logging an error, if the record can't be read or isn't a node.

### [`CIndexTreeFile::ReadMemoryNode`]

Returns pcParent's child at the slot if it is in memory.

- Returns: the child; NULL if the slot is empty, on disk or corrupt.

### [`CIndexTreeFile::HasMemoryNodes`]

Whether pcNode has a child in memory.

### [`CIndexTreeFile::Write`]

Writes a node's record.  It asks the node how big its record is, builds it ([`CIndexTreeNodeFile::WriteToBuffer`])
and finds the file for records of that size.  If that is the file the node is in already, the record is written
over the old one.  Otherwise it is added to the new file, the old record is deleted, and the node is given its new
place: the caller must then write the parent, whose record names the place.

It doesn't check the write over the old record: that case returns true whatever happened.

- Returns: false if the record couldn't be built, the file couldn't be made or the record couldn't be added.

### [`CIndexTreeFile::Delete`]

Deletes a node's record from its file.

- Returns: true if it was deleted or the node had no record.

### [`CIndexTreeFile::AllocateRoot`]

Allocates a root node with all 256 slots empty.  The form with cFileIndex also gives it its place on disk, for a
root about to be read.

### [`CIndexTreeFile::AllocateNodeSingle`]

Allocates a node with no slots under pcParent, in a block with room for uiDataSize bytes of data.  The node says it
has no data until the data is set.

### [`CIndexTreeFile::AllocateNodeRange`]

Allocates a node under pcParent with empty slots from uiFirstIndex to uiLastIndex and room for uiDataSize bytes.

### [`CIndexTreeFile::AllocateNodeFromBuffer`]

Allocates a node from its record: it reads the data size and the slots' range from the record's start, allocates a
block for them and fills it ([`CIndexTreeNodeFile::InitFromBuffer`]).

- Returns: the node; NULL if the record couldn't be read, in which case the block isn't freed.

### [`CIndexTreeFile::ReallocateNodeForContainIndex`]

Grows a node's range of slots to take in uiIndex, the new slots empty.  The node may move: see RemapNodePointers.

- Returns: the node, where it is now.

### [`CIndexTreeFile::ReallocateNodeForLargerData`]

Reallocates a node for more data and copies the data in.

- Returns: the node, where it is now; NULL if the block couldn't be had.

### [`CIndexTreeFile::ReallocateNodeForSmallerData`]

Sets a node's data to fewer bytes and shrinks its block.  NULL and 0 take the data away.

- Returns: the node, where it is now; NULL if the block couldn't be had.

### [`CIndexTreeFile::ReallocateNodeForUncontainIndex`]

Empties slot c of a node and, if c was at an end of the range, shrinks the range and the block.

- Returns: the node, where it is now.

### [`CIndexTreeFile::AllocateChildNode`]

Returns pcParent's child at a slot, for Put: the child in memory, the child read from disk, or a new node with no
data where there was none.  A slot outside the parent's range first grows the parent, which may move it.

- Returns: the child; NULL, logging an error, if it is on disk and can't be read, or the slot is corrupt.

### [`CIndexTreeFile::SetNodeData`]

Copies data into a node, reallocating it if the size differs from what it has, and marks it dirty.

- Returns: the node, where it is now; NULL if it couldn't be reallocated.

### [`CIndexTreeFile::AllocateKey`]

Returns the node a key ends at, making each node on its path that isn't there (AllocateChildNode).  For an empty
key that is the root.

This is a bug: it passes on to the next byte without looking at what AllocateChildNode returned, so a node that
can't be read makes it call through a NULL pointer.

### [`CIndexTreeFile::HasData`]

Whether a node holds a key's data as the tree's users see it: it has data, and isn't a node whose removal is
waiting to be written.

### [`CIndexTreeFile::RemapNodePointers`]

Mends the pointers to a node that a reallocation has moved: its parent's slot for it
([`CIndexTreeNodeFile::RemapChildNodes`]) and its children's pointers to their parent.  It does nothing if the node
didn't move.

This is a bug: it doesn't mend the data orderer's list, as [`CIndexTreeMemory::RemapNodePointers`] does
([`CIndexTreeDataOrderer::RemapNode`]).  A node with data is on that list by pointers into its block, so after it
moves the entries beside it point at freed memory.  A node with data moves when a longer key that starts with its
key is put, or when its own data is put at another size.

### [`CIndexTreeFile::RemoveWriteThrough`]

Takes a node's data away and frees what that leaves empty: while the node has neither data nor children, its slot
in its parent is emptied (shrinking the parent's range, unless the parent is the root), its record is deleted, it
is freed, and the same is asked of the parent.

- Returns: the first node left standing, which the caller must write; NULL if the node had no data or a record
  couldn't be deleted.

### [`CIndexTreeFile::RemoveWaitForFlush`]

Marks a node's key removed, for a tree that isn't write-through (RemoveSetPaths).

- Returns: false if the node has no data or is already marked.

### [`CIndexTreeFile::EvictNode`]

Frees a node from memory and then each ancestor that has no data and no other child in memory, stopping at the root.
Each freed node's slot in its parent is turned back into its place on disk
([`CIndexTreeNodeFile::ConvertToFileNode`]), and a node with data is taken off the data orderer's list first.  The
node must already be written.

- Returns: false if a slot couldn't be turned back; the node has been freed all the same.

### [`CIndexTreeFile::CanEvict`]

Whether a node may be evicted: it has no child in memory.  It logs an error when it has.

### [`CIndexTreeFile::ClearNodesFlags`]

Clears uiFlags on each node in papNodes and on each of its ancestors, going up while a node has any of them.

### [`CIndexTreeFile::FindWithFlags`]

Adds to papNodes every node that has any of uiAddFlags, searching from the root through the nodes that have any of
uiFollowFlags.  FlushDeleted finds the removed nodes with it, by the deleted path flag.

The search reads every child of each node it follows, so a Flush after a removal brings the brothers of each node
on the removed key's path into memory.

### [`CIndexTreeFile::RecurseNumElements`]

Counts the keys with data at and under pcNode, reading every node.

### [`CIndexTreeFile::RecurseNumMemoryElements`]

Counts the keys with data at and under pcNode among the nodes in memory; with iSize, those with data of that size.

### [`CIndexTreeFile::CountListSize`]

Returns the number of slots of every node, added up, reading the whole tree.  Nothing calls it.

### [`CIndexTreeFile::RecurseCountListSize`]

Counts the slots at and under pcNode.

### [`CIndexTreeFile::RecurseByteSize`]

Adds up the memory the nodes at and under pcNode need.

### [`CIndexTreeFile::RecurseFindWithFlags`]

FindWithFlags' step for the node the recursor is at.

### [`CIndexTreeFile::RecurseNumNodes`]

Counts the nodes at and under the recursor's node, reading each.

### [`CIndexTreeFile::RecurseNumMemoryNodes`]

Counts the nodes in memory at and under the recursor's node.

### [`CIndexTreeFile::ValidateLimits`]

Checks that each node but the root with slots has its first and last slot in use.

- Returns: false, logging the node and key, at the first that doesn't.

### [`CIndexTreeFile::RecurseValidateLimits`]

ValidateLimits' step for the recursor's node and those under it.

### [`CIndexTreeFile::RecurseValidateParentIndex`]

ValidateParentIndex's step for the recursor's node and those under it.  It recurses into each child twice.

### [`CIndexTreeFile::ValidateTransientFlags`]

Checks that no node has a dirty or deleted flag, as is so when everything has been written.

- Returns: false, logging the node, key and flags, at the first that has.

### [`CIndexTreeFile::RecurseValidateTransientFlags`]

ValidateTransientFlags' step for the recursor's node and those under it.

### [`CIndexTreeFile::ValidateMagic`]

Checks each node's magic number, which a node that has been overwritten or freed doesn't keep.

- Returns: false, logging the node and key, at the first without it.

### [`CIndexTreeFile::RecurseValidateMagic`]

ValidateMagic's step for the recursor's node and those under it.

### [`CIndexTreeFile::ValidateFileIndexes`]

Checks that each node but the root has a record on disk.

- Returns: false, logging the node and key, at the first without one.

### [`CIndexTreeFile::RecurseValidateFileIndexes`]

ValidateFileIndexes' step for the recursor's node and those under it.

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

### [`CIndexTreeFile::SetIteratorKey`]

Sets an iterator's key to pcNode's key, growing the key's array if it must.

### [`CIndexTreeFile::FlushDeleted`]

Writes the removals that are waiting.  It finds the deleted nodes (FindWithFlags), clears their deleted flags and
paths, takes copies of their keys, and for each key frees the node as a write-through removal does
(RemoveWriteThrough), marking the first node left dirty with its path.  It doesn't write those nodes: FlushDirty
does, and [`CIndexTreeEvicting::PotentiallyEvict`], which calls this alone, leaves them to a later flush or
eviction.

- Returns: false if a node couldn't be freed; the rest are still tried.

### [`CIndexTreeFile::FlushDirty`]

Writes every node that has changes, found from the root by the dirty path flag (RecurseFlushDirty).

- Returns: false at the first write that fails.

### [`CIndexTreeFile::RecurseFlushDirty`]

FlushDirty's step.  For a node on a dirty path it first does the same for its children in memory, then tells the
diagnostic callback if the node has data, writes the node with its path (WriteBackPathCaching) and clears its dirty
flags.

### [`CIndexTreeFile::WriteBackPathWriteThrough`]

Writes a dirty node and then each ancestor that is dirty, stopping at the first that isn't.  When a node's record
moves, its parent is marked dirty, so the writing goes up as far as places change.

- Returns: false at the first write that fails.

### [`CIndexTreeFile::WriteBackPathCaching`]

The same for a tree that isn't write-through, also clearing the dirty path flag of each node written that has no
other dirty child, and of the ancestors above the last one written (ClearDirtyPath).

- Returns: false at the first write that fails.

### [`CIndexTreeFile::SetDirtyPath`]

Sets the dirty path flag on a dirty node and on each ancestor up to the first that already has it.

- Returns: false, logging an error, for a write-through tree.

### [`CIndexTreeFile::SetDeletedPath`]

Sets the deleted path flag on a node and on each ancestor up to the first that already has it.

- Returns: false, logging an error, for a write-through tree or a node already marked deleted.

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

IsFlushed's step: false if the recursor's node or a node in memory under it has a dirty or deleted flag.

### [`CIndexTreeFile::ReadRootFileIndex`]

Reads the root's place from `Root.IDX`.

- Returns: the place; one that names no file if the file is empty, or, logging an error, holds more than one.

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

Reads a node's record into a [`SIndexTreeDebugNode`] without making a node of it.  It doesn't check the read.

### [`CIndexTreeFile::PrintChildFileIndexes`]

Appends the places of a node's children as the node in memory has them: `file:record` for each, `o` for a child in
memory that has no record yet and `.` for an empty slot.

### [`CIndexTreeFile::PrintNodeFileIndexes`]

Appends the places of a node's children as the node's record on disk has them.

### [`CIndexTreeFile::RecurseDump`]

Appends the path of each node in memory that has data, or no child in memory, under a heading with its key
(DebugKey).

### [`CIndexTreeFile::DiagnosticFlushCallback`]

Tells the diagnostic callback that a node's key and data are being written.

### [`CIndexTreeFile::DiagnosticEvictCallback`]

Tells the diagnostic callback that a node's key and data are leaving memory.
