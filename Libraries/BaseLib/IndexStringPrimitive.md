## [`CIndexStringPrimitive`]

CIndexBlock with keys of text and values of type D, returned by value.  D is the class template's parameter, meant for
a number: it is a [`CIndexStringTemplate`] whose Get returns a copy of the value, or a value the caller gives for a
key that has none (-1 unless given), and whose walk copies each value out.  [`CIndexStringInt`] is this class with D
an int.  Nothing outside TestBaseLib (TestIndexString) uses it.

Its Get and HasKey take the null value before szLastCharInclusive, so a key that ends before its text's 0 needs a null
value given too.  HasKey doesn't use it.

### [`CIndexStringPrimitive::Get`]

Returns the value of the key szKey, copied, or sNullValue if the key has none.  A value equal to sNullValue reads the
same as no key: HasKey tells them apart.

- `szKey`: the key's first character.
- `sNullValue`: what to return for a key with no value.
- `szLastCharInclusive`: the key's last character, or NULL to end it at the text's 0.

### [`CIndexStringPrimitive::HasKey`]

Whether the key szKey has a value ([`CIndexStringBlock::HasKey`]).  sNullValue isn't used: it is there so that the
arguments line up with Get's, and has to be given to give szLastCharInclusive.  Nothing calls it.

### [`CIndexStringPrimitive::Put`]

Puts a copy of sData as the value of the key szKey, freeing any value it had ([`CIndexStringTemplate::Put`]).

- `szKey`: the key's first character.
- `sData`: the value.
- `szLastCharInclusive`: the key's last character, or NULL to end it at the text's 0.
- Returns: whether the value was made.  An empty key, or one longer than the tree's most, is reported as made though
  the index doesn't hold it ([`CIndexBlock::Put(uint8*, size, size)`]).

### [`CIndexStringPrimitive::StartIteration`]

Starts a walk of the keys in the order of their characters ([`CIndexBlock::StartIteration`], the
[`SIndexTreeMemoryUnsafeIterator`] form), and copies the first key's value into pvData.

- `psIterator`: keeps the walk's place, for Iterate.
- `pvData`: gets the value; it must not be NULL.
- `pvDestKey`: gets the key's characters, ended with a 0 if there is room, or NULL.
- `puiKeySize`: gets the key's length, or NULL.
- `uiMaxKeySize`: the room at pvDestKey.
- Returns: false if the index is empty.

### [`CIndexStringPrimitive::Iterate`]

Moves the walk StartIteration started on to the next key, and copies its value and key out as StartIteration does.
Putting or removing keys between steps breaks the walk.

- Returns: false when there are no more keys.
