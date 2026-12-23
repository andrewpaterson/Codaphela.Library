## [`SDenseNode`]

A node of a dense array's tree: two children and the left one's element count.  [`__CArrayDenseTemplate`] keeps its
elements at the leaves of a binary tree of these.  Each of a node's two children is either another node or an element,
and two bits of iFlags say which.  The rest of iFlags counts the elements under the left child, which is all a walk
from the root needs to find the element at a position: it goes left when the position is less than the count, and
otherwise takes the count off the position and goes right.

The methods are written in the header without `inline`, so a program that includes [`ArrayDenseTemplate.h`] in two
source files defines each of them twice and doesn't link.  Only the array's test includes it.

### [`SDenseNode::iFlags`]

The count and the two kinds of child in one word.  The low 30 bits ([`DENSE_NODE_LEFT_COUNT_MASK`]) are how many
elements are under the left child.  [`DENSE_NODE_LEFT_ELEMENT`] is set when the left child is an element and clear
when it is a node, and [`DENSE_NODE_RIGHT_ELEMENT`] says the same of the right child.
[`__CArrayDenseTemplate::IncreaseLeftCounts`] and [`__CArrayDenseTemplate::DecreaseLeftCounts`] add and take one from
the whole word, which changes only the count.  Nothing checks that a count fits in 30 bits.

### [`SDenseNode::psParent`]

The node this one is a child of; NULL in the root.  [`__CArrayDenseTemplate::RemoveAt`] leaves it pointing at a node
that has been freed in some cases, which is a bug said there.

### [`SDenseNode::psLeftNode`]

The left child: a node, or an element's address cast to a node pointer when the left element flag is set.

### [`SDenseNode::psRightNode`]

The right child: a node, or an element's address when the right element flag is set.  It is NULL, with the flag set,
in the root of an array of one element.

### [`SDenseNode::Set`]

Sets iFlags whole: the left count and the two flags.  It doesn't touch the pointers.

### [`SDenseNode::GetLeftCount`]

How many elements are under the left child.

### [`SDenseNode::SetLeftCount`]

Replaces the count and keeps the two flags.

### [`SDenseNode::GetRight`]

Returns the right child, node or element: the caller asks IsRightElement which it is.

### [`SDenseNode::GetLeft`]

Returns the left child, node or element: the caller asks IsLeftElement which it is.

### [`SDenseNode::GetParentPointer`]

Returns the address of the parent's pointer to this node, its psLeftNode or its psRightNode, so that a rotation can
put another node there.

- Returns: that address; NULL if the node has no parent, or its parent points to it from neither side.

### [`SDenseNode::IsLeftElement`]

Whether the left child is an element rather than a node.

### [`SDenseNode::IsRightElement`]

Whether the right child is an element rather than a node.

### [`SDenseNode::SetRightElement`]

Sets or clears the flag that says the right child is an element.

### [`SDenseNode::SetLeftElement`]

Sets or clears the flag that says the left child is an element.

## [`__CArrayDenseTemplate`]

An array kept as a tree, so an insert moves no element; only its test uses it.  Elements are read, inserted and
removed by position as in an array, but each element is its own piece of a [`CFreeList`] and stays at its address
until it is removed.  The positions are kept by a binary tree of [`SDenseNode`] with the elements at its leaves, each
node counting the elements on its left; an array of n elements has n - 1 nodes, and one node when it has one element.

How it works:

- Get walks from the root by the left counts (Search) to the node that holds the element.
- InsertAt finds the element now at the position, puts a new node where that element was, with the new element and the
  old one as its two children, and adds one to the left count of every node above that it is on the left of.
- RemoveAt frees the element, puts the other child of the node that held it where that node was, and frees the node.
- Rebalance runs after every insert and removal.

Init is given the element's size, which need not be M's: M can be the start of a larger element.
[`CArrayDenseTemplate`] passes sizeof(M), and is the class the test makes.

What is wrong with it.  Nothing outside TestBaseLib's test of it uses the class, so none of this is reached by a
program:

- RemoveAt leaves a parent pointer aimed at a freed node when the node it removes has a node as its other child.
  Later calls then return the wrong elements, write to freed memory or never return.  The test's removals happen not
  to meet it.
- Rebalance doesn't keep the tree balanced cheaply.  For a node of two or more elements one of its two tests is always
  true, so it rotates at every node it reaches and goes on down both sides wherever the rotation could be made.
  Measured with a test program (g++, optimised): after 16,000 appends the tree was 30 levels deep, where 14 would do,
  and those appends took nearly five times as long as 8,000 did.
- RemoveRange never returns when its range is empty.
- Rebalance and TestStructure read through a NULL root when the array is empty.
- Kill leaves mpsRoot pointing at freed memory; Init clears it.

Not done: there is no search by value, no sort and no writing or reading.  RotateLeft, RotateRight, the Rebalance
functions and the left count functions are public though only the class calls them.

### [`__CArrayDenseTemplate::mcDenseNodes`]

The tree's nodes, each an [`SDenseNode`].

### [`__CArrayDenseTemplate::mcElementNodes`]

The elements, each the size Init was given.  An element stays where it is from the insert that makes it to the removal
that frees it.

### [`__CArrayDenseTemplate::mpsRoot`]

The tree's top node; NULL while the array is empty.  A rotation at the root replaces it.

### [`__CArrayDenseTemplate::miUsedElements`]

How many elements the array has.  PrivateAddElement adds one and PrivateRemoveElement takes one off.

### [`__CArrayDenseTemplate::miUsedNodes`]

How many tree nodes there are.  PrivateAddNode adds one and PrivateRemoveNode takes one off.

### [`__CArrayDenseTemplate::Init`]

Initialises the two free lists and makes the array empty.

- `iElementSize`: how many bytes an element has.

### [`__CArrayDenseTemplate::Kill`]

Frees every element and every node and sets the two counts to 0.  It doesn't clear mpsRoot.

### [`__CArrayDenseTemplate::Add`]

Add() inserts a new element after the last one (InsertAt at the count) and returns it; its bytes are whatever was
there.  Add(pvData) does the same and copies an element's worth of bytes from pvData into it.

- Returns: the new element.

### [`__CArrayDenseTemplate::AddGetIndex`]

Adds an element at the end, as Add() does, and sets *piPos to its position.

- Returns: the new element.

### [`__CArrayDenseTemplate::Set`]

Copies pvData's bytes over the element at iElementPos, as SafeSet does, without saying whether there was one.

### [`__CArrayDenseTemplate::SafeSet`]

Copies an element's worth of bytes from pvData over the element at iElementPos.

- Returns: false, having copied nothing, if iElementPos is the count or more.

### [`__CArrayDenseTemplate::InsertAt`]

InsertAt(iElementPos) makes a new element at that position; the element that was there and those after it are then one
position later, though none of them moves in memory.  iElementPos may be the count, which adds at the end.

- The first element makes the root, with the element on its left and a NULL right child marked as an element.
- The second goes into the root's right child, or into its left with the first moved to the right.
- From the third on, Search finds the node and side that hold the element now at the position (the last element, when
  adding at the end).  A new node takes that child's place, holding the new element and the old one in their order,
  and IncreaseLeftCounts adds the new element to the counts above.

Then it calls Rebalance.  The new element's bytes are whatever was there.

InsertAt(pvData, iElementPos) does the same and copies pvData's bytes into the element.  It doesn't check that there
is one: with a position past the end it copies to NULL.

- Returns: the new element; NULL, from InsertAt(iElementPos), if the position is more than the count.

### [`__CArrayDenseTemplate::RemoveAt`]

Removes the element at iElementPos and frees it; the elements after it are then one position earlier.  A position that
is the count or more does nothing.

With two or more elements left, DecreaseLeftCounts takes the element out of the counts above, the other child of the
node that held it is put where that node was (in its parent, or as the root), and the node is freed.  With one left,
the root keeps it as its left child.  With none left, the root is freed and mpsRoot is NULL.  Then, unless the array
is empty, it calls Rebalance.

This is a bug: when the child that is moved up is a node, its psParent isn't changed.  It still points to the node
just freed, and when that was the root the new root has a parent.  Rebalance's rotations and the left count functions
follow psParent, so they read and write a node that is back in the free list, or one the next insert has been given.
Measured: after three appends and RemoveAt(0) the next Add never returns; after five appends and RemoveAt(0) Get
returns the wrong elements; of the single removals from arrays of 3 to 9 appended elements, 5 of 42 went wrong.  The
test's removals miss it.  It writes to freed memory, but only the test uses the class.

### [`__CArrayDenseTemplate::RemoveRange`]

Removes the elements from iStartPos up to, not including, iEndPos, one RemoveAt each, from the highest down.  An
iEndPos of 0 does nothing.

This is a bug: if iStartPos equals iEndPos, or is more, the loop's test for iStartPos is never met on the way down.
It removes every element below iEndPos and then goes on counting down through every value of the position's type.
Measured: RemoveRange(3, 3) didn't return.  Nothing calls it.

### [`__CArrayDenseTemplate::RemoveTail`]

Removes the last element.  On an empty array it does nothing.

### [`__CArrayDenseTemplate::Get`]

Returns the element at iElementPos, as SafeGet does.

### [`__CArrayDenseTemplate::SafeGet`]

Returns the element at iElementPos, found by a walk from the root (Search).

- Returns: the element; NULL if iElementPos is the count or more.

### [`__CArrayDenseTemplate::NumUsedElements`]

How many elements the array has.

### [`__CArrayDenseTemplate::NumUsedNodes`]

How many tree nodes there are: one less than the elements, and one for a single element.

### [`__CArrayDenseTemplate::RotateLeft`]

Puts psNode's right child, a node, where psNode is, and makes psNode that node's left child; what was that node's left
child becomes psNode's right.  It sets the three parent pointers and the element flags, replaces mpsRoot if psNode was
the root, and adds psNode's left count to the count of the node that moved up.  The elements' order doesn't change.

- Returns: the node now where psNode was; NULL, having changed nothing, if psNode's right child is an element.

### [`__CArrayDenseTemplate::RotateRight`]

The mirror of RotateLeft: puts psNode's left child, a node, where psNode is, and makes psNode that node's right child;
what was that node's right child becomes psNode's left.  It takes the count of the node that moved up off psNode's
left count.

- Returns: the node now where psNode was; NULL, having changed nothing, if psNode's left child is an element.

### [`__CArrayDenseTemplate::Rebalance`]

Rebalances the whole tree: RecurseRebalance from the root, with the array's count.  InsertAt and RemoveAt call it
after every change.  Called on an empty array it reads through a NULL root.

### [`__CArrayDenseTemplate::RecurseRebalance`]

Rotates psNode one way or the other and then rebalances what is under the node that took its place.  If fewer than
half of its elements are on the left it calls RotateLeft; otherwise, if more than a quarter are, RotateRight.  With
two or more elements one of the two is always true, so it never leaves a node alone for being balanced: it only stops
going down where the rotation can't be made because the child on that side is an element.

- `iNumElements`: how many elements are under psNode.

### [`__CArrayDenseTemplate::RecurseRebalanceChildren`]

Calls RecurseRebalance for each child of psNode that is a node, with the number of elements under it: the left count
for the left child, the rest of iNumElements for the right.  A NULL psNode, which a rotation that couldn't be made
returns, does nothing.

### [`__CArrayDenseTemplate::IncreaseLeftCounts`]

Adds one element to the counts above psNode: it walks from psNode to the root and adds one to the left count of each
node it reaches from that node's left child.  InsertAt calls it with the node it has just made.

### [`__CArrayDenseTemplate::DecreaseLeftCounts`]

Takes one element off the counts above psNode, by the same walk as IncreaseLeftCounts.  RemoveAt calls it with the
node it is about to free.

### [`__CArrayDenseTemplate::TestGetRoot`]

Returns the root node, for the test to look at the tree's shape.

### [`__CArrayDenseTemplate::TestStructure`]

Whether the tree's parent pointers and child pointers agree, for the test: RecurseTestStructure1 and then
RecurseTestStructure2 from the root.  It reads through a NULL root when the array is empty.

### [`__CArrayDenseTemplate::Search`]

Finds the node that holds the element at iElementPos, walking down from the root by the left counts.

- `iElementPos`: a position, or the count, which finds the last element.
- `ppsNode`: is given the node; NULL if the array is empty.
- `pbLeft`: is given whether the element is the node's left child.
- `pbInsertionLeft`: is set only when the element is the node's right child: true if iElementPos is that element's
  position, so a new one goes before it, and false if iElementPos is the count, so a new one goes after it.

### [`__CArrayDenseTemplate::PrivateAddNode`]

Takes a node from mcDenseNodes and counts it.  It sets none of the node's fields.

### [`__CArrayDenseTemplate::PrivateAddElement`]

Takes an element from mcElementNodes and counts it.

### [`__CArrayDenseTemplate::PrivateRemoveElement`]

Gives psElement back to mcElementNodes, and takes one off the count if it was one of its elements.

### [`__CArrayDenseTemplate::PrivateRemoveNode`]

Gives psNode back to mcDenseNodes, and takes one off the count if it was one of its nodes.

### [`__CArrayDenseTemplate::Dump`]

Prints the tree, a line for each node and element, between lines of `>` and `<`.  It is protected and nothing calls
it: it is for debugging.

### [`__CArrayDenseTemplate::RecurseDump`]

Appends a node's line to psz, "L" or "R" for the side it is on, two spaces of indent for each level and its left count
in brackets, and then its two children's lines, each by RecurseDump or RecurseDumpElement.

### [`__CArrayDenseTemplate::RecurseDumpElement`]

Appends an element's line to psz: its side, its indent, and the first word of its bytes as a number between asterisks,
or `*void*` for a NULL element.  It reads a [`size`] from the element whatever the element's size is, so it reads past
the end of a smaller one.

### [`__CArrayDenseTemplate::RecurseTestStructure1`]

Whether each child node under psNode has psNode as its parent, all the way down.  It returns true as soon as it meets
a left child that is an element, without looking at the right child, so it doesn't check every node.

### [`__CArrayDenseTemplate::RecurseTestStructure2`]

Whether psNode, and every node under it, is the left or right child of the node its psParent names.

## [`CArrayDenseTemplate`]

A __CArrayDenseTemplate whose elements are the size of M.  It is [`__CArrayDenseTemplate`]`<M>` with an Init that
takes no size.  TestBaseLib's test of the dense array is its only user.

### [`CArrayDenseTemplate::Init`]

Initialises the array empty, for elements of sizeof(M) bytes.
