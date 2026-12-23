## [`STypeName`]

One primitive type's row of the type names: its sizes and its three names.  [`CTypeNames`] keeps an array of them
indexed by the type's [`EPrimitiveType`] value, and its getters each return one field of a row.

A type that was never added, with a value below the highest added, has a row of zeros: no names (NULL) and no sizes.
[`PT_float96`] is one.

### [`STypeName::eType`]

The type the row is for.  It is the row's own index, and nothing reads it.

### [`STypeName::iByteSize`]

The type's size in bytes, or 0 for a type smaller than a byte ([`PT_bit`] to [`PT_sixbits`]) and for the types whose
size isn't the type's (the strings, [`PT_Number`], [`PT_Undefined`]).

### [`STypeName::iBitSize`]

The type's size in bits: eight times the bytes, or for a type smaller than a byte the bits it was added with.

### [`STypeName::szPrettyName`]

The short name for people and files: `Int`, `Float3`, `Widechar`.  It is also the start of the one allocation that
holds all three names, so it is the pointer that is freed.

### [`STypeName::szCppName`]

The C++ type's name, `#!text int32` or `#!text SFloat32Vec3`, or an empty string for a type with none.  It points into
szPrettyName's allocation.

### [`STypeName::szPrimitiveName`]

The enumeration value's own name, `#!text PT_int32`.  It points into szPrettyName's allocation.

## [`CTypeNames`]

The table of the primitive types' names and sizes, gcTypeNames.  There is one, the global [`gcTypeNames`];
[`TypesInit`] fills it at the start of a program and [`TypesKill`] empties it at the end, and nearly every program and
test of the libraries calls them first and last.  [`gbTypeNames`] says whether it is filled, and [`TypesValidate`]
logs an error if it isn't.

It answers two kinds of question: what a type is called and how big it is (GetPrettyName, GetByteSize, GetBitSize),
and which type a name means (GetTypeFromPrettyName, GetTypeFromCPPName).  Code that lays out or packs data by type
asks it for the sizes; the house rule is that bit sizes come from GetBitSize and aren't written out.

A type has three names, which [`STypeName`] describes.  Two free functions use the third: [`PrintPrimitiveType`]
appends a type's enumeration name to a string, and [`PrimitiveTypeToString`] returns it in one of the logger's scratch
strings ([`StringToString`]), which is overwritten after a few more such calls.

The table is fixed: Init adds every type, and nothing adds one later.

Faults in the table, each tested:

- [`PT_Number`] is added with [`PT_String`]'s names, `Chars` and `#!text CChars`.  The later one wins in both maps, so
  either name looks up as [`PT_Number`] and no name gives [`PT_String`].
- [`PT_float96`], which the enumeration has, isn't added: its names are NULL and its sizes 0.

### [`CTypeNames::masTypeNames`]

The rows, indexed by type.  It is as long as the highest type added needs, with rows of zeros for types in between
that weren't added.

### [`CTypeNames::mmsziPrettyNames`]

The map from a short name to its type, for GetTypeFromPrettyName.  Every type added is in it but [`PT_Undefined`].

### [`CTypeNames::mmsziCppNames`]

The map from a C++ name to its type, for GetTypeFromCPPName.  Types added with an empty C++ name aren't in it.

### [`CTypeNames::Init`]

Initialises the array and the two maps and adds every type the table knows: the integers and floats, the vectors and
matrices, the characters, the types smaller than a byte, the boolean, pointers, void, data, the strings, the number,
the date types and the enum.

### [`CTypeNames::Kill`]

Frees the two maps, each row's names and the array.  (It has a statement left from debugging, a test of row 35 that
changes nothing.)

### [`CTypeNames::GetPrettyName`]

Returns the short name of eType, `Int` for [`PT_int32`].

- Returns: the name; NULL for a type past the end of the table or one that was never added.

### [`CTypeNames::GetCPPName`]

Returns the C++ type's name of eType, `#!text int32` for [`PT_int32`].  The two floats are `float` and `double`, not
the fixed-size names.  Nothing calls it.

- Returns: the name, an empty string for a type that has none; NULL for a type past the end of the table or never
  added.

### [`CTypeNames::GetPrimitiveName`]

Returns the enumeration value's own name, `#!text PT_int32` for [`PT_int32`].

- Returns: the name; NULL for a type past the end of the table or never added.

### [`CTypeNames::GetTypeFromPrettyName`]

Returns the type whose short name is szPrettyName, compared exactly.

It reads the 32 bit number the map holds through a pointer to a [`size`], which on a 64 bit build reads four bytes
past the number and then drops them.  The answer is right on a little-endian machine; the read is still past the value
(read from the code).

- Returns: the type; [`PT_Undefined`] for a name the table hasn't got, and for `Undefined` itself.

### [`CTypeNames::GetTypeFromCPPName`]

Returns the type whose C++ name is its parameter, compared exactly.  The parameter is declared as szPrettyName in the
header; it is the C++ name.  It reads the map's number as GetTypeFromPrettyName does.

- Returns: the type; [`PT_Undefined`] for a name the table hasn't got.

### [`CTypeNames::GetByteSize`]

Returns the size of eType in bytes.

- Returns: the size; 0 for a type smaller than a byte, a type whose size isn't its type's (a string), and a type the
  table hasn't got.

### [`CTypeNames::GetBitSize`]

Returns the size of eType in bits: 2 for [`PT_crumb`], 32 for [`PT_int32`].

- Returns: the size; 0 for a type whose size isn't its type's and a type the table hasn't got.

### [`CTypeNames::AddType`]

Adds one type's row and its names to the maps.  It grows the array to reach the type's index, zeroing new rows, sets
the row's sizes, copies the three names into one allocation of the host's `#!text malloc`, and puts the short name and
(if it isn't empty) the C++ name in their maps.

- `iSize`: the size in bytes, or with [`SIZE_IN_BITS`] set the size in bits of a type smaller than a byte.
