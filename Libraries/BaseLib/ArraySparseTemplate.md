## [`SSparseNode`]

A node of a sparse array's tree: an index, with its element just after it.  [`__CArraySparseTemplate`] allocates a
node and its element as one piece of a [`CFreeList`], so the element's bytes start straight after the node's fields.
The nodes make a binary search tree ordered by iIndex: smaller indexes down the left, larger down the right.

### [`SSparseNode::iIndex`]

The element's position in the sparse array, which is the key the tree is ordered by.
[`__CArraySparseTemplate::AllocateNode`] sets it and nothing changes it.

### [`SSparseNode::iLeafDepth`]

Meant to be how many steps there are from this node down to the furthest leaf under it: 0 for a node with no children.
[`__CArraySparseTemplate::RecurseRebalance`] compares two children's to decide whether to rotate.
[`__CArraySparseTemplate::RecurseIncreaseDepths`] raises it when a node is added below, and
[`__CArraySparseTemplate::RecurseUpdateDepth`] works it out again after a rotation, wrongly in two ways said there, so
the value kept is often not the tree's.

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
[`CArraySparseTemplate`] passes sizeof(M), and is the class that is made.  Its users are TestBaseLib's test of it and
TestMicroprocessorLib's single step tests, which keep the bytes of memory an instruction touches in one of uint8, a
node for each byte.

Not done: an element can't be removed, and there is no count of the elements and no way to walk them.  A new element's
bytes are whatever was there.  Nothing checks that a node could be allocated.

Set balances the tree after it adds a node (RecurseRebalance), by rotations chosen from the depth each node keeps.  It
looks like an AVL tree and isn't one:

- A node is only ever rotated once, left or right.  The case that needs two rotations stays as it is: setting 10, 30
  and 20 leaves a chain of three.
- The depths kept go wrong after a rotation (RecurseUpdateDepth), so later choices are made from wrong depths.

The tree is always a correct search tree whatever its shape, so Set and Get find the right element; only its depth
suffers.  Measured with a test program: 100,000 indexes set in ascending order made a tree 21 levels deep and 95,193
random ones 24, where 17 would do; the depths kept were already wrong after seven ascending indexes.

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
belongs under; a new node is hung on that node's left or right, RecurseIncreaseDepths raises the depths above it and
RecurseRebalance rotates where they call for it.  A new element's bytes aren't cleared.

Set(iElementPos, pvData) does the same and then copies an element's worth of bytes from pvData into the element, over
what an element already there held.

- Returns: the element.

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

- Returns: the new node.

### [`__CArraySparseTemplate::RotateLeft`]

Puts psNode's right child where psNode is and makes psNode that child's left child; what was that child's left becomes
psNode's right.  It sets the parent pointers, replaces mpsRoot if psNode was the root, and then calls
RecurseUpdateDepth for psNode.  The indexes stay in order.

- Returns: the node now where psNode was; NULL, having changed nothing, if psNode has no right child.

### [`__CArraySparseTemplate::RotateRight`]

The mirror of RotateLeft: puts psNode's left child where psNode is and makes psNode that child's right child; what was
that child's right becomes psNode's left.

- Returns: the node now where psNode was; NULL, having changed nothing, if psNode has no left child.

### [`__CArraySparseTemplate::RecurseRebalance`]

Walks from psNode up to the root, rotating each node whose children's kept depths differ by two or more: RotateRight
when the left is the deeper, RotateLeft when the right is.  A missing child counts as -1.  After a rotation it goes on
from the parent of the node that took the rotated one's place.  It makes one rotation at a node and doesn't look at
that node again, so the shape that needs a second rotation the other way is left unbalanced.

### [`__CArraySparseTemplate::RecurseIncreaseDepths`]

Raises psNode's kept depth to iLeafDepth if it is less, then its parent's to one more, and so on up, stopping at the
first node that is already deep enough.  Set calls it with the node it has hung a new node on and a depth of 1.

### [`__CArraySparseTemplate::RecurseUpdateDepth`]

Works out psNode's depth again from its children's, one more than the deeper child's, and if that changes the value
kept, does the same for its parent.  RotateLeft and RotateRight call it for the node they moved down.  A NULL psNode
does nothing.

This is a bug, twice over:

- The depths are a [`size`], which is unsigned, and a missing child is given -1, which there is the largest value.  A
  node with one child and one missing comes out as 0, not as one more than its child's depth.  Only a node with two
  children or none comes out right.  RecurseRebalance does the same sum in an int and gets it right.
- It stops at the first node whose depth comes out as it was.  After a rotation that is often the node that moved up:
  it is now one level higher with the depth it had, so the nodes above it, whose depths were worked out from the node
  it replaced, are left one too deep.

## [`CArraySparseTemplate`]

A __CArraySparseTemplate whose elements are the size of M.  It is [`__CArraySparseTemplate`]`<M>` with an Init that
takes no size, and the class its users declare.

### [`CArraySparseTemplate::Init`]

Initialises the array with no elements, each element to be sizeof(M) bytes.  The size is passed as a uint16, so an M
of 64KB or more is given the wrong size.
