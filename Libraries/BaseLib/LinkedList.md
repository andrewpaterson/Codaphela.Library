## [`SLLNode`]

The two links a node of a CLinkedList starts with.  A struct that is to be linked into a [`CLinkedList`] starts with
one, or holds one where its owner can find it: the list reads and writes only these two pointers, and never anything
after them.

### [`SLLNode::psNext`]

The node after this one, or NULL for the last.  The list sets it when the node is linked in; unlinking leaves it as
it was.

### [`SLLNode::psPrev`]

The node before this one, or NULL for the first.  The list sets it when the node is linked in; unlinking leaves it as
it was.

## [`CLinkedList`]

A doubly linked list of nodes its caller allocates; it allocates nothing.  Each node is an [`SLLNode`], usually the
start of a larger struct.  The list keeps only its first and last node: no count, so [`CLinkedList::NumElements`],
[`CLinkedList::Get`] and [`CLinkedList::IndexOf`] each walk it from the head.

It is seldom the list to use directly.  A list that allocates its elements is a [`CBaseLinkedListBlock`]:
[`CLinkedListTemplate`] for one type, [`CLinkedListBlock`] for elements of any size (the Collection Choice page).  Each
of those holds a CLinkedList ([`CBaseLinkedListBlock::mcList`]) and links the header in front of each element it
allocates.

Two classes link their own nodes with one.  [`CMemoryManager`] links its blocks of memory.  [`CIndexTreeDataOrderer`]
links an index tree's data nodes, each [`CIndexTreeDataNode`] holding its SLLNode: a new one goes first,
[`CAccessDataOrderer`] moves one to the front when it is read or written, and [`CModificationDataOrderer`] when it is
written.  When [`CIndexTreeNodeMemory`] reallocates a tree node, its data node moves with it, and
[`CIndexTreeDataOrderer::RemapNode`] calls [`CLinkedList::RemapNode`] to point the list at the copy.

Nothing checks that a node given to a member is in this list, or isn't in another.  Removing a node that isn't in the
list corrupts it: [`CLinkedList::Remove`] trusts the node's links.  The sorts take an offset from each node to the
value they compare, since the list knows nothing past the SLLNode.

### [`CLinkedList::mpsHead`]

The first node, or NULL when the list is empty.

### [`CLinkedList::mpsTail`]

The last node, or NULL when the list is empty.

### [`CLinkedList::Init`]

Initialises the list empty.

### [`CLinkedList::Kill`]

Empties the list, setting its head and tail to NULL.  It frees nothing and leaves the nodes' links as they were: the
nodes are the caller's.  [`CBaseLinkedListBlock::Kill`] frees its elements before calling it.

### [`CLinkedList::InsertAfterTail`]

Links psNewNode in as the last node, setting its links.  It does nothing if psNewNode is NULL.  psNewNode must not be
in a list: its old links are overwritten, and its old neighbours still point at it.

### [`CLinkedList::InsertBeforeHead`]

Links psNewNode in as the first node, setting its links.  It does nothing if psNewNode is NULL.

### [`CLinkedList::InsertBeforeNode`]

Links psNewNode in just before psExistingNode, which must be in this list.  It does nothing if either is NULL.

### [`CLinkedList::InsertAfterNode`]

Links psNewNode in just after psExistingNode, which must be in this list.  It does nothing if either is NULL.
[`CMemoryManager::AllocateNodeInUnused`] splits an unused block with it.

### [`CLinkedList::GetHead`]

Returns the first node, or NULL when the list is empty.

### [`CLinkedList::GetTail`]

Returns the last node, or NULL when the list is empty.

### [`CLinkedList::GetNext`]

Returns the node after psExistingNode, or NULL if it is the last.  It reads psExistingNode's link, so
psExistingNode must not be NULL.

### [`CLinkedList::GetPrev`]

Returns the node before psExistingNode, or NULL if it is the first.  psExistingNode must not be NULL.

### [`CLinkedList::RemoveTail`]

Unlinks the last node; nothing if the list is empty.  It frees nothing.

### [`CLinkedList::Remove`]

Unlinks psNode: its neighbours, or the head and tail, are pointed past it.  It does nothing for NULL, frees nothing,
and leaves psNode's own links as they were.  It doesn't check that psNode is in this list.  A node that isn't is
still taken at its word: one whose links are both NULL sets the head and tail to NULL, losing the whole list.
SafeRemove checks first.

### [`CLinkedList::SafeRemove`]

Unlinks psNode as Remove does, but only if it is in this list, found by walking from the head.

- Returns: whether psNode was in the list.

### [`CLinkedList::MoveToHead`]

Unlinks psNode and links it in again as the first node.  psNode must be in this list.

### [`CLinkedList::MoveToTTail`]

Unlinks psNode and links it in again as the last node.  psNode must be in this list.  The name's double T is in the
code.

### [`CLinkedList::RemapNode`]

Points psNewNode's neighbours, and the head or tail, at psNewNode in place of psOldNode.  psNewNode is a copy of
psOldNode, links included, at a new address; psOldNode may already be freed, since only its address is compared.
[`CIndexTreeDataOrderer::RemapNode`] calls it when a data node has moved with its reallocated tree node.

### [`CLinkedList::NumElements`]

How many nodes are in the list, counted by walking it from the head each call.

### [`CLinkedList::Get`]

Returns the node at iNum, 0 being the head, walking from the head; NULL past the end.

### [`CLinkedList::IndexOf`]

Finds psExistingNode by walking from the head.

- Returns: its position, 0 being the head; ARRAY_ELEMENT_NOT_FOUND (MAX_SIZE) if it isn't in the list, or is NULL.

### [`CLinkedList::IsInList`]

Whether psNode is in the list, found by walking from the head (IndexOf).

### [`CLinkedList::BubbleSort`]

Sorts the list with a bubble sort, moving links, never nodes: a pointer to a node stays good.  Nodes that compare
equal keep their order.  It makes passes until one swaps nothing, so it costs up to n² compares.

- `fCompare`: compares two values as `#!text qsort`'s function does; a node is moved after the next when it returns
  more than 0.
- `iOffset`: how far after each node's start the value fCompare is given is: [`CBaseLinkedListBlock::BubbleSort`]
  passes its header size, so fCompare gets the elements' data.

### [`CLinkedList::Swap`]

Exchanges the places of psNode1 and psNode2 in the list, whether or not they are next to each other, relinking them,
their neighbours and the head and tail.  It does nothing if either is NULL or they are the same node.  Both must be in
this list.

### [`CLinkedList::InsertIntoSorted`]

Links psNode in before the first node that fCompare says is greater than it, or last if none is: after the nodes
equal to it, so a list kept this way stays in the order nodes were added among equals.  It walks from the head.

- `fCompare`: called with psNode's value first, then a node's.
- `iOffset`: how far after each node's start the value compared is, as for BubbleSort.

### [`CLinkedList::SetNextOf`]

Makes psNext the node after psNode, or the list's first when psNode is NULL.  It sets that one pointer only: psNext's
own is the caller's to set.  Swap calls it.

### [`CLinkedList::SetPrevOf`]

Makes psPrev the node before psNode, or the list's last when psNode is NULL.  It sets that one pointer only: psPrev's
own is the caller's to set.  Swap calls it.
