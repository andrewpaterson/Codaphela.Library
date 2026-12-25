## [`CIndexAccess`]

Typed keys and values over an index, PutIntInt and the rest; values copied.  Each call turns its key and value
into bytes and calls the protected Put, Get, Remove, Has, DataSize, Flush or Evict, which a derived class implements
on its index.  The index may keep its values on disk and out of memory, so a Get copies the value out rather than
returning where it is: a number is returned, a text or data is copied into the caller's buffer.  [`CMapAccess`] is the
same family for maps in memory, whose values stay where they are.

The derived classes are [`CIndexTreeMemoryAccess`] (a [`CIndexTreeMemory`]), [`CIndexTreeFileAccess`] (a
[`CIndexTreeFile`]), [`CIndexTreeEvictingAccess`] (a [`CIndexTreeEvicting`]), [`CIndexedDataAccess`] (a
[`CIndexedData`]) and [`CMapIndexAccess`] (a [`CMapBlock`]).  StandardLib's [`CNamedIndexedObjects`] uses the first to
find, add and remove objects' names ([`CNamedIndexedObjects::Get`]); the rest are used by TestBaseLib's tests, which
make the same calls through several of them (TestIndexTreeAccess, TestIndexAccess).

A call's name says its key, then its value:

- The key: Long, the 8 bytes of an int64; Int, the 4 bytes of an int32; Short, the 2 bytes of an int16; String, a
  text's characters without its 0 (none for NULL or ""); Key, bytes the caller gives with their size.  A String key of
  2, 4 or 8 characters is the same key as a number's bytes.
- The value: Ptr, a pointer itself; Short, Int, Long and Char, the number's bytes; String, a text with its 0; Data,
  bytes the caller gives with their size.

A Get of a number returns the null value given (-1 unless another is) for a key whose value isn't the number's size,
and a Get of a pointer NULL.  These are declared but not defined, so a call to one fails to link: every form with a
Short key; GetLongShort, GetIntShort, GetStringShort and GetKeyShort; GetKeyLong; DeleteInt; and the int16 and int32
forms of DataSizeLong and FlushLong.  The access doesn't own its index: the caller Inits the index first and Kills the
access before it.

### [`CIndexAccess::Init`]

Does nothing.  Each derived class's Init calls it.

### [`CIndexAccess::Kill`]

Does nothing.  The derived classes' Kills forget their index and call it.

- Returns: true.

### [`CIndexAccess::Flush`]

`Flush()` writes every change the index holds to its files; `Flush(puiKey, iKeySize)`, protected, writes one key's.
Both are pure virtual: an index on disk writes ([`CIndexTreeFileAccess::Flush`], [`CIndexedDataAccess::Flush`]), and
one in memory only ([`CIndexTreeMemoryAccess`], [`CMapIndexAccess`]) writes nothing, `Flush()` returning true and the
one key form whether the key has a value.  FlushLong, FlushString and FlushKey call the second.

- Returns: false if a write failed; for one key, also if the key has no value, isn't in memory or is in a
  [`CIndexedDataAccess`], which can't write one key by itself.

### [`CIndexAccess::NumElements`]

How many keys have values.  It is pure virtual: each derived class asks its index.

### [`CIndexAccess::ValidateIndex`]

Checks the index's structure.  It is pure virtual: [`CMapIndexAccess`] returns true without checking.

- Returns: whether it is sound.

### [`CIndexAccess::Dump`]

Prints the index.  It is pure virtual: each derived class has its index print itself.

### [`CIndexAccess::PutLongPtr`]

Puts the pointer pvPointer itself, not what it points at, as the value of the key lliKey (its 8 bytes), replacing any
value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutLongShort`]

Puts iData (2 bytes) as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutLongInt`]

Puts iData (4 bytes) as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutLongChar`]

Puts cData (1 byte) as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutLongString`]

Puts a copy of pszData with its 0 as the value of the key lliKey (its 8 bytes), replacing any value it had.  NULL is put
as "".

- Returns: whether it was put.

### [`CIndexAccess::PutLongData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutLongLong`]

Puts lliData (8 bytes) as the value of the key lliKey (its 8 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutShortPtr`]

Meant to put the pointer pvPointer itself, not what it points at, as the value of the key iKey (its 2 bytes).  It is
declared but not defined: a call to it fails to link.

### [`CIndexAccess::PutShortShort`]

Meant to put iData (2 bytes) as the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it
fails to link.

### [`CIndexAccess::PutShortInt`]

Meant to put iData (4 bytes) as the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it
fails to link.

### [`CIndexAccess::PutShortLong`]

Meant to put lliData (8 bytes) as the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to
it fails to link.

### [`CIndexAccess::PutShortChar`]

Meant to put cData (1 byte) as the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it
fails to link.

### [`CIndexAccess::PutShortString`]

Meant to put a copy of pszData with its 0 as the value of the key iKey (its 2 bytes).  It is declared but not defined:
a call to it fails to link.

### [`CIndexAccess::PutShortData`]

Meant to put a copy of the iDataSize bytes at pvData as the value of the key iKey (its 2 bytes).  It is declared but
not defined: a call to it fails to link.

### [`CIndexAccess::PutIntPtr`]

Puts the pointer pvPointer itself, not what it points at, as the value of the key iKey (its 4 bytes), replacing any
value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutIntShort`]

Puts iData (2 bytes) as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutIntInt`]

Puts iData (4 bytes) as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutIntLong`]

Puts lliData (8 bytes) as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutIntChar`]

Puts cData (1 byte) as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutIntString`]

Puts a copy of pszData with its 0 as the value of the key iKey (its 4 bytes), replacing any value it had.  NULL is put
as "".

- Returns: whether it was put.

### [`CIndexAccess::PutIntData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key iKey (its 4 bytes), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutStringPtr`]

Puts the pointer pvPointer itself, not what it points at, as the value of the key pszKey (its characters, without its
0), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutStringData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key pszKey (its characters, without its 0), replacing
any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutStringChar`]

Puts cData (1 byte) as the value of the key pszKey (its characters, without its 0), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutStringShort`]

Puts iData (2 bytes) as the value of the key pszKey (its characters, without its 0), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutStringInt`]

Puts iData (4 bytes) as the value of the key pszKey (its characters, without its 0), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutStringLong`]

Puts lliData (8 bytes) as the value of the key pszKey (its characters, without its 0), replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutStringString`]

Puts a copy of pszData with its 0 as the value of the key pszKey (its characters, without its 0), replacing any value
it had.  NULL is put as "".

- Returns: whether it was put.

### [`CIndexAccess::PutKeyData`]

Puts a copy of the iDataSize bytes at pvData as the value of the key of the iKeySize bytes at puiKey, replacing any
value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutKeyShort`]

Puts iData (2 bytes) as the value of the key of the iKeySize bytes at puiKey, replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutKeyInt`]

Puts iData (4 bytes) as the value of the key of the iKeySize bytes at puiKey, replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutKeyLong`]

Puts lliData (8 bytes) as the value of the key of the iKeySize bytes at puiKey, replacing any value it had.

- Returns: whether it was put.

### [`CIndexAccess::PutKeyString`]

Puts a copy of pszData with its 0 as the value of the key of the iKeySize bytes at puiKey, replacing any value it had.
NULL is put as "".

- Returns: whether it was put.

### [`CIndexAccess::GetLongString`]

Copies the text kept for the key lliKey (its 8 bytes) into pszDest, at most uiMaxDataSize bytes, and returns pszDest.
If the key has no value it returns NULL and sets pszDest to "".  0 for uiMaxDataSize copies the whole value, so
pszDest must have room for it; a value cut short isn't ended with a 0.

- `pszDest`: gets the text.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.

### [`CIndexAccess::GetLongShort`]

Meant to return the value of the key lliKey (its 8 bytes).  It is declared but not defined: a call to it fails to
link.

### [`CIndexAccess::GetLongInt`]

Returns the int32 kept for the key lliKey (its 8 bytes), or iNullValue if the key has no value or its value isn't 4
bytes.

### [`CIndexAccess::GetLongLong`]

Returns the int64 kept for the key lliKey (its 8 bytes), or lliNullValue if the key has no value or its value isn't 8
bytes.

### [`CIndexAccess::GetLongChar`]

Returns the char kept for the key lliKey (its 8 bytes), or cNullValue if the key has no value or its value isn't 1
byte.

### [`CIndexAccess::GetLongData`]

Copies the value of the key lliKey (its 8 bytes) into pvData, at most uiMaxDataSize bytes.

- `pvData`: gets the value.
- `piDataSize`: gets the value's whole size, or NULL.  It is good only if the key has a value.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the key has a value.

### [`CIndexAccess::GetLongPtr`]

Returns the pointer kept for the key lliKey (its 8 bytes), copied out, or NULL if the key has no value or its value
isn't a pointer's size.

### [`CIndexAccess::GetShortString`]

Meant to return the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::GetShortShort`]

Meant to return the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::GetShortInt`]

Meant to return the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::GetShortLong`]

Meant to return the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::GetShortChar`]

Meant to return the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::GetShortPtr`]

Meant to return the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::GetShortData`]

Meant to return the value of the key iKey (its 2 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::GetIntString`]

Copies the text kept for the key iKey (its 4 bytes) into pszDest, at most uiMaxDataSize bytes, and returns pszDest.
If the key has no value it returns NULL and sets pszDest to "".  0 for uiMaxDataSize copies the whole value, so
pszDest must have room for it; a value cut short isn't ended with a 0.

- `pszDest`: gets the text.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.

### [`CIndexAccess::GetIntShort`]

Meant to return the value of the key iKey (its 4 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::GetIntInt`]

Returns the int32 kept for the key iKey (its 4 bytes), or iNullValue if the key has no value or its value isn't 4
bytes.

### [`CIndexAccess::GetIntLong`]

Returns the int64 kept for the key iKey (its 4 bytes), or iNullValue if the key has no value or its value isn't 8
bytes.

### [`CIndexAccess::GetIntChar`]

Returns the char kept for the key iKey (its 4 bytes), or cNullValue if the key has no value or its value isn't 1 byte.

### [`CIndexAccess::GetIntPtr`]

Returns the pointer kept for the key iKey (its 4 bytes), copied out, or NULL if the key has no value or its value isn't
a pointer's size.

### [`CIndexAccess::GetIntData`]

Copies the value of the key iKey (its 4 bytes) into pvData, at most uiMaxDataSize bytes.

- `pvData`: gets the value.
- `piDataSize`: gets the value's whole size, or NULL.  It is good only if the key has a value.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the key has a value.

### [`CIndexAccess::GetStringData`]

Copies the value of the key pszKey (its characters, without its 0) into pvData, at most uiMaxDataSize bytes.

- `pvData`: gets the value.
- `piDataSize`: gets the value's whole size, or NULL.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the key has a value; false for an empty pszKey.

### [`CIndexAccess::GetStringString`]

Copies the text kept for the key pszKey (its characters, without its 0).  The form taking pszDest copies it there, as
GetLongString does.  The form without returns a [`CChars`] of its own, for the caller to Kill: empty if pszKey is
empty, the key has no value or there is no memory for it, else as long as the value, its 0 counted, so the CChars's
length is one more than its text's.

- `pszDest`: gets the text.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: pszDest, or NULL if the key has no value; or the CChars.

### [`CIndexAccess::GetStringChar`]

Returns the char kept for the key pszKey (its characters, without its 0), or cNullValue if the key has no value or its
value isn't 1 byte.

### [`CIndexAccess::GetStringShort`]

Meant to return the value of the key pszKey (its characters, without its 0).  It is declared but not defined: a call
to it fails to link.

### [`CIndexAccess::GetStringInt`]

Returns the int32 kept for the key pszKey (its characters, without its 0), or iNullValue if the key has no value or
its value isn't 4 bytes.

### [`CIndexAccess::GetStringLong`]

Returns the int64 kept for the key pszKey (its characters, without its 0), or iNullValue if the key has no value or
its value isn't 8 bytes.

### [`CIndexAccess::GetStringPtr`]

Returns the pointer kept for the key pszKey (its characters, without its 0), copied out, or NULL if pszKey is empty,
the key has no value or its value isn't a pointer's size.

### [`CIndexAccess::GetKeyString`]

Copies the text kept for the key of the iKeySize bytes at puiKey into pszDest, at most uiMaxDataSize bytes, and
returns pszDest.  If the key has no value it returns NULL and sets pszDest to "".  0 for uiMaxDataSize copies the
whole value, so pszDest must have room for it; a value cut short isn't ended with a 0.

- `pszDest`: gets the text.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.

### [`CIndexAccess::GetKeyData`]

Copies the value of the key of the iKeySize bytes at puiKey into pvData, at most uiMaxDataSize bytes.

- `pvData`: gets the value.
- `piDataSize`: gets the value's whole size, or NULL.  It is good only if the key has a value.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the key has a value.

### [`CIndexAccess::GetKeyShort`]

Meant to return the value of the key of the iKeySize bytes at puiKey.  It is declared but not defined: a call to it
fails to link.

### [`CIndexAccess::GetKeyInt`]

Returns the int32 kept for the key of the iKeySize bytes at puiKey, or iNullValue if the key has no value or its
value isn't 4 bytes.

### [`CIndexAccess::GetKeyLong`]

Meant to return the value of the key of the iKeySize bytes at puiKey.  It is declared but not defined: a call to it
fails to link.

### [`CIndexAccess::HasShort`]

Meant to say whether the key iKey (its 2 bytes) has a value.  It is declared but not defined: a call to it fails to
link.

### [`CIndexAccess::HasInt`]

Whether the key iKey (its 4 bytes) has a value.

### [`CIndexAccess::HasLong`]

Whether the key lliKey (its 8 bytes) has a value.

### [`CIndexAccess::HasString`]

Whether the key pszKey (its characters, without its 0) has a value.

### [`CIndexAccess::HasKey`]

Whether the key of the iKeySize bytes at puiKey has a value.

### [`CIndexAccess::DeleteShort`]

Meant to remove the key iKey (its 2 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::DeleteInt`]

Meant to remove the key iKey (its 4 bytes).  It is declared but not defined: a call to it fails to link.

### [`CIndexAccess::DeleteLong`]

Removes the key lliKey (its 8 bytes) and its value.

- Returns: false if it had none, or it couldn't be removed.

### [`CIndexAccess::DeleteString`]

Removes the key pszKey (its characters, without its 0) and its value.

- Returns: false if it had none, or it couldn't be removed.

### [`CIndexAccess::DeleteKey`]

Removes the key of the iKeySize bytes at puiKey and its value.

- Returns: false if it had none, or it couldn't be removed.

### [`CIndexAccess::DataSizeLong`]

Returns the size of the value of the key lliKey (its 8 bytes), or 0 if it has none.  The forms taking an int16 and an
int32 are declared but not defined: a call to either fails to link, and a call with an int16 or int32 key picks them.

### [`CIndexAccess::DataSizeString`]

Returns the size of the value of the key pszKey (its characters, without its 0), or 0 if it has none.

### [`CIndexAccess::DataSizeKey`]

Returns the size of the value of the key of the iKeySize bytes at puiKey, or 0 if it has none.

### [`CIndexAccess::FlushLong`]

Writes the key lliKey (its 8 bytes) and its value to the index's files if they have changed: it calls the protected
Flush, which each derived class implements.  An index in memory only says whether the key has a value.  The forms
taking an int16 and an int32 are declared but not defined: a call to either fails to link, and a call with an int16 or
int32 key picks them.

- Returns: false if the key couldn't be written, has no value, or isn't in memory, even if its value is safe on disk;
  always false for a [`CIndexedDataAccess`], which can't write one key by itself.

### [`CIndexAccess::FlushString`]

Writes the key pszKey (its characters, without its 0) and its value to the index's files if they have changed: it
calls the protected Flush, which each derived class implements.  An index in memory only says whether the key has a
value.

- Returns: false if the key couldn't be written, has no value, or isn't in memory, even if its value is safe on disk;
  always false for a [`CIndexedDataAccess`], which can't write one key by itself.

### [`CIndexAccess::FlushKey`]

Writes the key of the iKeySize bytes at puiKey and its value to the index's files if they have changed: it calls the
protected Flush, which each derived class implements.  An index in memory only says whether the key has a value.

- Returns: false if the key couldn't be written, has no value, or isn't in memory, even if its value is safe on disk;
  always false for a [`CIndexedDataAccess`], which can't write one key by itself.

### [`CIndexAccess::EvictInt`]

Frees the key iKey (its 4 bytes) and its value from memory, leaving them in the index's files: it calls the protected
Evict, which each derived class implements.  An index in memory only can't evict.

- Returns: false if the key wasn't evicted.

### [`CIndexAccess::EvictLong`]

Frees the key lliKey (its 8 bytes) and its value from memory, leaving them in the index's files: it calls the
protected Evict, which each derived class implements.  An index in memory only can't evict.

- Returns: false if the key wasn't evicted.

### [`CIndexAccess::EvictString`]

Frees the key pszKey (its characters, without its 0) and its value from memory, leaving them in the index's files: it
calls the protected Evict, which each derived class implements.  An index in memory only can't evict.

- Returns: false if the key wasn't evicted.

### [`CIndexAccess::EvictKey`]

Frees the key of the iKeySize bytes at puiKey and its value from memory, leaving them in the index's files: it calls
the protected Evict, which each derived class implements.  An index in memory only can't evict.

- Returns: false if the key wasn't evicted.

### [`CIndexAccess::CreateIterator`]

Allocates an iterator over the index's keys and values, for the caller to free with FreeIterator.  It is pure virtual:
[`CIndexedDataAccess`] and [`CMapIndexAccess`] return NULL, as they can't iterate.

- Returns: the iterator, not yet started, or NULL.

### [`CIndexAccess::FreeIterator`]

Kills and frees an iterator CreateIterator made.  It is pure virtual.

### [`CIndexAccess::GetSized`]

Copies the value of the key of the iKeySize bytes at puiKey into pvData if it is exactly uiDataSize bytes.  The GetLong
and GetInt functions that return an int32, an int64 or a char call it.

- Returns: false, with pvData left alone, if the key has no value or one of another size.

### [`CIndexAccess::GetString`]

Copies the value of the key of the iKeySize bytes at puiKey into pszDest, at most uiMaxDataSize bytes, and returns
pszDest.  If the key has no value it returns NULL and, if pszDest isn't NULL, sets it to "".  GetLongString,
GetIntString, GetStringString and GetKeyString call it.

- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.

### [`CIndexAccess::GetPtr`]

Returns the pointer kept for the key of the iKeySize bytes at puiKey, copied out, or NULL if the key has no value or
its value isn't a pointer's size.  GetLongPtr, GetIntPtr and GetStringPtr call it.

### [`CIndexAccess::Put`]

Puts a copy of the iDataSize bytes at pvData as the value of the key of the iKeySize bytes at puiKey, replacing any
value it had.  It is pure virtual: each derived class puts it in its index.  Every Put form calls it.

- Returns: whether it was put.

### [`CIndexAccess::Get`]

Copies the value of the key of the iKeySize bytes at puiKey into pvData, at most uiMaxDataSize bytes.  It is pure
virtual: each derived class reads its index.

- `pvData`: gets the value, or NULL to copy nothing.
- `piDataSize`: gets the value's whole size, or NULL.  It is good only if the key has a value.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the key has a value.

### [`CIndexAccess::DataSize`]

Returns the size of the value of the key of the iKeySize bytes at puiKey, or 0 if it has none.  It is pure virtual.

### [`CIndexAccess::Remove`]

Removes the key of the iKeySize bytes at puiKey and its value.  It is pure virtual; the Delete forms call it.

- Returns: false if the key had no value, or it couldn't be removed.

### [`CIndexAccess::Has`]

Whether the key of the iKeySize bytes at puiKey has a value.  It is pure virtual; the Has forms call it.

### [`CIndexAccess::Evict`]

Frees the key of the iKeySize bytes at puiKey from memory, leaving it in the index's files.  It is pure virtual: an
index on disk evicts ([`CIndexTreeFileAccess::Evict`], [`CIndexedDataAccess::Evict`]); one in memory only returns
false.  The Evict forms call it.

- Returns: false if the key wasn't evicted.
