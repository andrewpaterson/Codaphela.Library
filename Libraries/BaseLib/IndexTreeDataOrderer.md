## [`SDataOrderIterator`]

Where a walk of a CIndexTreeDataOrderer's list is.  [`CIndexTreeDataOrderer::StartIteration`] and
[`CIndexTreeDataOrderer::Iterate`] keep it up to date; the caller only holds it.  It points into the tree, so it is
good only while the tree is left alone: see [`CIndexTreeDataOrderer`].

### [`SDataOrderIterator::pcNode`]

The data head of the key the walk last handed back, or NULL once the walk has ended.

## [`CIndexTreeDataOrderer`]

An order kept over an index tree's data, for a walk or an eviction by it.  An index tree ([`CIndexTree`]) can be
given one when it is initialised.  The tree then tells it of every key that gets data, is put again, is read, is
checked for or is removed, and the orderer keeps the tree's data in a list, newest first.  What moves an entry to the
front is the derived class's:

- [`CAccessDataOrderer`]: every put, read and key check, so the last entry is the least recently used.
- [`CModificationDataOrderer`]: every put, so the last is the one changed longest ago.
- [`CCreationDataOrderer`]: nothing, so the last is the one that got its data first.

The list costs no memory of its own.  Each node with data has a [`CIndexTreeDataNode`] before its data, whose first
field is a list link, and the list ([`CLinkedList`]) is threaded through those.  A list entry and a data head are
the same address, which is how the orderer gets from an entry to its tree node
([`CIndexTree::GetNodeForDataNode`]).  It is also why the list must be mended when a node moves in memory
(RemapNode).

How it is driven:

- The derived class's Init calls Init.  [`CIndexTree::Init`] then calls SetIndexTree with itself.  An orderer serves
  one tree.
- The tree calls New when a key first gets data ([`CIndexTree::InsertReorderData`]), then Put after every put, Get
  after every read, HasKey after a key check that finds data, and Remove before the data goes.
- [`CIndexTreeEvictionStrategyDataOrderer::Run`] asks for the last entry's node (GetLastTreeNode) and evicts it.
- StartIteration and Iterate hand back each key and its data in the list's order.  Only tests call them.

The walk is not safe, as the header says: the iterator is a pointer to a data head, so removing that key, or
anything that reallocates its node, leaves it pointing at freed memory.  The walk doesn't count as reading the data:
it changes no order.

A tree on disk doesn't keep the list right.  [`CIndexTreeMemory::RemapNodePointers`] calls RemapNode when a node with
data has moved, but [`CIndexTreeFile::RemapNodePointers`] doesn't.  This is a bug: when a [`CIndexTreeFile`] node
that has data is reallocated and moves, as it is when a longer key that starts with its key is put, the entries
beside it on the list go on pointing at the freed block.  A scratch program that put `Z`, `A` and `Y`, then `Aa` to
`Az`, walked the list round and round `Aa` and `Y` without end.  A put of the moved key itself mends it by accident
in the two orderers whose Put moves the entry to the front.

The orderer is a [`CConstructable`] so that [`CDataOrderers`] can make one from its class name: a
[`CIndexTreeMemory`] writes its orderer's class in its file and gets a new one of that class when it is read.

### [`CIndexTreeDataOrderer::mcDataOrder`]

The list of the tree's data heads, the newest first.  New adds to it, the derived classes move and remove its
entries, and Kill forgets it.

### [`CIndexTreeDataOrderer::mpcIndexTree`]

The tree whose data is ordered, set by SetIndexTree.  The walk and the two tree-node getters use it to get from a
data head to its node, key and data.

### [`CIndexTreeDataOrderer::Init`]

Initialises the orderer with an empty list and no tree.  It isn't virtual: each derived class's Init calls it.

### [`CIndexTreeDataOrderer::Kill`]

Forgets the list and the tree.  It frees nothing, since the entries are inside the tree's nodes.

### [`CIndexTreeDataOrderer::New`]

Puts the data head psNode first on the list.  The tree calls it when a key that had no data gets some
([`CIndexTree::InsertReorderData`]), and a tree on disk also when it reads a node with data into memory.  psNode
must not be on the list already.

### [`CIndexTreeDataOrderer::Put`]

Called by the tree after a key's data is put, for a new key (after New) and for one that had data
([`CIndexTree::PutReorderData`]).  The derived class says what it does to the order.

### [`CIndexTreeDataOrderer::Get`]

Called by the tree when a key's data is read ([`CIndexTree::GetReorderData`]): by its Get, by each step of its own
iteration and by its GetDataSize.  The derived class says what it does to the order.
[`CIndexTreeMemory::GetDataSize`] passes NULL for a key whose node has no data.

### [`CIndexTreeDataOrderer::Remove`]

Called by the tree before a key's data is removed, and by a tree on disk before a node with data is evicted
([`CIndexTree::RemoveReorderData`]).  Every derived class takes psNode off the list.

### [`CIndexTreeDataOrderer::HasKey`]

Called by the tree when a key is checked for and has data ([`CIndexTree::HasKeyReorderData`]).  The derived class
says what it does to the order.

### [`CIndexTreeDataOrderer::SetIndexTree`]

Sets the tree whose data is ordered.  It logs an error if it is given a tree while it already has one, and takes
the new one all the same.  [`CIndexTree::Init`] calls it.

### [`CIndexTreeDataOrderer::Empty`]

Forgets every node, without reading them.  [`CIndexTreeMemory::ReInit`] calls it when it has freed them.  The orderer
stays the tree's.

### [`CIndexTreeDataOrderer::StartIteration`]

Starts a walk at the first entry on the list, and hands back its key and data as Iterate does.

- Returns: false if the list is empty.

### [`CIndexTreeDataOrderer::Iterate`]

Moves the walk to the entry after the one psIter names, and hands back its key and data: the tree copies the key to
puiDestKey and the data to pvDestData ([`CIndexTree::GetNodeKey`], [`CIndexTree::GetNodeData`]).  At the end it sets
*piDataSize to 0 and leaves the key's size as it was.

- `psIter`: the walk, as StartIteration or the last Iterate left it.
- `puiDestKey`: where the key is copied to.
- `piKeySize`: where the key's whole length is put; may be NULL.
- `iDestKeySize`: how many bytes of key puiDestKey has room for.
- `pvDestData`: where the data is copied to.
- `piDataSize`: where the data's whole size is put; may be NULL.
- `iDestDataSize`: how many bytes of data pvDestData has room for.
- Returns: false when there are no more entries.

### [`CIndexTreeDataOrderer::GetFirstTreeNode`]

Returns the tree node whose data is first on the list, or NULL if the list is empty.  Nothing calls it.

### [`CIndexTreeDataOrderer::GetLastTreeNode`]

Returns the tree node whose data is last on the list, or NULL if the list is empty.
[`CIndexTreeEvictionStrategyDataOrderer::Run`] evicts that node.

### [`CIndexTreeDataOrderer::RemapNode`]

Mends the list after a node with data has moved in memory, taking its data head from psOldNode to psNewNode.  The
move copied the head's own links, so it points the entries before and after at psNewNode, or the list's first or
last if psOldNode was that ([`CLinkedList::RemapNode`]).  psOldNode is only compared, never read: its block may
have been freed.  Only [`CIndexTreeNodeMemory::RemapvDataLinks`] calls it; a tree on disk doesn't, which is the bug
the class's section tells of.

### [`CIndexTreeDataOrderer::IterateNode`]

Makes psNode the walk's entry and hands back its key and data, for StartIteration and Iterate.  With a NULL psNode,
the end of the list, it sets the walk's entry to NULL and *piDataSize to 0.

- `psNode`: the list entry to hand back, which is a data head, or NULL.
- Returns: false if psNode is NULL.
