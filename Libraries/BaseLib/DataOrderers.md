## [`CDataOrderers`]

The data orderer classes by name, so an index tree's config can name its own.  [`CIndexTreeConfig::Write`] writes
the class name of the tree's orderer through Write, and [`CIndexTreeConfig::Read`] reads it back through Read, which
makes a new orderer of that class.  Only the class is kept: the order itself isn't written, and the tree read back
builds a new one as its keys are put into it.

There is one, [`gcDataOrderers`], which [`DataOrderersInit`] fills with BaseLib's three orderers,
[`CAccessDataOrderer`], [`CModificationDataOrderer`] and [`CCreationDataOrderer`].  DataOrderersInit adds each class
to [`gcConstructors`] too, which keeps a prototype of each, and the map here points at those prototypes.  It then sets
[`gbDataOrderers`]; Read and Write fail, logging an error, until it is set ([`DataOrderersValidate`]), and also before
MemoryInit.  [`DataOrderersKill`] kills the map.

A program that reads or writes a [`CIndexTreeMemory`] calls DataOrderersInit after MemoryInit and DataOrderersKill
before MemoryKill: TestBaseLib's index tree, index block and index template tests do, and TestStandardLib's object
tests.

Traps in the functions around it:

- DataOrderersInit given a CDataOrderers initialises [`gcDataOrderers`], not the one given, then adds the classes to
  the one given.  Every caller passes gcDataOrderers, so it works.
- DataOrderersKill leaves [`gbDataOrderers`] set, so after it Read and Write pass their check and use a killed map.
- Read makes the orderer through [`gcConstructors`], whatever constructors DataOrderersInit was given.

### [`CDataOrderers::mmszClasses`]

Each orderer class's name, as its ClassName gives it, mapped to its prototype in [`gcConstructors`].  Names are
compared with case.  The prototypes aren't owned.

### [`CDataOrderers::Init`]

Initialises the map empty.

### [`CDataOrderers::Kill`]

Frees the map.  The prototypes are left to [`gcConstructors`].

### [`CDataOrderers::Add`]

Adds an orderer class by its name, pcMalloc being its prototype.  The parameter's name and the error's text
("A mallocator named ... already exists") are copied from [`CMallocators::Add`]: they mean the orderer.

- Returns: false, logging an error, if a class of that name is there already.

### [`CDataOrderers::Read`]

Reads an orderer's class name, as Write wrote it, and makes a new orderer of that class: a copy of its prototype, in
memory from `#!text malloc` ([`CConstructors::Construct`]).  The orderer isn't initialised: it works because the
prototype's list and tree were zeroed when it was made, which is what Init would set.  The caller owns it; a tree
given it kills and frees it.

- `ppcDataOrderer`: gets the new orderer, or NULL for no orderer (an empty name) and when Read returns false.
- Returns: false, logging an error, if the name can't be read, names no class here (one of more than 1023 characters is
  cut short) or DataOrderersInit hasn't run.

### [`CDataOrderers::Write`]

Writes pcDataOrderer's class name as a string ([`CFileWriter::WriteString`]), or an empty one if it is NULL.

- Returns: false, logging an error, if the write failed or DataOrderersInit hasn't run.
