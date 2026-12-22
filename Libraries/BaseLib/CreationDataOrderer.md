## [`CCreationDataOrderer`]

Orders an index tree's data by when its key got data, newest first.  It is a [`CIndexTreeDataOrderer`] that leaves
its list as the base builds it: the base puts a key's data at the front when the key first gets data
([`CIndexTreeDataOrderer::New`]), and this class's Put, Get and HasKey do nothing.  So the data last on the list is
the oldest still in the tree, which [`CIndexTreeEvictionStrategyDataOrderer::Run`] evicts.  Replacing a key's data
doesn't move it; removing the key and putting it again does.

For a tree on disk, "got data" means came into memory: [`CIndexTreeFile`] also calls New when it reads a node with
data from its files, and Remove when it evicts one.  So there the last on the list is the data that has been in
memory longest, wherever it was first put.

[`CIndexTreeEvictionStrategyFactory::Create`] makes one for [`ITESST_Creation`], which nothing asks for.  TestBaseLib
makes its own, to check that a tree's orderer is written and read back by its class name
(TestIndexTreeConfig, and TestIndexTreeMemoryReadWriteDataOrderer, which also shows the order of a tree read back is
the order its keys were read in, not the order they were first put).

### [`CCreationDataOrderer::Init`]

Initialises the orderer with an empty list and no tree ([`CIndexTreeDataOrderer::Init`]).  The tree sets itself as
the orderer's tree when it is initialised with it.

### [`CCreationDataOrderer::Kill`]

Forgets the list and the tree.  It frees nothing: the list's entries are inside the tree's nodes.

### [`CCreationDataOrderer::Put`]

Does nothing: putting a key's data doesn't change its place.  A new key's data was put at the front by New.

### [`CCreationDataOrderer::Get`]

Does nothing: reading a key's data doesn't change its place.

### [`CCreationDataOrderer::Remove`]

Takes the key's data off the list.  The tree calls it before it removes a key's data, and a tree on disk before it
evicts a node that has data ([`CIndexTreeFile::EvictNode`]).

### [`CCreationDataOrderer::HasKey`]

Does nothing: checking a key doesn't change its place.

### [`CCreationDataOrderer::Create`]

Allocates and initialises an orderer, for a tree to own.

- Returns: the orderer, in a [`CLifeInit`] telling its owner to kill and free it.
