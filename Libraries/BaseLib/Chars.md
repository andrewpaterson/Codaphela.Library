## [`CCharsBase`]

A string that grows, written once for CChars and CLargeChars.  It is a template of two classes: STRING is the class
deriving from it, whose functions take and return it, and TEXT is the array it keeps its characters in.  [`CChars`]
is it over a [`CArrayChar`] and [`CLargeChars`] over a [`CArrayLargeChar`], and code uses those two names, never
this one.  Chars.cpp instantiates the two and no other unit compiles the functions.

Count is the array's count type: a [`size`] for a [`CChars`] and an [`lsize`] for a [`CLargeChars`].  Every length
and index is a Count of bytes; the string doesn't know what encoding its bytes are in.  A function that looks for
something returns its index or the array's not found value, [`ARRAY_ELEMENT_NOT_FOUND`] for a [`CChars`] and
[`ARRAY_LARGE_ELEMENT_NOT_FOUND`] for a [`CLargeChars`] ("not found" below).  Case is ASCII's, A to Z.

How it is driven:

- It has no constructor or destructor.  One of the Init functions makes it, and Kill frees it.  Assigning one or
  passing one by value copies the object and not its characters, so both then share the text and only one may be
  killed.  The functions that take a STRING by value only read it.
- The characters are in mcText with the zero that ends them as its last element, so Text is a C string and the
  array has one element more than Length says.  Every function that changes the text puts the zero back.
- An empty string owns no memory: its array is a view of one zero byte that every empty string shares
  ([`gszEmptyString`]).  The first characters added allocate (Unfake), and a string emptied again frees its memory
  and goes back to the shared byte (SetEmpty).  A string given a mallocator of its own (Init(pcMalloc)) keeps an
  array of one zero in that mallocator's memory instead, since the shared byte would lose the mallocator
  (KeepsArray).
- The Append functions return the string, so appends chain.  When the array can't grow they add nothing.
- A string has a text even when there is no memory: a change that can't get it leaves the string as it was, and an
  Init leaves an empty one.  Text is never NULL after an Init.  What must know that all of its text is there compares
  the length with what it should be, as [`CFileUtil::AppendToPath`] does.
- Fake makes a string that borrows text it doesn't own, for handing a C string to a function that takes a STRING.

Traps, each said again at its member:

- A string borrowed with Fake is for reading: Set and the Appends copy nothing into it, but a function that changes
  text in place writes to the text it borrows.  One that borrows part of a text has no zero at its end, so Text and
  everything that reads Text as a C string runs on past it.
- Append(STRING), Equals, Compare, Contains and the other functions that go through Text as a C string stop at a
  zero inside the text, though Length counts it.
- Replace with a longer text replaces the occurrences found from the end, the others those found from the start.

### [`CCharsBase::mcText`]

The characters, in an array whose last element is the zero that ends them.  For an empty string it is a view of the
shared zero byte and owns nothing (InitEmpty), or one zero in the string's own mallocator's memory (KeepsArray).
After _Init it has no memory and no elements.  Kill frees it.

### [`CCharsBase::_Init`]

Sets the array's fields to nothing, so that Kill is safe on a string that was never initialised.  It doesn't make
the string usable: Text is then NULL, and appending to it crashes, as it has no mallocator.  [`CChunkFileFileSystem`],
[`CFileNodeSystemFile`] and [`CNaiveFile`] call it on a string they initialise later.

### [`CCharsBase::Init`]

Initialises the string.  Each form frees nothing the string held before: Kill first, or use Set.

- Init(void) makes it empty, sharing the one zero byte.
- Init(pcMalloc) makes it empty with its memory to come from pcMalloc: an array of one zero there, which the string
  keeps whenever it is empty.  With a [`CReuseAllocator`] emptying and refilling the string then reuses the same
  memory.  NULL or [`gcSystemAllocator`] gives the same string as Init(void), and so does a pcMalloc with no memory
  for the zero: the string doesn't use it again.
- Init(szString) copies a C string.  NULL or an empty one gives an empty string.
- Init(szString) and Init(psz) with a STRING copy another string's array, zero and all.  A NULL psz gives an empty
  string.  A copy of a string that borrows part of a text (Fake) has that piece's characters and a zero of its own.
- Init(szString, iStartInclusive) copies a C string from index iStartInclusive to its zero.  It doesn't check that
  the index is inside the text.
- Init(szString, iStartInclusive, iEndExclusive) copies the characters from iStartInclusive up to but not including
  iEndExclusive, of a C string or of a STRING.  It is empty if the end isn't after the start.  It doesn't check
  that the end is inside the text, and copies zeros it meets as characters.
- Init(cPadCharacter, iNumber) makes it cPadCharacter iNumber times.
- Init(pcString) copies a [`CExternalString`]'s piece of text.

- Returns: the string.

### [`CCharsBase::InitList`]

Initialises the string as several texts joined, the list ending with a NULL.  InitList(szFirst, ...) with C strings
joins every one up to the NULL; an empty one adds nothing.  InitList(szFirst, ...) with STRING pointers stops at the
NULL or at the first empty string, whichever comes first: this is a trap, since the strings after an empty one are
left out.

- Returns: the string.

### [`CCharsBase::InitLength`]

Initialises the string with iLength characters that are not set, and the zero after them, for the caller to fill
through Text.  Until they are filled the characters are whatever was in the memory, and a zero among them ends the
text early for the functions that read it as a C string.  A length of 0 gives an empty string.
InitLength(pcMalloc, iLength) takes the memory from pcMalloc, as Init(pcMalloc) does.  [`CArrayChars::AddLength`],
[`CBaseParser::GetString`] and [`CTypeParser::ParseString`] call it and then fill the characters.

If there is no memory for them the string is empty, and shares the zero byte, which mustn't be written.  So a caller
checks that Length is iLength before it fills them.

- Returns: the string.

### [`CCharsBase::InitData2`]

Initialises the string empty and appends iDataLength bytes of szData for a person to read, as AppendData2 does: as
text if nine in ten of them print, and otherwise as hexadecimal.  [`CIndexTreeNodeDebug::GenerateBadKey`] makes a
key's text with it.

- Returns: true if the bytes were written as hexadecimal; false if they were written as text, or szData was NULL
  or iDataLength 0.

### [`CCharsBase::Kill`]

Frees the characters.  An empty string sharing the zero byte has nothing to free, and a string made by Fake frees
nothing, since its array's mallocator is [`gcNullAllocator`], which has no memory.  The string can't be used again
until it is initialised.

### [`CCharsBase::DumpKill`]

Prints the text to the debug output (Dump) and then kills the string.  The Dump functions of the collections and
files build their text in a string and end with it.

### [`CCharsBase::Fake`]

Makes the string a view of text it doesn't own: nothing is copied and Kill frees nothing.  Like an Init, it frees
nothing the string held before.  [`CArrayChars`] uses it to look a C string up among its strings and to add
borrowed strings to a faked list, and [`CFilenames`], [`CFileUtil`] and [`CFiles`] to hand a C string to a function
that takes a STRING.

- Fake(szString) borrows a whole C string, its zero included.  NULL gives an empty string.
- Fake(szString, iStartInclusive, iEndExclusive) borrows the characters from iStartInclusive up to but not including
  iEndExclusive.  Length is right, but the element where the zero should be is the character after the piece: Text
  of the first five characters of "Hello World" printed all of it.  Use such a string with the functions that
  take a length (GetChar, the Equals that takes a length), not those that read a C string.  It is empty if the end
  isn't after the start.

A borrowed string is for reading, and the text must outlast it and must not move.  What the functions that change a
string do to it:

- Its array can't grow, so the Appends leave it as it was.
- Set copies nothing into it.  A longer text leaves it as it was, a shorter one only cuts it to that length, and an
  empty one makes it an ordinary empty string.
- The functions that change text in place (SetChar, Overwrite, Replace, LowerCase and the like) write to the text it
  borrows.

### [`CCharsBase::ReInit`]

Kills the string and initialises it empty, as Init(void).  A string that had a mallocator of its own loses it.

- Returns: the string.

### [`CCharsBase::Length`]

How many characters the string has, not counting the zero at its end: the array's elements less one, or 0 for an
empty string.  A zero inside the text is counted like any character.

### [`CCharsBase::Set`]

Replaces the text with a copy of szString's or psz's, resizing the array to fit.  An empty or NULL C string, an empty
STRING, or a C string with more characters than the string can count (65,535 or more where a [`size`] is 16 bits),
empties the string (SetEmpty).  The STRING forms copy the other's Length characters and its zero, so a
zero inside it is kept.  A NULL psz crashes.  A string made by Fake is left as it was, unless Set empties it.

### [`CCharsBase::Append`]

Adds to the end of the text and puts the zero back.  Each form returns the string.  If the array can't grow it adds
nothing.

- Append(szString) adds a C string, up to its zero.  NULL or an empty one adds nothing.  A C string too long for
  the string's Count is taken to have no length (CStringLength), and adds nothing; this can only happen where
  Count is 16 bits.
- Append(szString, iStrlen) adds iStrlen bytes, zeros among them too.
- Append(szString) and Append(psz) with a STRING, and Append(psz) with a [`CCharsImmutable`], add the other's Text as
  a C string.  So a zero inside the other ends what is added, and a string that borrows part of a text (Fake) is
  added on past its length, up to the borrowed text's zero.
- Append(cPadCharacter) adds one character: the character goes over the zero, and a new zero after it.
- Append(cPadCharacter, iNumber) adds the character iNumber times.
- Append(i) and Append(ui) add a 32 bit number in decimal, and with uiBase in that base ([`IntToString`]: bases 2 to
  16, digits a to f in lower case).  A negative number has a minus sign only in base 10; in another base its 32 bits
  are written as an unsigned number.  A base outside 2 to 16 adds nothing.  The int64 and uint64 forms add decimal
  only ([`LongToString`]).  On the W65C816, where an int is 16 bits, there are int16 and uint16 forms too, which call
  the 32 bit ones: without them an int would match none of the forms exactly.
- Append(f) and Append(d) add a float or a double through [`FloatToString`] and [`DoubleToString`], which need
  [`NumberInit`] to have been called: without it they add nothing.  iMaxDecimals is how many decimals to write: the
  number is rounded to them, or has zeros added if it has a point and fewer.  -1 writes as many as the number needs.
  bAppendF puts an f after the number ("2.f"), and bAppendD keeps the point of a whole number ("2.").
- Append(pcString) adds a [`CExternalString`]'s piece.  NULL or a piece of no length adds nothing.

### [`CCharsBase::AppendList`]

Adds each C string of a list that ends with a NULL, in order.

- Returns: the string.

### [`CCharsBase::AppendQuoted`]

Adds a character between single quotes, or a C string between double quotes.  Nothing inside is escaped.

- Returns: the string.

### [`CCharsBase::AppendNewLine`]

Adds a line feed, '\n'.  AppendNewLine(szString) adds the string and then the line feed.

- Returns: the string.

### [`CCharsBase::AppendCarriageReturn`]

Adds a carriage return, '\r'.

- Returns: the string.

### [`CCharsBase::AppendHexHiLo`]

Adds iNumBytes bytes at pv as two hexadecimal digits each, a to f in lower case, from the last byte to the first.
On a host, where a number's low byte is first, a number then reads as it is written: the four bytes of 0x12345678
are added as "12345678".  No prefix is added.

- Returns: the string.

### [`CCharsBase::AppendHexLoHi`]

Adds iNumBytes bytes at pv as two hexadecimal digits each, a to f in lower case, from the first byte to the last:
a block of bytes in the order it is in memory, as an MD5 sum is printed.  The four bytes of 0x12345678 on a host
are added as "78563412".

- Returns: the string.

### [`CCharsBase::AppendHex`]

Adds a number's hexadecimal digits, A to F in upper case, with zeros before them if they are fewer than
uiMinDigits: `#!text printf`'s %0nX.  No prefix is added.

- Returns: the string.

### [`CCharsBase::AppendHexLower`]

Adds a number's hexadecimal digits as AppendHex does, with a to f in lower case: `#!text printf`'s %0nx.

- Returns: the string.

### [`CCharsBase::AppendSubString`]

Adds part of a text, zeros in it included.

- AppendSubString(szString, iLength) adds the first iLength bytes at szString.  NULL or a length of 0 adds nothing.
- AppendSubString(szString, iStartInclusive, iEndExclusive), for a C string, a STRING or a pointer to one, adds the
  bytes from iStartInclusive up to but not including iEndExclusive.  It doesn't check either against the text's
  length, and an end before the start makes the length wrap round.
- AppendSubString(szStartInclusive, szEndExclusive) adds the bytes from one pointer up to but not including the
  other.

- Returns: the string.

### [`CCharsBase::AppendBool`]

Adds "True" or "False" for bValue, or szTrue or szFalse when they are given.

- Returns: the string.

### [`CCharsBase::AppendData`]

Adds bytes that may not be text.

- AppendData(szData, iMaxLength) adds the bytes up to the first zero, or iMaxLength of them if there is none: the text
  of a fixed length field that needn't be zero terminated.
- AppendData(szData, iDataLength, iMaxLength) adds the bytes for a person to read, at most iMaxLength of them, with
  "..." after them if there were more.  A byte that prints (32 to 126) is added as it is.  A zero is "\0" after one
  that printed, and " 0x00" at the start or after one that didn't.  Any other byte is " 0x" and its two hexadecimal
  digits.  After a byte that didn't print the next is separated by a comma, and by a space too if it prints.  A line
  feed is "\n", or " 0x0a" after a byte that didn't print.  The Dump functions of [`CCircularMemoryList`],
  [`CMemoryCacheAllocation`] and [`CIndexTreeFile`] print bytes with it.

- Returns: the string.

### [`CCharsBase::AppendData2`]

Adds iDataLength bytes of szData for a person to read, choosing one form for all of them.  If at least nine in ten
of the bytes print (32 to 126) it adds them as they are, the others too.  Otherwise it adds "0x" and then each
byte as two hexadecimal digits in lower case, a space between bytes.  The index trees print their keys with it.

- Returns: true if the bytes were added as hexadecimal; false if they were added as text, or nothing was added
  because szData was NULL or iDataLength 0.

### [`CCharsBase::AppendPointer`]

Adds "0x" and the pointer's bytes as hexadecimal digits, highest first (AppendHexHiLo), so 16 digits where a pointer
is 64 bits.  StandardLib's dumps print objects' addresses with it.

- Returns: the string.

### [`CCharsBase::AppendFlag`]

Adds szFlagName if uiFlags has any bit of uiFlag set, with ", " before it when bAppendComma is true.
[`CIndexTreeNode::GetFlagsString`] builds a list of a node's flags with it, passing as each call's bAppendComma
whether any call before it added a name.

- Returns: true if the name was added.

### [`CCharsBase::EndCopy`]

Puts a zero at the end of a string just copied from another.  The other's last element isn't one if it borrows part of
a text.

### [`CCharsBase::Insert`]

Puts characters into the text at index iPos, moving the characters from there on up.  An iPos of Length adds at the
end, before the zero, and one past Length does nothing.

- Insert(iPos, c) inserts one character.
- Insert(iPos, c, uiCount) inserts c uiCount times.
- Insert(iPos, szString) and Insert(iPos, pszString) insert a C string's or a STRING's characters.  NULL or an
  empty one does nothing.

### [`CCharsBase::Minimize`]

Has the array give back the room it isn't using ([`CArrayBlockBase::Finalise`]).  It does nothing to an empty string
sharing the zero byte.  Only [`CString`]'s function of the same name calls it, and nothing calls that.

### [`CCharsBase::Text`]

Returns the characters.  Text(void) returns the start of the array, a C string that is good until the string next
changes: the shared zero byte for an empty string, and NULL after _Init.  Text(iIndex) returns a pointer to the
character at iIndex, or to the zero at the end of the string if iIndex is past its last character, and NULL for a
string with no array.  Each has a const form.

### [`CCharsBase::Empty`]

Whether the string has no characters: Length is 0.

### [`CCharsBase::LeftAlign`]

Adds szString to the end of the text in a column iWidth wide, at the column's left: the text and then
cPadCharacter up to the width.  A text longer than the width is cut to its first iWidth characters, and an empty one
adds iWidth pad characters.  The CSV rows' Dump functions print their columns with it.

### [`CCharsBase::RightAlign`]

Pads text to a width with cPadCharacter on its left.

- RightAlign(szString, cPadCharacter, iWidth) adds szString to the end of the text in a column iWidth wide, at the
  column's right: the pad characters and then the text.  A text longer than the width is cut to its first iWidth
  characters, and an empty one adds iWidth pad characters.
- RightAlign(cPadCharacter, iWidth) pads the whole string: if it is shorter than iWidth it puts pad characters
  before it to make it that long.  The Print functions of the vectors line their numbers up with it.
- RightAlign(uiOffset, cPadCharacter, uiWidth) pads the text from index uiOffset to the end in the same way,
  inserting the pad characters at uiOffset.  It does nothing if there is no text after uiOffset or that text is
  longer than uiWidth.

### [`CCharsBase::RemoveLastCharacter`]

Removes the string's last character.  It does nothing to an empty string, and a string of one character becomes
empty (SetEmpty).

### [`CCharsBase::RemoveFromStart`]

Removes the first iNumChars characters, or all of them if there are fewer.

### [`CCharsBase::RemoveFromEnd`]

Removes the last iNumChars characters, or all of them if there are fewer.

### [`CCharsBase::Remove`]

Removes the characters from index iStartInclusive up to but not including iEndExclusive, and frees the string's
memory if none are left (CleanIfEmpty).  An end past the last character is taken as the string's length; a start
at or after the end removes nothing.

### [`CCharsBase::RemoveEnd`]

Removes the characters from index iIndex to the end, so the string is iIndex long.  An index of 0 empties it, and
an index at or past its length does nothing.  [`CFileUtil`] cuts the last name and the extension off a path with
it.

### [`CCharsBase::RemoveCharacter`]

Removes the character at index iPos, and frees the string's memory if none are left.  An index past the last
character does nothing.

### [`CCharsBase::Split`]

Adds to aszDest the parts of the text between each cSplitter, in order, one string for each part, empty parts too:
"a,,b," is four parts, the second and the last empty.  An empty string adds one empty part.  aszDest must be
initialised and isn't emptied first.  If aszDest is a faked list ([`CArrayChars::Fake`]) the parts are borrowed
pieces of this string's text and nothing is copied; otherwise each is a copy.  Each part is a [`CChars`], whichever
string is split: a part of a [`CLargeChars`] too long for one is added empty (AddPart).

### [`CCharsBase::SplitLines`]

Adds to aszDest the text's lines, splitting at each line feed as Split does.  Carriage returns are not looked for:
take them out first (PassifyNewlines).  A text that ends with a line feed has an empty last part.

### [`CCharsBase::Equals`]

Whether the text is the same as another, the case counted.

- Equals(szString) with a C string compares up to the first zero of each ([`StringCompare`]).  A NULL is equal to
  nothing.
- Equals(szString, iLen) compares iLen bytes, zeros too, and is false unless iLen is the string's Length.  This is
  the form to use on a string that borrows part of a text.
- Equals(szString) and Equals(pszString) with a STRING compare with the other's Text as a C string.

### [`CCharsBase::EqualsIgnoreCase`]

Whether the text is the same as a C string's or a STRING's whatever the case of their letters
([`StringInsensitiveCompare`]).

### [`CCharsBase::Contains`]

Whether the text has szString in it, the case counted (`#!text strstr`), or has the character c.  A NULL szString
is in nothing, and an empty one is in every string.

### [`CCharsBase::ContainsIgnoreCase`]

Whether the text has szString in it whatever the case of the letters ([`StrIStr`]).

### [`CCharsBase::EndsWith`]

Whether the text's last characters are szString, or its last character is c, the case counted.  NULL ends nothing, and
an empty szString ends every string.

### [`CCharsBase::EndsWithIgnoreCase`]

Whether the text's last characters are szString whatever the case of the letters.  NULL ends nothing.

### [`CCharsBase::StartsWith`]

Whether the text's first characters are szString, or its first character is c, the case counted.  NULL starts
nothing, and an empty szString starts every string.

### [`CCharsBase::StartsWithIgnoreCase`]

Whether the text's first characters are szString whatever the case of the letters.  NULL starts nothing.

### [`CCharsBase::Occurrences`]

How many times szString or the character c is in the text.  Occurrences of a C string are counted from the start
and don't overlap: "aa" is in "aaaa" twice.  An empty szString is counted 0 times.  It isn't called Count because
that is the name of the count's type.

### [`CCharsBase::SubStringEquals`]

Whether szString is in the text at index iStart, the case counted.  It is false if the text ends before szString
does, or if iStart is at or past the text's end; so an empty szString is found at every index of the text but its
length, and in an empty string only at 0.  StartsWith, EndsWith, Find and FindFromEnd are made from it.

### [`CCharsBase::SubStringEqualsIgnoreCase`]

Whether szString is in the text at index iStart whatever the case of the letters.  It is false if the text ends
before szString does.  Unlike SubStringEquals it finds an empty szString at any index, past the end too.

### [`CCharsBase::FindFromEnd`]

Looks backwards through the text for a C string or a character.

- FindFromEnd(szString) returns the index of the last place szString is.
- FindFromEnd(iPos, szString) returns the last place at or before index iPos that szString starts.  An iPos past
  the string's length finds nothing.
- FindFromEnd(c) returns the index of the last c.
- FindFromEnd(iIndex, c) returns the last c at or before iIndex.  An index past the end starts at the last
  character.

- Returns: the index, or not found.

### [`CCharsBase::Find`]

Looks forwards through the text for a C string or a character.

- Find(szString) returns the index of the first place szString is.
- Find(iPos, szString) returns the first place at or after index iPos that szString starts.
- Find(c) returns the index of the first c, and Find(iPos, c) the first at or after iPos.

An iPos past the end finds nothing.  An empty szString is found at iPos if there is a character there, and at 0 in
an empty string.

- Returns: the index, or not found.

### [`CCharsBase::FindDigit`]

Looks for the first digit, 0 to 9, at or after index iStartIndex.  Only [`CString`]'s function of the same name calls
it, and nothing calls that.

- Returns: the digit's index, or not found.

### [`CCharsBase::GetChar`]

Returns the character at index iIndex, or 0 if the index is past the array's last element.  It reads the array and
not the C string, so it is right for a string that borrows part of a text, whose index Length is the character
after the piece.

### [`CCharsBase::SetChar`]

Sets the character at index iPos to c.  An index at or past Length does nothing, so it can't write over the zero
or lengthen the string.

### [`CCharsBase::Difference`]

Pairs this string's characters with those of szOldString: for each character of this string, in order, it finds
the first equal character of the old string not yet paired with one.  Both arrays must be initialised; they are
resized, and an element with no pair is -1.  If there is no memory for an array nothing is paired.  Only its test and
[`CString`]'s function of the same name call it, and nothing calls that one.

- `paiNewToOldIndices`: gets an element for each character of this string, the index of its pair in szOldString.
- `paiOldToNewIndices`: gets an element for each character of szOldString, the index of its pair in this string.

### [`CCharsBase::IsWhitespace`]

Whether characters are white space.  IsWhitespace(iPos, bIncludeNewLines) says whether the character at iPos is a
space or a tab, or with bIncludeNewLines a line feed or a carriage return too; an index past the end is not white
space.  IsWhitespace(void) says whether every character of the string is one of the four, which is true of an
empty string.

### [`CCharsBase::SetLength`]

Makes the string iLength characters long and puts the zero after them.  Lengthening it leaves the new characters
unset, for the caller to fill through Text; shortening it cuts the text.  A length of 0 empties the string
(SetEmpty).  [`CTextFile::Read`] sets the length to the file's and reads the file into Text.

### [`CCharsBase::StripWhitespace`]

Removes the spaces and tabs from the start and the end of the text, and with bIncludeNewLines the line feeds and
carriage returns there too.  A string of nothing else becomes empty.

- Returns: how many characters were removed from the start; for a string of nothing but white space, its length.

### [`CCharsBase::Compare`]

Compares the text with a STRING's or a C string's, a byte at a time with the case counted ([`StringCompare`]).  The
free functions [`CompareChars`] and [`CompareCharsIgnoreCase`] in [`Chars.h`] are this and CompareIgnoreCase for two
pointers to [`CChars`], as a sort or a sorted search takes them.

- Returns: -1 if this text sorts first, 1 if the other does, 0 if they are the same.

### [`CCharsBase::CompareIgnoreCase`]

Compares the text with a STRING's or a C string's whatever the case of the letters
([`StringInsensitiveCompare`]).

- Returns: -1 if this text sorts first, 1 if the other does, 0 if they are the same but for case.

### [`CCharsBase::Replace`]

Replaces every cFind with cReplace, or every szFind in the text with szReplace.  A NULL or empty szFind replaces
nothing, and a NULL szReplace takes each szFind out.  The text form calls one of three functions by the two texts'
lengths: ReplaceWithEqualLength, ReplaceWithShorter or ReplaceWithLonger.

This is a trap: the first two replace the occurrences found from the start of the text, and ReplaceWithLonger those
found from the end.  Where occurrences overlap they are different ones: replacing "aa" in "aaa" with "b" gives
"ba", and with "bbb" gives "abbb".

- Returns: how many were replaced.

### [`CCharsBase::Overwrite`]

Writes szReplace's characters over the text's from index iPos.  It stops at the end of the text and never
lengthens it, so a szReplace that runs past the end is cut.  A NULL or empty szReplace does nothing.  The three
Replace functions put each replacement in with it.

### [`CCharsBase::Reverse`]

Reverses the order of the characters, leaving the zero at the end.

### [`CCharsBase::Clear`]

Empties the string (SetEmpty): it frees the memory and goes back to sharing the zero byte, or keeps one zero if it
has a mallocator of its own.  The string is still initialised and can be added to.

### [`CCharsBase::CountNewLines`]

Returns how many line ends the text has ([`CountNewLines`]): its line feeds, or its carriage returns if it has no
line feeds.  If it has both and not the same number of each, the count is [`MAX_LSIZE`], cut to a Count.

### [`CCharsBase::LowerCase`]

Makes the letters A to Z lower case, up to the text's first zero.  Bytes outside ASCII are left as they are.

### [`CCharsBase::UpperCase`]

Makes the letters a to z upper case, up to the text's first zero.  Bytes outside ASCII are left as they are.

### [`CCharsBase::ReplaceNonTabsWithSpace`]

Replaces every character that isn't a tab with a space, line feeds too.
[`CTextParser::GetLineLocationMarkerString`] makes the line that goes under a line of source with it, so that the
marker it then adds stands under the right column whatever the tabs are worth.

### [`CCharsBase::WriteString`]

Writes the string's array to pcWriter: its allocator and counts and then its characters, zero included
([`CArrayBlockBase::Write`]).  An empty string sharing the zero byte is written as an array of no elements, and a
string that borrows its text (Fake) as a copy with its own array.  It pairs with ReadString.

- Returns: false if a write failed, or there was no memory for the copy.

### [`CCharsBase::ReadString`]

Reads into the string what WriteString wrote.  The string must not be initialised: the array is initialised by the
read.  An array of no elements becomes an empty string sharing the zero byte.  If it fails, the string holds nothing
and needn't be killed.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the string.  Without it a file
  with a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if a read failed, or the text doesn't end in a zero.

### [`CCharsBase::ReadChars`]

Reads into the string a C string that [`CFileWriter::WriteString`] wrote: a length that counts the zero, then the
characters and the zero.  The string must not be initialised.  A length of 1, an empty text, makes an empty string
sharing the zero byte.  If it fails, the string holds nothing and needn't be killed.

- Returns: false if a read or the allocation failed, or the text doesn't end in a zero.

### [`CCharsBase::CopyIntoBuffer`]

Copies the text and its zero into szDest, a buffer iDestLength bytes long.  A text that doesn't fit is cut short: its
first iDestLength - 1 characters and a zero are copied.  A length of 0 copies nothing, and the not found value copies
all of it whatever its length.  The float printer cuts its text to its caller's buffer with it.

- Returns: szDest.

### [`CCharsBase::PassifyNewlines`]

Makes every line end in the text a line feed, in place ([`PassifyNewlines`]), and shortens the string to what is left:
a "\r\n" becomes "\n", and so does a carriage return alone.  [`CTextFile`], [`CPropertiesFile`] and
[`CMarkupBase::Print`] call it on text from outside.

The comment above it in the header, "Suspicious... should be in CharsHelper or something", is about this
and MakeCPlusPlus.

### [`CCharsBase::MakeCPlusPlus`]

Turns the text into C++ string literals, one for each line: a double quote before each line and after it, and each
line feed written as "\n" inside the quotes with a real line feed after them, except at the end of the text.  A double
quote, a backslash, a tab and a carriage return are escaped with a backslash, and any other character below 32, and
127, is a backslash and three octal digits.  Bytes of 128 and more are left as they are.  An empty string becomes two
quotes.  Only its test calls it.

### [`CCharsBase::Dump`]

Prints text to the debug output ([`EngineOutput`]): standard output, the debugger's output in a Visual Studio
build, and nowhere on the 65C64 and the W65C816.
Dump(void) prints the string, in pieces of 10,000 characters when it is longer than that.  The static
Dump(szString) prints a C string.

### [`CCharsBase::PrivateGrow`]

Makes room at the end of the text for iNumberOfCharacters more characters, and one for the zero if the string had
no array, giving an empty string an array of its own first.  The caller copies the characters in and writes the
zero.  Asked for no characters it empties the string; its callers test for that first.

- Returns: where the new characters go, which is where the old zero was; NULL if the array couldn't grow.

### [`CCharsBase::PrivateAppendHex`]

Adds a number's hexadecimal digits, its most significant first, with zeros before them if they are fewer than
uiMinDigits.  AppendHex and AppendHexLower call it.

- `cTen`: the digit of ten, 'A' or 'a'.
- Returns: the string.

### [`CCharsBase::AppendHexByte`]

Adds c as two hexadecimal digits, the high one first, a to f in lower case.  AppendHexHiLo and AppendHexLoHi call it
for each byte.

### [`CCharsBase::ReplaceWithLonger`]

Replaces every szFind with a longer szReplace.  It counts the occurrences from the start (Occurrences), grows the
array once by all the room they need, and then works back from the end of the text: it finds the last occurrence
(FindFromEnd), moves the text after it up to its final place and writes the replacement, then the one before.
Working backwards moves each character once.  It is why Replace with a longer text replaces the occurrences found
from the end.

- `iFindLen`: szFind's length.
- `iDifference`: how much longer szReplace is than szFind.
- Returns: how many were replaced; 0 if there were none or the array couldn't grow, which leaves the text as it was.

### [`CCharsBase::ReplaceWithShorter`]

Replaces every szFind with a shorter szReplace, or with nothing.  It works forwards from the start: it writes each
replacement and moves the text between one occurrence and the next down over what the replacements before it
saved, and at the end shortens the array by all of it.  A string left with no characters keeps its array of one
zero.

- `iReplaceLen`: szReplace's length, which may be 0.
- `iFindLen`: szFind's length.
- `iDifference`: how much shorter szReplace is than szFind.
- Returns: how many were replaced.

### [`CCharsBase::AddPart`]

Adds szText's first uiLength characters to aszDest as a [`CChars`], for Split.  Where a [`size`] is 16 bits and they are
65,535 or more, which a [`CChars`] can't hold, it adds an empty string and a debug build says so in the user's error.

### [`CCharsBase::KeepText`]

Makes the string the shared empty one if its array has no elements, which is how it is when an Init or Unfake couldn't
allocate its text: Text is then never NULL.

### [`CCharsBase::ReplaceWithEqualLength`]

Replaces every szFind with a szReplace of the same length, writing each over the one found (Overwrite), from the
start of the text.  Nothing moves.

- `iFindLen`: the length of both.
- Returns: how many were replaced.

### [`CCharsBase::FindEndOfLeadingWhitespace`]

Returns the index of the first character that isn't white space (IsWhitespace), which is how many white space
characters the text starts with; the string's length if it is all white space.  StripWhitespace calls it.

### [`CCharsBase::FindStartOfTrailingWhitespace`]

Returns the index of the last character that isn't white space, so the white space at the end starts after it; 0 if
the string is empty or all white space.  StripWhitespace calls it.

### [`CCharsBase::SetNonNull`]

Replaces the text with uiLen bytes at szString, which count the zero: it resizes the array to that, copies them in and
puts a zero at the end, giving an empty string an array of its own first.  If the array can't be resized, or is
borrowed (Fake), it copies nothing.  The three Set functions call it for a text that isn't empty.

### [`CCharsBase::SetEmpty`]

Empties the string.  A string whose memory is the system allocator's frees it and goes back to sharing the zero
byte; one with a mallocator of its own (KeepsArray) shrinks its array to the one zero.  It does nothing to a string
that already shares the zero byte.

### [`CCharsBase::CleanIfEmpty`]

Empties the string properly (SetEmpty) if its array is down to the zero alone or has no elements.  The Inits that
copy part of a text, the InitLists, Remove and RemoveCharacter call it after they may have left such an array.

### [`CCharsBase::InitEmpty`]

Makes the array a view of the one zero byte every empty string shares ([`gszEmptyString`]), with one element.  It
frees nothing: the callers do that first.

### [`CCharsBase::KeepsArray`]

Whether the string keeps its array, and so its mallocator, when it is emptied: it does when its memory is neither
the system allocator's nor a borrowed text's (Init(pcMalloc)).

### [`CCharsBase::IsFakeEmpty`]

Whether the string is an empty one sharing the zero byte: its array points at [`gszEmptyString`].

### [`CCharsBase::CStringLength`]

Returns szString's length as a Count.  Where Count is 16 bits a C string of [`MAX_SIZE`] characters or more can't
be counted: it is taken to have no length rather than cut short, and a debug build sets the user's error
([`gcUserError`]).  Where Count is as wide as an [`lsize`] every length fits.

### [`CCharsBase::Unfake`]

Gives the string an array of its own holding the one zero, in the system allocator's memory, in place of the view
of the shared byte.  If there is no memory for that the string goes on sharing the byte, and can't grow.  It frees
nothing, so it is only for a string that shares the zero byte.

### [`CCharsBase::UnfakeIfFakeEmpty`]

Gives the string an array of its own (Unfake) if it is an empty one sharing the zero byte, so that what follows can
write to it.  Append of one character, the Inserts and SetLength call it before they touch the array.  The other
Appends go through PrivateGrow, which does the same itself.

## [`CChars`]

A string that grows, its characters counted in a size.  It is the string almost all code uses: [`CCharsBase`] over a
[`CArrayChar`], where every function it has is declared and described.  It adds nothing but its name
(StaticClassName, ClassName and ClassSize, from [`NAMED_CLASS`]).

Where a [`size`] is 16 bits, as on the W65C816, it can't hold 64KB: text that may be longer goes in a
[`CLargeChars`].  On the hosts the two types are the same size and so are the two strings.  An array of them is a
[`CArrayChars`].

## [`CLargeChars`]

A string that grows, its characters counted in an lsize.  It is [`CCharsBase`] over a [`CArrayLargeChar`], for text
that can pass 64KB where a [`size`] is 16 bits: a file read whole, the text a writer builds, the assembly the
compiler writes out.  It has every function of [`CCharsBase`], with [`lsize`] counts and
[`ARRAY_LARGE_ELEMENT_NOT_FOUND`] for not found, and adds the two Appends below.  Nothing appends a large string to
a [`CChars`].

### [`CLargeChars::Append`]

Adds a [`CChars`]'s text to the end of this string, as a C string: up to its first zero.  Append(szString) takes
the string by value and only reads it; Append(psz) takes a pointer to it.  The [`CCharsBase`] forms of Append stay
visible beside these two.

- Returns: this string.
