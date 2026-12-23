## [`CCharsHelper`]

Functions over strings and arrays of them that fit in no other class.  All four are static: the class is never
initialised and has no fields.  Two of them compare lists of strings ([`CArrayChars`]) and two print bytes for a
programmer to read or paste.  Nothing in the libraries calls any of them; TestBaseLib tests Intersect and
InverseIntersect.

### [`CCharsHelper::GenerateRandomNumbersCharList`]

Prints the C++ declaration of an array of iNum random bytes, `uint8 uc[] = {0xbe, 0xd7, ...};`, to the debug output
([`CCharsBase::Dump`]), for pasting into a test.  The bytes come from a [`CRandom`] it initialises without a seed,
which takes one from the clock, so each call prints different bytes.

### [`CCharsHelper::GenerateBitStream`]

Prints the bits of iByteCount bytes as text, a space before each byte's eight digits, and a line feed.  Each bit is
put in at the front of the text, so the line reads as one binary number: the last byte is printed first, and each
byte's highest bit first (the bytes 0x01, 0x80 print as " 10000000 00000001").

### [`CCharsHelper::Intersect`]

Adds to paszDest each string of the shorter of the two lists that the longer one also has.  It sorts a copy of the
longer list and looks each string of the shorter one up in it, so neither list is changed.  The strings are put into
paszDest in order ([`CArrayChars::InsertIntoSorted`]), each once however often the lists have it: paszDest must be
initialised, and either empty or already sorted.

### [`CCharsHelper::InverseIntersect`]

Adds to paszDest each string that only one of the two lists has: first those of paszLeft that paszRight doesn't
have, in paszLeft's order, then those of paszRight that paszLeft doesn't have.  It works out the strings both have
with Intersect and leaves those out.  The strings are added at paszDest's end ([`CArrayChars::Add`]), not in
sorted order, and a string a list has twice is added twice.
