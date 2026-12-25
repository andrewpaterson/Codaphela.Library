## [`CIndexTreeMemoryConfig`]

The settings of a CIndexTreeMemory, as its file starts with them.  It is the [`CIndexTreeConfig`] that can be made:
it adds nothing to it, each member passing on to the base's, and gives Kill a body.  [`CIndexTreeMemory::WriteConfig`]
makes one on the stack from the tree's settings and writes it, and [`CIndexTreeMemory::ReadConfig`] reads one and
initialises the tree from it.  TestBaseLib's tests also make one to initialise a tree with
([`CIndexTreeMemory::Init`]); the config is then killed, and the tree keeps the mallocator and orderer.

### [`CIndexTreeMemoryConfig::Init`]

Initialises the config with the settings given ([`CIndexTreeConfig::Init`]), or with those read from pcFileReader.
The form with settings takes the sizes as int, where the base takes size: [`CIndexTreeMemory::WriteConfig`] casts
its sizes to int to call it.

- Returns: for the form that reads, false if the settings couldn't be read ([`CIndexTreeConfig::Read`]).

### [`CIndexTreeMemoryConfig::Kill`]

Does nothing: the mallocator and orderer are left to the tree given them.

### [`CIndexTreeMemoryConfig::Write`]

Writes the settings ([`CIndexTreeConfig::Write`]).

- Returns: false if a write failed.

### [`CIndexTreeMemoryConfig::Read`]

Reads the settings and initialises the config with them ([`CIndexTreeConfig::Read`]).  It is public here, where the
base's is protected, so [`CIndexTreeMemory::ReadConfig`] calls it.

- Returns: false if the mallocator, the key order, a size or the orderer couldn't be read.
