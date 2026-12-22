## [`CIndexStringBlock`]

CIndexBlock with keys of text and values of any size.  A key is a text's characters, without the 0 that ends it, so
"Inter" and "Interstellar" share the nodes of their first five characters, and
[`CIndexStringBlock::GetLongestPartial`] finds the longest key that starts a text.  Each call takes the key's
characters, works out its length and passes both to the [`CIndexBlock`] form of the same name.

Every call takes szLastCharInclusive, the key's last character, for a key that is part of a longer text: the key is
then the characters from szKey to it.  NULL, the default, takes the text to its 0.  A last character before szKey, or
an empty text, makes an empty key, which the index never holds: Get finds nothing, and Put returns a block that it
then leaks ([`CIndexBlock::Put(uint8*, size, size)`]).

CppCompilerLib's [`CASCIITree`] keeps names in one, each value an [`SASCIINameIndex`] of its own size: the name's ID
and a copy of the name.  It walks them with the [`CIndexBlock::StartIteration`] it inherits.  [`CIndexStringTemplate`]
is this class with each value of one type.

### [`CIndexStringBlock::Get`]

Finds the value of the key szKey.  The value isn't copied: what is handed back is its block in the index.

- `szKey`: the key's first character.
- `ppvData`: gets the value's block, or NULL.
- `piDataSize`: gets the value's size, or NULL.
- `szLastCharInclusive`: the key's last character, or NULL to end it at the text's 0.
- Returns: the four argument form, whether the key has a value; the two argument form, the block, or NULL.

### [`CIndexStringBlock::GetLongestPartial`]

Finds the value of the longest key that starts szKey: the whole text if it is a key, else the longest of its
beginnings that is ([`CIndexBlock::GetLongestPartial`]).  The four argument form takes szKey and szLastCharInclusive
as char*, not const char*, so a const text can't be passed to it.

- `szKey`: the text's first character.
- `ppvData`: gets the value's block, or NULL.
- `piDataSize`: gets the value's size, or NULL.
- `szLastCharInclusive`: the text's last character, or NULL to end it at its 0.
- Returns: the four argument form, whether any beginning is a key; the two argument form, the block, or NULL.

### [`CIndexStringBlock::Put`]

Puts a value of iDataSize bytes for the key szKey, freeing any value it had.  The three argument form leaves the block
uninitialised for the caller to fill; the four argument form copies pvData into it.

- `szKey`: the key's first character.
- `pvData`: the value's bytes to copy.
- `iDataSize`: the value's size.
- `szLastCharInclusive`: the key's last character, or NULL to end it at the text's 0.
- Returns: the block, or whether it was made.  An empty key or one longer than the tree's most is reported as made, as
  above.

### [`CIndexStringBlock::HasKey`]

Whether the key szKey, to szLastCharInclusive or its 0, has a value.

### [`CIndexStringBlock::Remove`]

Removes the key szKey, to szLastCharInclusive or its 0, and frees its value ([`CIndexBlock::Remove`]).

- Returns: false if the key had no value.
