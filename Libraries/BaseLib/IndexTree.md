## [`CIndexTree`]

The base of the index trees: a trie's settings, key order and node sizes.  An index tree is a trie: a node stands for
the bytes of a key read so far, has a slot for each byte that can come next, and holds the key's data if a key ends
at it.  A look-up reads one node for each byte of the key and compares nothing.  Two trees derive from this class:

- [`CIndexTreeMemory`] keeps every node in memory.
- [`CIndexTreeFile`] keeps its nodes in files and reads them into memory as they are needed; [`CIndexTreeEvicting`]
  holds one and evicts them again.

This class has what the two share:

- The mallocator the nodes are allocated with (Malloc, Realloc, Free).
- The data orderer, if the tree was given one, and the five functions that tell it of each key put, read, checked
  and removed (InsertReorderData and the others).
- The order a key's bytes are walked in (StartKey, LoopKey).
- The sizes of a node's parts, which differ between the two trees.  [`CIndexTreeNode`] asks for them, so its code
  finds a node's data and slots in either tree.
- The longest key and the most data a key may have (ValidatePut).

It has no nodes: each derived tree has its own root, and its own Put, Get and iteration, which aren't virtual.  Only
Kill, ReInit, Remove, HasKey, Dump and four protected functions that read a node's key and data are virtual here.  The
data orderer calls two of the four, GetNodeKey and GetNodeData, to hand back keys and data in its order
([`CIndexTreeDataOrderer::IterateNode`]).

A node is one block of memory: the node object, then, if the node has data, a [`CIndexTreeDataNode`] and the data's
bytes, then the slots.  muiSizeofNode is the size of the node object, muiSizeofDataNode that with the data head
added, and muiSizeofNodePtr the size of a slot.  The functions that step between a node, its data head and its data
(GetNodeForData and the others) only add or subtract those sizes.

A tree's keys are walked forwards ([`IKR_No`]: the first byte chooses the root's slot) or backwards ([`IKR_Yes`]:
the last byte does), as Init is told.  Walked forwards, keys that begin alike share their first nodes; walked
backwards, keys that end alike do.  Either way keys are given and handed back in their own order.  A tree left at
[`IKR_Unknown`] can't walk a key: StartKey logs an error and returns false.

A key is at most [`MAX_KEY_SIZE`] bytes (4KB; 260 on the W65C816) and its data at most [`MAX_DATA_SIZE`] (8KB).
[`INDEX_TREE_ITERATOR_KEY_SIZE`], also defined in this header, is how many bytes of a key the trees' iterators keep
inside themselves before they allocate.

### [`CIndexTree::mcMallocLife`]

Whether Kill kills and frees the mallocator, as the [`CLifeInit`] given to Init said.

### [`CIndexTree::mpcMalloc`]

The mallocator every node is allocated with.  Init sets it and Kill sets it to NULL.

### [`CIndexTree::mcDataOrdererLife`]

Whether Kill kills and frees the data orderer, as the [`CLifeInit`] given to Init said.

### [`CIndexTree::mpcDataOrderer`]

The tree's data orderer, or NULL if it has none.  The five ReorderData functions pass it each node's data head, and
do nothing when it is NULL.

### [`CIndexTree::meReverseKey`]

Whether keys are walked from their last byte ([`IKR_Yes`]) or their first ([`IKR_No`]).  Init sets it; _Init and Kill
leave it [`IKR_Unknown`].

### [`CIndexTree::muiSizeofNode`]

How many bytes a node object takes: the size of [`CIndexTreeNodeMemory`] or of [`CIndexTreeNodeFile`], as the derived
tree told Init.  A node's data head, or its slots if it has no data, start that far into its block.

### [`CIndexTree::muiSizeofNodePtr`]

How many bytes one slot of a node takes: a pointer in a tree in memory, a [`CIndexTreeChildNode`] in a tree on disk.

### [`CIndexTree::muiSizeofDataNode`]

How many bytes come before a node's data: the node object and the [`CIndexTreeDataNode`].

### [`CIndexTree::miMaxDataSize`]

The most bytes of data a key may be given, at most [`MAX_DATA_SIZE`].  ValidatePut checks against it.

### [`CIndexTree::miMaxKeySize`]

The longest key that may be put, in bytes, at most [`MAX_KEY_SIZE`].  ValidatePut checks against it.

### [`CIndexTree::_Init`]

Sets every field to nothing: no mallocator, no orderer, the key order unknown and the sizes 0.  It is for a tree
that may be killed without having been initialised; [`CIndexTreeMemory::_Init`] calls it.

### [`CIndexTree::Init`]

Initialises the settings; the derived tree's Init calls it and then makes its root.  It takes over the mallocator and
the orderer as their [`CLifeInit`]s say, and tells the orderer, if there is one, that this is its tree
([`CIndexTreeDataOrderer::SetIndexTree`]).

A limit that is 0 or too big is logged as an error and set to the most allowed, and the tree is initialised all the
same.

- `cMalloc`: the mallocator for the nodes, and whether the tree kills and frees it.
- `eKeyReverse`: whether keys are walked from their last byte.
- `uiSizeofNode`: the size of the derived tree's node object.
- `uiSizeofDataNode`: that size with a [`CIndexTreeDataNode`] added.
- `uiSizeofNodePtr`: the size of one slot.
- `iMaxDataSize`: the most bytes of data a key may have.
- `iMaxKeySize`: the longest key.
- `cDataOrderer`: the data orderer, or a null [`CLifeInit`] for none.
- Returns: false if a limit was 0 or too big.  The tree on disk then fails its own Init; the tree in memory goes on
  with the limit set.

### [`CIndexTree::Kill`]

Kills and frees the orderer and then the mallocator, each only if the tree owns it, and sets every field to nothing.
It frees no nodes: the derived tree frees them first, while the mallocator is still there.  An orderer the tree
doesn't own is left as it is, its list still pointing into the freed nodes: its owner must kill it.

### [`CIndexTree::ReInit`]

Empties the tree and initialises it again with the settings it had.  Each derived tree says how.

### [`CIndexTree::Remove`]

Removes a key and its data.  Each derived tree says how.

- Returns: false if the key had no data.

### [`CIndexTree::HasKey`]

Whether the key has data in the tree.  Each derived tree says how; both count it as a use of the key for the data
orderer (HasKeyReorderData).

### [`CIndexTree::SizeofNode`]

Returns how many bytes a node object takes.

### [`CIndexTree::SizeofDataNode`]

Returns how many bytes come before a node's data: the node object and the data head.

### [`CIndexTree::SizeofNodePtr`]

Returns how many bytes one slot of a node takes.

### [`CIndexTree::ReverseKeys`]

Returns the tree's key order.  [`CIndexTreeWriter::Write`] gives the tree on disk it writes the same order as the
tree in memory it copies.

### [`CIndexTree::CalculateRootNodeSize`]

Returns how many bytes the root's block takes: a node with no data and all 256 slots.

### [`CIndexTree::CalculateNodeSize`]

Returns how many bytes a node's block takes with iRequiredIndices slots and iDataSize bytes of data.  A node with
data also has a data head; one with none (iDataSize 0) doesn't.

### [`CIndexTree::GetNodeKey`]

The public form appends pcNode's key to pacKey, and does nothing if pcNode is NULL.  It asks the derived tree for the
key's length and bytes (GetNodeKeySize and the protected form), through a buffer that is on the stack up to 2KB.
Only a class in TestIndexTreeFile calls it.

The protected form is the derived tree's: it copies pcNode's key, in the order the key was given in, to puiDestKey.

- `puiDestKey`: where the key is copied to.
- `iDestKeySize`: how many bytes puiDestKey has room for.
- Returns: the protected form, the key's whole length, which may be more than was copied.

### [`CIndexTree::GetNodeKeyBelow`]

What both derived trees' GetNodeKey do, given their root.  It goes up from pcNode to pcRoot taking each node's byte
([`CIndexTreeNode::GetIndexInParent`]), which gives the key last byte first in a tree walked forwards, so it then
reverses what it copied.  A zero follows the key if there is room.

This is a trap: a buffer shorter than the key gets the key's last bytes in a tree walked forwards ([`IKR_No`]) and
its first bytes in one walked backwards ([`IKR_Yes`]).  Compare the length returned with iDestKeySize to know.

- `pcRoot`: the derived tree's root, whose own place isn't part of a key.
- Returns: the key's whole length; 0 if pcNode is NULL, or, with an error logged, if the tree's key order is
  [`IKR_Unknown`].

### [`CIndexTree::Dump`]

Prints the tree, for debugging.  Each derived tree says what it prints.

### [`CIndexTree::GetDataOrderer`]

Returns the tree's data orderer, NULL if it has none.

### [`CIndexTree::GetMalloc`]

Returns the mallocator the nodes are allocated with.  [`CIndexBlock`] allocates its values with its tree's.

### [`CIndexTree::ClearFields`]

Sets every field but the two lives to nothing: no mallocator or orderer, the key's direction unknown and the sizes 0.
_Init and Kill call it.

### [`CIndexTree::Malloc`]

Allocates uiSize bytes with the tree's mallocator.

- Returns: the memory, or NULL if there is none.

### [`CIndexTree::Realloc`]

Reallocates pv to uiSize bytes with the tree's mallocator.  The trees grow and shrink a node with it, so a node may
move.

- Returns: the memory, which may be at another address, or NULL if there is none.

### [`CIndexTree::Free`]

Frees memory the tree's mallocator allocated.

### [`CIndexTree::ValidatePut`]

Checks that a key of iKeySize bytes and data of iDataSize bytes are within the tree's limits, and logs an error if
either has no bytes or is too long.

- Returns: false if the key or the data is empty or too long.

### [`CIndexTree::ValidateKeySize`]

Checks that a key of iKeySize bytes is within the tree's limit, and logs an error if it has no bytes or is too long.
ValidatePut calls it, and [`CIndexTreeMemory::ReadElement`] before it reads a key.

- Returns: false if the key is empty or too long.

### [`CIndexTree::InsertReorderData`]

Tells the data orderer that pcNode has just been given data ([`CIndexTreeDataOrderer::New`], which puts it first in
the order).  The trees call it when a key that had no data gets some, and [`CIndexTreeFile::Read`] when it reads a
node with data into memory.  It does nothing without an orderer, as do the four functions that follow.

### [`CIndexTree::GetReorderData`]

Tells the data orderer that pcNode's data has been read ([`CIndexTreeDataOrderer::Get`]).  The trees call it from
their Get and GetDataSize and from each step of an iteration, and [`CIndexTreeMemory`] also from GetLongestPartial and
GetKey.

### [`CIndexTree::PutReorderData`]

Tells the data orderer that pcNode's data has been put ([`CIndexTreeDataOrderer::Put`]).  The trees call it after
every put, of a new key (after InsertReorderData) or of one that had data.

### [`CIndexTree::RemoveReorderData`]

Tells the data orderer that pcNode's data is about to go, so that it takes it out of the order
([`CIndexTreeDataOrderer::Remove`]).  The trees call it before they remove a key's data, and
[`CIndexTreeFile::EvictNode`] before it frees a node that has data.

### [`CIndexTree::HasKeyReorderData`]

Tells the data orderer that pcNode's key has been checked for ([`CIndexTreeDataOrderer::HasKey`]).  The trees' HasKey
call it when the key has data.

### [`CIndexTree::FreeNode`]

Frees a node's block.  It doesn't free the node's children or tell the orderer.

### [`CIndexTree::StartKey`]

Sets *pi to the position of the first byte of a key to walk: 0 in a tree that walks forwards, the last byte's in one
that walks backwards.  A tree walks a key by calling it once and then LoopKey after each byte, until one of them
returns false.

- `pi`: where the position is put.
- `iKeySize`: the key's length in bytes.
- Returns: whether there is a byte at *pi: false for an empty key, and false, with an error logged, if the tree's
  key order is [`IKR_Unknown`].

### [`CIndexTree::LoopKey`]

Moves *pi to the position of the next byte of a key being walked: one on in a tree that walks forwards, one back in
one that walks backwards.

- Returns: whether there is a byte at *pi: false when the walk has passed the key's last byte to walk, and false,
  with an error logged, if the tree's key order is [`IKR_Unknown`].

### [`CIndexTree::GetNodeForDataNode`]

Returns the node whose data head is pcDataNode: the address muiSizeofNode bytes before it.  The data orderer, which
keeps data heads on its list, gets back to nodes this way.

### [`CIndexTree::GetNodeForData`]

Returns the node whose data is at pvData: the address muiSizeofDataNode bytes before it.  pvData must be the start of
a node's data, as [`CIndexTreeMemory::Put`] returns it; nothing checks.

### [`CIndexTree::GetDataForNode`]

Returns where pcNode's data is: muiSizeofDataNode bytes after the node.  It doesn't check that the node has data;
the callers do.

### [`CIndexTree::GetNodeKeySize`]

Returns how many bytes pcNode's key has, which is how far the node is below the root.  Each derived tree counts it.

### [`CIndexTree::GetNodeDataSize`]

Returns how many bytes of data pcNode has, 0 for none.  Each derived tree says how.

### [`CIndexTree::GetNodeData`]

Copies pcNode's data to pvDestData, at most iDestDataSize bytes of it.  Each derived tree says how.

- Returns: how many bytes of data the node has, which may be more than was copied; 0 if it has none.
