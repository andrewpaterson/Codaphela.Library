## [`CTypeParser`]

Reads a value of a named primitive type from a text parser.  Where a [`CTextParser`] reads "an integer", this reads "a
[`uint8`]": the number, and a check that it fits the type.  It also reads vectors of two, three or four numbers with
the brackets and separator the caller names, booleans and strings, and Parse takes the type as an [`EPrimitiveType`]
for code that knows a field only by its type.  InputLib's device reader reads its values with it.

It works on a text parser in one of two ways.  Init with a text allocates a text parser of its own, which Kill kills
and frees.  Init with a text parser borrows the caller's, so that a larger parser can read a typed value in the middle
of its own text and carry on after it; Kill then leaves the parser alone.

The functions return an [`ETristate`] as the text parser's do.  After a [`TRIFALSE`] the position is back where it was,
but for one case: a whole number that doesn't fit its type returns [`TRIFALSE`] with the position after the number
(tested), unless it is too large for 64 bits.  A caller that wants to try something else after that saves the position
itself first ([`CTextParser::PushPosition`]).

Not done:

- ParseNumber and ParseDate have no bodies worth the name: both return [`TRIERROR`] for every text.
- Parse has no case for [`PT_int8`], [`PT_char16`], the vectors of doubles or the matrices: it returns [`TRIERROR`]
  for them.

### [`CTypeParser::mpcParser`]

The text parser the values are read from: one this object allocated, or the caller's.

### [`CTypeParser::mbFreeParser`]

Whether the text parser was allocated here, and so is Kill's to kill and free.

### [`CTypeParser::Init`]

Initialises the type parser.  Four forms:

- Init(szText, iTextLen), Init(szText) and Init(pszText) allocate a text parser and initialise it over the text, with
  C++'s white space and strings.  The text isn't copied and must outlive the type parser.
- Init(pcParser) borrows a text parser that the caller has initialised and will kill.

- Returns: for the forms with a text, what [`CTextParser::Init`] returned: false for a text with a carriage return in
  it.  The text parser is allocated all the same, so Kill is still called, but it reads as an empty text does.

### [`CTypeParser::AllocateParser`]

Allocates the text parser and notes that it is to be freed.  The Init functions with a text call it; a caller doesn't.

### [`CTypeParser::Kill`]

Kills and frees the text parser if it was allocated here, and clears the pointer.  A borrowed text parser is left as
it is, at the position the reads reached.

### [`CTypeParser::GetSmallIntegerValue`]

Reads a decimal whole number with an optional sign and checks that it is within lliMin to lliMax.  Every whole number
function but ParseULong is written with it.

A number out of the range returns [`TRIFALSE`] with the position after the number, not back before it.  One too large
for an unsigned 64 bit value puts the position back.  The number is read as an unsigned 64 bit value and a sign, and a
value over [`MAX_INT64`] is refused whatever the sign, so the most negative 64 bit number can't be read (tested).

- `plliValue`: is set to the number, only on [`TRITRUE`].
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no whole number is next or it is out of the range; [`TRIERROR`] if the text
  has ended.

### [`CTypeParser::GetCharAndFloat`]

Reads the character c, unless it is 0, and then a float into pf.  ParseNumbers reads each float with it, c
being the opening bracket for the first and the separator for the rest, and puts the position back if one isn't there.

- Returns: [`TRITRUE`]; [`TRIFALSE`] or [`TRIERROR`] as the character's or the float's read returned, with the
  position after the character if that was there.

### [`CTypeParser::GetCharAndInt`]

Reads the character c, unless it is 0, and then a 32 bit whole number into pi: GetCharAndFloat for whole numbers.

- Returns: [`TRITRUE`]; [`TRIFALSE`] or [`TRIERROR`] as the character's or the number's read returned, with the
  position after the character if that was there.

### [`CTypeParser::ParseNumbers`]

Reads uiNum numbers, each with the character before it (GetCharAndFloat or GetCharAndInt), and then cClose.  A
character that is 0 is left out.  If any part isn't there the position goes back to where it was.  ParseFloats and
ParseInts are this.

- `pvNumbers`: room for uiNum [`float32`]s, or [`int32`]s if bFloats is false.
- `cOpen`: the character before the first number; cSplit is the one before each of the others.
- Returns: [`TRITRUE`]; [`TRIFALSE`] or [`TRIERROR`] as the first part that wasn't there returned.

### [`CTypeParser::ParseFloats`]

Reads uiNum floats into af, with cOpen before them, cSplit between them and cClose after them, each left out if it is
0 (ParseNumbers).  The vector functions are written with it.

- `af`: room for uiNum numbers.  Those before a part that isn't there are written all the same.
- Returns: [`TRITRUE`]; [`TRIFALSE`] or [`TRIERROR`] as the first part that wasn't there returned.

### [`CTypeParser::ParseInts`]

Reads uiNum 32 bit whole numbers into ai, with cOpen before them, cSplit between them and cClose after them, each left
out if it is 0 (ParseNumbers).  The vector functions are written with it.

- `ai`: room for uiNum numbers.  Those before a part that isn't there are written all the same.
- Returns: [`TRITRUE`]; [`TRIFALSE`] or [`TRIERROR`] as the first part that wasn't there returned.

### [`CTypeParser::ParseInt`]

Reads a whole number that fits an [`int32`] into piDest.

- Returns: [`TRITRUE`]; [`TRIFALSE`], with piDest untouched, if no whole number is next or it doesn't fit;
  [`TRIERROR`] if the text has ended.

### [`CTypeParser::ParseChar`]

Reads a whole number from -128 to 127 into szDest.  It reads a number, not a character: `65` gives 'A', and `A` gives
[`TRIFALSE`].

- Returns: as ParseInt.

### [`CTypeParser::ParseShort`]

Reads a whole number that fits an [`int16`] into piDest.

- Returns: as ParseInt.

### [`CTypeParser::ParseFloat`]

Reads a decimal number into pfDest, narrowed to a float ([`CTextParser::GetFloat`], so with no exponent, and with what
that function takes and refuses).

- Returns: [`TRITRUE`]; [`TRIFALSE`], with pfDest untouched, if no number is next; [`TRIERROR`] if the text has ended
  or a decimal point has no digit after it.

### [`CTypeParser::ParseDouble`]

Reads a decimal number into pfDest ([`CTextParser::GetFloat`]).

- Returns: as ParseFloat.

### [`CTypeParser::ParseUInt`]

Reads a whole number from 0 to the largest [`uint32`] into puiDest.  A negative number returns [`TRIFALSE`].

- Returns: as ParseInt.

### [`CTypeParser::ParseUShort`]

Reads a whole number from 0 to 65535 into puiDest.

- Returns: as ParseInt.

### [`CTypeParser::ParseUChar`]

Reads a whole number from 0 to 255 into puiDest.  Parse reads the types smaller than a byte with it too, without
narrowing the range to theirs.

- Returns: as ParseInt.

### [`CTypeParser::ParseLong`]

Reads a whole number that fits an [`int64`] into piDest, but for the most negative one, which GetSmallIntegerValue
can't read.

- Returns: as ParseInt.

### [`CTypeParser::ParseULong`]

Reads a whole number of up to 64 bits into puiDest.  A number with a minus sign returns [`TRIFALSE`], with its digits
written to puiDest and the position after it.  A number too large for 64 bits returns [`TRIFALSE`] with the position put
back ([`CTextParser::GetDigits`]).

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no whole number is next, or it is negative or too large; [`TRIERROR`] if the
  text has ended.

### [`CTypeParser::ParseFloat2`]

Reads two floats into psDest: cOpen, a float, cSplit, a float, cClose.  With the defaults it reads `1.5, 2`; with
brackets given, `(1.5, 2)`.  White space is allowed round every part.  If a part isn't there the position is put back
and psDest isn't written (ParseFloats).

- `cOpen`: the character before the first number; 0, the default, for none.
- `cSplit`: the character between numbers, a comma by default; 0 for none, the numbers then being apart by white
  space.
- `cClose`: the character after the last number; 0, the default, for none.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if a part isn't there; [`TRIERROR`] if the text ends before one.

### [`CTypeParser::ParseFloat3`]

Reads three floats into psDest as ParseFloat2 reads two: `(1.5, 2, -3)` with brackets given.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if a part isn't there; [`TRIERROR`] if the text ends before one.

### [`CTypeParser::ParseFloat4`]

Reads four floats into psDest as ParseFloat2 reads two.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if a part isn't there; [`TRIERROR`] if the text ends before one.

### [`CTypeParser::ParseInt2`]

Reads two 32 bit whole numbers into psDest as ParseFloat2 reads floats (ParseInts).

- Returns: [`TRITRUE`]; [`TRIFALSE`] if a part isn't there; [`TRIERROR`] if the text ends before one.

### [`CTypeParser::ParseInt3`]

Reads three 32 bit whole numbers into psDest as ParseFloat2 reads floats.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if a part isn't there; [`TRIERROR`] if the text ends before one.

### [`CTypeParser::ParseInt4`]

Reads four 32 bit whole numbers into psDest as ParseFloat2 reads floats.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if a part isn't there; [`TRIERROR`] if the text ends before one.

### [`CTypeParser::ParseBool`]

Reads a boolean into pbDest: `0`, `1`, `true` or `false`, the words in any case.

It tests for the digit first and for nothing after it, so `10` reads as true and leaves the `0`.

- Returns: [`TRITRUE`]; [`TRIERROR`] for any other text and at the end of the text.  It never returns [`TRIFALSE`].

### [`CTypeParser::ParseString`]

Reads a string in quotes, as the text parser's config reads one, into pszDest, which it initialises to the string's
length: the caller kills pszDest after a [`TRITRUE`], and it isn't initialised otherwise.  It measures the string
first and goes back to read it ([`CTextParser::GetString`]).  One form fills a [`CChars`] and the other a
[`CCharsImmutable`].

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no string is next; [`TRIERROR`] if the text ends in it, an escape is
  wrong or there is no memory for it.

### [`CTypeParser::ParseNumber`]

Returns [`TRIERROR`]: reading a [`CNumber`] isn't written.  [`CTextParser::GetNumber`] reads one.

### [`CTypeParser::ParseDate`]

Returns [`TRIERROR`]: reading a [`CDate`] isn't written.

### [`CTypeParser::Parse`]

Reads a value of the type eType into pvDest, by calling the function for the type, after checking that iDestLength is
at least the type's size.

The types it reads: the signed integers of 16, 32 and 64 bits; the unsigned of 8 to 64; [`PT_char8`] as a number
(ParseChar); the two floats; the vectors of two to four floats and of 32 bit integers; [`PT_bool`]; [`PT_String`] and
[`PT_StringImmutable`]; and the types smaller than a byte, each read as a number of 0 to 255 into one byte.
[`PT_Number`] and [`PT_Date`] reach their functions, which return [`TRIERROR`].

- `iDestLength`: how many bytes pvDest has.
- `cOpen`, `cSplit`, `cClose`: for a vector, as ParseFloat2 takes them.
- Returns: what the type's function returns; [`TRIERROR`] for a type with no case ([`PT_int8`] is one) and for a
  pvDest too small.
