## [`CIndexTreeConfig`]

An index tree's settings: its mallocator, key order, sizes and data orderer.  A [`CIndexTreeMemory`] can be
initialised from one ([`CIndexTreeMemory::Init`]), as [`CIndexBlock::Init`] passes one on, and the config writes
itself to a file and reads itself back.  That is how a CIndexTreeMemory saves its settings ahead of its keys:
[`CIndexTreeMemory::WriteConfig`] fills a config from the tree and writes it, and [`CIndexTreeMemory::ReadConfig`]
reads one and initialises the tree from it.  [`CIndexTreeMemoryConfig`] is the only class made from it (Kill is pure
virtual).  The trees on disk, [`CIndexTreeFile`] and [`CIndexTreeEvicting`], don't use one.

Write writes, and Read reads, in this order:

| Field | Written as |
|---|---|
| The mallocator | Its short name, then a local mallocator's own settings ([`WriteMallocator`]) |
| The key order | The string [`IKR_Yes`] or [`IKR_No`] |
| The most bytes of data a key may have | A size ([`CFileWriter::WriteSize`]) |
| The longest key | A size |
| The data orderer | Its class name, or an empty string for none ([`CDataOrderers::Write`]) |

A string is its length, its terminating zero counted, then its characters ([`CFileWriter::WriteString`]).

The config holds the mallocator and the orderer as [`CLifeInit`]s: each says whether the tree it is given to kills
and frees it, and the config itself never does (Kill does nothing).  The tree takes them over when it is initialised
from the config ([`CIndexTree::Init`]).  So a config is for one tree.  Given to two, both would free a mallocator or
orderer they own; given to none after Read, what Read made is leaked.

### [`CIndexTreeConfig::mcMalloc`]

The mallocator the tree allocates its nodes with, and whether the tree is to kill and free it.

### [`CIndexTreeConfig::mcDataOrderer`]

The orderer the tree keeps its data in order with, or NULL for none, and whether the tree is to kill and free it.

### [`CIndexTreeConfig::miMaxDataSize`]

The most bytes of data a key may have.  [`CIndexTree::Init`] cuts it to [`MAX_DATA_SIZE`], logging an error.

### [`CIndexTreeConfig::miMaxKeySize`]

The most bytes a key may have.  [`CIndexTree::Init`] cuts it to [`MAX_KEY_SIZE`], logging an error.

### [`CIndexTreeConfig::meKeyReverse`]

Whether the tree holds each key's bytes last first ([`EIndexKeyReverse`]).

### [`CIndexTreeConfig::Init`]

Initialises the config with the settings given, or, given pcFileReader, with those it reads from it (Read).  The
mallocator and orderer are kept as given, with what the tree is to do with them.

- Returns: for the form that reads, what Read returns.

### [`CIndexTreeConfig::Kill`]

Is pure virtual, though it has a body, which does nothing; [`CIndexTreeMemoryConfig::Kill`] does nothing either.  It
neither kills nor frees the mallocator or the orderer: they are the tree's.

### [`CIndexTreeConfig::Write`]

Writes the settings to pcFileWrite, in the form the class's section shows, stopping at the first that fails.

- Returns: false if a write failed, or if the key order is [`IKR_Unknown`] (it writes [`IKR_Unknown`], which Read
  can't read back).

### [`CIndexTreeConfig::GetMalloc`]

Returns the mallocator, with whether the tree is to kill and free it.

### [`CIndexTreeConfig::GetKeyReverse`]

Returns whether the tree holds each key's bytes last first.

### [`CIndexTreeConfig::GetMaxDataSize`]

Returns the most bytes of data a key may have.

### [`CIndexTreeConfig::GetMaxKeySize`]

Returns the most bytes a key may have.

### [`CIndexTreeConfig::GetDataOrderer`]

Returns the orderer, or NULL for none, with whether the tree is to kill and free it.

### [`CIndexTreeConfig::Read`]

Reads the settings Write wrote, then initialises the config with them; it isn't to be initialised before.  The
mallocator is a new one, owned by the tree, if its class is local, or the shared one of that name, not owned
([`ReadMallocator`]).  The orderer is a new one of the class named, owned by the tree ([`CDataOrderers::Read`]); it
isn't initialised.

- Returns: false if the mallocator, the key order or a size couldn't be read; a local mallocator already made is then
  killed and freed.  An orderer that can't be read leaves the config with none, and Read still returns true.

### [`CIndexTreeConfig::ReadKeyReverse`]

Reads the key order as Write wrote it.  A name of more than 31 characters, which only a damaged file has, is cut
short ([`CFileReader::ReadString`]) and is neither.

- Returns: [`IKR_Yes`] or [`IKR_No`]; [`IKR_Unknown`], logging an error, if it couldn't be read or is neither.

### [`CIndexTreeConfig::WriteKeyReverse`]

Writes eKeyReverse as the string [`IKR_Yes`] or [`IKR_No`].

- Returns: false if the write failed, or if eKeyReverse is [`IKR_Unknown`], which it writes as [`IKR_Unknown`].

### [`CIndexTreeConfig::ReadDataOrderer`]

Reads an orderer's class name and makes a new orderer of that class ([`CDataOrderers::Read`] on [`gcDataOrderers`]).

- Returns: the new orderer; NULL for none, or if it couldn't be read.

### [`CIndexTreeConfig::WriteDataOrderer`]

Writes the class name of the orderer, or an empty string for NULL ([`CDataOrderers::Write`] on
[`gcDataOrderers`]).

- Returns: false if the write failed.
