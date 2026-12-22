## [`CIndexStringTemplate`]

CIndexBlock with keys of text and values of type D.  D is the class template's parameter: each key is a text, as for
[`CIndexStringBlock`], and each value a block of sizeof(D) bytes that stays where it is until its key is put again or
removed.  The values are copied as bytes: no constructor, Init or Kill of D is called.

The calls it doesn't declare (HasKey, Remove, GetLongestPartial, and the walks) are CIndexStringBlock's and
[`CIndexBlock`]'s, which give a value as a void*.  [`CIndexStringPrimitive`] is this class with the values handed
back by value.  Nothing outside TestBaseLib (TestIndexString) declares one.

### [`CIndexStringTemplate::Get`]

Finds the value of the key szKey ([`CIndexStringBlock::Get`]).  The value isn't copied: what is handed back is where
it is in the index.

- `szKey`: the key's first character.
- `szLastCharInclusive`: the key's last character, or NULL to end it at the text's 0.
- Returns: the value, or NULL if the key has none.

### [`CIndexStringTemplate::Put`]

Puts a value of sizeof(D) bytes for the key szKey, freeing any value it had.  The two argument form leaves it
uninitialised for the caller to fill; the three argument form copies psData's bytes into it.

- `szKey`: the key's first character.
- `psData`: the value to copy.
- `szLastCharInclusive`: the key's last character, or NULL to end it at the text's 0.
- Returns: the value, or whether it was made.  An empty key, or one longer than the tree's most, is reported as made
  though the index doesn't hold it ([`CIndexBlock::Put(uint8*, size, size)`]).
