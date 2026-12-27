## [`SRedBlackNode`]

A node of a [`CRedBlackTree`]: its links and colour, its element just after it.  The tree allocates a node and its
element as one block from its free list, so the element starts sizeof(SRedBlackNode) bytes after the node, and
[`CRedBlackTree::GetData`] and [`CRedBlackTree::GetNode`] step between them.  The walking functions here follow the
links only; they compare no keys.

### [`SRedBlackNode::psParent`]

The node above this one; NULL for the root.

### [`SRedBlackNode::psLeft`]

The child whose keys are all smaller than this node's; NULL if there is none.

### [`SRedBlackNode::psRight`]

The child whose keys are all larger than this node's; NULL if there is none.

### [`SRedBlackNode::iColour`]

The node's colour, [`RED_BLACK_RED`] or [`RED_BLACK_BLACK`].  A NULL child counts as black.

### [`SRedBlackNode::GetNext`]

Returns the node with the next larger key: the leftmost node under the right child if there is one, else the first
node above whose left subtree this node is in.

- Returns: NULL if this node has the largest key.

### [`SRedBlackNode::GetPrevious`]

Returns the node with the next smaller key: the rightmost node under the left child if there is one, else the first
node above whose right subtree this node is in.

- Returns: NULL if this node has the smallest key.

### [`SRedBlackNode::GetLeftmost`]

Returns the node with the smallest key under this one, this node included, by following left children down.

### [`SRedBlackNode::GetRightmost`]

Returns the node with the largest key under this one, this node included, by following right children down.

## [`SRedBlackTreeIterator`]

Where a walk of a [`CRedBlackTree`] is, and the key it stops after.  [`CRedBlackTree::StartIteration`] fills it in and
[`CRedBlackTree::Iterate`] moves it on.  It holds a pointer to the current node, not a copy of anything, so the walk
sees the tree as it is at each step.

### [`SRedBlackTreeIterator::psCurrent`]

The node the walk is at; NULL when there is nothing left.

### [`SRedBlackTreeIterator::pvEndKey`]

The caller's key the walk stops after, or NULL to run to the last element.  It is a pointer to the caller's key, not
a copy, so the key must outlive the walk.

## [`CRedBlackTree`]

A red-black tree of fixed size elements, smallest key first.  It is a port of Logicim's RedBlackTree.  Each element
holds its own key, at a fixed offset in it (where Logicim asks the element for its key, TreeItem.getTreeKey), and a
compare function given to Init compares two keys.  Keys are unique: [`CRedBlackTree::Add`] refuses a key that is
there.  A look-up, an add and a remove each walk one path from the root, so they cost O(log n) compares.

Elements are copied into the tree with `#!text memcpy`, each into a node of its own taken from a [`CFreeList`], and
stay at the same address until they are removed.  Rebalancing and removing relink nodes; they never move an element
from one node to another.  So a pointer the tree returns stays good while other elements are added and removed.  The
tree calls nothing on an element: no constructor when it is copied in, nothing when it is removed or the tree is
killed.  An element that owns memory is initialised before it is added and killed before it is removed.

A walk ([`CRedBlackTree::StartIteration`], [`CRedBlackTree::Iterate`]) keeps only the current node and finds the next
from the links as they are at each step.  Removing an element other than the current one doesn't disturb it, and an
element added after the current one is reached if it is in range.  Removing the current element leaves the walk
pointing at a freed node: take the next one first.

[`CTimeline`] keeps one, a [`CRedBlackTreeTemplate`] of [`CSimultaneousEvents`] keyed by their time
([`CSimultaneousEvents::GetTimeOffset`], [`CompareLong`]).  [`CTimeline::AddEvent`] gets the
events at a time or adds a new set, [`CTimeline::RunToTime`] takes the earliest with GetFirst, and
[`CTimeline::RemoveSimultaneousEvents`] kills a set and then removes it with RemoveElement.  [`CTimeline::Kill`]
walks the tree killing each set before killing the tree.  [`CLogFile`] keeps another ([`CLogFile::mcWrites`]), its
writes by position: GetOnOrBefore and GetNext find the ones in a range of the file.  HCP65's compiler tests also compile it for the 65C64
and the W65C816 (RedBlackTreeProject).

It has no reading or writing, no copy, and no duplicate keys.  The functions that take an element
([`CRedBlackTree::GetNext`], [`CRedBlackTree::GetPrevious`], [`CRedBlackTree::RemoveElement`]) check nothing: the
element must be one the tree returned and still holds, and NULL crashes.

### [`CRedBlackTree::mcNodes`]

Where the nodes are allocated: a [`CFreeList`] whose elements are a node and an element together, 8 byte aligned.

### [`CRedBlackTree::mpsRoot`]

The root node; NULL when the tree is empty.

### [`CRedBlackTree::mfCompare`]

The function comparing two keys.  It returns less than, equal to or more than 0, as `#!text memcmp` does.  A look-up
passes the key being looked for (Add the key of the element being added) first and a node's key second, but a walk
passes its end key second, so the function must take either way round.

### [`CRedBlackTree::miKeyOffset`]

Where the key is in an element, in bytes from its start.

### [`CRedBlackTree::miElementSize`]

How many bytes an element is: what Add and Put copy.

### [`CRedBlackTree::miNumElements`]

How many elements the tree holds.

### [`CRedBlackTree::Init`]

Initialises the tree empty, for elements of iElementSize bytes whose keys are at iKeyOffset and compared by
fCompare.

- `iElementSize`: the bytes of an element, copied into the tree as they are.
- `iKeyOffset`: where the key is in an element, in bytes from its start.
- `fCompare`: compares two keys, the caller's key first or second (mfCompare).

### [`CRedBlackTree::Kill`]

Frees every node, and the elements in them, at once.  It calls nothing on the elements; [`CTimeline::Kill`] kills
each of its own first.

### [`CRedBlackTree::Add`]

Copies pvElement into a new node, puts the node in order by the key inside it, and rebalances the tree
(FixAfterAdd).

- `pvElement`: the element to copy; its key is at the tree's key offset.
- Returns: the copy in the tree; NULL, and nothing copied, if an element with that key is already there or there is no
  memory for the node.

### [`CRedBlackTree::Put`]

Copies pvElement over the element with the same key if there is one, else adds it as Add does.

- Returns: the copy in the tree, or NULL if there is no memory for a new one.

### [`CRedBlackTree::GetOrAdd`]

Finds the element with pvElement's key, or if there is none copies pvElement into the tree as Add does.  It walks the
tree once, where a Get and then an Add walk it twice.

- `pvElement`: the element to copy if its key isn't in the tree; it is not copied over one that is.
- Returns: the element that was there, or the new copy; NULL if there is no memory for a new one.

### [`CRedBlackTree::Get`]

Finds the element whose key equals pvKey.

- Returns: the element, or NULL if no key equals it.

### [`CRedBlackTree::GetOnOrBefore`]

Finds the element with the largest key not greater than pvKey.

- Returns: the element, or NULL if every key is greater.

### [`CRedBlackTree::GetOnOrAfter`]

Finds the element with the smallest key not less than pvKey.

- Returns: the element, or NULL if every key is smaller.

### [`CRedBlackTree::GetFirst`]

Returns the element with the smallest key, or NULL if the tree is empty.

### [`CRedBlackTree::GetLast`]

Returns the element with the largest key, or NULL if the tree is empty.

### [`CRedBlackTree::GetNext`]

Returns the element with the next larger key after pvElement's, or NULL after the last.  pvElement must be in the
tree: NULL crashes.

### [`CRedBlackTree::GetPrevious`]

Returns the element with the next smaller key before pvElement's, or NULL before the first.  pvElement must be in the
tree: NULL crashes.

### [`CRedBlackTree::Contains`]

Whether an element's key equals pvKey.

### [`CRedBlackTree::Remove`]

Removes the element whose key equals pvKey, as RemoveElement does.

- Returns: false if no key equals it.

### [`CRedBlackTree::RemoveElement`]

Takes pvElement's node out of the tree, rebalances it, and returns the node to the free list.  If the node has two
children, the next node in order is relinked into its place: no element moves.  pvElement must be in the tree: NULL
crashes.

### [`CRedBlackTree::RemoveAll`]

Empties the tree: frees the free list and initialises it again for the same element size.  The key offset and
compare function are kept.  It calls nothing on the elements.

### [`CRedBlackTree::NumElements`]

How many elements the tree holds.

### [`CRedBlackTree::IsEmpty`]

Whether the tree holds no element.

### [`CRedBlackTree::StartIteration(SRedBlackTreeIterator*)`]

Starts a walk of every element, smallest key first, with no end key.

- Returns: the first element, or NULL if the tree is empty.

### [`CRedBlackTree::StartIteration(SRedBlackTreeIterator*, void*, void*)`]

Starts a walk of the elements whose keys are from pvStartKey to pvEndKey, both included.

- `psIter`: the walk, filled in here.
- `pvStartKey`: the walk starts at the smallest key not less than it; NULL for the first element.
- `pvEndKey`: the walk stops after the largest key not greater than it; NULL to run to the last element.  The walk
  keeps the pointer, so the key must outlive it.
- Returns: the first element in range, or NULL if there is none.

### [`CRedBlackTree::Iterate`]

Moves the walk on to the element with the next larger key, found from the tree's links as they are now.

- Returns: that element, or NULL past the last or past the end key.

### [`CRedBlackTree::IsValid`]

Whether the tree keeps its rules: the root has no parent and is black, the keys grow strictly from first to last,
every node's colour is red or black and its children point back at it, no red node has a red child, every path down
has as many black nodes, and the count of nodes is miNumElements.  [`CTimeline::IsValid`] and the tests call it.

### [`CRedBlackTree::TestGetRoot`]

Returns the root node, or NULL if the tree is empty.  It is for tests.

### [`CRedBlackTree::PrivateAdd`]

Walks down from the root for pvElement's key.  If the key isn't there it copies pvElement into a new node where the
walk ended and rebalances the tree (FixAfterAdd).

- `bGetExisting`: whether an element that already has the key is returned (GetOrAdd) or NULL is (Add).
- Returns: the copy, or what bGetExisting says; NULL if there is no memory for the node.

### [`CRedBlackTree::FindNode`]

Finds the node whose key equals pvKey, walking down from the root.

- Returns: the node, or NULL if no key equals it.

### [`CRedBlackTree::FindNodeOnOrBefore`]

Finds the node with the largest key not greater than pvKey: an equal key, else the last node it went right from.

- Returns: the node, or NULL if every key is greater.

### [`CRedBlackTree::FindNodeOnOrAfter`]

Finds the node with the smallest key not less than pvKey: an equal key, else the last node it went left from.

- Returns: the node, or NULL if every key is smaller.

### [`CRedBlackTree::InRange`]

Checks psNode against the walk's end key.

- Returns: psNode, or NULL if its key is greater than the end key.  NULL stays NULL.

### [`CRedBlackTree::GetKey`]

Returns the key of psNode's element: the element's start plus the key offset.

### [`CRedBlackTree::GetData`]

Returns psNode's element, just after the node; NULL for NULL.

### [`CRedBlackTree::GetNode`]

Returns the node an element is in, just before it; NULL for NULL.

### [`CRedBlackTree::FixAfterAdd`]

Colours a newly added node: black if it is the root, else red, and if its parent is red too, mends the two reds with
FixDoubleRed.

### [`CRedBlackTree::FixDoubleRed`]

Mends a red child under a red parent.  If the parent is the root it makes the parent black.  Otherwise it takes the
child, the parent and the grandparent, orders them by key, puts the middle one where the grandparent was with the
other two as its children (their four subtrees hung under them in order), and colours the middle one red and the other
two black.  The middle one is made black if it is now the root, and mended again if its own parent is red.  It
restructures this way, as Logicim's does, whether the uncle is red or black, where the textbook algorithm only
recolours a red uncle; the number of black nodes on each path is kept either way.

### [`CRedBlackTree::RemoveNode`]

Takes psNode out of the tree, frees it to the free list, and counts one element less.  A node with at most one child
is replaced by that child.  A node with two is replaced by the next node in order, which is first unlinked from where
it was and takes psNode's children and colour.  If the node unlinked was black, FixAfterRemove mends the tree from
where it was.

### [`CRedBlackTree::FixAfterRemove`]

Mends the tree after a black node was unlinked, from psNode, the child that took its place, up.  It recolours and
rotates around psNode's sibling until the missing black is made up, then makes psNode black.

- `psNode`: the child that took the unlinked node's place; it may be NULL.
- `psParent`: psNode's parent, given because psNode may be NULL.

### [`CRedBlackTree::Replace`]

Puts psReplacement where psNode is: as its parent's child, or as the root, and sets psReplacement's parent.  It
changes nothing else of psNode's, nor psReplacement's children.

- `psReplacement`: may be NULL, to cut psNode out.

### [`CRedBlackTree::RotateLeft`]

Lifts psNode's right child into psNode's place, with psNode as its left child and the child's old left subtree as
psNode's right.  psNode must have a right child.

### [`CRedBlackTree::RotateRight`]

Lifts psNode's left child into psNode's place, with psNode as its right child and the child's old right subtree as
psNode's left.  psNode must have a left child.

### [`CRedBlackTree::RecurseValidate`]

Checks the subtree under psNode for IsValid, counting its nodes into piCount: each node's colour, its children's
links back to it, no red under red, and as many black nodes on the left as on the right.

- Returns: the subtree's black height, an empty subtree counting 1; -1 if a check fails.

## [`CRedBlackTreeTemplate`]

A [`CRedBlackTree`] of elements of type M, its calls typed.  Each function casts and calls CRedBlackTree's: the
element size is sizeof(M).  Elements are copied in as bytes, with no constructor called, so M must be a type that can
be copied that way.  Keys are still passed untyped.  Two are in use:
[`CTimeline`]'s, of [`CSimultaneousEvents`], and [`CLogFile`]'s, of [`SLogFileWrite`].

### [`CRedBlackTreeTemplate::Init`]

Initialises the tree empty, for elements of type M whose keys are at iKeyOffset and compared by fCompare.

- `iKeyOffset`: where the key is in an M, in bytes from its start.
- `fCompare`: compares two keys, the caller's key first or second ([`CRedBlackTree::mfCompare`]).

### [`CRedBlackTreeTemplate::Add`]

Copies pvElement into the tree as [`CRedBlackTree::Add`] does.

- Returns: the copy, or NULL if its key is already there or there is no memory.

### [`CRedBlackTreeTemplate::Put`]

Copies pvElement over the element with its key, or adds it, as [`CRedBlackTree::Put`] does.

- Returns: the copy in the tree, or NULL if there is no memory for a new one.

### [`CRedBlackTreeTemplate::GetOrAdd`]

Returns the element with pvElement's key, or copies pvElement into the tree, as [`CRedBlackTree::GetOrAdd`] does.

- Returns: the element that was there, or the copy; NULL if there is no memory for a new one.

### [`CRedBlackTreeTemplate::Get`]

Returns the element whose key equals pvKey, or NULL ([`CRedBlackTree::Get`]).

### [`CRedBlackTreeTemplate::GetOnOrBefore`]

Returns the element with the largest key not greater than pvKey, or NULL ([`CRedBlackTree::GetOnOrBefore`]).

### [`CRedBlackTreeTemplate::GetOnOrAfter`]

Returns the element with the smallest key not less than pvKey, or NULL ([`CRedBlackTree::GetOnOrAfter`]).

### [`CRedBlackTreeTemplate::GetFirst`]

Returns the element with the smallest key, or NULL if the tree is empty.

### [`CRedBlackTreeTemplate::GetLast`]

Returns the element with the largest key, or NULL if the tree is empty.

### [`CRedBlackTreeTemplate::GetNext`]

Returns the element after pvElement in key order, or NULL after the last ([`CRedBlackTree::GetNext`]).

### [`CRedBlackTreeTemplate::GetPrevious`]

Returns the element before pvElement in key order, or NULL before the first ([`CRedBlackTree::GetPrevious`]).

### [`CRedBlackTreeTemplate::StartIteration(SRedBlackTreeIterator*)`]

Starts a walk of every element, smallest key first.

- Returns: the first element, or NULL if the tree is empty.

### [`CRedBlackTreeTemplate::StartIteration(SRedBlackTreeIterator*, void*, void*)`]

Starts a walk of the elements whose keys are from pvStartKey to pvEndKey, both included, as
[`CRedBlackTree::StartIteration(SRedBlackTreeIterator*, void*, void*)`] does.

- `psIter`: the walk, filled in here.
- `pvStartKey`: the first key; NULL for the first element.
- `pvEndKey`: the last key; NULL to run to the last element.  It must outlive the walk.
- Returns: the first element in range, or NULL.

### [`CRedBlackTreeTemplate::Iterate`]

Moves the walk on to the next element in key order.

- Returns: that element, or NULL past the last or past the end key.
