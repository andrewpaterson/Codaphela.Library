## [`CMapAccess`]

Typed keys and values over a map, PutIntInt and the rest; values not copied.  Each call turns its key and value
into bytes and calls the protected Put, Get, Remove, Has or DataSize, which a derived class implements on its map:
[`CMapMapAccess`] on a [`CMapBlock`], [`CIndexMapAccess`] on a [`CIndexBlock`].  The map keeps each value in memory of
its own, so a Put returns where the value is kept and a Get returns that place, not a copy; the Get forms of a number
read it from there.  [`CIndexAccess`] is the same family for indexes that may be on disk, whose values are copied out.

A call's name says its key, then its value:

- The key: Long, the 8 bytes of an int64; Int, the 4 bytes of an int32; Short, the 2 bytes of an int16; String, a
  text's characters without its 0 (none for NULL or ""); Key, bytes the caller gives with their size.  Keys of
  different sizes never meet, but a String key of 2, 4 or 8 characters is the same key as a number's bytes.
- The value: Ptr, a pointer itself (Get returns where it is kept); Short, Int, Long and Char, the number's bytes;
  String, a text with its 0; Data, bytes the caller gives with their size.

A Get of a number doesn't check the value's size: it reads as many bytes as its type has, so a value put shorter is
read past its end.  A key with no value returns the null value given, -1 unless another is.  Some forms take a `char*`
key, not a `const char*` (PutShortString's value, PutStringShort, GetStringShort, DataSizeString).  The access doesn't
own its map: the caller Inits the map first and Kills the access before it.

Only TestBaseLib's TestMapAccess uses the family; the same calls are made through both derived classes and give the
same results.  The hash maps have no access class.

### [`CMapAccess::Init`]

Does nothing.  Neither [`CMapMapAccess::Init`] nor [`CIndexMapAccess::Init`] calls it.

### [`CMapAccess::NumElements`]

How many keys the map holds.  It is pure virtual: each derived class asks its map.

### [`CMapAccess::Dump`]

Prints the map.  It is pure virtual: each derived class has its map print itself; [`CIndexBlock::Dump`] prints
nothing.

### [`CMapAccess::PutLongPtr`]

Puts the pointer pvPointer itself, not what it points at, as the value of the key lliKey (its 8 bytes), replacing any
value it had.

- Returns: where the pointer is kept, or NULL if it couldn't be put.

### [`CMapAccess::PutLongShort`]

Puts iData (2 bytes) as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutLongInt`]

Puts iData (4 bytes) as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutLongLong`]

Puts lliData (8 bytes) as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutLongChar`]

Puts cData (1 byte) as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutLongString`]

Puts a copy of pszData with its 0 as the value of the key lliKey (its 8 bytes), replacing any value it had.  For NULL
or "" it passes a value of no bytes.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutLongData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutShortPtr`]

Puts the pointer pvPointer itself, not what it points at, as the value of the key iKey (its 2 bytes), replacing any
value it had.

- Returns: where the pointer is kept, or NULL if it couldn't be put.

### [`CMapAccess::PutShortShort`]

Puts iData (2 bytes) as the value of the key iKey (its 2 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutShortInt`]

Puts iData (4 bytes) as the value of the key iKey (its 2 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutShortLong`]

Puts lliData (8 bytes) as the value of the key iKey (its 2 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutShortChar`]

Puts cData (1 byte) as the value of the key iKey (its 2 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutShortString`]

Puts a copy of pszData with its 0 as the value of the key iKey (its 2 bytes), replacing any value it had.  For NULL or
"" it passes a value of no bytes.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutShortData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key iKey (its 2 bytes), replacing any value it had.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutIntPtr`]

Puts the pointer pvPointer itself, not what it points at, as the value of the key iKey (its 4 bytes), replacing any
value it had.

- Returns: where the pointer is kept, or NULL if it couldn't be put.

### [`CMapAccess::PutIntShort`]

Puts iData (2 bytes) as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutIntInt`]

Puts iData (4 bytes) as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutIntLong`]

Puts lliData (8 bytes) as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutIntChar`]

Puts cData (1 byte) as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutIntString`]

Puts a copy of pszData with its 0 as the value of the key iKey (its 4 bytes), replacing any value it had.  For NULL or
"" it passes a value of no bytes.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutIntData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutStringPtr`]

Puts the pointer pvPointer itself, not what it points at, as the value of the key pszKey (its characters, without its
0), replacing any value it had.

- Returns: where the pointer is kept, or NULL if it couldn't be put.

### [`CMapAccess::PutStringData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key pszKey (its characters, without its 0), replacing
any value it had.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutStringChar`]

Puts cData (1 byte) as the value of the key pszKey (its characters, without its 0), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutStringShort`]

Puts iData (2 bytes) as the value of the key pszKey (its characters, without its 0), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutStringInt`]

Puts iData (4 bytes) as the value of the key pszKey (its characters, without its 0), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutStringLong`]

Puts lliData (8 bytes) as the value of the key pszKey (its characters, without its 0), replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutStringString`]

Puts a copy of pszData with its 0 as the value of the key pszKey (its characters, without its 0), replacing any value
it had.  For NULL or "" it passes a value of no bytes.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutKeyData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key of the iKeySize bytes at pvKey, replacing any
value it had.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::PutKeyInt`]

Puts iData (4 bytes) as the value of the key of the iKeySize bytes at pvKey, replacing any value it had.

- Returns: where the map keeps the value, or NULL if it couldn't be put.

### [`CMapAccess::PutKeyString`]

Puts a copy of pszData with its 0 as the value of the key of the iKeySize bytes at pvKey, replacing any value it had.
For NULL or "" it passes a value of no bytes.

- Returns: the copy, or NULL if it couldn't be put.

### [`CMapAccess::GetLongString`]

Returns the text kept for the key lliKey (its 8 bytes): where the map keeps it, not a copy.  It returns NULL if the
key has no value; a value that isn't text is returned all the same.

### [`CMapAccess::GetLongShort`]

Returns the int16 kept for the key lliKey (its 8 bytes), read from the value's first 2 bytes, or iNullValue if the key
has no value.

### [`CMapAccess::GetLongInt`]

Returns the int32 kept for the key lliKey (its 8 bytes), read from the value's first 4 bytes, or iNullValue if the key
has no value.

### [`CMapAccess::GetLongLong`]

Returns the int64 kept for the key lliKey (its 8 bytes), read from the value's first 8 bytes, or lliNullValue if the
key has no value.

### [`CMapAccess::GetLongChar`]

Returns the char kept for the key lliKey (its 8 bytes), read from the value's first 1 byte, or cNullValue if the key
has no value.

### [`CMapAccess::GetLongData`]

Returns where the map keeps the value of the key lliKey (its 8 bytes), or NULL if it has none.

- `piDataSize`: gets the value's size, or NULL.

### [`CMapAccess::GetLongPtr`]

Returns where the map keeps the pointer stored for the key lliKey (its 8 bytes), or NULL if it has none: not the
pointer itself, though it is declared void*.  The caller reads the pointer through it.

### [`CMapAccess::GetShortString`]

Returns the text kept for the key iKey (its 2 bytes): where the map keeps it, not a copy.  It returns NULL if the key
has no value; a value that isn't text is returned all the same.

### [`CMapAccess::GetShortShort`]

Returns the int16 kept for the key iKey (its 2 bytes), read from the value's first 2 bytes, or iNullValue if the key
has no value.

### [`CMapAccess::GetShortInt`]

Returns the int32 kept for the key iKey (its 2 bytes), read from the value's first 4 bytes, or iNullValue if the key
has no value.

### [`CMapAccess::GetShortLong`]

Returns the int64 kept for the key iKey (its 2 bytes), read from the value's first 8 bytes, or iNullValue if the key
has no value.

### [`CMapAccess::GetShortChar`]

Returns the char kept for the key iKey (its 2 bytes), read from the value's first 1 byte, or cNullValue if the key has
no value.

### [`CMapAccess::GetShortData`]

Returns where the map keeps the value of the key iKey (its 2 bytes), or NULL if it has none.

- `piDataSize`: gets the value's size, or NULL.

### [`CMapAccess::GetShortPtr`]

Returns where the map keeps the pointer stored for the key iKey (its 2 bytes), or NULL if it has none: not the pointer
itself, though it is declared void*.  The caller reads the pointer through it.

### [`CMapAccess::GetIntString`]

Returns the text kept for the key iKey (its 4 bytes): where the map keeps it, not a copy.  It returns NULL if the key
has no value; a value that isn't text is returned all the same.

### [`CMapAccess::GetIntShort`]

Meant to return the int16 kept for the key iKey (its 4 bytes), or iNullValue if it has none.  It looks the key up by 2
bytes, not 4, so it finds the key of iKey's first 2 bytes, as GetShortShort would, and never a key PutIntShort put.

### [`CMapAccess::GetIntInt`]

Returns the int32 kept for the key iKey (its 4 bytes), read from the value's first 4 bytes, or iNullValue if the key
has no value.

### [`CMapAccess::GetIntLong`]

Returns the int64 kept for the key iKey (its 4 bytes), read from the value's first 8 bytes, or iNullValue if the key
has no value.

### [`CMapAccess::GetIntChar`]

Returns the char kept for the key iKey (its 4 bytes), read from the value's first 1 byte, or cNullValue if the key has
no value.

### [`CMapAccess::GetIntData`]

Returns where the map keeps the value of the key iKey (its 4 bytes), or NULL if it has none.

- `piDataSize`: gets the value's size, or NULL.

### [`CMapAccess::GetIntPtr`]

Returns where the map keeps the pointer stored for the key iKey (its 4 bytes), or NULL if it has none: not the pointer
itself, though it is declared void*.  The caller reads the pointer through it.

### [`CMapAccess::GetStringData`]

Returns where the map keeps the value of the key pszKey (its characters, without its 0), or NULL if it has none.

- `piDataSize`: gets the value's size, or NULL.

### [`CMapAccess::GetStringString`]

Returns the text kept for the key pszKey (its characters, without its 0): where the map keeps it, not a copy.  It
returns NULL if the key has no value; a value that isn't text is returned all the same.

### [`CMapAccess::GetStringChar`]

Returns the char kept for the key pszKey (its characters, without its 0), read from the value's first 1 byte, or
cNullValue if the key has no value.

### [`CMapAccess::GetStringShort`]

Returns the int16 kept for the key pszKey (its characters, without its 0), read from the value's first 2 bytes, or
iNullValue if the key has no value.

### [`CMapAccess::GetStringInt`]

Returns the int32 kept for the key pszKey (its characters, without its 0), read from the value's first 4 bytes, or
iNullValue if the key has no value.

### [`CMapAccess::GetStringLong`]

Returns the int64 kept for the key pszKey (its characters, without its 0), read from the value's first 8 bytes, or
iNullValue if the key has no value.

### [`CMapAccess::GetStringPtr`]

Returns where the map keeps the pointer stored for the key pszKey (its characters, without its 0), or NULL if it has
none: not the pointer itself, though it is declared void*.  The caller reads the pointer through it.

### [`CMapAccess::GetKeyString`]

Returns the text kept for the key of the iKeySize bytes at pvKey: where the map keeps it, not a copy.  It returns NULL
if the key has no value; a value that isn't text is returned all the same.

### [`CMapAccess::GetKeyData`]

Returns where the map keeps the value of the key of the iKeySize bytes at pvKey, or NULL if it has none.

- `piDataSize`: gets the value's size, or NULL.

### [`CMapAccess::GetKeyShort`]

Returns the int16 kept for the key of the iKeySize bytes at pvKey, read from the value's first 2 bytes, or iNullValue
if the key has no value.

### [`CMapAccess::GetKeyInt`]

Returns the int32 kept for the key of the iKeySize bytes at pvKey, read from the value's first 4 bytes, or iNullValue
if the key has no value.

### [`CMapAccess::GetKeyLong`]

Returns the int64 kept for the key of the iKeySize bytes at pvKey, read from the value's first 8 bytes, or
lliNullValue if the key has no value.

### [`CMapAccess::HasShort`]

Whether the key iKey (its 2 bytes) has a value.

### [`CMapAccess::HasInt`]

Whether the key iKey (its 4 bytes) has a value.

### [`CMapAccess::HasLong`]

Whether the key lliKey (its 8 bytes) has a value.

### [`CMapAccess::HasString`]

Whether the key pszKey (its characters, without its 0) has a value.

### [`CMapAccess::HasKey`]

Whether the key of the iKeySize bytes at pvKey has a value.

### [`CMapAccess::DeleteShort`]

Removes the key iKey (its 2 bytes) and its value.

- Returns: false if it had none.

### [`CMapAccess::DeleteInt`]

Removes the key iKey (its 4 bytes) and its value.

- Returns: false if it had none.

### [`CMapAccess::DeleteLong`]

Removes the key lliKey (its 8 bytes) and its value.

- Returns: false if it had none.

### [`CMapAccess::DeleteString`]

Removes the key pszKey (its characters, without its 0) and its value.

- Returns: false if it had none.

### [`CMapAccess::DeleteKey`]

Removes the key of the iKeySize bytes at pvKey and its value.

- Returns: false if it had none.

### [`CMapAccess::DataSizeInt`]

Returns the size of the value of the key iKey (its 2 bytes), or 0 if it has none.  Its name and DataSizeShort's are
swapped: this one takes an int16, the Short key.

### [`CMapAccess::DataSizeShort`]

Returns the size of the value of the key iKey (its 4 bytes), or 0 if it has none.  Its name and DataSizeInt's are
swapped: this one takes an int32, the Int key.

### [`CMapAccess::DataSizeLong`]

Returns the size of the value of the key lliKey (its 8 bytes), or 0 if it has none.

### [`CMapAccess::DataSizeString`]

Returns the size of the value of the key pszKey (its characters, without its 0), or 0 if it has none.

### [`CMapAccess::DataSizeKey`]

Returns the size of the value of the key of the iKeySize bytes at pvKey, or 0 if it has none.

### [`CMapAccess::CreateIterator`]

Allocates an iterator over the map's values, for the caller to free with FreeIterator.  It is pure virtual:
[`CMapMapAccess`] makes a [`CMapMapIterator`] and [`CIndexMapAccess`] a [`CIndexMapIterator`].

- Returns: the iterator, not yet started: its first [`CMapIterator::Iterate`] gives the first value.

### [`CMapAccess::FreeIterator`]

Kills and frees an iterator CreateIterator made.  It is pure virtual.

### [`CMapAccess::GetString`]

Returns where the map keeps the value of the key of the iKeySize bytes at pvKey, as a char*, or NULL if it has none.
The Get forms ending String call it.

### [`CMapAccess::Put`]

Puts a copy of the iDataSize bytes at pvData as the value of the key of the iKeySize bytes at pvKey, replacing any
value it had.  It is pure virtual: each derived class puts it in its map.  Every Put form calls it.

- Returns: where the map keeps the copy, or NULL if it couldn't be put.

### [`CMapAccess::Get`]

Finds the value of the key of the iKeySize bytes at pvKey.  It is pure virtual: each derived class asks its map.
Every Get form calls it.

- `piDataSize`: gets the value's size, or NULL.
- Returns: where the map keeps the value, or NULL if the key has none.

### [`CMapAccess::DataSize`]

Returns the size of the value of the key of the iKeySize bytes at pvKey, or 0 if it has none.  It is pure virtual.

### [`CMapAccess::Remove`]

Removes the key of the iKeySize bytes at pvKey and its value.  It is pure virtual.

- Returns: false if the key had no value.

### [`CMapAccess::Has`]

Whether the key of the iKeySize bytes at pvKey has a value.  It is pure virtual.
