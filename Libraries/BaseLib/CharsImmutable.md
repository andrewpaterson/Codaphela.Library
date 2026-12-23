## [`SStringAlloc`]

An allocated text: its mallocator, its characters and its length.  It is a [`CCharsImmutable`]'s text when it is too
long to be held in the object, one of the two members of [`UString`].

### [`SStringAlloc::pcMalloc`]

The mallocator the characters were allocated from.  It frees them, and [`CCharsImmutable::WriteString`] saves it.

### [`SStringAlloc::szString`]

The characters, zero terminated, in a block of exactly the length and one more.

### [`SStringAlloc::uiLength`]

How many characters there are, not counting the zero.

## [`UString`]

A CCharsImmutable's text: held in it when short, allocated when not.  It is a union, so the two members share the
same bytes, and [`CCharsImmutable::mbMallocated`] says which one is in use.  It is as big as the larger of them:
24 bytes in a 64 bit build, where the [`SStringAlloc`] is two pointers and a [`size`], though only
[`MAX_EMBEDDED_CHARS`] of them are used for a text held in it.

### [`UString::sStringAlloc`]

The text when it is allocated: where its characters are, how many, and whose memory they are in.

### [`UString::sz`]

The text when it is held in the object: up to 11 characters and the zero after them, [`MAX_EMBEDDED_CHARS`] bytes
in all.

## [`CCharsImmutable`]

A string set once and not grown, a short one held in the object itself.  It is for a name kept many times over, as
a markup tag's ([`CMarkupTag`]), an XML entity's, a calculator variable's, a font's, or an object's name in
StandardLib.  A text of up to 11 characters is held in the object and costs no allocation; a longer one is allocated
at its exact length, from the system allocator unless another mallocator is given.  The object is 32 bytes in a 64
bit build either way.

One of the Init functions makes it and Kill frees it; it has no constructor or destructor.  Nothing grows or edits
the text: Set replaces all of it.  It has the reading functions of [`CChars`] (Equals, Contains, Find, StartsWith
and the rest), written again here, and [`ARRAY_ELEMENT_NOT_FOUND`] is their not found.  Lengths and indices are in
bytes and case is ASCII's.

Three faults, each said again at its member:

- Set crashes when a text held in the object is replaced by one too long to be.
- SubStringEquals answers true when the string ends before the text it is asked about does, so StartsWith says
  "abc" starts with "abcdef".  [`CCharsBase::SubStringEquals`] doesn't.
- A text shorter than 12 characters made with InitLength is allocated all the same, and WriteString and ReadString
  don't agree about such a string.

### [`CCharsImmutable::mbMallocated`]

Whether the text is allocated (muString's sStringAlloc is in use) or held in the object (its sz is).  The Init
functions set it by the text's length, InitLength always sets it, and Kill clears it.

### [`CCharsImmutable::muString`]

The text, in one of its two forms: see [`UString`].

### [`CCharsImmutable::_Init`]

Initialises the string empty, as Init(void) does.  It is there so that code written for a [`CChars`], which has an
_Init, compiles with this class in its place.  Nothing calls it.

### [`CCharsImmutable::Init`]

Initialises the string with a copy of a text.

- Init(void) makes it empty: held in the object, every byte zero.
- Init(sz) copies a C string, allocating from [`gcSystemAllocator`] if it is 12 characters or longer.
- Init(sz, pcMalloc) copies a C string, allocating from pcMalloc if it is 12 characters or longer.  A shorter text
  never uses pcMalloc and doesn't remember it.
- Init(sz, uiLength) and Init(sz, uiLength, pcMalloc) copy uiLength bytes at sz and put the zero after them, so sz
  needn't be zero terminated.

None of them frees what the string held before: Kill first, or use Set.

### [`CCharsImmutable::InitLength`]

Initialises the string with room for uiLength characters and the zero, always allocated, from
[`gcSystemAllocator`] or from pcMalloc.  The characters and the zero are not set: the caller fills them through
Text.  [`CTypeParser::ParseString`] and ReadString make their strings this way.

This is a bug for a short text: a string of fewer than 12 characters made this way is allocated, and WriteString
then writes its mallocator where ReadString, going by the length alone, doesn't expect one.

### [`CCharsImmutable::Kill`]

Frees the characters if they were allocated and leaves the string empty and held in the object.

### [`CCharsImmutable::Dump`]

Prints the text to the debug output ([`EngineOutput`]).  Nothing calls it.

### [`CCharsImmutable::Text`]

Returns the characters, a zero terminated C string: the allocated block, or the bytes in the object.  The pointer is
good until Set or Kill, and one into the object moves if the object does.  The form that isn't const is how the
callers of InitLength fill the text.

### [`CCharsImmutable::Length`]

How many characters the string has, not counting the zero.  An allocated text has its length kept; one held in the
object is counted up to its zero each time.

### [`CCharsImmutable::Set`]

Replaces the text with a copy of sz.  It frees the old characters if they were allocated and initialises the string
again, with the same mallocator as before.

This is a bug: a text held in the object has no mallocator, so the new one is initialised with a NULL one, and if
it is 12 characters or longer the allocation goes through that NULL pointer and crashes.  Setting a short text, or
setting any text over a long one, works.  [`CMarkupTag::SetName`] and [`CCalcVariable::Set`] call it.

### [`CCharsImmutable::Empty`]

Whether the string has no characters.

### [`CCharsImmutable::Equals`]

Whether the text is the same as another, the case counted.  Equals(szString) compares with a C string
([`StringCompare`]), and a NULL is equal to nothing.  Equals(szString, iLen) compares iLen bytes and is false
unless iLen is the string's length.  Equals(pszString) compares with a [`CChars`]'s text.

### [`CCharsImmutable::EqualsIgnoreCase`]

Whether the text is the same as a C string's or a [`CChars`]'s whatever the case of their letters
([`StringInsensitiveCompare`]).

### [`CCharsImmutable::Contains`]

Whether the text has szString in it, the case counted (`#!text strstr`), or has the character c.  A NULL szString
is in nothing.  Nothing calls it.

### [`CCharsImmutable::ContainsIgnoreCase`]

Whether the text has szString in it whatever the case of the letters ([`StrIStr`]).

### [`CCharsImmutable::EndsWith`]

Whether the text's last characters are szString, or its last character is c, the case counted.  NULL and a
szString longer than the text end nothing.

### [`CCharsImmutable::EndsWithIgnoreCase`]

Whether the text's last characters are szString whatever the case of the letters.  NULL and a szString longer than
the text end nothing.

### [`CCharsImmutable::StartsWith`]

Whether the text's first characters are szString, or its first character is c, the case counted.  NULL starts
nothing.  This is a bug: it doesn't check that szString is no longer than the text, and SubStringEquals answers true
when the text runs out first, so "abc" starts with "abcdef".

### [`CCharsImmutable::StartsWithIgnoreCase`]

Whether the text's first characters are szString whatever the case of the letters.  NULL starts nothing.  It has
StartsWith's bug, and one more: an empty string starts with any szString.

### [`CCharsImmutable::SubStringEquals`]

Whether szString is in the text at index iStart, the case counted.  It compares until either runs out.  This is a
bug: when the text runs out first it answers true, though szString has characters left ("bcd" is found at 1 in
"abc").  Find and EndsWith check the lengths before they call it; StartsWith and FindFromEnd don't.  In an empty
string only an empty szString is found, and only at 0; an iStart at or past the end of any other finds nothing.

### [`CCharsImmutable::SubStringEqualsIgnoreCase`]

Whether szString is in the text at index iStart whatever the case of the letters.  It has SubStringEquals' bug, and
no check of iStart or of an empty string: at or past the text's end it answers true for any szString.

### [`CCharsImmutable::FindFromEnd`]

Looks backwards through the text for a C string or a character.

- FindFromEnd(szString) returns the index of the last place szString is.
- FindFromEnd(iPos, szString) returns the last place at or before index iPos that szString starts.  An iPos past
  the string's length finds nothing.  Because of SubStringEquals' bug it also answers a place where only the start
  of szString fits before the text ends: looking for "cd" from 2 in "abc" returned 2.
- FindFromEnd(c) returns the index of the last c.
- FindFromEnd(iIndex, c) returns the last c at or before iIndex.  It doesn't check iIndex against the length, and
  reads the byte there wherever it is.

- Returns: the index, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CCharsImmutable::Find`]

Looks forwards through the text.  Find(szString) returns the index of the first place szString is, and
Find(iPos, szString) the first at or after index iPos; Find(c) and Find(iPos, c) do the same for a character.  An
iPos past the end finds nothing.

- Returns: the index, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CCharsImmutable::WriteString`]

Writes the string to pcWriter: its length counting the zero, as a [`size`]; then, only if the text is allocated, its
mallocator ([`WriteMallocator`]); then the characters and the zero.  StandardLib saves an object's fields of this
type with it.

- Returns: false if a write failed.

### [`CCharsImmutable::ReadString`]

Reads into the string what WriteString wrote.  The string must not be initialised.  It reads the length; if that
is more than [`MAX_EMBEDDED_CHARS`] it reads the mallocator and allocates the text from it (InitLength), and
otherwise it initialises the string empty and reads into the object.  Then it reads the characters and the zero.

It decides from the length whether a mallocator follows, where WriteString decides from how the text is held.  The
two agree for every string the Init functions made.  For a short one made by InitLength they don't: a three
character string written that way was read back as one character of the mallocator's bytes, and the string read
after it failed.

If it fails, the string holds nothing and needn't be killed.

- Returns: false if a read or the allocation failed, the mallocator isn't one the program has, the length is 0 or the
  text doesn't end in a zero.
