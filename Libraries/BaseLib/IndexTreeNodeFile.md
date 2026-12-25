## [`CIndexTreeNodeFile`]

A node of the index tree on disk, as held in memory: its children and its data.  A [`CIndexTreeFile`] is a trie:
each node stands for the bytes of a key read so far, and has a child for each byte that can come next.  A node that
ends a key holds that key's data.  Each node that has been written has a record in the tree's index files.  The tree
reads a node into memory when a call needs it ([`CIndexTreeFile::ReadNode`]), and frees it again when it is evicted
([`CIndexTreeFile::EvictNode`]) or removed ([`CIndexTreeFile::FreeRemovedNodes`]).

A node is one block of memory that CIndexTreeFile allocates at the size it needs: this object, then its data if it has
any (a [`CIndexTreeDataNode`] and the bytes), then one [`CIndexTreeChildNode`] slot for each byte value from its first
index to its last, both included.  A slot is empty, holds the child's place on disk, or points to the child in
memory.  Growing or shrinking the range or the data means a new block
([`CIndexTreeFile::ReallocateNodeForContainIndex`] and the other Reallocate functions), which may move the node:
RemapChildNodes and SetChildrensParent then mend the pointers to it.  The object itself is 32 bytes in a 64 bit build
and 24 in a 32 bit one (measured with g++).

The root always keeps all 256 slots, 0 to 255: [`CIndexTreeFile::FreeRemovedNodes`] empties a root slot with
ClearIndex but shrinks another node's range with ClearIndexAndUncontain.

A node is written as one record in an index file ([`CIndexedFiles`]), and mcFileIndex says which file and which
record.  The tree keeps an index file for each record size, so a node whose size changes moves to another file
([`CIndexTreeFile::Write`]).  WriteToBuffer writes the record and InitFromBuffer reads it back:

| Bytes | Holds |
|---|---|
| 4 | The record's size: CalculateFileSize |
| 4 | The data's size in the record: CalculateDataBufferSize |
| 2 | The data's size in memory, as [`CIndexTreeFileDataCallback::IndexTreeSourceSizeToFile`] writes it |
| 1 | The first index |
| 1 | The last index |
| 1 | The index in the parent: the byte of the key that leads to this node |
| 1 | The flags, less those kept only in memory ([`INDEX_TREE_NODE_TRANSIENT_FLAGS`]) |
| As the second field says | The data, as the tree's [`CIndexTreeFileDataCallback`] writes it |
| 8 a slot | Each slot's child: its file number, then its record index; 0xFFFFFFFF for an empty slot |

Every build writes the same record, in the byte order of the machine.  The first two sizes are four bytes for that,
and the data callback sees to the data.  The data's size in memory can depend on the build, so the callback chooses
the number written for it: for the Codabase's tree of descriptors, whose data is a [`CIndexedDataDescriptor`], that is
40 on every build ([`CIndexedDescriptorsFile`]).  A node read back is given the reading build's size, not the number
in the record.

A slot whose child is in memory is written as that child's own place on disk, so a child must be written before its
parent, as the tree's flushes do.  A child written to a new place marks its parent dirty, to be written again.

### [`CIndexTreeNodeFile::mcFileIndex`]

Where the node's record is: which of the tree's index files, and which record in it.  It has no file
([`CFileDataIndex::HasFile`] is false) until the node is first written.  [`CIndexTreeFile::Write`] sets it, through
SetFileIndex, and reads it to rewrite the record in place; [`CIndexTreeFile::Read`] sets it when it reads the node.
While the node is dirty, the record it names holds the node as it was last written.

### [`CIndexTreeNodeFile::Init`]

Initialises the node for its tree and its parent, with no flags.  The forms differ in what the node starts with:

- Given a first and last index, it has a slot for each, all empty.  Without them it has no slots, and its range
  reads 0 to 0.
- Given uiDataSize, it has data of that size ([`CIndexTreeNode::Init`] sets it up); otherwise none.
- Given cFileIndex, its record is there; otherwise it has none yet.

The block must already be big enough for the slots and data asked for.  [`CIndexTreeFile::AllocateRoot`] makes the
root with all 256 slots, [`CIndexTreeFile::AllocateNodeRange`] and [`CIndexTreeFile::AllocateNodeFromBuffer`] a node
with a range, and [`CIndexTreeFile::AllocateNodeSingle`] one with no slots.  Nothing calls the form with a record but
no range.

- `pcIndexTree`: the tree the node is in.
- `pcParent`: the node above it, NULL for the root.
- `uiFirstIndex`: the first byte value it has a slot for.
- `uiLastIndex`: the last, included.
- `uiDataSize`: the size of its data in memory.
- `uiIndexInParent`: the byte of the key that leads to it from its parent, 0 for the root.

### [`CIndexTreeNodeFile::InitFromBuffer`]

Reads the node's flags, data and slots from its record.  [`CIndexTreeFile::AllocateNodeFromBuffer`] calls it on a
node it has just sized and initialised from the same record, and [`CIndexTreeFile::InitRoot`] on the root.  The data
is copied in through the data callback, which is told the size the data has in this build's memory
([`CIndexTreeFileDataCallback::IndexTreeSourceSizeFromFile`]).  Of the flags it takes those that are kept on disk.
Every slot becomes empty or a place on disk: none of its children are in memory.

- `pvBuffer`: the record, as WriteToBuffer wrote it.
- `iMaxBufferSize`: the most bytes the record may take.
- `pcCallback`: the tree's data callback.
- Returns: how many bytes it read, or 0, logging an error, if the record can't be this node's.  That is when it says
  it is longer than iMaxBufferSize; its first index, last index, index in the parent or data size differ from the
  node's; its size isn't what its header, data and slots add up to; its flags say it has data and its sizes that it
  hasn't; or the data callback couldn't read the data.

### [`CIndexTreeNodeFile::SetFileIndex`]

Sets where the node's record is.  [`CIndexTreeFile::Write`] calls it when it puts the record in a new place, and
[`CIndexTreeFile::Read`] when it reads the node.

### [`CIndexTreeNodeFile::GetFileIndex`]

Returns a pointer to where the node's record is, which has no file if the node has never been written.

### [`CIndexTreeNodeFile::Get`]

Returns the slot for byte uiIndex, or NULL if the node has no slot for it.

### [`CIndexTreeNodeFile::SetFile`]

Makes the slot for byte uiIndex hold a child's place on disk.  Nothing calls it.

- Returns: false, changing nothing, if the node has no slot for uiIndex.

### [`CIndexTreeNodeFile::SetMemory`]

Points the slot for byte uiIndex at a child in memory.  [`CIndexTreeFile::AllocateChildNode`] and
[`CIndexTreeFile::PutNewNode`] call it for a new child.

- Returns: false, changing nothing, if the node has no slot for uiIndex.

### [`CIndexTreeNodeFile::ClearIndex`]

Empties the slot for byte uiIndex, keeping the node's range.  [`CIndexTreeFile::FreeRemovedNodes`] calls it on the
root, whose range never shrinks.

- Returns: false, changing nothing, if the node has no slot for uiIndex.

### [`CIndexTreeNodeFile::ClearIndexAndUncontain`]

Empties the slot for byte uiIndex, then shrinks the node's range if that slot was its first or last (Uncontain).  It
doesn't free the memory left over: [`CIndexTreeFile::ReallocateNodeForUncontainIndex`] does, when it returns true.

- Returns: whether the range shrank.  False, changing nothing, if the node has no slot for uiIndex; false, having
  emptied the slot, if it was inside the range.

### [`CIndexTreeNodeFile::GetNode`]

Returns the slot for byte i, without checking that the node has one: i must be in its range.

### [`CIndexTreeNodeFile::GetNodes`]

Returns the node's first slot, the start of its slots, or NULL if it has none.

### [`CIndexTreeNodeFile::NumValidIndexes`]

How many of the node's slots hold a child, in memory or on disk.

### [`CIndexTreeNodeFile::NumValidMemoryIndexes`]

How many of the node's children are in memory.  [`CIndexTreeEvictionStrategyRandom`] uses it, with
GetValidMemoryNode, to walk down to a node it can evict.

### [`CIndexTreeNodeFile::RemapChildNodes`]

Points this node's slot for a child that has moved in memory at its new place, found by the child's index in its
parent.  [`CIndexTreeFile::RemapNodePointers`] calls it on the parent after it reallocates a node.  pcOldNode isn't
used, and a slot that doesn't point to a child in memory is left as it is.

### [`CIndexTreeNodeFile::FindPrevLastIndex`]

Returns the highest byte below the last index whose slot holds a child, or the first index if there is none.
Uncontain uses it when the last slot is emptied.

### [`CIndexTreeNodeFile::FindNextFirstIndex`]

Returns the lowest byte above the first index whose slot holds a child, or the last index if there is none.
Uncontain uses it when the first slot is emptied.

### [`CIndexTreeNodeFile::SetChildrensParent`]

Points each child in memory back at this node as its parent.  [`CIndexTreeFile`] calls it after this node has moved
in memory.

### [`CIndexTreeNodeFile::CalculateNodeSize`]

Returns the size of the node's record less its data: the 14 bytes of the record's header and 8 for each slot.
TestIndexTreeEvicting works out its cache sizes from it.

### [`CIndexTreeNodeFile::CalculateDataBufferSize`]

Returns the size the node's data takes in its record, as pcCallback's IndexTreeDataSize says for its size in memory.

### [`CIndexTreeNodeFile::CalculateFileSize`]

Returns the size of the node's whole record: CalculateNodeSize and CalculateDataBufferSize.  [`CIndexTreeFile::Write`]
writes the record to the index file for records of that size.

### [`CIndexTreeNodeFile::WriteToBuffer`]

Writes the node's record into pvBuffer, in the form the class's section shows: its header, its data through
pcCallback, then each slot's child's place on disk.  A child in memory that has never been written is written as an
empty slot.

- `iBufferSize`: the buffer's size, at least CalculateFileSize.
- Returns: how many bytes it wrote, or 0, logging an error, if the buffer is too small.

### [`CIndexTreeNodeFile::HasFile`]

Whether the node has a record in an index file: whether it has ever been written.

### [`CIndexTreeNodeFile::HasOnlyFileNodes`]

Whether none of the node's children are in memory: every slot is empty or a place on disk.  A node with a child in
memory can't be evicted ([`CIndexTreeFile::CanEvict`]).

### [`CIndexTreeNodeFile::HasChildWithFlags`]

Whether any child in memory has any of uiFlags.  CIndexTreeFile asks it of [`INDEX_TREE_NODE_FLAG_DIRTY_PATH`] and
[`INDEX_TREE_NODE_FLAG_DELETED_PATH`] as it writes or clears a path ([`CIndexTreeFile::WriteBackPath`],
[`CIndexTreeFile::ClearDirtyPath`], [`CIndexTreeFile::ClearDeletedPath`]), to keep a path's flag on a node that still
leads to another change.

### [`CIndexTreeNodeFile::ConvertToFileNode`]

Turns this node's slot for pcNode, a child in memory, into a slot holding the child's place on disk, so that the
child can be freed.  [`CIndexTreeFile::EvictNode`] and [`CIndexTreeFile::EvictNodeWithoutData`] call it, and free the
child if it returns true.  It first checks pcNode against its parent (ValidateParent), and changes nothing if they
disagree.

- Returns: true if the slot now holds the child's place.  False, logging an error, if the slot doesn't point to the
  child, or if the child has never been written, is dirty or is deleted.

### [`CIndexTreeNodeFile::GetValidMemoryNode`]

Returns the child in memory that comes iIndex-th among the children in memory, counting from 0 in byte order, or
NULL if there are no more.

### [`CIndexTreeNodeFile::ValidateNodesEmpty`]

Checks that the node is marked as having no slots exactly when none of its slots holds a child.

- Returns: true if they agree; false, logging an error, if not.

### [`CIndexTreeNodeFile::ValidateParent`]

Checks that the node's parent's slot for it points to this node.

[`CIndexTreeFile::Evict`] and ConvertToFileNode call it before evicting the node, and neither goes on if it fails.

- Returns: true if it does; false, logging an error with the node's key, if the slot holds a place on disk or another
  node, or if the node has no parent (the root).

### [`CIndexTreeNodeFile::Print`]

Appends the node to psz: its range and data size as [`CIndexTreeNode::Print`] writes them, then a space and a
character for each slot.  `X` is a child in memory that has a record, `x` one in memory that hasn't been written, `o`
a child on disk only, and `.` an empty slot.  A node with no slots has no characters.

- `bHex`: whether the range is written in hexadecimal.

### [`CIndexTreeNodeFile::Dump`]

Prints the node as Print writes it, in decimal, on one line through [`CChars::Dump`].  Nothing calls it: it is for
a debugger.

### [`CIndexTreeNodeFile::Uncontain`]

Shrinks the node's range after the slot for byte uiIndex has been emptied, if it was the first or last.  When it was
the only slot, the node is marked as having none and its range reads 0 to 0; when it was the first, the slots after
it move down to start at the next one that holds a child; when it was the last, the range ends at the previous one
that holds a child.  It assumes the other end of the range holds a child, as it does in a tree.

- Returns: whether the range changed: false if uiIndex was inside it.
