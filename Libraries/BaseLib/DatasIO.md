## [`CDatasIO`]

Each type's Save and Load, looked up by the type's name.  It maps a name to an [`SDataIO`]: pointers to the type's
`bool Save(CFileWriter*)` and `bool Load(CFileReader*)`, cast to [`SDataTypeIO`]'s so that one entry fits any type.
Names are compared with case, and adding a name again replaces its entry.

There is one, [`gcDataTypesIO`], and StandardLib saves objects' primitive fields through it:

- [`DataIOInit`] initialises it and adds the primitive types under their pretty names (int32 as "Int", PT_Data as
  "Data"), each as a struct of [`BaseLib/DataTypesIO.h`] ([`SIOInt32`] and the rest); the vector and matrix types; and
  "CChars", whose WriteString and ReadString it adds directly.  Nothing in the libraries calls it: the programs and
  tests call it themselves, and [`DataIOKill`] when they are done.
- [`CClasses::AddConstructorAndIO`] adds a class's own Save and Load under its StaticClassName, unless the name is
  there already.
- [`CClass::Primitive`] looks up the SDataIO of a primitive field's type by its name and keeps it with the field;
  [`CBaseObject::SavePrimitives`] and [`CBaseObject::LoadPrimitives`] call through it.

### [`CDatasIO::mcDataIOs`]

The entries, each an [`SDataIO`] under its type's name, in a [`CMapStringBlock`] that is case sensitive and replaces
an entry put again.  Init and Kill initialise and free it; Add puts into it and the Get functions read it.

### [`CDatasIO::Init`]

Initialises it empty.

### [`CDatasIO::Kill`]

Frees every entry.

### [`CDatasIO::Add`]

Adds a type's Save and Load under a name, replacing any entry the name had.  The overloads differ in where the
functions and the name come from:

- `Add(szFilename, fSpecificClassFileSave, fSpecificClassFileLoad)` adds the two pointers given, already cast to
  [`DataIO_FileWriter`] and [`DataIO_FileReader`], under szFilename, which is the type's name, not a file's.
  [`DataIOInit`] adds CChars this way.
- `Add<Class>(szClassName)` takes Class::Save and Class::Load and adds them under szClassName.
- `Add<Class>()` does the same under the name a Class reports: it makes one on the stack and asks its ClassName, so
  Class must be constructible with no arguments.

An empty name makes the map return no entry, and Add then writes through a NULL pointer, so a name must not be empty.

### [`CDatasIO::GetFileWriter`]

Returns the Save kept for a type: `GetFileWriter(szClassName)` by name, `GetFileWriter<Class>()` by the name a Class
reports (it makes one on the stack to ask).  Only TestDataTypesIO calls it, by name; StandardLib uses GetIO.

- Returns: the pointer; NULL if the name has no entry.

### [`CDatasIO::GetFileReader`]

Returns the Load kept for a type, found as GetFileWriter finds the Save.  Only TestDataTypesIO calls it, by name.

- Returns: the pointer; NULL if the name has no entry.

### [`CDatasIO::GetIO`]

Returns the entry kept for szClassName, Save and Load together.

- Returns: the [`SDataIO`]; NULL if the name has no entry.

### [`CDatasIO::NumDataIOs`]

How many types it has entries for.  Nothing calls it.
