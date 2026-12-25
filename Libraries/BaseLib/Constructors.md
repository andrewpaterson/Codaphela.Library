## [`CConstructors`]

Makes an object of a class from the class's name, by copying a made one.  Reading a file needs it: the file has a
class's name and the code must make an object of that class.

Add constructs one object of a class and keeps its bytes in a map under the class's name.  Construct allocates the
class's size and copies those bytes in.  The copy has the class's virtual function table and whatever else the
constructor set, though no constructor ran for it; its Init is still the caller's to call.  A class whose constructor
allocates, or keeps a pointer to itself, would be wrong made this way.

[`gcConstructors`] is the one every library shares.  [`MemoryInit`] initialises it and [`MemoryKill`] kills it.  Its
users:

- [`CMallocators::Read`] makes the local mallocator a file names; a global one is the registered one, not a new object.
- [`CDataOrderers::Read`] makes the orderer a file names.
- StandardLib adds each class as it is registered ([`CClasses`]) and [`CUnknowns`] constructs its objects from
  their names, in its own mallocator's memory.

The header also has [`StackConstruct`], which constructs an object in a [`CStackMemory`].  Add and Get use it to
make an object they can ask for its class name without its destructor running afterwards.

### [`CConstructors::mcConstructors`]

The made objects' bytes by class name: a [`CMapStringBlock`], each value the size of its class.

### [`CConstructors::Init`]

Initialises the map empty.

### [`CConstructors::Kill`]

Frees the map with the made objects' bytes.  No Kill or destructor is called on them.

### [`CConstructors::Add`]

Adds class M, so that objects of it can be constructed by name, and returns the made object the map keeps.

Add(szClassName) keeps it under the name given: it reserves `#!text sizeof(M)` bytes in the map, zeroes them and
constructs an M there.  Add() asks the class: it constructs an M on the stack, takes its ClassName and ClassSize
([`CConstructable`], or a class with [`NAMED_CLASS`]), and copies that many of its bytes into the map.

- Returns: the made object in the map; NULL, with an error logged, if the name has been added already or is longer than
  [`MAX_KEY_SIZE`]; NULL if the name is empty or there was no memory for the object.

### [`CConstructors::Get`]

Returns the made object kept for a class, which is not a new object: Construct makes those.

Get(szConstructorName, puiSize) looks the name up and logs an error if it hasn't been added.  The two template forms
construct an M on the stack to ask its ClassName, look that up, and check that the object found says the same name.
They log nothing if it hasn't been added.

- `puiSize`: set to the class's size in bytes.
- Returns: the made object, or NULL if the name hasn't been added.  The template forms return NULL too if M doesn't fit
  the stack's memory and none could be allocated for it.

### [`CConstructors::Construct`]

Makes a new object of the class named, by allocating its size and copying the made object's bytes in.  It doesn't
call the object's Init.

Construct(szConstructorName) allocates with `#!text malloc`, as [`NewMalloc`] does, so the object is freed with
`#!text free` ([`SafeKill`], or a [`CLife`] that owns it).  The forms given pcMalloc allocate from it, and the object
is freed with its Free.

- `pcMalloc`: the mallocator the object's memory comes from.
- `uiAdditionalSize`: bytes to allocate after the object, which aren't set to anything; StandardLib's [`CUnknowns`]
  asks for them.
- `pacDebugName`: passed to the mallocator with the allocation.
- Returns: the object; NULL, with an error logged, if the name hasn't been added, or NULL if there is no memory for it.

### [`CConstructors::NumConstructors`]

How many classes have been added.

### [`CConstructors::Contains`]

Whether a class of that name has been added.  It logs nothing, so it is the way to ask before Add or Construct.

### [`CConstructors::ValidateMemoryInitialised`]

Whether the map's mallocator has been initialised ([`CMapBlock::IsMallocInitialised`]), which it hasn't if the
global memory was never set up.  StandardLib's [`CUnknowns::Init`] calls it.

- Returns: false, with an error logged that says to call [`MemoryInit`], if it hasn't.

### [`CConstructors::ValidateNotAdded`]

Whether szClassName is free to add.  The two Adds call it first.

- Returns: false, with an error logged, if a class of that name has been added already.
