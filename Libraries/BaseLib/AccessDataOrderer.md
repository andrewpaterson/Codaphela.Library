## [`CAccessDataOrderer`]

Orders an index tree's data by use: each put, get or key check moves it first.  It is the [`CIndexTreeDataOrderer`]
for evicting the data least recently used.  The tree tells its orderer of each key it puts, reads or checks
([`CIndexTree::PutReorderData`], [`CIndexTree::GetReorderData`], [`CIndexTree::HasKeyReorderData`]), and this one
moves that key's data to the front of its list each time.  So the data last on the list is the least recently used,
which [`CIndexTreeEvictionStrategyDataOrderer::Run`] evicts.

The list is [`CIndexTreeDataOrderer`]'s: a [`CLinkedList`] threaded through the [`CIndexTreeDataNode`] of each node
that has data, so the orderer allocates nothing.  The base puts a key's data at the front when it first gets data
([`CIndexTreeDataOrderer::New`]), and for a tree on disk also when a node with data is read into memory.  What counts
as a get is wider than Get: [`CIndexTreeMemory::GetDataSize`] and [`CIndexTreeMemory::GetKey`] count, and so does
each step of a walk over the tree, so iterating over every key reorders them all (TestIndexTreeDataOrderer checks
this).

[`CIndexTreeEvictionStrategyFactory::Create`] makes one for [`ITESST_Access`], the type [`CCodabaseFactory::Create`]
asks for, so the Codabase's index and names trees evict the data least recently used.  The compiler's
[`CIndexTreeSpillStore`] keeps one as a member and gives it to both its tree and its strategy.

### [`CAccessDataOrderer::Init`]

Initialises the orderer with an empty list and no tree ([`CIndexTreeDataOrderer::Init`]).  The tree sets itself as
the orderer's tree when it is initialised with it.

### [`CAccessDataOrderer::Kill`]

Forgets the list and the tree.  It frees nothing: the list's entries are inside the tree's nodes.

### [`CAccessDataOrderer::Put`]

Moves the key's data to the front of the list.  The tree calls it after each put, of a new key or not; a new key's
data was put at the front by New just before, so it stays there.

### [`CAccessDataOrderer::Get`]

Moves the key's data to the front of the list.  [`CIndexTreeMemory::GetDataSize`] calls it with NULL for a key whose
node has no data: [`CIndexTreeDataNode::GetListNode`] then returns NULL, as the list link is the data node's first
field, and the list ignores a NULL node.  So nothing happens, though calling a member on a NULL pointer is undefined
in C++.

### [`CAccessDataOrderer::Remove`]

Takes the key's data off the list.  The tree calls it before it removes a key's data, and a tree on disk before it
evicts a node that has data ([`CIndexTreeFile::EvictNode`]).

### [`CAccessDataOrderer::HasKey`]

Moves the key's data to the front of the list: a check that a key has data counts as a use.

### [`CAccessDataOrderer::Create`]

Allocates and initialises an orderer, for a tree to own.

- Returns: the orderer, in a [`CLifeInit`] telling its owner to kill and free it.
