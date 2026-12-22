## [`CIndexTemplate`]

CIndexBlock with keys of bytes and values of type D.  D is the class template's parameter: a key is any run of bytes
given with its size, as for [`CIndexBlock`], and each value a block of sizeof(D) bytes that stays where it is until
its key is put again or removed.  The values are copied as bytes: no constructor, Init or Kill of D is called.

SupportLib's [`CFontDescription`] keeps its glyphs in one, D an [`SGlyphDescription`] and each key a character's
bytes: [`CFontDescription::PutGlyph`] puts a description and fills it in place.  [`CIndexPtr`] is this class with D a
pointer.

Two of its members are broken.  The three argument Get doesn't compile, so nothing calls it.  The
[`SIndexTreeMemoryIterator`] forms of StartIteration and Iterate hand back the pointer stored at the start of each
value rather than the value, as [`CIndexBlock::StartIteration`] does: [`CFontDescription::CalculateWidths`] uses the
[`SIndexTreeMemoryUnsafeIterator`] forms for that reason.

### [`CIndexTemplate::Get`]

Finds the value of the key iKeySize bytes long at puiKey.  The value isn't copied: what is handed back is where it is
in the index.  The three argument form passes ppvData, a D**, where [`CIndexBlock::Get`] takes a void**, so a call to
it doesn't compile.

- Returns: the two argument form, the value, or NULL if the key has none.

### [`CIndexTemplate::Put`]

Puts a value of sizeof(D) bytes for the key, freeing any value it had.  The two argument form leaves it uninitialised
for the caller to fill; the three argument form copies sizeof(D) bytes from pvData into it.

- `pvData`: the value to copy.
- Returns: the value, or whether it was made.  As with [`CIndexBlock::Put(uint8*, size, size)`], a value the tree
  refused (an empty key, or one longer than its most) is returned all the same.

### [`CIndexTemplate::Remove`]

Removes the key and frees its value ([`CIndexBlock::Remove`]).

- Returns: false if the key had no value.

### [`CIndexTemplate::DataSize`]

Returns the size of the key's value, sizeof(D), or 0 if it has none.

### [`CIndexTemplate::HasKey`]

Whether the key has a value.

### [`CIndexTemplate::StartIteration`]

Starts a walk of the keys in the order of their bytes ([`CIndexBlock::StartIteration`]), and hands back the first key
and its value.  The [`SIndexTreeMemoryUnsafeIterator`] form gives the value in ppvData.  The
[`SIndexTreeMemoryIterator`] form gives the first sizeof(void*) bytes of the value, read as a pointer, which is right
only if D is a pointer.

- `psIterator`: keeps the walk's place, for Iterate.
- `pvDestKey`: gets the key's bytes, ended with a 0 if there is room, or NULL.
- `puiKeySize`: gets the key's size, or NULL.
- `uiMaxKeySize`: the room at pvDestKey.
- `ppvData`: gets the value, as above, or NULL.
- Returns: false if the index is empty.

### [`CIndexTemplate::Iterate`]

Moves the walk StartIteration started on to the next key, and hands back the key and its value as StartIteration
does.

- Returns: false when there are no more keys.
