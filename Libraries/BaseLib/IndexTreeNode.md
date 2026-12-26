## [`CIndexTreeNode`]

The head of an index tree's node: its tree, parent, slot range and flags.  An index tree ([`CIndexTree`]) is a trie:
a node stands for the bytes of a key read so far, has a slot for each byte that can come next, and holds the key's
data if a key ends at it.  This class is what a node of either tree starts with; [`CIndexTreeNodeMemory`] (a tree in
memory, a slot a pointer to the child) and [`CIndexTreeNodeFile`] (a tree on disk, a slot a [`CIndexTreeChildNode`])
derive from it and add what a slot holds.  Nothing makes a CIndexTreeNode on its own.

A node is one block of memory, which its tree allocates at the size the node needs:

1. The node object: this class's fields, and the derived class's if it has any.  Its size is the tree's
   ([`CIndexTree::SizeofNode`]).
2. If the node has data, a [`CIndexTreeDataNode`] (the data's size and its links on the data orderer's list), then
   the data's bytes.
3. The slots: one for each byte value from muiFirstIndex to muiLastIndex, both included, each
   [`CIndexTree::SizeofNodePtr`] bytes.  A node may have none.

So the data and the slots have no fields pointing at them: GetNodeData, GetDataPtr and GetNodesMemory work out where
they are from the sizes the tree gives and the data's size.  Changing the data's size moves the slots
(ChangeDataSize), and growing the range at its start moves them too (MoveNodesRight).

The node never allocates.  Every function here that makes the node bigger (Init with a range or data, SetData with
more bytes, Contain) assumes that the tree has already made the block big enough, and those that make it smaller
leave the tree to give the spare memory back.  The CalculateRequiredNodeSize functions say what size to ask for.
Reallocating may move the node, after which the tree mends the pointers to it
([`CIndexTreeMemory::RemapNodePointers`], [`CIndexTreeFile::RemapNodePointers`]).

A byte value is passed as a [`size`] and kept as a [`uint8`]: an index is 0 to 255, and the last index is included
in the range because 256 can't be kept in a byte.

The flags (muiFlags):

- [`INDEX_TREE_NODE_FLAG_DATA`]: the node has data.
- [`INDEX_TREE_NODE_FLAG_NODES_EMPTY`]: the node has no slots, and its range means nothing.
- [`INDEX_TREE_NODE_FLAG_DIRTY_NODE`]: the node has changed since it was written to its file.
- [`INDEX_TREE_NODE_FLAG_DIRTY_PATH`]: the node is on the way from the root to a dirty node.
- [`INDEX_TREE_NODE_FLAG_DELETED_NODE`]: the node's key has been removed and the removal not yet written.
- [`INDEX_TREE_NODE_FLAG_DELETED_PATH`]: the node is on the way from the root to a deleted node.

Only [`CIndexTreeFile`] sets the last four ([`INDEX_TREE_NODE_TRANSIENT_FLAGS`]), and it leaves them out of the
record it writes for a node ([`CIndexTreeNodeFile::WriteToBuffer`]).  A tree in memory uses the first two.

[`IndexTreeCopyData`], a function in this header, copies a node's data in or out.  Data the size of a pointer, at
addresses a pointer may have, is read and written as one whole pointer ([`AtomicLoadPointer`],
[`AtomicStorePointer`]); anything else is a `#!text memcpy`.  It is so because StandardLib's [`CIndexObject`] keeps
object pointers in nodes that a load on one thread rewrites in place while another thread reads them.  With Libc65, on
the 65C64 and the W65C816, every copy of four bytes is done whole, whatever its address, as an int32 ([`AtomicLoad`],
[`AtomicStore`]).  It isn't copied as a pointer because a W65C816 address is 24 bits: the compiler needn't carry a
pointer's top byte, so data that isn't a pointer could lose its fourth byte.

The object is 16 bytes in a 32 bit build, of which 14 are used, and 24 in a 64 bit one.  Not done: it could be
smaller without mpcIndexTree in every node but the root (the commented-out flag `INDEX_TREE_NODE_FLAG_ROOT_NODE` would
mark the root) and without muiMagic.

### [`CIndexTreeNode::mpcIndexTree`]

The tree the node is in, set by Init.  The node asks it for the sizes of a node object, a data head and a slot, which
is how this class works for both kinds of tree.

### [`CIndexTreeNode::mpcParent`]

The node above this one, NULL for the root.  Init sets it; the derived classes' SetChildrensParent rewrite it in each
child when a node has moved in memory.

### [`CIndexTreeNode::muiMagic`]

Always [`INDEX_TREE_NODE_MAGIC`] (0x5A37), set by Init, so that a pointer that doesn't point at a node can be told
from one that does.  Only IsMagic reads it.

### [`CIndexTreeNode::muiFirstIndex`]

The byte value of the node's first slot.  It means nothing while the node has no slots (HasNodes).

### [`CIndexTreeNode::muiLastIndex`]

The byte value of the node's last slot, which the range includes.

### [`CIndexTreeNode::muiIndexInParent`]

The byte of the key that leads from the parent to this node: the parent's slot for that byte is this node's.  It is 0
for the root.  A key is read back from a node by collecting this byte from each node up to the root
([`CIndexTreeMemory::GetNodeKey`]).

### [`CIndexTreeNode::muiFlags`]

The node's flags, as the class's section lists them.  Init clears them all.

### [`CIndexTreeNode::Init`]

Initialises the node object in a block the tree has allocated.  Both forms set the magic number, the tree, the parent
and the byte that leads to the node, and clear the flags.  They differ in what the node has:

- With a range, the node has a slot for each byte from uiFirstIndex to uiLastIndex, each byte of every slot set to
  uiClearValue.  If uiDataSize isn't 0 the node is marked as having data and its data head is initialised for that
  many bytes; the data's bytes are left as they were.  The roots are made this way, with 0 to 255.
- Without one, the node has no slots and no data, and its range reads 0 to 0.

The block must already be big enough for the data and the slots asked for.

- `pcIndexTree`: the tree the node is in.
- `pcParent`: the node above it, NULL for the root.
- `uiFirstIndex`: the first byte value it has a slot for.
- `uiLastIndex`: the last, included.
- `uiDataSize`: how many bytes of data it has, 0 for none.
- `uiClearValue`: the byte an empty slot is filled with: 0 in a tree in memory (a NULL pointer),
  [`INDEX_TREE_FILE_NODE_UNALLOCATED_BYTE`] in a tree on disk.
- `uiIndexInParent`: the byte of the key that leads to it from its parent.

### [`CIndexTreeNode::SetData`]

SetData(pvObject, uiSize) gives the node uiSize bytes of data.  If that isn't the size it has, it first changes the
size (ChangeDataSize), which moves the slots; then it copies the bytes from pvObject ([`IndexTreeCopyData`]), or
fills them with zeros if pvObject is NULL.  A uiSize of 0 takes the node's data away.  When the data grows, the block
must already be big enough: [`CIndexTreeMemory::ReallocateNodeForLargerData`] reallocates before it calls this, and
[`CIndexTreeMemory::ReallocateNodeForSmallerData`] after.

SetData(bHasData) only sets or clears the flag that says the node has data.  Init and ChangeDataSize call it; it
moves nothing.

- `pvObject`: the bytes to copy, or NULL for zeros.
- `uiSize`: how many bytes the data has.

### [`CIndexTreeNode::RemapDataLinks`]

Mends the data orderer's list after this node has moved in memory from pcOldNode.  It works out where the node's data
head was in the old block, at the same offset, and has the orderer point the data's neighbours, or the list's head or
tail, at its new place ([`CIndexTreeDataOrderer::RemapNode`]).  The old block has been freed: only its address is
used.  It does nothing if the node has no data.  [`CIndexTreeMemory::RemapNodePointers`] and
[`CIndexTreeFile::RemapNodePointers`] call it.

### [`CIndexTreeNode::GetDataSize`]

Returns how many bytes of data the node has, 0 if it has none.

### [`CIndexTreeNode::GetNodeData`]

Returns the node's data head, which is straight after the node object, or NULL if the node has no data.  The tree
passes it to its data orderer ([`CIndexTree::GetReorderData`] and the others).

### [`CIndexTreeNode::GetDataPtr`]

Returns the node's data: the bytes after the node object and the data head.  It returns NULL if the node has no
data.  The pointer lasts until the node is next reallocated.

### [`CIndexTreeNode::HasData`]

Whether the node has data, that is, whether a key ends at it.

### [`CIndexTreeNode::GetNodesMemory`]

Returns the start of the node's slots, which is after the node object and its data (SizeofNodeAndData), or NULL if
the node has no slots.  The derived classes cast it to their slot's type.

### [`CIndexTreeNode::GetParent`]

Returns the node above this one, NULL for the root.

### [`CIndexTreeNode::GetIndexInParent`]

Returns the byte of the key that leads from the parent to this node.

### [`CIndexTreeNode::GetFlags`]

Returns all the node's flags.  [`CIndexTreeEvicting::GetRootFlags`] and [`CNamedIndexes::GetRootFlags`] read the
root's with it.

### [`CIndexTreeNode::GetIndexTree`]

Returns the tree the node is in.  [`CIndexTreeMemory::RecurseValidateNodeTree`] checks with it that every node points
back at its tree.

### [`CIndexTreeNode::NumIndexes`]

NumIndexes() returns how many slots the node has: muiLastIndex less muiFirstIndex plus one, or 0 if it has none.  It
counts slots, not children: an empty slot inside the range counts.

The static NumIndexes(uiFirstIndex, uiLastIndex) returns how many slots a range from uiFirstIndex to uiLastIndex
has, both included.

### [`CIndexTreeNode::GetAdditionalIndexes`]

Returns how many slots the node would have if its range were grown to take in byte uiIndex.  In spite of its name,
and of the comment at its end, that is all the slots and not only the new ones: a uiIndex already inside the range
gives the present count.  It reads the range without checking that the node has slots; only
CalculateRequiredNodeSizeForIndex calls it, and only for a node that has.

### [`CIndexTreeNode::IsEmpty`]

Whether the node has neither data nor slots.  The trees free such a node when a key is removed
([`CIndexTreeMemory::Remove`]).  A node whose slots are all empty isn't empty by this until its range has been
shrunk to nothing (the derived classes' Uncontain).

### [`CIndexTreeNode::IsDirty`]

Whether the node has changed since it was written ([`INDEX_TREE_NODE_FLAG_DIRTY_NODE`]).

### [`CIndexTreeNode::IsPathDirty`]

Whether the node is on the way to a dirty node ([`INDEX_TREE_NODE_FLAG_DIRTY_PATH`]).

### [`CIndexTreeNode::IsDeleted`]

Whether the node's key has been removed and the removal not yet written ([`INDEX_TREE_NODE_FLAG_DELETED_NODE`]).

### [`CIndexTreeNode::IsPathDeleted`]

Whether the node is on the way to a deleted node ([`INDEX_TREE_NODE_FLAG_DELETED_PATH`]).

### [`CIndexTreeNode::IsMagic`]

Whether muiMagic is [`INDEX_TREE_NODE_MAGIC`], as Init set it.  [`CIndexTreeFile::RecurseValidateMagic`] checks every
node in memory with it.

### [`CIndexTreeNode::HasFlags`]

Whether the node has any of the flags in uiFlags: one is enough.

### [`CIndexTreeNode::ClearFlags`]

Clears every flag in uiFlags and leaves the others.

### [`CIndexTreeNode::GetFirstIndex`]

Returns the byte value of the node's first slot.  It doesn't check that the node has slots: for a node with none it
returns whatever the range was left at, 0 after Init.

### [`CIndexTreeNode::GetLastIndex`]

Returns the byte value of the node's last slot, with the same caution as GetFirstIndex.

### [`CIndexTreeNode::HasNodes`]

Whether the node has slots ([`INDEX_TREE_NODE_FLAG_NODES_EMPTY`] is clear).  It doesn't say whether any slot holds a
child.

### [`CIndexTreeNode::NumAllocatedNodes`]

Returns NumIndexes: the number of slots, whatever they hold, not the number of children.  Nothing calls it.

### [`CIndexTreeNode::ContainsIndex`]

Whether the node has a slot for byte uiIndex: it has slots and uiIndex is from muiFirstIndex to muiLastIndex.

### [`CIndexTreeNode::SetNodesEmpty`]

Sets or clears the flag that says the node has no slots.  It changes neither the range nor the memory.  Its body is
in [`IndexTreeNodeMemory.cpp`].

### [`CIndexTreeNode::SetDirtyNode`]

Sets or clears [`INDEX_TREE_NODE_FLAG_DIRTY_NODE`].  [`CIndexTreeFile`] sets it on a node it has changed and clears
it once the node is written.

### [`CIndexTreeNode::SetDeletedNode`]

Sets or clears [`INDEX_TREE_NODE_FLAG_DELETED_NODE`].  [`CIndexTreeFile::RemoveSetPaths`] sets it on the node of a
removed key, where it stays until the removal is flushed.

### [`CIndexTreeNode::SetDirtyPath`]

Sets or clears [`INDEX_TREE_NODE_FLAG_DIRTY_PATH`].  [`CIndexTreeFile::SetDirtyPath`] sets it on a dirty node and each
node above it, so a flush finds the dirty nodes without walking the whole tree.

### [`CIndexTreeNode::SetDeletedPath`]

Sets or clears [`INDEX_TREE_NODE_FLAG_DELETED_PATH`].  [`CIndexTreeFile::SetDeletedPath`] sets it on a deleted node
and each node above it.

### [`CIndexTreeNode::Contain`]

Grows the node's range so that it has a slot for byte uiIndex, the new slots filled with uiClearValue:

- A node with no slots gets one, for uiIndex.
- A uiIndex below the range moves the slots up and adds the new ones before them (MoveNodesRight).
- A uiIndex above the range adds the new slots after them (ClearLastNodes).
- A uiIndex inside the range changes nothing.

Every byte between uiIndex and the old range gets a slot too.  The block must already be big enough:
[`CIndexTreeMemory::ReallocateNodeForIndex`] and [`CIndexTreeFile::ReallocateNodeForContainIndex`] reallocate it to
CalculateRequiredNodeSizeForIndex first.

- `uiClearValue`: the byte each new slot is filled with.

### [`CIndexTreeNode::ClearOnlyNode`]

Makes the node's range the one byte uiIndex and fills that slot with uiClearValue.  Contain calls it for a node that
had no slots, after marking it as having them; called on a node still marked as having none it would write through
a NULL pointer.

### [`CIndexTreeNode::MoveNodesLeft`]

Drops the slots below byte uiNextFirstIndex: moves the slots from uiNextFirstIndex to the last down to the start of
the slots and makes uiNextFirstIndex the first index.  The derived classes' Uncontain call it when the first slot has
been emptied; the tree then gives the spare memory back.

### [`CIndexTreeNode::MoveNodesRight`]

Grows the range at its start to byte uiNewFirstIndex: moves the slots up to make room, fills the new slots before
them with uiClearValue and makes uiNewFirstIndex the first index.  Only Contain calls it.

### [`CIndexTreeNode::ClearLastNodes`]

Grows the range at its end to byte uiNewLastIndex: fills the new slots after the old last one with uiClearValue and
makes uiNewLastIndex the last index.  It clears new slots, not old ones.  Only Contain calls it.

### [`CIndexTreeNode::SizeofNodeAndData`]

Returns how many bytes come before the node's slots: the node object, and if the node has data, the data head and
the data.  The header notes that it is to be renamed SizeofNode.

### [`CIndexTreeNode::SizeofNode`]

Returns the size of the node object, with the data head's added if the node has data; the data's own bytes aren't
counted.  Nothing calls it, and the header notes that it is to be removed.

### [`CIndexTreeNode::SizeofNodePtr`]

Returns how many bytes a slot takes, which the tree says ([`CIndexTree::SizeofNodePtr`]).

### [`CIndexTreeNode::Print`]

Appends the node to psz: `Empty` if it has neither data nor slots, else its first and last index with a colon
between; then, if it has data, a space and the data's size in brackets.  A node with data and no slots is written
with the range 0:0.  It isn't virtual: the derived classes' Print call it and add the slots.

- `bHex`: whether the indexes are written in hexadecimal.

### [`CIndexTreeNode::PrintDescription`]

Appends the node's line in a printed tree: "root" if uiIndexFromParent is MAX_SIZE, else that index (as a character
if it has one), with (X) if the node has data and an arrow if it has nodes.

### [`CIndexTreeNode::GetFlagsString`]

Appends the names of the flags that are set to psz, with a comma and a space between them: `DIRTY_NODE`,
`DIRTY_PATH`, `DELETED_NODE`, `DELETED_PATH`, `HAS_DATA` and `NODES_EMPTY`, in that order.

- Returns: psz's text.

### [`CIndexTreeNode::PrintFlagsAndSize`]

Appends what the trees' debug prints have after a node: its flags (GetFlagsString) in round brackets if bShowFlags, and
the bytes its block needs (CalculateRequiredNodeSizeForCurrent) in square ones if bShowSize.

### [`CIndexTreeNode::CalculateRequiredNodeSizeForIndex`]

Returns how many bytes the node's block needs for its range to take in byte uiIndex, with the data it has.  A node
with no slots needs room for one.

### [`CIndexTreeNode::CalculateRequiredNodeSizeForData`]

Returns how many bytes the node's block needs to hold uiDataSize bytes of data with the slots it has.  A uiDataSize
of 0 gives the size without a data head.

### [`CIndexTreeNode::CalculateRequiredNodeSizeForCurrent`]

Returns how many bytes the node's block needs as the node is: its object, its data and its slots.  The trees
reallocate a node to this after making it smaller, and add it up over every node for their size in memory
([`CIndexTreeMemory::ByteSize`]).

### [`CIndexTreeNode::ChangeDataSize`]

Changes how many bytes of data the node has, to uiSize, without setting the bytes.  It moves the slots to where they
belong after the change, and:

- from no data to some, marks the node as having data and initialises the data head, off the orderer's list;
- from some to another size, sets the size in the data head, which keeps its place on the list;
- from some to none, clears the data head and the flag.

It doesn't take the data off the orderer's list or put it on: the tree does ([`CIndexTree::RemoveReorderData`],
[`CIndexTree::InsertReorderData`]).  When the data grows the block must already be big enough.  Only SetData calls
it.
