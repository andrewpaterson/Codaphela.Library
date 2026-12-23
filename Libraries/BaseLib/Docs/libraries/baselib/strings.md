# Strings and Text

BaseLib's strings are bytes.  This page is about the classes that hold them, grow them and take them apart, the
functions for C strings, newlines, the classes that read and write UTF-8, UTF-16 and Latin-1, regular expressions,
and the two searches made for editors: the text search and the name matcher.

Some text is on other pages.  The text parser and the XML, JSON and YAML readers are on [Parsers and
Markup](parsers-and-markup.md), the editor's text, caret and undo on [Text Editing and Undo](text-editing.md), the
strings made for a log message on [Errors and Logging](errors.md#strings-for-a-message), and strings in files on
[Files](files.md#strings).

## Parts

| Part | What it is |
|---|---|
| [`CChars`], [`CLargeChars`] | A string that grows: the one almost all code uses. |
| [`CCharsImmutable`] | A string set once, a short one held in the object itself. |
| [`CExternalString`] | A pointer and a length: a piece of someone else's text. |
| [`CArrayChars`] | An array of strings. |
| [`CListCharsMinimal`] | A fixed number of strings packed into one block. |
| [`StringHelper.h`] | Functions on C strings: comparing, copying safely, finding, numbers as text. |
| [`Newline.h`] | Counting line ends and taking carriage returns out. |
| [`CUTF8`], [`CUTF16`], [`CLatin1`] | Readers of text in an encoding, a code point at a time. |
| [`CUnicodeWriter`] | Writes what a reader reads in another encoding. |
| [`CRegex`] | A regular expression, compiled and matched. |
| [`CTextSearch`] | An editor's Find: plain text or a regular expression, with or without case and whole words. |
| [`CNameMatcher`] | Matches names against a few typed letters, and scores the matches. |

## What a character is

Everywhere on this page but in the encoding classes a character is a `char`, one byte.  No string class knows what
encoding its bytes are in.  By convention they are UTF-8, which for ASCII text is the same bytes.

- A length, an index and a count are in bytes.  A letter with an accent written in UTF-8 has a length of 2.
- Upper and lower case are ASCII's, A to Z.  Comparing without case doesn't match `É` with `é`.
- Order is by the value of each `char`.  Where `char` is signed, as it is on the hosts, a byte of 0x80 or more
  sorts before every ASCII character: [`StringCompare`] puts `é` before `z` and the C library's
  `#!text strcmp` puts it after.
- White space and the characters of a word are ASCII's too ([`IsAsciiSpace`], [`IsAsciiNameCharacter`]).

The encoding classes are where a character is more than a byte.  They are described under
[Encodings](#encodings).

## CChars

A [`CChars`] is a string that owns its characters and grows as they are added.  It is a thin class over
[`CCharsBase`], the template both it and [`CLargeChars`] are made from, which is where its functions are declared.

### Making and ending one

A string has no constructor and no destructor ([Types and Objects](types.md#objects)).  One of its Inits makes
it and [`CChars::Kill`] frees it.

| Init | The string is |
|---|---|
| [`CChars::Init(void)`] | empty |
| [`CChars::Init(const char*)`] | a copy of a C string |
| `Init(sz, start, end)` | a copy of part of one, from `start` up to and not including `end` |
| `Init(c, count)` | one character, a number of times |
| [`CChars::Init(STRING*)`] | a copy of another string |
| [`CChars::InitList`] | several C strings joined, the list ending with [`NULL`] |
| [`CChars::InitLength`] | a length of characters not yet set, for the caller to fill through [`CChars::Text`] |
| [`CChars::Init(CMallocator*)`] | empty, with its memory to come from that mallocator |

[`CChars::_Init`] only makes a string safe to kill.  It isn't a string yet: its text is [`NULL`], and appending
to it crashes.

A string is a plain struct, so `a = b` and passing one by value copy the object's bytes and not its characters.
Both then point at the same memory, and only one of them may be killed.  The functions that take a string by value
([`CChars::Append(STRING)`], [`CArrayChars::Add(CChars)`]) read it and neither keep it nor kill it.

### Where the memory comes from

The characters are in an array of `char` ([`CArrayChar`]) with the zero that ends them as its last element, so the
array has one element more than [`CChars::Length`] says.  The array's memory is from the system allocator
unless the string was given another ([Memory](memory.md)).

**An empty string has no memory.**  Its array points at one zero byte shared by every empty string
([`gszEmptyString`]), which is never written or freed.  The first character added allocates, and a string emptied
again frees its memory and goes back to the shared byte.  So a struct with many strings that are mostly empty pays
only for the objects: 48 bytes each in a 64 bit build.

**It grows as an array grows**, by a chunk that gets bigger as the string does ([Collection
Types](collections.md#growing-and-shrinking)), so appending a character at a time doesn't copy the string each
time.  [`CChars::Minimize`] gives back what the last chunk left unused.

**A string with its own mallocator keeps one byte when it is empty.**  Pointing at the shared byte would lose the
mallocator, so the string holds its zero in the mallocator's memory instead.

When the array can't grow, an append adds nothing and the string is as it was.  [`CChars::Append(char)`] is the
exception, and is in Not done.

### Zero at the end

[`CChars::Text`] is a C string: every function that changes the text puts the zero back.  The pointer is good
until the string next changes.  Three things are not zero terminated:

- A string made by [`CChars::InitLength`] or grown by [`CChars::SetLength`] has its zero, and before it
  characters with whatever was in the memory, until the caller fills them.
- A string that borrows part of a text (the next section) ends where its length says, with no zero there.
- A string after [`CChars::_Init`] has no text at all.

A string can hold a zero in its middle (the Append that takes a text and a length copies that many bytes, zeros
too), and its length counts it.  But the functions that compare and search go through the C string functions and
stop at the first zero, and so does appending one string to another.

### Borrowed text

[`CChars::Fake`] makes a string that points at text it doesn't own.  Nothing is copied and Kill frees nothing.
It is for handing a C string to a function that takes a [`CChars`], as [`CArrayChars::FindInSorted`] does to look
a C string up in a sorted array.

A borrowed string is for reading only.  Its array has no mallocator, so it can't grow.  Appending a string to one
did nothing, and appending one character wrote over the borrowed text's zero and then crashed.

`Fake(sz, start, end)` borrows part of a text.  Its length is right and it isn't zero terminated: `Text()` of the
`Wor` in `Hello World` printed `World`.  Use it with the functions that take a length
(the Equals that takes a text and a length, [`CChars::GetChar`]), not the ones that read a C string.

### What copies

| Copies the characters | Shares them |
|---|---|
| Every Init but the mallocator's, [`CChars::Set`] | [`CChars::Fake`] |
| Every Append and Insert | `a = b`, and a string passed by value |
| [`CArrayChars::Add`], unless the array is a faked one | [`CChars::Text`], until the string changes |
| [`CChars::Split`], a new string for each part | A [`CExternalString`] |
| [`CChars::CopyIntoBuffer`] | A reader such as [`CUTF8`], which keeps a pointer to the text it reads |

### Natural and large forms

[`CChars`] counts its characters in a [`size`] and [`CLargeChars`] in an [`lsize`].  On the hosts the two types are
the same, and so are the two strings.  On the W65C816 a [`size`] is 16 bits ([Types and
Objects](types.md#sizes-on-every-target)), so a [`CChars`] can't pass 64 KB and its code is small and quick, and
[`CLargeChars`] is there for the text that can: a file read whole, the XML a writer builds, the assembly the
compiler writes out.  They are one template, [`CCharsBase`], given two arrays ([Collection
Types](collections.md#size-policies)).

- A function that finds something returns an index or not found, which is [`ARRAY_ELEMENT_NOT_FOUND`] for the
  natural string and [`ARRAY_LARGE_ELEMENT_NOT_FOUND`] for the large one.
- A large string appends a natural one ([`CLargeChars::Append(CChars*)`]).  Nothing appends a large string to a
  natural one.
- A [`CArrayChars`] counts its strings in an [`lsize`]: each string is a natural one, but together they can pass
  64 KB.

What the 16 bit count does was tested in the `BASELIB_SIZE16` build on the host, which has the W65C816's sizes:

- A [`CChars`] stopped growing at 52,487 characters, not at 65,534.  The array grows in whole chunks, a chunk there
  is 13,122 bytes, and the fifth chunk would pass 64 KB.  The append that doesn't fit adds nothing, and a debug
  build sets the user's error ([Errors and Logging](errors.md#users-error)).
- A C string of 65,535 characters or more given to a [`CChars`] is taken as empty, not cut short, with the user's
  error set in a debug build.  See Not done for what that does to an append.
- A [`CLargeChars`] made from 70,000 characters, with 70,000 more appended and every one of the first replaced by
  two, was right at 210,007.

### Building and changing text

Each Append returns the string, so appends chain.

- **Text**: C strings, strings, single characters, a character a number of times, part of a text
  ([`CChars::AppendSubString`]), and a list ending with [`NULL`] ([`CChars::AppendList`]).
- **Whole numbers** in a base from 2 to 16, lower case digits; any other base appends nothing.  A negative number
  has a minus sign only in base 10: in another base it is its bits (-1 is `ffffffff`).
- **Hexadecimal with leading zeros**: [`CChars::AppendHex`] (`0000BEEF`) and [`CChars::AppendHexLower`];
  [`CChars::AppendHexHiLo`] and [`CChars::AppendHexLoHi`] write a block of bytes from its last byte or
  from its first.
- **Floats**, through [`FloatToString`] and [`DoubleToString`]: nine significant digits for a `float` and seventeen
  for a `double` (0.1f is `0.100000001`), or rounded to a number of decimals.  [`NumberInit`] must have been
  called: without it the append logs an error and adds nothing.
- **Bytes for a person to read**: [`CChars::AppendData`] writes the characters that print as they are and the
  others as escapes or hexadecimal, and [`CChars::AppendData2`] writes the bytes as text if nine in ten of them
  print and otherwise all as hexadecimal.

[`CChars::Insert`], the Remove functions, [`CChars::Replace`] (which returns how many it replaced),
[`CChars::StripWhitespace`], [`CChars::LowerCase`], [`CChars::UpperCase`] and
[`CChars::Reverse`] change the text in place.  [`CChars::LeftAlign`] and [`CChars::RightAlign`] append
a text padded to a width, cutting one that is too long.

### Finding and comparing

[`CChars::Find`] and [`CChars::FindFromEnd`] return an index or not found.  [`CChars::Contains`],
[`CChars::StartsWith`], [`CChars::EndsWith`] and [`CChars::Equals`] answer yes or no, and most have a
form that ignores case.  Counting how often something is in the text is [`CChars::Occurrences`], because
`Count` is the name of the count's type.

[`CChars::Split`] cuts the text at a character into a [`CArrayChars`], one string for each part, empty parts
too: `a,b,,c,` is five parts.  An empty string splits into one empty part.  [`CChars::SplitLines`] splits at
`\n`.

[`CChars::Compare`] is [`StringCompare`] on the two texts, and [`CompareChars`] is the same as a function a
sort takes.

### Saving

[`CChars::WriteString`] writes the string's array: its mallocator's name, its counts and its characters with
their zero.  [`CChars::ReadString`] reads that back into a string that has not been initialised.  The two are a
pair.  [`CChars::ReadChars`] reads a string that [`CFileWriter::WriteString`] wrote from a C string, which is
a length and the characters ([Files](files.md#strings)).

## Other strings

### A string that doesn't change

A [`CCharsImmutable`] is for a name kept many times over: a font's name, an object's name in StandardLib.  A text
of up to 11 characters is held in the object itself and costs no allocation.  A longer one is allocated at its
exact length, with the mallocator and the length kept beside the pointer.  The object is 32 bytes in a 64 bit
build either way.

It has [`CChars`]'s reading functions (Equals, Contains, Find, StartsWith and the rest) and none that grow it.
[`CCharsImmutable::Set`] replaces the whole text.

### A piece of someone else's text

A [`CExternalString`] is a pointer and a length and nothing else.  It owns nothing, isn't zero terminated, and is
good for as long as the text it points into.  The C++ compiler's preprocessor is its user: a token's text and
the names it looks up are [`CExternalString`]s into the source file's text, copied only when one is needed as a
string ([`CChars::Init(CExternalString*)`]).

### Arrays of strings

A [`CArrayChars`] is an array of [`CChars`], each string its own allocation.  [`CArrayChars::Add`] copies what it
is given.  [`CArrayChars::Kill`] kills every string and then the array.

- **Order and searching.**  [`CArrayChars::GetIndex`], [`CArrayChars::Contains`] and
  [`CArrayChars::AddIfUnique`] compare with every string held.  [`CArrayChars::QuickSort`] sorts the array, after
  which [`CArrayChars::FindInSorted`] is a binary search and [`CArrayChars::InsertIntoSorted`] keeps the order.
  For many distinct texts a hash set is the better collection ([Collection Choice](choosing.md)).
- **A mallocator.**  [`CArrayChars::Init(CMallocator*)`] makes the array and every string added to it allocate
  from one mallocator, for a list of strings made and thrown away together.
- **A faked array.**  After [`CArrayChars::Fake`] the array adds borrowed strings, which point into the text they
  were added from and copy nothing.  Splitting a long text into a faked array makes one small object a part and
  no copy.  The parts are not zero terminated, and the text must outlive the array.
- **Joining.**  [`CArrayChars::Join`] appends the strings with a separator between them and, if one is given, a
  different one before the last: `a, b and c`.  [`GetListSeparator`] gives those two separators one at a time,
  for a list made as it is written.

[`CCharsHelper::Intersect`] puts the strings two arrays share into a third, and
[`CCharsHelper::InverseIntersect`] the strings only one of them has.

### A fixed list in one block

A [`CListCharsMinimal`] is a number of strings packed into one block the caller allocates: the counts, an offset
for each string, then the strings.  It is sized before it is filled and nothing is removed.  A row of an immutable
CSV file is one ([`CCSVFileImmutable`]).

## C strings

[`StringHelper.h`] is for text held as a plain `char*`.  The code's rule is [`StringCompare`] and not
`#!text strcmp`: it takes a [`NULL`], and is the same on every target.

- **Comparing.**  [`StringCompare`] and [`StringInsensitiveCompare`] return -1, 0 or 1.  A [`NULL`] sorts before
  any text and equals a [`NULL`].  [`MemICmp`] compares a length of bytes without case ([`MemICmpLarge`] takes an
  [`lsize`] length), and [`StrIStr`] finds one text in another without case.  [`StringStartsWith`] says whether a
  text starts with another, case counting; neither may be [`NULL`].
- **Finding a character.**  [`FindChar`] returns a pointer to the first of a character in a text, or to the last if
  asked to look backwards, and [`NULL`] if there is none.  [`FindCharIndex`] starts at an index and returns how far
  past that index the character is, not its place in the whole text: looking for `.` in `a.b.c` from 2 gives 1.
- **Copying into a buffer.**  [`StrCpySafe`] and [`StrCatSafe`] are given the buffer's whole length.  They cut what
  doesn't fit and always end the text with a zero, and they can say how long the source was, so a caller can tell
  that it was cut.  [`StrCpy`] copies up to and including a character the caller points at, and doesn't check the
  buffer.  [`StrCpySafeStripSurroundingSpaces`] leaves out the spaces at both ends.  It gives an empty text when what
  is left is longer than the length given, and its buffer needs one byte more than that length.
- **Changing in place.**  [`ToLower(char*)`], [`ToUpper(char*)`] and [`StrRev(char*)`] change a text where it is.
  The first two change only the letters A to Z, and have forms that take one character.
- **Lengths.**  [`StrLen`] is a length as a [`size`]: where that is 16 bits a longer text's length is [`MAX_SIZE`].
  [`StrEmpty`] is true for [`NULL`] too, [`StrFills`] says whether bytes read from a file are one text with its zero
  at their end, and [`NullToEmpty`] turns [`NULL`] into an empty text.
- **Is this word one of these.**  [`FindStringInList`], [`FindStringInListIgnoreCase`], [`FindPrefixInList`] and
  [`FindSuffixInList`] return which of a list of texts a text is, starts with or ends with.
  [`FindStringInTable`] does it for a table whose texts are a field of an array of structs.  The list has a count
  or ends with a [`NULL`] ([`STRING_LIST_TO_NULL`]).
- **Words.**  [`ContainsWholeWord`] and [`StartsWithWholeWord`] find a word that isn't part of a longer one, and
  [`IsAsciiNameStart`], [`IsAsciiNameCharacter`] and [`IsAsciiSpace`] are the character tests the rest of the
  code shares.  [`SkipBlanks`] steps over spaces and tabs, [`SkipBlanksBack`] steps back over those
  before a place, and [`ReadDecimal`] reads a number's digits.
- **Texts one after another.**  [`NextString`] returns what follows a text's zero: the next text in a block of them.
- **Numbers as text.**  [`IntToString(char*, size, int32, uint16)`], [`LongToString`], [`SizeToString`],
  [`ShortToString`] and [`ByteToString`] write a number into the caller's buffer in a base from 2 to 16, cut to fit as
  [`StrCpySafe`] cuts.  [`FlagsToString`] writes a number's bits, [`BoolToString`] `true` or `false`, and
  [`CharToString`] a character in quotes, escaped.  [`NumberOfDigits`] is how many decimal digits a [`size`] takes.
  The forms that take no buffer are the logger's ([Errors and Logging](errors.md#strings-for-a-message)), and
  [`HexString.h`] has two more of those: [`HexByteToString`] and [`HexShortToString`], two and four hexadecimal digits
  with leading zeros.
- **Escapes.**  [`GetEscapeCode`] turns the letter after a backslash into its character (`n` into a line feed) and
  returns `@` for a letter that isn't one.  [`GetEscapeString`] goes the other way, and writes a byte that isn't
  printable as `\x` and two digits.  The text parser and the C++ and Java lexers use them.

## Newlines

Inside a program a line ends with `\n` and nothing else.  The text parser refuses a text with a carriage return in
it ([Parsers and Markup](parsers-and-markup.md#text-parser)), and [`CChars::SplitLines`] and
[`CChars::AppendNewLine`] know only `\n`.

So text from outside is passified first: [`PassifyNewlines`] takes every `\r` out of a text, in place, and returns
the new length.  A text file does it after reading ([`CTextFile::PassifyNewlines`]), and so do the readers of XML,
YAML, properties, fonts, meshes, KiCad and Gerber files.  A `\r\n` becomes `\n`.  A `\r` alone is removed too, so
the two lines it was between become one.

[`CountCarriageReturns`] and [`CountLineFeeds`] each count one of the two characters, and [`CountNewLines`] counts a
text's line ends.  If the text has both carriage returns and line feeds and not the same
number of each, it returns [`MAX_LSIZE`]: the text isn't one a count can be given for.

The Windows clipboard is the one place that puts carriage returns back: it copies each `\n` out as `\r\n`, and
on a paste makes a `\r\n` and a `\r` alone both a `\n`.  A file is written with whatever the text has.

## Encodings

### What is assumed where

- The strings and the C string functions assume nothing: they move bytes.
- The search classes work a byte at a time.  A character outside ASCII in a pattern is found as the bytes it is
  written with, which is right for UTF-8.  A regular expression's `.` matches one byte of such a character, and a
  set with one in it matches either of its bytes.
- The name matcher takes every byte of 0x80 or more as a letter, so a UTF-8 name matches byte for byte.
- Text that is drawn is read as UTF-8: SupportLib's fonts and WindowLib's labels and text areas walk it with a
  [`CUTF8`], and so does the editor's navigation ([Text Editing and Undo](text-editing.md)).
- UTF-16 is what Windows gives and takes: the Windows clipboard converts each way.  SupportLib's text reader takes
  a UTF-16 file when the file starts with its byte order mark.
- Latin-1 is the X11 clipboard's older text format, converted to and from UTF-8.
- The XML, JSON and YAML parsers step over a UTF-8 byte order mark.  An XML document's `encoding` is read and
  checked ([`CCharEncoding`]) and then not acted on: the bytes are read the same whatever it names.

### Readers

A reader walks a text it doesn't own or copy, a code point at a time.  [`CUnicodeReader`] is the interface, and
the three readers differ in what a step is:

| Reader | The text is | A code point is | The position counts |
|---|---|---|---|
| [`CUTF8`] | bytes | one to four bytes | bytes |
| [`CUTF16`] | 16 bit units | one unit, or two for a surrogate pair | units |
| [`CLatin1`] | bytes | one byte, the code point of the same value | bytes |

- [`CUnicodeReader::GetCodePointUint32`] returns the next code point and steps past it.  At the end of the text it
  returns 0.
- [`CUnicodeReader::GetCodePointUint16`] is the same for a caller that keeps 16 bits.  For a code point that needs
  more it returns 0xFFFD ([`UNICODE_REPLACEMENT_CHARACTER`]) and doesn't step.
- [`CUnicodeReader::PeekUTFBytes`] says how many bytes the next character takes, without stepping.
- [`CUnicodeReader::GetPosition`] and [`CUnicodeReader::GetCurrentData`] say where the reader is.

**Joined characters.**  Code points joined by a zero width joiner (U+200D, [`UNICODE_ZWJ`]) are one character on
the screen, as an emoji of a family is.  [`CUnicodeReader::PeekUTFBytes`] gives the length of the whole joined
character, and [`CUnicodeReader::GetCodePointMulti`] reads all of it into a buffer: each code point as one to three
bytes, low byte first, with a zero byte where each joiner was and one at the end.  SupportLib's fonts look a glyph
up by those bytes.

### Bad input

A reader that can't read what is next returns an error value and doesn't move: 0xFFFF
([`UNICODE_NON_CHARACTER`]), which [`CUnicodeReader::IsError`] tests for.  The caller has to stop, since asking
again gives the same answer.

[`CUTF8`] checks a character of three or four bytes fully.  It is an error if the text ends inside it, if a byte
after the first isn't a continuation byte, if it is written longer than it need be, if it is a surrogate, or if
it is above U+10FFFF.  A character of two bytes is not checked: see Not done.

[`CUTF16`] returns an error for a high surrogate with no low one after it.  A low surrogate alone is returned as
it is, and the writer then refuses it.  [`CLatin1`] has no bad input: every byte is a character.

### Byte order marks

No reader looks for a byte order mark by itself.  [`CUnicodeReader::GetByteOrderMark`] steps over one if it is
next and says whether it was.  A UTF-8 text whose mark isn't stepped over has it as its first character, U+FEFF,
and it is converted like any other.

[`GetUnicodeEncoding`] looks at a text's first bytes and names its encoding from its mark alone: UTF-8 with a mark,
UTF-16 in either byte order, and plain UTF-8 for everything else.  It never answers Latin-1.

### Writer

A [`CUnicodeWriter`] converts.  It is given a reader, the encoding to write ([`UE_UTF8`], [`UE_UTF8BOM`],
[`UE_UTF16LE`] or [`UE_Latin1`]) and the array to append to: a [`CArrayUint8`] for UTF-8 and Latin-1, a
[`CArrayUint16`] for UTF-16.  The caller then does these in order:

1. [`CUnicodeWriter::ReadBOM`], to step over the input's mark if it may have one.
2. [`CUnicodeWriter::WriteBOM`], if the output is to start with one.  It writes nothing for [`UE_UTF8`] and returns
   false for Latin-1, which has none.
3. [`CUnicodeWriter::WriteCharacters`], once for everything or again and again with a most to write.

[`CUnicodeWriter::WriteCharacters`] returns one of three numbers:

| Returns | Meaning |
|---|---|
| -1 | It reached the end of the text. |
| 1 | It wrote as many elements as it was asked to, or a character more, and stopped.  Call it again. |
| 0 | The text isn't valid, or the output encoding isn't one it writes. |

The most to write is counted in elements of the output (bytes or 16 bit units) and checked before each character.
After a 0 the array holds what was converted before the bad character.  The clipboards throw that away and copy
nothing.

Written as Latin-1, a character Latin-1 doesn't have is a question mark, and so is a joined character.

## Regular expressions

A [`CRegex`] is a regular expression in the syntax an editor's Find takes (Java's, which for what is here is
ECMAScript's too).  [`CRegex::Compile`] compiles a pattern once, and [`CRegex::MatchAt`] and [`CRegex::Find`] then
match it against any text.  The text is a pointer and a length: it needn't end with a zero and may have zeros in it.

### Syntax

| Written | Matches |
|---|---|
| `x` | The character x.  A space is a character: nothing in a pattern is skipped. |
| `\.` `\*` `\(` `\[` `\\` | The character after the backslash, when it isn't a letter or a digit. |
| `.` | Any character but a line feed or a carriage return. |
| `[abc]` `[a-z0-9_]` | One character of a set.  `a-z` is a range; a `-` first or last in the set is a `-`. |
| `[^abc]` | One character that isn't in the set, a line's end included. |
| `\d` `\w` `\s` | A digit; a letter, a digit or an underscore; white space.  They can be written in a set. |
| `\D` `\W` `\S` | A character that isn't one of those. |
| `\t` `\n` `\r` `\f` `\v` `\0` | A tab, a line feed, a carriage return, a form feed, a vertical tab, a zero byte. |
| `\xHH` | The byte with that code, two hexadecimal digits exactly. |
| `^` `$` | The start and the end of a line, or of the text. |
| `\b` `\B` | The start or the end of a word, and anywhere that isn't one. |
| `(x)` | A group that is remembered.  Groups are numbered from 1 by their opening bracket; there can be nine. |
| `(?:x)` | A group that isn't remembered. |
| `\1` to `\9` | What that group matched, again. |
| `x|y` | x, and if no match comes of that, y. |
| `x*` `x+` `x?` | None or more, one or more, none or one: as many as it can. |
| `x{n}` `x{n,}` `x{n,m}` | n of them, n or more, n to m.  A count is 1,000 at most ([`REGEX_MAX_REPEAT`]). |
| `x*?` `x+?` `x??` `x{n,m}?` | The same repeats, taking as few as it can. |

Some things a reader may not expect:

- `^` and `$` always work by lines.  `^` is the text's start or just after a `\n`; `$` is the text's end or just
  before a `\n` or a `\r\n`.  A `\r` alone isn't a line's end.
- A `{` that doesn't start a count is a `{`, so C++ can be searched for without escaping every brace.
  `x{,5}` is those five characters.
- `[]` is a set of nothing and matches nothing, and `[^]` matches any character.  A `]` in a set is written
  `\]`.
- A backslash before a letter that means nothing is an error, not that letter.  In a set `\b` is a backspace.
- Of two alternatives the first that leads to a match is taken, not the longer: `a|ab` matches the `a` of `ab`.
- A back reference to a group that took no part in the match fails.
- Without case, letters match in either case, sets too, and so does a back reference.  The case is ASCII's.
- A pattern can't have a carriage return in it.  `\r` matches one.

### What isn't there

Look ahead and look behind, named groups, `\u` and Unicode classes, POSIX classes (`[[:alpha:]]`), flags written
in the pattern (`(?i)`), possessive repeats and atomic groups.  A group that starts `(?` and isn't `(?:` is an
error.  A repeat straight after a repeat (`a**`) is an error too: the first goes in a group.

### Compiling

[`CRegex::Compile`] returns false for a pattern that isn't one.  [`CRegex::GetError`] is then a sentence saying
why (`A ( has no ) after it.`) and [`CRegex::GetErrorPosition`] where in the pattern.

The pattern is parsed with a [`CTextParser`] straight into a program of small instructions
([`SRegexInstruction`], six bytes each): match this character, match a character of this set, go on at one of two
places, jump, remember where a group starts or ends, and the tests of place (`^`, `$`, `\b`).  A set is a bit for
each of the 256 byte values ([`SRegexClass`]).  Jumps are relative, so a run of instructions can be copied.

A counted repeat is copied out.  `x{3,5}` is x three times and then two more that can each be skipped.  That makes
the program grow with the counts multiplied together: `a{1000}` is 1,001 instructions and `(a{100}){100}` is
10,201.  A program can have 16,000 ([`REGEX_MAX_PROGRAM`]), and `(a{200}){100}` is refused as too big.

### How matching works

The matcher backtracks.  It steps through the program from one place in the text.  Where the program can go on two
ways (a repeat, an alternative) it takes the first and puts the second on a stack.  When a step fails it takes the
last way put there and goes on from it.  The first way to reach the program's end is the match.

- **The stack is the matcher's own**, an array kept between matches, not the machine's.  A long text can't
  overflow the machine's stack, which on the W65C816 is small, and a match allocates nothing once the array has
  grown.
- **Groups are undone on the way back.**  Where a group starts and ends is written as the match goes; the value
  written over goes on the stack and is put back when the matcher backs out past it.
- **A loop that matches nothing ends.**  A repeat whose body can match nothing (`(a*)*`) marks where each turn
  starts and leaves when a turn has moved nowhere, where it would otherwise turn for ever.
- **The order of the two ways is the meaning.**  A repeat that takes as many as it can tries another turn first,
  and one that takes as few tries leaving first.

[`CRegex::MatchAt`] tries one place.  [`CRegex::Find`] tries each place from where it is told to start, until one
matches or the matcher gives up at one (below).  When the pattern starts with a plain character whose case counts, it
goes from place to place with `#!text memchr`, which is much the quickest way through text the character isn't in.

A match is an [`SRegexMatch`]: where it starts and ends, and the same for each group, with
[`REGEX_NO_POSITION`] for a group that took no part.  A match can be of nothing (`x*` where there is no x).

### Giving up

A backtracking matcher can take time that doubles with each character of the text, on a pattern such as `(a+)+b`
and a run of `a` with no `b`.  The matcher gives up on a match instead: it returns no match, and
[`CRegex::GaveUp`] says that is why.  There are two limits.

- **Steps.**  A match from one place may take 200,000 steps and 16 more for each character of the text after
  where the search began.  `(a+)+b` on thirty `a` gave up in a few milliseconds.
- **Ways kept.**  The stack may hold 1,000,000 entries ([`REGEX_MAX_STACK`]).  A repeat that takes as many as it
  can keeps an entry for every turn, so one repeat can't cross more than that many characters: `.*x` matched a
  line of 999,990 characters and gave up on one of 1,100,000.  A group inside the repeat costs two more entries a
  turn: `(a)*x` matched 300,000 characters and gave up on 400,000.  A repeat that takes as few as it can keeps one
  entry in all, and `a+?x` matched the 1,100,000.

Where a [`size`] is 16 bits both arrays are kept under a quarter of 64 KB: 2,730 instructions and 2,730 entries.
This is read from the code.

### What it costs

A pattern that only walks the text takes a few steps for each character: 2,000,000 characters were searched for
`ab` in 0.13 seconds (the times here are of a debug build).

The limits are for one starting place, and [`CRegex::Find`] tries every place.  So a pattern that fails slowly
from each place, without passing the limit at any, takes the two multiplied.  `a*b` on a run of `a` with no `b`
walks to the end of the run from every place in it: 5,000 characters took 1.8 seconds, 20,000 took 24, and 40,000
took 131.  The matcher never gave up.  The same search with a `b` at the end matched at once.

### Replacements

[`CRegex::AppendReplacement`] appends what a match is to be replaced with: the replacement's text, with `$0` to
`$9` as what those groups matched, `\n` a line feed, `\t` a tab, and any other character after a backslash itself
(`\$`, `\\`).  A group that took no part is nothing.  [`CRegex::CheckReplacement`] says whether a replacement names
only groups the pattern has.

## Text search

A [`CTextSearch`] is an editor's Find.  It is made once from the pattern and three choices (match case, whole
words, regular expression) and then asked again and again:

- [`CTextSearch::Find`] returns where the pattern first is at or after a place in a text, or
  [`TEXT_SEARCH_NOT_FOUND`].  [`CTextSearch::GetFoundLength`] is then how much of the text was found, which for a
  regular expression differs from find to find.
- [`CTextSearch::Count`] counts the finds, each starting after the one before ended: `aa` is in `aaaaa` twice.
- [`CTextSearch::AppendReplacement`] appends what the last find is replaced with: the replacement as it is, or
  for a regular expression with its groups put in.

The text is a pointer and a length.  An empty pattern is never found.

**Plain text** is searched for by its first character with `#!text memchr`, and the rest compared where that is
found.  Without case the pattern is kept in lower case and both cases of its first letter are looked for.

**Whole words** means the find isn't part of a longer word: the character before it and the one after aren't
letters, digits or underscores.  An end of the find that isn't one of those itself isn't tested, so `+` is a whole
word in `a+b`.

**A regular expression** is a [`CRegex`].  A match of nothing isn't a find, and the search goes on after it.  A
pattern that doesn't compile finds nothing: [`CTextSearch::IsValid`] is false and [`CTextSearch::GetError`] says
why.  [`CTextSearch::GaveUp`] passes on the matcher's.

The HCP65 IDE's find, replace and find in files are its users.  The IDE's to-do patterns use [`CRegex`] directly.

## Name matcher

A [`CNameMatcher`] finds names from a few typed letters, as a go to class or go to file box does.
[`CNameMatcher::Match`] says whether a name matches the pattern and fills an [`SNameMatch`]: a score, and the runs
of the name that matched, for the caller to draw in bold.

**The rule.**  The pattern's characters are found in the name in order, without case.  Each must come straight
after the one before or start a word of the name, and the first must start a word.  `CTA` and `TeArea` find
`#!text CTextArea`; `ext` doesn't.

**Where a word starts** ([`IsNameWordStart`]):

- at the name's first character, if it is a letter or a digit;
- at an upper case letter after a lower case one or a digit (the A of `TextArea`);
- at the last of a run of upper case letters, when a lower case one follows (the P of `HTMLParser`);
- at a digit after a letter;
- at a letter or digit after anything else, such as an underscore or a dot.

**Wild cards.**  A `*` or a space in the pattern lets the next character be anywhere further on: `*ext` finds
`#!text CTextArea`.  Spaces at the pattern's ends are dropped.  An empty pattern matches every name.

**Paths.**  [`CNameMatcher::MatchPath`] takes the pattern in pieces at each `/` or `\`.  The last piece must match
the file's name, and each piece before it must match one of the path's folders, in order: `wl/tf` finds
`WindowLib/TextField.h`.  A pattern with no slash is matched against the file's name only.

**The score** puts the best match highest.  The caller sorts by it.

| For | Score |
|---|---|
| each character matched | +10, and +2 more if its case is the same |
| each run of characters matched | -15 |
| the first match at the name's start | +500 |
| every character of the name matched | +1,000 more |
| the name and the pattern the same, case and all | +1,000 more |
| a first match further in | -1 for each character before it |
| the name's length | -1 a character |
| each folder piece of a path | a quarter of its own score |

So an exact name comes first, then a name the pattern is the start of, then fewer and longer runs nearer the
start, then shorter names: `TextArea` scores 2,573 against `TextArea`, 567 against `TextAreaLayout` and 71
against `#!text CTextArea`.

The matcher tries every way of placing the characters, and remembers each place it has found to lead nowhere, so
a long name can't take long.  A pattern of more than 64 characters or a name of more than 512 doesn't match, and
at most 16 runs are given back ([`NAME_MATCHER_PATTERN`], [`NAME_MATCHER_NAME`], [`NAME_MATCHER_RANGES`]).

Its users are WindowLib's go to dialog, chooser and filtered lists, the HCP65 IDE's navigation and its move
refactorings, and LogiCim's go to.

## Tests

TestBaseLib has these:

- TestChars checks [`CChars`]: replacing, inserting, splitting, aligning, removing, finding out of bounds,
  stripping, reading and writing, and a [`CLargeChars`] of 70,017 characters.  [`CArrayChars`] is tested there
  too (reading and writing, joining), and TestCharsHelper checks the two intersections.
- TestStringHelper checks the C string functions: comparing, finding, lists of texts, whole words, numbers as
  text.  TestEscapeCodes checks the escapes.
- TestCharsImmutable checks only that one reads and writes and how big it is.  TestListCharsMinimal checks the
  packed list.
- TestUTF8 and TestUTF16 check the readers on files of each, joined characters included.  TestUnicode and
  TestUnicodeWriter convert each way, Latin-1 too, and check that four kinds of bad input are refused.
- TestRegex checks the syntax, the errors, groups, repeats, case, finding, giving up and replacements.
  TestTextSearch and TestNameMatcher check those two.

HCP65's TestBaseLib65 runs TestBaseLib's tests compiled for the 65C64 and the W65C816.

These have no test of their own: [`PassifyNewlines`] and [`CountNewLines`]; [`StrCpySafe`] and [`StrCatSafe`];
[`CChars::CopyIntoBuffer`] and [`CChars::AppendData`]; appending a float to a string; [`HexString.h`];
[`CExternalString`], which the compiler's tests use; a [`CCharsImmutable`]'s reading functions; UTF-16 in big
endian order; and a string or an array of strings with a mallocator of its own.

## Not done

These are faults.  Each was seen in a test program, in a debug build on the host, unless it says otherwise.

In the encodings:

- **The writer spoils a code point that has a zero byte in it.**  It reads a joined character's code points out of
  the reader's buffer as C strings, and takes a zero byte inside a code point for the end of it.  It reads every
  UTF-8 character of three or four bytes that way when writing UTF-8, and every surrogate pair when reading
  UTF-16.  U+4E00 from UTF-8 to UTF-8 came out as the bytes `00 E2 80 8D 4E`, and U+1F600, the first emoji face,
  from UTF-16 to UTF-8 as `00 E2 80 8D C7 B6`.  One code point in 256 has a zero for its low byte.  The Windows
  clipboard's paste is such a conversion.
- **The writer stops at a long joined character.**  Its buffer is 19 bytes, and [`CUTF8::GetCodePointMulti`] compares
  that with the character's length in the text, not with the bytes it puts in the buffer.  An emoji of a family of
  three is 18 bytes of UTF-8 and is written; one of a family of four is 25, and [`CUnicodeWriter::WriteCharacters`]
  returned 0 with nothing of it or after it written.
- **A UTF-8 character of two bytes isn't checked.**  Its second byte needn't be a continuation byte (`C3 28` read
  as U+00E8, swallowing the bracket), and a form longer than need be is taken: `C0 80` read as U+0000 and `C1 81`
  as `A`.  Text checked for a character before it is decoded can hide the character that way.
- **UTF-16 is written wrongly above U+1FFFF.**  [`CUnicode::GetUTF16ElementUint32`] makes the pair from the code
  point's low 16 bits.  U+20000 was written as `D800 DC00` (it is `D840 DC00`) and U+10FFFF as `D83F DFFF`.
- **Big endian UTF-16 isn't read or written.**  [`CUTF16::GetByteOrderMark`] knows the big endian mark and notes
  it, and nothing swaps the bytes after: `a` came out as U+6100.  Writing [`UE_UTF16BE`] writes the mark and then
  fails.
- **Two real code points are taken for the error values.**  U+FFFD in a text makes writing UTF-16 fail, so text
  with one in it can't be copied to the Windows clipboard.  U+FFFF read from UTF-8 is the error value itself.
- [`CUTF8`]'s [`CUnicodeReader::GetCodePointUint32`] returns 0xFFFD, not the error value, for a continuation
  byte on its own and for a first byte of F8 or more, and doesn't step.  A caller that tests only for the error
  value never gets past it.

In the strings:

- **[`CChars::CopyIntoBuffer`] is wrong when the text doesn't fit.**  It copies two characters fewer than the
  buffer's length and puts the zero in the buffer's last byte, so the byte between is never written: into a buffer
  of 6, `0123456789` gave `0123`, a byte of what was there before, and the zero.  With a buffer of 1 it asks for a
  copy of [`MAX_SIZE`] bytes, which ran off the end of the buffer and crashed.  The float printer cuts its text
  with it.
- **[`CChars::Append(char)`] doesn't look at whether the string grew.**  When it didn't, it has already
  written the character over the string's zero, and it then writes the new zero through a [`NULL`] pointer.  In
  the 16 bit build a string at its limit crashed on the next character.  On the hosts it takes running out of
  memory.
- **A C string too long for a [`CChars`] empties the string it is appended to.**  In the 16 bit build, `abc` with
  a text of 70,000 characters appended had a length of 0.
- **A not-a-number float appends bytes that were never set.**  The float printer makes its text and doesn't copy
  it out, and the append then adds whatever its buffer on the stack held.  Six bytes of the stack were appended.
- **[`CCharsImmutable::Set`] crashes** when a text held in the object is set to one too long to be: it allocates
  through a mallocator pointer it has just set to [`NULL`].
- **[`HexByteToString`] and [`HexShortToString`] don't end their text.**  Padding moves the digits and not the
  zero, so the text is right only while the logger's buffer still has zeros in it: once the ring of buffers had
  gone round, `0x0f` came back as `0f54321`.  The signed form given a negative number crashed.
- **[`NumberOfDigits`] is one too many for some long numbers.**  It takes the logarithm of the number as a double,
  which rounds: 999,999,999,999,999 has 15 digits and gave 16.  Its one caller pads the lines of a printed set.
- [`CCharsImmutable::StartsWith`] says yes to a text longer than the string that starts with all of it: `abc`
  starts with `abcd`.  [`CChars`]'s doesn't.
- [`CCharsImmutable::InitLength`] allocates a text of fewer than 12 characters, which the other Inits hold in the
  object, and [`CCharsImmutable::WriteString`] and [`CCharsImmutable::ReadString`] then don't agree about it: the
  one writes a mallocator and the other, going by the length, doesn't expect it.  This is read from the code.
- A string copied from one that borrows part of a text has no zero at its end: the copy of `Wor` printed `Worl`.
- [`CArrayChars::Split`], the one that takes a C string, splits a copy of the text and frees the copy.  Into a
  faked array that leaves every part pointing at freed memory.
- The Insert of a character a number of times does nothing to an empty string.  The other Inserts work on one.
- [`CChars::AppendData`] writes a line feed as `\r`, or as `0x0D` after another byte it couldn't print.
- [`CChars::MakeCPlusPlus`], which turns a text into C++ string literals a line each, doesn't escape the quotes
  and backslashes in it.
- [`PassifyNewlines`] removes a `\r` that has no `\n` after it, joining two lines.

Read from the code, not tested:

- [`CUTF8::GetByteOrderMark`] reads four bytes wherever it is, and [`GetUnicodeEncoding`] four from a text of
  three, so each can read past a short text's end.  [`CUTF16::GetByteOrderMark`] reads a unit from an empty
  text.
- [`CListCharsMinimal::IndexOf`] returns -1 for not found, which is [`ARRAY_ELEMENT_NOT_FOUND`] only because
  both are every bit set.

And what isn't there:

- Case, order and word characters outside ASCII.  Nothing folds `É` to `é`, sorts by a language's rules or
  normalises text.
- Telling an encoding without a byte order mark, and a reader of UTF-32.
- A regular expression engine whose time is bounded by the text.  One slow pattern from each of many places
  isn't caught (What it costs), and one repeat can't cross a million characters.
- A natural string on the W65C816 stops at 52,487 characters, well short of what its count could hold.
- Nothing calls [`CCharsHelper::GenerateRandomNumbersCharList`], [`CCharsHelper::GenerateBitStream`],
  [`CChars::FindLineContaining`], [`CUnicode::GetZWJCodePoint`], [`StrPrintable`] or
  [`CListCharsMinimal::IndexOf`], and only its test calls [`CChars::MakeCPlusPlus`].
