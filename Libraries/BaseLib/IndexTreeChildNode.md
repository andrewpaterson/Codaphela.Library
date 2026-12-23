## [`CIndexTreeChildNode`]

One child slot of a CIndexTreeNodeFile: empty, a node in memory or one on disk.  A [`CIndexTreeNodeFile`] keeps a
slot for each byte value from its first index to its last, after its data, and the slot for a byte says where the
child for that byte of the key is.  A slot is one of three kinds, which iType names:

- Unallocated: there is no child.  iType is [`INDEX_TREE_FILE_NODE_UNALLOCATED`] (0xFFFFFFFF).  A node's slots start
  this way: [`CIndexTreeNodeFile::Init`] fills them with [`INDEX_TREE_FILE_NODE_UNALLOCATED_BYTE`].
- File: the child is on disk only, at u.mcFile: which of the tree's index files it is in, and where in that file.
  iType is [`INDEX_TREE_FILE_NODE_FILE`].
- Memory: the child has been read or made, and u.mpcMemory points to it.  iType is [`INDEX_TREE_FILE_NODE_MEMORY`].

[`CIndexTreeFile::ReadNode`] turns a file slot into a memory slot when the child is needed: [`CIndexTreeFile::Read`]
reads the node from its file and points the slot at it.  When [`CIndexTreeFile::EvictNode`] frees a child,
[`CIndexTreeNodeFile::ConvertToFileNode`] first turns its slot back into a file slot.  A slot whose iType is none of
the three is corrupt: CIndexTreeFile logs an error for it and takes the child as missing.

In a node's file form every slot is eight bytes, a file number and an index, whatever its kind in memory: a memory
slot is written as its child's own place on disk ([`CIndexTreeNodeFile::WriteToBuffer`]).  In memory a slot is 12
bytes in a 32 bit build and 16 in a 64 bit one (measured with g++).

### [`CIndexTreeChildNode::iType`]

Which kind of slot this is: [`INDEX_TREE_FILE_NODE_UNALLOCATED`], [`INDEX_TREE_FILE_NODE_MEMORY`] or
[`INDEX_TREE_FILE_NODE_FILE`].  Init and Clear set it and the Is functions read it; CIndexTreeFile also reads it to
log a corrupt slot's value.

### [`CIndexTreeChildNode::u`]

The child, one of the two that follow.  They share their bytes, so only the one iType names means anything.

### [`CIndexTreeChildNode::mcFile`]

In u, for a file slot: the child's place on disk, a [`CFileDataIndex`].

### [`CIndexTreeChildNode::mpcMemory`]

In u, for a memory slot: the child's node.

### [`CIndexTreeChildNode::Init`]

Makes the slot a file slot at a place on disk, or, given a node, a memory slot pointing to it.  The three file forms
differ only in how the place is given: a [`CFileDataIndex`], a pointer to one, or its file number and index.  None of
them checks that the place names a file.  The form given a [`CFileDataIndex`] by value is called only by
[`CIndexTreeNodeFile::SetFile`], which nothing calls.

### [`CIndexTreeChildNode::Clear`]

Makes the slot unallocated by setting every byte of it to 0xFF, so iType reads [`INDEX_TREE_FILE_NODE_UNALLOCATED`]
and u.mcFile reads as no file.

### [`CIndexTreeChildNode::IsValid`]

Whether the slot holds a child, in memory or on disk.

### [`CIndexTreeChildNode::IsMemory`]

Whether the slot points to its child in memory.

### [`CIndexTreeChildNode::IsFile`]

Whether the slot holds its child's place on disk, the child not being in memory.

### [`CIndexTreeChildNode::IsUnallocated`]

Whether the slot is empty.  A corrupt slot is neither empty nor valid.
