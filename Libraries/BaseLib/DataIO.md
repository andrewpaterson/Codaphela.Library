## [`SDataTypeIO`]

A stand-in type: any type's Save and Load are kept as pointers to these.  A [`CDatasIO`] keeps, for each type it
knows, pointers to the type's own `bool Save(CFileWriter*)` and `bool Load(CFileReader*)` members, cast to pointers to
SDataTypeIO's ([`DataIO_FileWriter`] and [`DataIO_FileReader`]), so that one [`SDataIO`] can hold any type's.

The caller casts a value's address to an SDataTypeIO and calls through the pointer: [`CBaseObject::SavePrimitives`]
and [`CBaseObject::LoadPrimitives`] save and load an object's primitive fields this way.  The type's own Save or Load
then runs with the value as its object.  C++ doesn't promise that a member function called through a pointer cast to
an unrelated class works; it does on the compilers these libraries are built with, for types like these with no
virtual functions and no bases.

### [`SDataTypeIO::Save`]

Returns true and writes nothing.  It is never meant to be called: it is there so that the pointer type has a member to
point at.

### [`SDataTypeIO::Load`]

Returns true and reads nothing; never meant to be called, as Save.

## [`SDataIO`]

A type's Save and Load, which a CDatasIO keeps under the type's name.  [`CDatasIO::Add`] fills one in for each type,
and [`CDatasIO::GetIO`] returns it.  StandardLib keeps one with each primitive field of a class ([`CClass::Primitive`]
looks it up by the field's type's name), and [`CBaseObject::SavePrimitives`] and [`CBaseObject::LoadPrimitives`] call
through it.

### [`SDataIO::fWriter`]

The type's Save, cast to a pointer to [`SDataTypeIO::Save`].  [`CDatasIO::Add`] sets it.

### [`SDataIO::fReader`]

The type's Load, cast to a pointer to [`SDataTypeIO::Load`].  [`CDatasIO::Add`] sets it.

## [`CDataIO`]

The writer and reader of a collection's elements, which its holder can replace.  A collection keeps a CDataIO pointer
and writes and reads each element through it:

- [`CMapBlock`] and [`CSetBlock`] derive from CDataIO, and their pointer starts as themselves: their own WriteData and
  ReadData write an element's bytes as they are.
- [`CIndexTreeMemory`] derives from it too, but is given its pointer in Init.  [`CIndexBlock`], a CDataIO itself,
  gives its tree itself.

A class holding one of them that needs its elements written another way gives the collection itself instead
(SetDataIOCallback, or the CDataIO argument of the collection's Read).  StandardLib's maps and indices of objects do
this ([`CMapCommonUnknown`] and [`CIndexUnknown`]): an element there is a pointer to an object, which is saved and
loaded as the object, not as the pointer ([`CUnknowns::SaveUnknown`]).

What pvData points at is the collection's: a map's node, whose key and value [`CMapBlock::WriteData`] writes; a set's
element; an index tree's value, as an [`SIndexIOElement`], the tree writing the key itself.

### [`CDataIO::WriteData`]

Writes the element pvData points at to pcFileWriter.

- Returns: false if it couldn't be written, which stops the collection's Write.

### [`CDataIO::ReadData`]

Reads an element from pcFileReader into the space pvData points at, which the collection has allocated.

- Returns: false if it couldn't be read, which stops the collection's Read.
