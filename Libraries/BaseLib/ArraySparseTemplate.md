## [`SSparseNode`]

A node of a sparse array's tree: an index, with its element just after it.  [`__CArraySparseTemplate`] allocates a
node and its element as one piece of a [`CFreeList`], so the element's bytes start straight after the node's fields.
The nodes make a binary search tree ordered by iIndex: smaller indexes down the left, larger down the right.

### [`SSparseNode::iIndex`]

The element's position in the sparse array, which is the key the tree is ordered by.
[`__CArraySparseTemplate::AllocateNode`] sets it and nothing changes it.

### [`SSparseNode::iLeafDepth`]

How many steps there are from this node down to the furthest leaf under it: 0 for a node with no children.
[`__CArraySparseTemplate::Rebalance`] compares two children's to decide whether to rotate, and
[`__CArraySparseTemplate::UpdateDepth`] works it out from the children's.

### [`SSparseNode::psParent`]

The node this one is a child of; NULL in the root.

### [`SSparseNode::psLeft`]

The child whose indexes are all smaller than this node's, or NULL.

### [`SSparseNode::psRight`]

The child whose indexes are all larger than this node's, or NULL.

### [`SSparseNode::GetParentPointer`]

Returns the address of the parent's pointer to this node, its psLeft or its psRight, so that a rotation can put
another node there.

- Returns: that address; NULL if the node has no parent, or its parent points to it from neither side.

## [`__CArraySparseTemplate`]

Elements found by index, kept as a search tree: only set indexes take memory.  An index can be any [`size`]; Set makes
the element at an index the first time it is asked for, and Get returns it, or NULL for an index never set.  Each
element is an [`SSparseNode`] with the element's bytes after it, a piece of one [`CFreeList`], so an element stays at
its address until Kill.

Init is given the element's size, which need not be M's: M can be the start of a larger element.
[`CArraySparseTemplate`] passes sizeof(M), and is the class that is made.  It is for a large space of which little is
touched: MicroprocessorLib's simulated SDRAM and SD card keep in one only the rows or the sectors written to, and its
single step tests the bytes of memory an instruction touches.

Not done: an element can't be removed, and there is no count of the elements and no way to walk them.  A new element's
bytes are whatever was there.  Nothing checks that a node could be allocated.

Set balances the tree after it adds a node (Rebalance).  It is an AVL tree: the depths of a node's two sides never
differ by more than one, so a search takes a few steps however the indexes came.  100,000 indexes set in ascending
order make a tree 16 steps deep, the least there can be, and 100,000 random ones 19.

Search, Dump and RecurseDump are public though only the class and debugging want them.

### [`__CArraySparseTemplate::mcNodes`]

The nodes, each an [`SSparseNode`] followed by an element's bytes.  Init initialises it, AllocateNode takes nodes from
it, and Kill frees it with every node.

### [`__CArraySparseTemplate::miElementSize`]

How many bytes an element has, as Init was given.  Set(iElementPos, pvData) copies this many.

### [`__CArraySparseTemplate::mpsRoot`]

The tree's top node; NULL until the first Set.  A rotation at the root replaces it.  Kill doesn't clear it; Init does.

### [`__CArraySparseTemplate::Init`]

Initialises the array with no elements.

- `uiElementSize`: how many bytes an element has: a uint16, so less than 64KB.

### [`__CArraySparseTemplate::Kill`]

Frees every node and its element.  It leaves mpsRoot pointing at the freed root, so the array must be initialised
again before it is used.

### [`__CArraySparseTemplate::Set`]

Set(iElementPos) returns the element at that index, making it if the index was never set.  For an empty array the new
node is the root.  Otherwise Search finds the node with the index, which is returned as it is, or the node the index
belongs under; a new node is hung on that node's left or right, and Rebalance puts the depths above it right and
rotates where they call for it.  A new element's bytes aren't cleared.

Set(iElementPos, pvData) does the same and then copies an element's worth of bytes from pvData into the element, over
what an element already there held.

- Returns: the element; NULL if the index was never set and there was no memory to make it.

### [`__CArraySparseTemplate::Search`]

Walks down from the root comparing iElementPos with each node's index, left for smaller and right for larger.

- Returns: the node with that index; if there is none, the last node on the way, which is the one a node for the index
  would hang from; NULL if the array is empty.

### [`__CArraySparseTemplate::Get`]

Returns the element at iElementPos without making one.

- Returns: the element; NULL if the index was never set.

### [`__CArraySparseTemplate::Dump`]

Prints the tree, a line for each node, between lines of `>` and `<`.  Nothing calls it: it is for debugging.

### [`__CArraySparseTemplate::RecurseDump`]

Appends psNode's line to psz, "L" or "R" for the side it is on, two spaces of indent for each level, its index in
brackets and the depth it keeps, and then the lines of its left and right children.  A NULL psNode appends nothing.

### [`__CArraySparseTemplate::TestGetRoot`]

Returns the root node, for a test to look at the tree's shape.

### [`__CArraySparseTemplate::AllocateNode`]

Takes a node from mcNodes and sets its fields: no children, the parent and index given, and a depth of 0.  It doesn't
make the parent point to it; Set does.

- Returns: the new node; NULL if there was no memory for it.

### [`__CArraySparseTemplate::RotateLeft`]

Puts psNode's right child where psNode is and makes psNode that child's left child; what was that child's left becomes
psNode's right.  It sets the parent pointers, replaces mpsRoot if psNode was the root, and then works out the depth of
psNode and of the node above it (UpdateDepth).  The indexes stay in order.

- Returns: the node now where psNode was; NULL, having changed nothing, if psNode has no right child.

### [`__CArraySparseTemplate::RotateRight`]

The mirror of RotateLeft: puts psNode's left child where psNode is and makes psNode that child's right child; what was
that child's right becomes psNode's left.

- Returns: the node now where psNode was; NULL, having changed nothing, if psNode has no left child.

### [`__CArraySparseTemplate::Rebalance`]

Puts the tree right after a node was added under psNode.  From psNode up to the root it works out each node's depth
from its children's (UpdateDepth) and rotates a node whose two sides differ by two: right when the left is the deeper,
left when the right is.  When the deeper child is itself deeper on its inner side, that child is rotated outward
first, as one rotation would only move the depth across.

### [`__CArraySparseTemplate::GetDepth`]

Returns psNode's depth ([`SSparseNode::iLeafDepth`]), or -1 for NULL, so that a missing child is one less than a leaf.

### [`__CArraySparseTemplate::UpdateDepth`]

Sets psNode's depth to one more than its deeper child's, which makes it 0 for a leaf.  The children's depths must be
right already.

## [`CArraySparseTemplate`]

A __CArraySparseTemplate whose elements are the size of M.  It is [`__CArraySparseTemplate`]`<M>` with an Init that
takes no size, and the class its users declare.

### [`CArraySparseTemplate::Init`]

Initialises the array with no elements, each element to be sizeof(M) bytes.  The size is passed as a uint16, so an M
of 64KB or more is given the wrong size.
