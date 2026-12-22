## [`CIndexTreeNodeMemory`]

A node of the index tree in memory: its children and its data.  A [`CIndexTreeMemory`] is a trie: each node stands
for the bytes of a key read so far, and has a child for each byte that can come next.  A node that ends a key holds
that key's data.  The whole tree is in memory; it is written and read as a list of keys and data, never by node.

A node is one block of memory that the tree allocates, with its mallocator, at the size it needs: this object, then
its data if it has any (a [`CIndexTreeDataNode`] and the bytes), then one pointer for each byte value from its first
index to its last, both included.  A slot is NULL or points to the child.  The object adds no fields to
[`CIndexTreeNode`]: it is 24 bytes in a 64 bit build and 16 in a 32 bit one (measured with g++).

Growing or shrinking the range or the data means reallocating the block
([`CIndexTreeMemory::ReallocateNodeForIndex`] and the other Reallocate functions), which may move the node.
[`CIndexTreeMemory::RemapNodePointers`] then mends the pointers to it: its parent's slot (RemapChildNodes), its
children's parent (SetChildrensParent) and its data's neighbours on the data orderer's list (RemapvDataLinks).

The root always keeps all 256 slots, 0 to 255 ([`CIndexTreeMemory::AllocateRoot`]).  Another node starts with no
slots and no data ([`CIndexTreeMemory::AllocateNode`]), and its range grows as children are added to it (Contain).
[`CIndexTreeMemory::Remove`] empties a root slot with ClearIndex but shrinks another node's range with
ClearAndUncontain.  [`CIndexTreeNodeFile`] is the same for a tree on disk, whose slots can also hold a child's
place in a file.

[`IndexTreeNodeMemory.cpp`] also holds [`CIndexTreeNode::SetNodesEmpty`], a member of the base class.

### [`CIndexTreeNodeMemory::Init`]

Initialises the node for its tree and its parent, with no flags and no data.  The forms differ in its slots:

- Given a first and last index, it has a slot for each, all NULL.  [`CIndexTreeMemory::AllocateRoot`] makes the
  root so, with 0 to 255.
- Without them it has no slots, and its range reads 0 to 0.  [`CIndexTreeMemory::AllocateNode`] makes every other
  node so.

The block must already be big enough for the slots asked for.

- `pcIndexTree`: the tree the node is in.
- `pcParent`: the node above it, NULL for the root.
- `uiFirstIndex`: the first byte value it has a slot for.
- `uiLastIndex`: the last, included.
- `uiIndexInParent`: the byte of the key that leads to it from its parent, 0 for the root.

### [`CIndexTreeNodeMemory::Get`]

Returns the child for byte uiIndex, or NULL if the slot is empty or the node has no slot for it.

### [`CIndexTreeNodeMemory::Set`]

Points the slot for byte uiIndex at pcNode.  It does nothing if the node has no slot for uiIndex: the caller
([`CIndexTreeMemory::SetOldWithCurrent`]) has grown the range first.

### [`CIndexTreeNodeMemory::ClearIndex`]

Empties the slot for byte uiIndex, keeping the node's range; it does nothing if the node has no slot for it.
[`CIndexTreeMemory::Remove`] calls it on the root, whose range never shrinks.

### [`CIndexTreeNodeMemory::ClearAndUncontain`]

Empties the slot for byte uiIndex, then shrinks the node's range if that slot was its first or last (Uncontain).  It
doesn't free the memory left over: [`CIndexTreeMemory::Remove`] reallocates the node smaller when it returns true.

- Returns: whether the range shrank.  False, changing nothing, if the node has no slot for uiIndex; false, having
  emptied the slot, if it was inside the range.

### [`CIndexTreeNodeMemory::GetNode`]

Returns the i-th slot, counting from the first index, without checking that the node has one: i must be less than
NumIndexes.  The tree's recursive walks ([`CIndexTreeMemory::RecurseKill`] and the others) call it for each slot.

### [`CIndexTreeNodeMemory::GetNodes`]

Returns the node's first slot, the start of its slots, or NULL if it has none.

### [`CIndexTreeNodeMemory::NumValidIndexes`]

How many of the node's slots hold a child.  ValidateNodesEmpty and TestBaseLib's tree tests use it.

### [`CIndexTreeNodeMemory::GetParent`]

Returns the node above this one, NULL for the root.

### [`CIndexTreeNodeMemory::RemapChildNodes`]

Points this node's slot for a child that has moved in memory at its new place, found by the child's index in its
parent.  [`CIndexTreeMemory::RemapNodePointers`] calls it on the parent after it reallocates a node.  pcOldNode isn't
used.

### [`CIndexTreeNodeMemory::RemapvDataLinks`]

Mends the data orderer's list after this node has moved in memory from pcOldNode.  It works out where the node's
data head was in the old block, at the same offset, and has the orderer point the data's neighbours, or the list's
head or tail, at its new place ([`CIndexTreeDataOrderer::RemapNode`]).  The old block has been freed: only its address
is used.  It does nothing if the node has no data.

### [`CIndexTreeNodeMemory::Contain`]

Grows the node's range to include byte uiIndex, the new slots NULL ([`CIndexTreeNode::Contain`]).  The block must
already be big enough: [`CIndexTreeMemory::ReallocateNodeForIndex`] calls it after reallocating.

### [`CIndexTreeNodeMemory::FindPrevLastIndex`]

Returns the highest byte below the last index whose slot holds a child, or the first index if there is none.
Uncontain uses it when the last slot is emptied.

### [`CIndexTreeNodeMemory::FindNextFirstIndex`]

Returns the lowest byte above the first index whose slot holds a child, or the last index if there is none.
Uncontain uses it when the first slot is emptied.

### [`CIndexTreeNodeMemory::FindIndex`]

Returns the byte whose slot points at pcChild, searching the slots.  [`CIndexTreeMemory::StepNext`] uses it to go
back up to the parent's next slot.  The child's own index in its parent would give the same.

- Returns: the byte; 0 if no slot points at pcChild, which can't be told from byte 0.

### [`CIndexTreeNodeMemory::SetChildrensParent`]

Points each child back at this node as its parent.  [`CIndexTreeMemory::RemapNodePointers`] calls it after this node
has moved in memory.

### [`CIndexTreeNodeMemory::ValidateNodesEmpty`]

Checks that the node is marked as having no slots exactly when none of its slots holds a child.  Only
TestIndexTreeNodeMemory calls it.

- Returns: true if they agree; false, logging an error, if not.

### [`CIndexTreeNodeMemory::Print`]

Appends the node to psz: its range and data size as [`CIndexTreeNode::Print`] writes them, then a space and a
character for each slot, `x` for a child and `.` for an empty slot.  A node with no slots has no characters.  Dump
and TestIndexTreeMemoryResizeData call it.

- `bHex`: whether the range is written in hexadecimal.

### [`CIndexTreeNodeMemory::Dump`]

Prints the node as Print writes it, in decimal, on one line through [`CChars::Dump`].  Nothing calls it: it is for
a debugger.

### [`CIndexTreeNodeMemory::Uncontain`]

Shrinks the node's range after the slot for byte uiIndex has been emptied, if it was the first or last.  When it was
the only slot, the node is marked as having none and its range reads 0 to 0; when it was the first, the slots after
it move down to start at the next one that holds a child; when it was the last, the range ends at the previous one
that holds a child.  It assumes the other end of the range holds a child, as it does in a tree.

- Returns: whether the range changed: false if uiIndex was inside it.
