## [`CExternalString`]

A piece of text held elsewhere: a pointer and a length, nothing copied.  It names a run of characters inside a longer
text, which needn't end with a zero there, and allocates nothing: the text must outlast it and must not move.  It
has no Kill.  The C++ preprocessor (CppCompilerLib) names its tokens, the names of its defines and its header paths
this way, as pieces of the file it is reading, and [`CTextPositionPrinter`] can be given the text it prints a
position in as one.

Both fields are public and the users read them directly.  [`CCharsBase::Init(CExternalString*)`] and
[`CCharsBase::Append(CExternalString*)`] copy the piece into a string when a zero terminated copy is wanted.

### [`CExternalString::msz`]

The piece's first character, in the text it is a piece of, or NULL when it names nothing.  Init and Clear set it.

### [`CExternalString::miLen`]

How many characters the piece has.  Init and Clear set it.

### [`CExternalString::Init`]

Sets the piece.

- Init(void) makes it name nothing: a NULL pointer and no length, as Clear does.
- Init(sz, iLen) makes it the iLen characters starting at sz.
- Init(szStart, szLastCharInclusive) makes it the characters from szStart up to and including the one
  szLastCharInclusive points at.  With a NULL szLastCharInclusive it is szStart up to its zero, and if
  szLastCharInclusive is before szStart it is szStart with no length.  So this form can't make an empty piece from
  two pointers into a text: the same pointer twice is one character.

### [`CExternalString::Clear`]

Makes it name nothing: msz NULL and miLen 0.

### [`CExternalString::EndInclusive`]

Returns a pointer to the piece's last character, the one Init(szStart, szLastCharInclusive) was given.

- Returns: the last character; NULL if the piece has no length.

### [`CExternalString::Dump`]

Prints the piece and a line feed to the debug output, through a [`CChars`] copy of it ([`CCharsBase::Dump`]).

### [`CExternalString::Equals`]

Whether the piece has the same characters as another, compared a byte at a time, so the case must match.
Equals(pcOther) compares with another piece, and Equals(sz) with a zero terminated string.  Two pieces of no
length are equal wherever they point.
