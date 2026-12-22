## [`CIndexTreeDataNode`]

The head of an index tree node's data: its size and its place in the order.  A node of an index tree is one block of
memory: the node object ([`CIndexTreeNodeMemory`] or [`CIndexTreeNodeFile`]), then, if the node holds data, this
head and the data's bytes, then the node's child slots.  [`CIndexTreeNode::GetNodeData`] finds it straight after the
node object, and [`CIndexTree::GetNodeForDataNode`] steps back from it to the node.  A node without data has none:
its slots follow the node object.

[`CIndexTreeNode`] makes it when the node gets data (Init, from [`CIndexTreeNode::Init`] or
[`CIndexTreeNode::ChangeDataSize`]), changes its size when the data's size changes, and kills it when the data is
removed.

Its list link puts the data on the tree's data orderer's list ([`CIndexTreeDataOrderer`]).  The link is its first
field, so a list entry is the data head itself: the orderer casts the entry back, and from it finds the node and the
key.  When a node moves in memory, its list neighbours still point at the old place:
[`CIndexTreeNodeMemory::RemapvDataLinks`] and [`CIndexTreeDataOrderer::RemapNode`] mend them.  A tree without an
orderer leaves the links NULL.

It is 24 bytes in a 64 bit build and 12 in a 32 bit one (measured with g++).

### [`CIndexTreeDataNode::msListNode`]

The data's link in the tree's data orderer's list: the next and previous data in the order, or NULL at an end or
while it isn't on the list.

### [`CIndexTreeDataNode::muiDataSize`]

The size of the data in bytes, the bytes following this head.  It is 16 bits: Init and SetDataSize cut a larger size
without a check, but a tree's data is at most [`MAX_DATA_SIZE`], 8 KB.

### [`CIndexTreeDataNode::Init`]

Initialises the head for data of uiDataSize bytes, off the list.  The tree then puts it on its orderer's list
([`CIndexTreeDataOrderer::New`]).

### [`CIndexTreeDataNode::Kill`]

Sets the size to 0 and clears the list link, without taking the data off the list: the tree has its orderer remove it
first ([`CIndexTree::RemoveReorderData`]).

### [`CIndexTreeDataNode::GetDataSize`]

Returns the size of the data in bytes.

### [`CIndexTreeDataNode::SetDataSize`]

Sets the size of the data, keeping its place on the list.  [`CIndexTreeNode::ChangeDataSize`] calls it when a node's
data changes size; the caller has made the block the right size and moved the slots.

### [`CIndexTreeDataNode::GetListNode`]

Returns the data's list link, for the orderers to move it on their list.  Called on NULL, as
[`CAccessDataOrderer::Get`] is for a key without data, it returns NULL, the link being the first field.
