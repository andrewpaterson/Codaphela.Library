## [`STNode`]

A CTreeTemplate node's links: its first child, next sibling and parent.  Every node of a [`CTreeTemplate`] is one
block of memory, an STNode followed by the node's M, and the tree hands out the M: it finds the links by stepping
back the size of an STNode from the data's address ([`DataGetHeader`]), and the data by stepping forward
([`HeaderGetData`]).  [`CTreeBlock`]'s header, [`STUNode`], ends with one so that the same step finds it.

The field names take the tree as growing upwards from its root: up is towards the children and down is towards the
root.

### [`STNode::psUp`]

The node's first child, or NULL if it has none.  The other children are reached from it through psAcross.

### [`STNode::psAcross`]

The node's next sibling, the next child of the same parent, or NULL if it is the last.  The root's is NULL.

### [`STNode::psDown`]

The node's parent, or NULL for the root.  Every child of a node has it, not only the first.

## [`CTreeTemplate`]

A tree of parents and children, each node an M: never use this tree.  The warning is the header's own.  Its members
check little of what they are given, as the list below says.  Nothing uses the class but [`CTreeBlock`], which derives
from it with M void, and TestBaseLib.

It is a hierarchy, not a search tree: one root, each node with any number of children kept in order, and nothing
sorted or looked up by key.  A node is one allocation from the tree's allocator, an [`STNode`] of links followed by
the M, and every member takes and returns a pointer to the M.  A node stays at its address until it is removed.

Using one:

- Init, then InsertRoot for the root, then the insert members, which add a node as a child of a node already in
  the tree: first (InsertOnLeftOfChildren), last (InsertOnRightOfChildren), at an index (InsertAtChildNum), after a
  sibling (InsertOnAcross) or between a node and its children (InsertOnUp).
- Each insert has two forms.  The plain one allocates the node (AllocateDetached) and returns its data, for the
  caller to fill or with an M to copy in.  The "Detached" one links in a node the caller allocated with
  AllocateDetached, or took out of a tree with Detach.
- A walk visits every node, parents before their children and children first to last: StartTraversal gives the
  root and TraverseFrom the node after the one it is given, NULL at the end.  GetUp, GetRight and GetDown step to a
  node's first child, next sibling and parent.
- A node's place can be written as a path: from the root, the index of the child to take at each level, so a path
  of no indices is the root.  GetPathTo makes one, TraversePath follows one, and InsertOnPath puts a node at one.
  WriteTreeTemplate writes each node with its path and ReadTreeTemplate puts each back.
- Remove takes one node out, RemoveLeaf a node without children, RemoveBranch a node and everything under it.  Kill
  frees every node.

A new node is constructed with M's default constructor unless M is trivially constructible
([`CPostMalloc::PostMalloc`]); nothing destroys one, and the members that copy an M copy its bytes.  No allocation
is checked: a node that can't be allocated is NULL, and the insert that follows writes through it.

What to watch for, each said under its member:

- InsertRoot over a root that is there drops the old tree without freeing it.
- The inserts and TraversePath don't check the path or the child index they are given, and no member checks that a node
  belongs to the tree.
- A tree with a node 1024 ([`MAX_TREE_DEPTH`]) or more levels above the root can't be written or read: WriteTreeTemplate
  and ReadTreeTemplate return false.
- Copy and InitTreeFromNode drop what the tree held without freeing it, and the copy's nodes come from
  [`gcSystemAllocator`].

### [`CTreeTemplate::mpsRoot`]

The root node's links, or NULL while the tree is empty.  Init and Kill set it to NULL; InsertDetachedOnPath with an
empty path sets it; RemoveLeaf, Remove and DetachTree change it when they are given the root.  DetachTree also sets the
destination tree's.

### [`CTreeTemplate::miNumElements`]

How many nodes the tree holds.  Each insert adds one, the removes and Detach take off what they take out, and Kill
counts down as it frees.  It is kept by hand, not counted: InsertRoot over an existing root leaves the dropped nodes
counted.

### [`CTreeTemplate::miLevel`]

How deep the node a walk has reached is, 0 for the root.  StartTraversal sets it to 0, and TraverseSubTreeFrom adds one
when it steps to a child and takes one off for each step back towards the root.  It is public, and means something only
during a walk of this tree started with StartTraversal: two walks at once, or a walk of a branch, share the one field.

### [`CTreeTemplate::Init`]

Initialises the tree empty, with no root.  Without pcMalloc the nodes come from [`gcSystemAllocator`].  It frees
nothing the tree held.

### [`CTreeTemplate::Kill`]

Frees every node, counting each down, and leaves the tree with no root.  It keeps the allocator, so the tree can be
added to again without an Init.  It destroys no M.

### [`CTreeTemplate::Copy`]

Initialises this tree as a copy of pcTreeSrc: the same shape, each M copied by its bytes (InitTreeFromNode from the
source's root).  It initialises this tree first, so what it held isn't freed, and the copy's nodes come from
[`gcSystemAllocator`] whatever the source's allocator is.

- Returns: false if there was no memory for a node; this tree is then empty.

### [`CTreeTemplate::NumElements`]

How many nodes the tree holds, as counted by the inserts and removes (miNumElements).

### [`CTreeTemplate::ByteSize`]

How many bytes the nodes take: the node count times the size of an M and its links.

### [`CTreeTemplate::InsertRoot`]

Allocates a node and makes it the root, with no children.  InsertRoot() returns its data for the caller to fill;
InsertRoot(psData) copies an M's bytes into it and returns nothing.  A root that was there is dropped, with every
node under it, without being freed, and those nodes stay counted.

- Returns: InsertRoot(), the new root's data; NULL, with the root that was there still in place, if there was no memory
  for it.

### [`CTreeTemplate::InsertDetachedOnRightOfChildren`]

Links the node psChild in as psParent's last child, after the children it has.  psChild must be out of any tree; its
links are set here, so it comes in with no children of its own.

### [`CTreeTemplate::InsertOnRightOfChildren`]

Allocates a node and adds it as psParent's last child.  With psData it copies an M's bytes into it.

- Returns: the new node's data; NULL, with the tree as it was, if there was no memory for it.

### [`CTreeTemplate::InsertDetachedOnLeftOfChildren`]

Links the node psChild in as psParent's first child, before the children it has.  psChild comes in with no children
of its own.

### [`CTreeTemplate::InsertOnLeftOfChildren`]

Allocates a node and adds it as psParent's first child.  With psData it copies an M's bytes into it.

- Returns: the new node's data; NULL, with the tree as it was, if there was no memory for it.

### [`CTreeTemplate::InsertDetachedAtChildNum`]

Links the node psChild in as psParent's child at index iChildNum, before the child that was there.  An index equal
to the number of children adds it last; one past that follows a NULL link and crashes.  If psParent has no children
the index is ignored and psChild becomes its only child.

### [`CTreeTemplate::InsertAtChildNum`]

Allocates a node and adds it as psParent's child at index iChildNum, as InsertDetachedAtChildNum does.  With psData
it copies an M's bytes into it.

- Returns: the new node's data; NULL, with the tree as it was, if there was no memory for it.

### [`CTreeTemplate::InsertDetachedOnPath`]

Links the node psData in where a path says.  With an empty path (uiLevel 0) it makes the node the root, dropping
any root there was without freeing it.  Otherwise it follows all but the last index from the root (TraversePath)
and links the node in as that node's child at the last index (InsertDetachedAtChildNum).  The path isn't checked: a
parent that isn't there crashes.

The form with an old path is quicker when the node comes straight after one just put in: if the two paths are the same
length and the new one's last index is one more than the old one's, it links the node in as psOldData's next sibling
(InsertDetachedOnAcross) without walking from the root.  It compares only the last index, not the indices before it, so
the caller must know the two have the same parent.  ReadNodes, which uses this form through InsertOnPath, compares the
earlier indices first.

- `auiPos`: the index of the child to take at each level, from the root.
- `uiLevel`: how many indices the path has; 0 for the root.
- `psData`: the node to link in.
- `aiOldPos`: the path of the node put in before.
- `uiOldLevel`: how many indices the old path has.
- `psOldData`: the node put in before.

### [`CTreeTemplate::CanInsertOnPath`]

Whether the tree has a place for a new node at a path.  An empty path (uiLevel 0) has one while there is no root.  Any
other has one if the path leads to a parent that is there, and the parent has all the children that come before the
path's last index.  It changes nothing; the reads ask it before they insert at a path a file gave.

### [`CTreeTemplate::InsertOnPath`]

Allocates a node and puts it where a path says, as InsertDetachedOnPath does.

- InsertOnPath(auiPos, uiLevel) follows the path from the root.
- InsertOnPath(puiPos, uiLevel, psData) does the same and copies an M's bytes into the node.
- InsertOnPath(auiPos, uiLevel, aiOldPos, uiOldLevel, psOldData) takes the short way when the node comes straight
  after psOldData.

- Returns: the new node's data; NULL, with the tree as it was, if there was no memory for it.

### [`CTreeTemplate::StartTraversal`]

Starts a walk of the whole tree: sets miLevel to 0 and returns the root.

- Returns: the root's data, or NULL if the tree is empty.

### [`CTreeTemplate::TraverseFrom`]

Returns the node a walk of the whole tree visits after psCurrent: its first child if it has one, else its next sibling,
else the next sibling of the nearest ancestor that has one.  It keeps miLevel in step.  The tree must not change during
the walk in a way that removes psCurrent.

- Returns: the next node's data; NULL when psCurrent was the last.

### [`CTreeTemplate::TraverseSubTreeFrom`]

Returns the node a walk of the branch at psSubRoot visits after psCurrent, as TraverseFrom does for the whole tree,
ending when the walk comes back down to psSubRoot.  The walk starts with psCurrent the branch's root itself.  One
form takes the branch's root as its data, the other as its links.

- Returns: the next node's data; NULL when psCurrent was the branch's last, or is its root and has no children.

### [`CTreeTemplate::TraversePath`]

Follows a path from the root: at each level it takes the child at that level's index.  Nothing is checked, so a
path that names a child that isn't there follows a NULL link and crashes.

- `auiPos`: the index of the child to take at each level.
- `uiLevel`: how many indices the path has; 0 returns the root.
- Returns: the data of the node the path ends at.

### [`CTreeTemplate::GetNumChildren`]

How many children the node psPos has, counted along their sibling links.

### [`CTreeTemplate::GetRoot`]

Returns the root's data, or NULL if the tree is empty.

### [`CTreeTemplate::GetDown`]

Returns the parent of the node psPos, or NULL for the root.

### [`CTreeTemplate::GetUp`]

Returns the first child of the node psPos, or NULL if it has none.

### [`CTreeTemplate::GetRight`]

Returns the next sibling of the node psPos, or NULL if it is its parent's last child.

### [`CTreeTemplate::GetPathTo`]

Writes the path from the root to psNode into auiPath: for each level, the index among its siblings of the node on
the way.  It works back from the node to the root, counting each node's place among its siblings.

- `auiPath`: where the path is written.  It must have room for as many indices as the node is deep; nothing here
  knows its size.
- Returns: how many indices the path has, which is the node's depth; 0 for the root.

### [`CTreeTemplate::GetChildNum`]

Two members share the name.

GetChildNum(psParent, iChildNum) returns psParent's child at index iChildNum, or NULL if it has no such child.

GetChildNum(psChild) returns the index of psChild among its parent's children, 0 for the first, and 0 for the root.

### [`CTreeTemplate::GetNodeDepth`]

How many steps psNode is from the root: 0 for the root, 1 for its children.  A node that isn't in this tree walks
off the end of its parents and crashes.

### [`CTreeTemplate::InitTreeFromNode`]

Initialises this tree as a copy of the branch of pcTreeSource whose root is psNodeSource: that node becomes this
tree's root, and every node under it is copied with its M's bytes and in its order.  With a NULL psNodeSource the
tree is left empty.  It calls Init first, so what the tree held isn't freed and the nodes come from
[`gcSystemAllocator`].

- Returns: false if there was no memory for a node; the tree is then empty.

### [`CTreeTemplate::Equals`]

Whether pcTree has the same shape and the same data: the two trees hold the same number of nodes, and walking both
together finds, node for node, the same depth, the same place among its siblings and the same bytes.
Equals(pcTree) compares the whole M; the other form compares iKeySize bytes starting iKeyOffset bytes into each M.

### [`CTreeTemplate::InsertDetachedOnUp`]

Links the node psNewData in between the node psPosData and its children: it becomes psPosData's only child, and the
children psPosData had become its children, in their order.

### [`CTreeTemplate::InsertOnUp`]

Allocates a node and puts it between the node psPos and its children, as InsertDetachedOnUp does.  With psNewData
it copies an M's bytes into it.

- Returns: the new node's data; NULL, with the tree as it was, if there was no memory for it.

### [`CTreeTemplate::InsertDetachedOnAcross`]

Links the node psNewData in as the next sibling of the node psPosData, under the same parent and before the sibling
that followed it.  psNewData comes in with no children.  psPosData must not be the root, which has no siblings: the
new node would be linked beside it with no parent.

### [`CTreeTemplate::InsertOnAcross`]

Allocates a node and adds it as the next sibling of the node psPos, as InsertDetachedOnAcross does.  With psNewData
it copies an M's bytes into it.

- Returns: the new node's data; NULL, with the tree as it was, if there was no memory for it.

### [`CTreeTemplate::Detach`]

Takes a node out of the tree without freeing it, and counts one node less.  It does nothing to the root.

Detach(psNodeData) takes the node by its data, and does nothing for NULL.  The node's children take its place among
its siblings, in their order, and the node is left with no links, ready to be freed (FreeDetached) or linked in
somewhere else.

Detach(psNodeHeader, bDetachChildren) takes the node by its links.  Without bDetachChildren it does the same.  With
it the node keeps its children, so the whole branch comes out and the node's siblings close up; the count still
goes down by one only, which DetachTree puts right.

### [`CTreeTemplate::AllocateDetached`]

Allocates a node, links and M in one block, and constructs the M as the class says.  The node is in no tree and its
links aren't set: an insert sets them.

- Returns: the node's data; NULL if there was no memory for it.

### [`CTreeTemplate::FreeDetached`]

Frees the node psNodeData, which must already be out of the tree; NULL does nothing.  It destroys no M.

### [`CTreeTemplate::DetachTree`]

Moves the branch at psNodeData out of this tree and into pcDestTree, whose root it becomes.  It sets the
destination's root, its count (by walking the branch) and its level, and takes the branch's nodes off this tree's
count.  It doesn't set the destination's allocator and frees nothing the destination held: the caller initialises
pcDestTree first, with this tree's allocator, since the destination's Kill frees the nodes through its own.

Given the root it moves the whole tree, which leaves this one empty.

### [`CTreeTemplate::RemoveLeaf`]

Takes the node psNodeData out of the tree and frees it, if it has no children.

A root with no children may be removed, which leaves the tree empty.

- Returns: false if psNodeData is NULL or has children, when nothing is done.

### [`CTreeTemplate::RemoveBranch`]

Takes the node psNodeData out of the tree with every node under it, and frees them.  A node with no children is
removed as RemoveLeaf does.

A node with children is moved, with its branch, into a CTreeTemplate on the stack that has this tree's allocator
(DetachTree), and killed there.  The root removes the whole tree.

- Returns: how many nodes were removed; 0 if psNodeData is NULL.

### [`CTreeTemplate::Remove`]

Takes the node psNodeData out of the tree, its children taking its place among its siblings, and frees it.

The root may be removed if it has no children, which leaves the tree empty, or one, which becomes the root.

- Returns: whether it was removed; false if psNodeData is NULL, or is a root with more than one child: they can't
  all take its place.

### [`CTreeTemplate::WriteTreeTemplate`]

Writes the tree to a file: its allocator's name ([`WriteMallocator`]), the size of an M in four bytes, the tree's
object (WriteTreeObject), then each node in the order a walk visits them, parents before children: the length of
its path, the path's indices, four bytes each, and the M's bytes as they are in memory.

- Returns: false if a write failed or a node's path has 1024 indices or more.

### [`CTreeTemplate::ReadTreeTemplate`]

Reads a tree WriteTreeTemplate wrote.  It initialises the tree itself, dropping any nodes it held without freeing
them, checks that the file's element size is the size of an M, reads the node count and then the nodes (ReadNodes).
The nodes come from the allocator the file names.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the tree.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the allocator isn't known, the element size differs, a node couldn't be read or a path has no place
  in the tree.  The tree holds nothing then and needn't be killed.  If the allocator couldn't be read, the tree is left
  as it was.

### [`CTreeTemplate::ReadNodes`]

Reads uiNumElements nodes into the tree.  For each it reads the path, puts a new node there and reads the M's bytes
into it.  A node one to the right of the node before, as most are, is put after it without walking from the root
(InsertOnPath, the form with an old path); any other must have a place in the tree (CanInsertOnPath).

- Returns: false if a read failed, there was no memory for a node, or a path has [`MAX_TREE_DEPTH`] (1024) indices or
  more, or no place in the tree.
  The nodes read so far stay in the tree, for ReadTreeTemplate to free.

### [`CTreeTemplate::WriteTreeObject`]

Writes the tree's own fields as a 32 bit build lays them out, sixteen bytes: 0 for the allocator pointer, 0 for
the root pointer, the node count, and 0 for the level.  Only the count is read back; the rest keeps the file the
same in 32 and 64 bit builds.  [`CTreeBlock::WriteTreeUnknown`] calls it too.

- Returns: false if a write failed.

### [`CTreeTemplate::ReadTreeObject`]

Reads the sixteen bytes WriteTreeObject wrote and sets *puiNumElements to the node count in them.  It changes
nothing in the tree.

- Returns: false if a read failed.

### [`CTreeTemplate::RecursiveFreeNodes`]

Frees psNode, everything under it, and its later siblings with everything under them, counting each down.  It calls
itself for each node's children, so it goes as deep on the stack as the tree is deep.  Kill calls it with the root.

### [`CTreeTemplate::RecursiveAddNodeForCreate`]

Copies the M at pvData1Source over the one at pvData2Dest, then for each child of the source node adds a child to
the destination node and calls itself for the pair.  InitTreeFromNode calls it with the two roots.

- `pcTreeSource`: the tree the source node is in.
- `pvData1Source`: the node to copy from.
- `pvData2Dest`: the node of this tree to copy into, already linked in.
- Returns: false if there was no memory for a child.

### [`CTreeTemplate::PrivateFindLeftChild`]

Finds the sibling just before the node psNodeHeader, by walking its parent's children from the first.

- Returns: that sibling's links; NULL if the node is its parent's first child, or the root.

### [`CTreeTemplate::PrivateRemove`]

Takes the node with the links psNodeHeader out of the tree without freeing it, for Remove and [`CTreeBlock::Remove`],
which free it.  A node that isn't the root is taken out by Detach.  A root's only child becomes the root.

- Returns: false, with nothing changed, for a root with more than one child.

### [`CTreeTemplate::CountElements`]

Counts the nodes by walking the whole tree, without using or changing the count the tree keeps.  DetachTree counts
a branch with it.

- Returns: how many nodes the walk visited.
