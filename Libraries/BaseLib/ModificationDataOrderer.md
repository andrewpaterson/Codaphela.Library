## [`CModificationDataOrderer`]

Orders an index tree's data by when it was last put, newest first.  It is a [`CIndexTreeDataOrderer`] whose Put moves
the key's data to the front of the list each time the tree puts data for that key
([`CIndexTree::PutReorderData`]); reading or checking a key leaves it where it is.  So the data last on the list is
the one put longest ago, which [`CIndexTreeEvictionStrategyDataOrderer::Run`] evicts.

The base puts a key's data at the front when it first gets data ([`CIndexTreeDataOrderer::New`]), and for a tree on
disk also when a node with data is read into memory: such data counts as just put until something newer is.

[`CIndexTreeEvictionStrategyFactory::Create`] makes one for [`ITESST_Modification`], which nothing asks for; only
TestBaseLib's TestIndexTreeDataOrderer makes one.

### [`CModificationDataOrderer::Init`]

Initialises the orderer with an empty list and no tree ([`CIndexTreeDataOrderer::Init`]).  The tree sets itself as
the orderer's tree when it is initialised with it.

### [`CModificationDataOrderer::Kill`]

Forgets the list and the tree.  It frees nothing: the list's entries are inside the tree's nodes.

### [`CModificationDataOrderer::Put`]

Moves the key's data to the front of the list.  The tree calls it after each put, of a new key or not; a new key's
data was put at the front by New just before, so it stays there.

### [`CModificationDataOrderer::Get`]

Does nothing: reading a key's data doesn't change its place.

### [`CModificationDataOrderer::Remove`]

Takes the key's data off the list.  The tree calls it before it removes a key's data, and a tree on disk before it
evicts a node that has data ([`CIndexTreeFile::EvictNode`]).

### [`CModificationDataOrderer::HasKey`]

Does nothing: checking a key doesn't change its place.

### [`CModificationDataOrderer::Create`]

Allocates and initialises an orderer, for a tree to own.

- Returns: the orderer, in a [`CLifeInit`] telling its owner to kill and free it.
