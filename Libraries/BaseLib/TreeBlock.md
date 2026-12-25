## [`STUNode`]

The header before a [`CTreeBlock`] node's data: its size and the tree links.  [`CTreeBlock::AllocateDetached`]
allocates a header and its data as one block and hands out the data, which starts just after the header.  The links
are the header's last field, so they are just before the data too, where [`CTreeTemplate`]'s functions look for an
[`STNode`]: that is how CTreeBlock passes its nodes to them.

### [`STUNode::iSize`]

How many bytes of data the node holds after the header.

### [`STUNode::sTNode`]

The node's links in the tree: its first child (psUp), its next sibling (psAcross) and its parent (psDown).

## [`CTreeBlock`]

A tree of parents and children whose nodes each hold data of their own size.  It is a [`CTreeTemplate`] of void: a
tree as a hierarchy (a node's children in order, each with children of its own), not a search tree.  Each node is
allocated from the tree's mallocator, an [`STUNode`] header followed by the data, and the tree hands out the data;
[`CTreeBlock::GetNodeSize`] says how big it is.  The tree owns its nodes and frees them in Kill and the removes.

Its own functions hide [`CTreeTemplate`]'s of the same names; none is virtual.  CTreeTemplate frees a node at its
STNode, which in a CTreeBlock is not where the node was allocated, so CTreeBlock's frees are the ones to call.  A
CTreeBlock used through a CTreeTemplate pointer, or one of CTreeTemplate's functions that frees (its Kill,
RemoveLeaf, Remove, RemoveBranch, FreeDetached), frees the wrong address.  Init, the walks
([`CTreeTemplate::StartTraversal`], [`CTreeTemplate::TraverseFrom`]) and the paths are CTreeTemplate's.

A node's place is written as a path: from the root, the index of the child to take at each level.
[`CTreeBlock::WriteTreeUnknown`] writes each node's path and data, and [`CTreeBlock::ReadTreeUnknown`] puts each
back where its path says.

Nothing uses it but TestBaseLib's tests.

### [`CTreeBlock::Kill`]

Frees every node and its data, counting each down, and leaves the tree with no root.  The mallocator is kept.

### [`CTreeBlock::GetNodeSize`]

Returns how many bytes of data the node pvData holds.  pvData must be a node's data: NULL crashes.

### [`CTreeBlock::InsertRoot`]

Allocates a node of uiDataSize bytes and makes it the root, with no children.  A root that was there is dropped
without being freed, and its nodes are still counted.

- Returns: the new node's data, for the caller to fill.

### [`CTreeBlock::InsertOnRightOfChildren`]

Allocates a node of uiDataSize bytes and adds it as pvParent's last child.

- Returns: the new node's data, for the caller to fill.

### [`CTreeBlock::InsertOnLeftOfChildren`]

Allocates a node of uiDataSize bytes and adds it as pvParent's first child.

- Returns: the new node's data, for the caller to fill.

### [`CTreeBlock::InsertOnPath(size*, size, size)`]

Allocates a node of uiDataSize bytes and puts it where the path says: the root if the path is empty, else the child
at the path's last index of the node the rest of the path leads to.  The path isn't checked: a parent that isn't there
crashes.

- `auiPos`: the index of the child to take at each level, from the root.
- `uiLevel`: how many indexes the path has; 0 for the root.
- `uiDataSize`: the bytes of data the node holds.
- Returns: the new node's data, for the caller to fill.

### [`CTreeBlock::InsertOnPath(size*, size, size, size*, size, void*)`]

Allocates a node of uiDataSize bytes and puts it where the path says, as the other InsertOnPath does, but quicker when
the node comes straight after one just put: if the two paths are the same length and the new one's last index is one
more than the old one's, the node is put after pvOldNode among its siblings without walking from the root.  The indexes
before the last aren't compared: the caller must know that the two have the same parent.

- `auiPos`: the new node's path.
- `uiLevel`: how many indexes the new path has.
- `uiDataSize`: the bytes of data the node holds.
- `auiOldPos`: the path of the node put before.
- `uiOldLevel`: how many indexes the old path has.
- `pvOldNode`: the node put before.
- Returns: the new node's data, for the caller to fill.

### [`CTreeBlock::InsertAtChildNum`]

Allocates a node of uiDataSize bytes and adds it as pvParent's child at iChildNum, before the child that was there.
iChildNum may be the number of children, to add it last; past that crashes.  If pvParent has no children the index is
ignored.

- Returns: the new node's data, for the caller to fill.

### [`CTreeBlock::InsertOnUp`]

Allocates a node of uiDataSize bytes and makes it pvPos's only child, with pvPos's children moved under it.

- Returns: the new node's data, for the caller to fill.

### [`CTreeBlock::InsertOnAcross`]

Allocates a node of uiDataSize bytes and adds it as pvPos's next sibling, under the same parent.

- Returns: the new node's data, for the caller to fill.

### [`CTreeBlock::Detach`]

Takes the node pvNodeData out of the tree without freeing it: its children take its place among its siblings, and
the tree counts one node less.  It does nothing to the root.

### [`CTreeBlock::RemoveLeaf`]

Takes the node pvNodeData out of the tree and frees it, if it has no children.  Removing the root leaves the tree
empty.

- Returns: false if pvNodeData is NULL or has children.

### [`CTreeBlock::RemoveBranch`]

Takes the node pvNodeData out of the tree with every node under it, and frees them.  A node with no children is removed
as RemoveLeaf does.  Otherwise the branch is moved into a CTreeBlock on the stack with the same mallocator, and killed
there.

- Returns: how many nodes were removed; 0 if pvNodeData is NULL.

### [`CTreeBlock::Remove`]

Takes the node pvNodeData out of the tree, its children taking its place among its siblings, and frees it.

The root may be removed if it has no children, which leaves the tree empty, or one, which becomes the root.

- Returns: whether it was removed; false if pvNodeData is NULL, or is a root with more than one child: they can't all
  take its place.

### [`CTreeBlock::ByteSize`]

Returns the bytes the nodes take: each node's header and data, found by walking the tree.

### [`CTreeBlock::WriteTreeUnknown`]

Writes the tree: the node count ([`CTreeTemplate::WriteTreeObject`]), then each node in the order a walk visits them,
parents before children: the data's size, the path's length, the path and the data.

- Returns: false if a write failed or a node is [`MAX_TREE_DEPTH`] (1024) or more levels above the root, when the nodes
  before it have been written.

### [`CTreeBlock::ReadTreeUnknown`]

Reads a tree WriteTreeUnknown wrote.  It initialises the tree with the system allocator, dropping any nodes it held
without freeing them, then puts each node where its path says and reads its data into it.

- Returns: false if a read or an allocation failed, a node's size is so large that it would wrap round, or a path has
  [`MAX_TREE_DEPTH`] (1024) indices or more, or no place in the tree.  The tree holds nothing then and needn't be
  killed.  If the node count itself couldn't be read, the tree is left as it was.

### [`CTreeBlock::FreeDetached`]

Frees the node pvNodeData, which must already be out of the tree; NULL does nothing.

### [`CTreeBlock::AllocateDetached`]

Allocates a node of uiDataSize bytes, not yet in the tree, and sets its size.  Its links are left for the insert to
set.

- Returns: the node's data; NULL if the allocation failed.

### [`CTreeBlock::RecursiveFreeNodes`]

Frees psNode, everything under it, and its later siblings with everything under them, counting each down.
