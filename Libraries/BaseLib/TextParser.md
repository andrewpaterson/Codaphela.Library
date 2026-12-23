## [`CTextParser`]

Walks a text in memory, reading what a parser asks for and keeping its place.  It doesn't copy the text: Init is given
a pointer and a length, and the text must stay where it is until Kill.  Every parser in the libraries is written over
one: the XML, JSON and YAML parsers through [`CBaseParser`], the calculator, the regular expression compiler, the Java
tokeniser, the model and font readers of SupportLib, the Gerber and KiCad readers.

How it is driven:

- Init with the text.  The text must not hold a carriage return: Init logs an error and returns false for one, and the
  parser must not then be read from (see Init).  A file reader passes its line ends first
  ([`CChars::PassifyNewlines`], [`CTextFile::PassifyNewlines`]).
- Call the Get functions in the order the grammar allows.  Each returns an [`ETristate`]: [`TRITRUE`] when what it
  looked for was there, with the position after it; [`TRIFALSE`] when it wasn't, with the position where it was (but
  for white space a few of them leave skipped, as their sections say); [`TRIERROR`] when the text ended first, or,
  from the number functions, for a number that started and went wrong.
- A grammar that needs several steps to know saves the position with PushPosition, and then either goes back with
  PopPosition or forgets the saved one with PassPosition.  Every push needs one of the two: the saved positions are a
  stack.
- Kill.

Units.  The position is a pointer into the text (mszParserPos) with a line and a column beside it (miLine, miColumn),
both counted from 0 and in bytes: a tab is one column and so is each byte of a UTF-8 character.  The end of the text
is kept as a pointer to its last character (mszEndOfText), not one past it, so an empty text has an end before its
start.  mbOutsideText says the position is off either end, and the Get functions test it rather than the pointers.

Most Get functions take bSkipWhitespace, true by default, and skip white space before they look.  What white space is,
how a string in quotes is read, and what an identifier is are the caller's to say: Init takes an [`STextParserConfig`]
of four functions, and SkipWhitespace, GetString, GetIdentifier and GetExactIdentifier call them.  An Init without one
gives C++'s: `/* */` and `//` comments are white space ([`SkipCPPWhitespace`]), a string is in double quotes with C's
escapes ([`ParseCPPString`]), an identifier is letters, digits and underscores ([`ParseCPPIdentifier`]).

GetString and GetIdentifier write into memory of the caller's and aren't told how much there is.  Both take NULL for
the destination and still give the length, so a caller measures first, allocates, goes back and reads again
([`CBaseParser::GetString`] does).

Two free functions read a whole text as one number.  [`ParseInteger`] makes a parser over a text, calls GetInteger and
kills the parser.  [`ParseFloat`] reads a float and an optional `e` and exponent; it returns [`TRIFALSE`] for anything
it can't read, and it returns before it kills its parser on every path, so what the parser allocated for its saved
positions is lost each call.  This is a bug, read from the code.

What isn't done, and the faults found (each is in its member's section):

- Numbers aren't checked for overflow: digits past 64 bits wrap round and the function still returns [`TRITRUE`]
  (GetDigits).
- GetInteger(uint32) never sets its sign.
- GetFloatLiteral drops a decimal exponent's minus sign, applies a hexadecimal float's exponent as a power of 16,
  reports an `L` suffix as a `D`, and needs a decimal point.
- GetDigits tests only the apostrophe when both separators are allowed.
- GetStringLiteral isn't held to the size of its destination for one-byte characters, and a `\u` or `\x` escape takes
  every hexadecimal digit after it.
- FindExactIdentifier and FindExactCharacterSequence leave the line and column at the end of what they found, not at
  its start.
- StepLeft counts the column one short when it steps back onto the first line's line feed.
- GetEnumeratedCharacter with no destination takes characters and returns [`TRIFALSE`].
- mbCaseSensitive and mbAnnotated are set and nothing reads them.

### [`CTextParser::mszStartOfText`]

The first character of the text, or NULL for a parser with no text.  Init sets it and Kill clears it.

### [`CTextParser::miTextLen`]

How many bytes the text has, as Init was given it.  IsEmpty reads it; Length works its length out from the pointers
instead.

### [`CTextParser::mszParserPos`]

The position: the character the next read looks at.  It is one before mszStartOfText or one past mszEndOfText when the
position has stepped off the text.  Callers outside the class read it to take a piece of the text between two
positions ([`CXMLParser::ParseValue`], [`CXMLParser::ParseComment`]).

### [`CTextParser::mszEndOfText`]

The last character of the text: the end is inclusive.  For an empty text it is the byte before mszStartOfText, and for
a parser with no text it is NULL.

### [`CTextParser::mbCaseSensitive`]

Init sets it to true (but not when the text has a carriage return) and nothing reads it: it is unused.  The functions
that ignore case are named for it (GetExactCaseInsensitiveCharacter).

### [`CTextParser::mbOutsideText`]

Whether the position is off the text: before mszStartOfText or past mszEndOfText.  TestEnd sets it, and every function
that moves the position calls TestEnd.  A parser with no text, or an empty one, is always outside.

### [`CTextParser::masPositions`]

The stack of saved positions.  PushPosition adds one, PopPosition and PassPosition take the last off.  Init pushes the
start of the text as the first, which Kill takes off, so a parser whose pushes have all been popped or passed holds
one.  Init makes it with room for [`TEXT_PARSER_POSITIONS_CHUNK`] positions so that pushing and popping don't
allocate.

### [`CTextParser::miLine`]

The line the position is on, from 0.  StepRight adds one as it steps over a line feed and StepLeft takes one off as it
steps back onto one.

### [`CTextParser::miColumn`]

How many bytes the position is from the start of its line, from 0.  StepRight adds one for every byte that isn't a
line feed and sets it to 0 after one.  SkipUTF8BOM doesn't count the byte order mark's three bytes.

### [`CTextParser::mbAnnotated`]

Init sets it to false and ReadLine copies it to the line's parser.  Nothing else writes it and nothing reads it: it is
unused.

### [`CTextParser::meError`]

Why the last failing read failed: TPE_EndOfFile, TPE_SyntaxError, or TPE_NotSet from Init.  SetErrorEndOfFile and
SetErrorSyntaxError set it and AppendError prints it.  Nothing clears it after a read that works, so it is only worth
reading straight after a [`TRIERROR`].

### [`CTextParser::msConfig`]

The four functions that read white space, strings, exact identifiers and identifiers.  Init copies the caller's
[`STextParserConfig`] into it, and the three Set functions change one each.

### [`CTextParser::Init`]

Initialises the parser at the start of a text, line 0 and column 0, and pushes that position as the first saved one.
The six forms differ in how the text and the config are given:

- Init(szText, iTextLen, psConfig) is the one the others call.
- Init(szText, psConfig) measures a zero-terminated text.
- Init(szText, iTextLen), Init(szText) and Init(pszText) use C++'s white space, strings and identifiers.
- Init() makes a parser with no text: every read returns [`TRIERROR`].  Nothing is pushed.  ReadLine initialises the
  parser it is given this way before it knows the line.

A NULL szText is the same as Init().  The text isn't copied.

This is a bug: for a text with a carriage return Init clears the pointers to the text but doesn't set mbOutsideText,
which the reads test first.  In an object not initialised before, it is whatever was in memory; if that is false, the
first read uses the NULL position and crashes (tested).  A caller checks what Init returns and kills the parser
without reading.

- Returns: false if the text holds a carriage return, with the error logged and the parser left with no text and not
  to be read from, only killed; true otherwise.

### [`CTextParser::Kill`]

Clears the pointers to the text and frees the saved positions.  It doesn't free the text, which is the caller's.

### [`CTextParser::IsEmpty`]

Whether the text has no bytes: miTextLen is 0.

### [`CTextParser::SetStringParser`]

Sets the function GetString calls to read a string.  GerberLib's parser changes it as it goes from one part of a file
to another, since a Gerber comment and a Gerber field end differently.

### [`CTextParser::SetIdentifierParser`]

Sets the function GetIdentifier calls to read an identifier.

### [`CTextParser::SetExactIdentifierParser`]

Sets the function GetExactIdentifier calls to match a given identifier.  Nothing calls it.

### [`CTextParser::StepRight`]

Moves the position one byte on, counting the line and column: a line feed stepped over starts a new line at column 0,
and any other byte adds a column.  It does nothing when the position is already past the end.  It sets mbOutsideText.

### [`CTextParser::StepLeft`]

Moves the position one byte back.  Stepping back onto a line feed takes one off the line and counts the column again
by walking back to the line feed before it; stepping back onto any other byte takes one off the column.  It does
nothing when the position is already before the start.

This is a bug: the walk back stops at the first character of the text without counting it, so stepping back onto the
first line's line feed gives a column one too small (tested: in "ab", a line feed, then "cd", stepping back from 'c'
gives column 1 where the line feed is at column 2).  Later lines are counted right.

### [`CTextParser::TestEnd`]

Sets mbOutsideText from the position: false if it is on a character of the text, true if it is before the start or
past the end.

### [`CTextParser::SkipWhitespace`]

Moves the position past white space by calling the config's function ([`STextParserConfig::fSkipWhitespace`]).  What
counts as white space, comments included, is that function's to say.

### [`CTextParser::SkipNewLine`]

Steps over a line feed if the position is on one.  If it is on the last character of the text instead, whatever that
is, it steps over that, which is how ReadLine gets past a last line with no line feed.  It does nothing off the text.

### [`CTextParser::Restart`]

Moves the position back to the start of the text, line 0 and column 0, and empties the saved positions but for the
start, pushed again.  It makes the saved positions anew without the room Init gave them.  Nothing calls it.

### [`CTextParser::SaveState`]

Initialises psTextPosition and copies the position and all the saved positions into it.  The caller kills it
([`SParseState::Kill`]) when done.  Nothing calls it.

### [`CTextParser::LoadState`]

Sets the position and the saved positions from a state SaveState filled, and sets mbOutsideText.  It doesn't kill the
state.  Nothing calls it.

### [`CTextParser::PushPosition`]

Saves the position, with its line and column, on top of the stack of saved positions.

### [`CTextParser::PopPosition`]

Takes the last saved position off the stack and goes back to it: the pointer, the line and the column.  A parser calls
it when what it tried wasn't there.

### [`CTextParser::PassPosition`]

Takes the last saved position off the stack and stays where the parse got to.  A parser calls it when what it tried
was there.

### [`CTextParser::IsWhitespace`]

Whether cCurrent is a space, a line feed or a tab.  It is the class's own test, not the config's, and only
FindWhitespace uses it.

### [`CTextParser::PassPositions`]

Takes the last iNum saved positions off the stack and stays where the parse got to: PassPosition, iNum times.  Only a
test calls it.

### [`CTextParser::PopPositions`]

Goes back to the position saved iNum pushes ago and takes it and the ones saved since off the stack: PopPosition, iNum
times.  Nothing calls it.

### [`CTextParser::LastPosition`]

Goes back to the last saved position and leaves it on the stack, to try again from the same place.  Nothing calls it.

### [`CTextParser::GetPosition`]

Copies the position, its line and its column into psPosition, without touching the stack.  GetLongest and
GetLineLocationMarkerString keep a place this way, and the Java tokeniser stamps each token with where it started.

- Returns: psPosition.

### [`CTextParser::SetPosition`]

Moves the position to one GetPosition gave, with its line and column, and sets mbOutsideText.

### [`CTextParser::Line`]

Returns the line the position is on, from 0.

### [`CTextParser::Column`]

Returns the column the position is at, from 0, in bytes.

### [`CTextParser::Length`]

How many bytes the text has, worked out from its first and last characters.  For a parser with no text (Init()) both
are NULL and it returns 1, which is wrong; IsEmpty is right for one.

### [`CTextParser::RemainingLength`]

How many bytes are left from the position to the end of the text, the position's own byte counted.

### [`CTextParser::UsedLength`]

How many bytes the position is from the start of the text.

### [`CTextParser::SearchLength`]

How many bytes PrintPosition searches for line feeds: the text's length less one, since a line feed that is the text's
last character ends no line worth showing.

### [`CTextParser::GetExactCharacter`]

Reads the character c if it is next.

- `bSkipWhitespace`: skip white space first.  It stays skipped when the character isn't there.
- Returns: [`TRITRUE`] with the position after the character; [`TRIFALSE`] if another character is next; [`TRIERROR`]
  if the text has ended.

### [`CTextParser::GetExactCaseInsensitiveCharacter`]

Reads the letter c, in either case, if it is next.  It is GetExactCharacter with both characters made upper case
before they are compared.

### [`CTextParser::GetEnumeratedCharacter`]

Reads one character if it is one of those in szCharacters, trying each in the string's order, and writes the one it
read to c.

This is a bug: with a NULL c the function doesn't stop at the character it read.  It goes on to try the rest of
szCharacters against what follows, can read more characters, and returns [`TRIFALSE`] with the position moved (tested:
"abc" with NULL over the text "abcd" reads three characters and returns [`TRIFALSE`]).  Nothing calls it.

- Returns: [`TRITRUE`] with the character in c; [`TRIFALSE`] if the next character is none of them; [`TRIERROR`] if
  the text has ended.

### [`CTextParser::GetCharacter`]

Reads the next character, whatever it is, into pc.  It skips nothing.

- Returns: [`TRITRUE`], or [`TRIERROR`] if the text has ended.

### [`CTextParser::GetEscapeCode`]

Reads the character after a backslash and writes the character the pair stands for to c: 'n' gives a line feed.  The
table is [`GetEscapeCode`]'s: n, r, t, a, b, f, v, 0, a backslash, both quotes and a question mark.
[`ParseCPPString`] calls it for each backslash in a string.

- Returns: [`TRITRUE`]; [`TRIERROR`] for a character that isn't in the table, with the error set to a syntax error and
  the position not moved, or if the text has ended.

### [`CTextParser::GetExactIdentifier`]

Reads szIdentifier if it is next as a whole identifier, by calling the config's function
([`STextParserConfig::fParseExactIdentifier`]).  With C++'s function `wid` isn't read from `width`: the character
after must not be one an identifier can hold.  The position is put back when it isn't there, white space included.

- Returns: [`TRITRUE`], [`TRIFALSE`], or [`TRIERROR`] if the text has ended.

### [`CTextParser::GetIdentifier`]

Reads an identifier of any name into szIdentifier, zero terminated, by calling the config's function
([`STextParserConfig::fParseIdentifier`]).  The position is put back when there isn't one.

It writes as many bytes as the identifier has and one more, and isn't told how many szIdentifier holds.  A NULL
szIdentifier writes nothing and still sets piLength, so a caller can measure first ([`CXMLParser::ParseIdentifier`]
does, then goes back and reads into a string of that length).

- `piLength`: is set to the identifier's length, without its zero.  May be NULL.
- Returns: [`TRITRUE`], [`TRIFALSE`], or [`TRIERROR`] if the text has ended.

### [`CTextParser::GetString`]

Reads a string in quotes into szString, zero terminated, by calling the config's function
([`STextParserConfig::fParseString`]).  With C++'s function the string is in double quotes and its escapes are turned
into the characters they stand for.  The position is put back when there isn't one.

It writes as many bytes as the string has and one more, and isn't told how many szString holds.  A NULL szString
writes nothing and still sets piLength, so a caller can measure first.

- `piLength`: is set to the string's length, without its quotes or its zero.  May be NULL.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no quote is next; [`TRIERROR`] if the text ends before the closing quote or an
  escape is unknown.

### [`CTextParser::GetExactCharacterSequence`]

Reads the characters of szSequence if they are next, whatever follows them: `wid` is read from `width`.  The position
is put back when they aren't, white space included.

- Returns: [`TRITRUE`]; [`TRIFALSE`]; [`TRIERROR`] if the text has ended before the first character.

### [`CTextParser::GetLongestIdentifier`]

Reads whichever of the identifiers in aszNames is next, and the longest of them if several are, each matched as
GetExactIdentifier matches.  The Java tokeniser reads its keywords with it.

- `puiIndex`: is set to the index in aszNames of the one read, or to [`ARRAY_ELEMENT_NOT_FOUND`].
- Returns: [`TRITRUE`]; [`TRIFALSE`] if none is next; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetLongestCharacterSequence`]

Reads whichever of the character sequences in aszNames is next, and the longest of them if several are, each matched
as GetExactCharacterSequence matches: `>>=` before `>>` before `>`.  The Java tokeniser reads its operators and
separators with it.

- `puiIndex`: is set to the index in aszNames of the one read, or to [`ARRAY_ELEMENT_NOT_FOUND`].
- Returns: [`TRITRUE`]; [`TRIFALSE`] if none is next; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetExactCaseInsensitiveCharacterSequence`]

Reads the characters of szSequence if they are next, in either case: GetExactCharacterSequence with both sides made
upper case before they are compared.  The XML parser reads `<!DOCTYPE` and its entity names with it.

- Returns: [`TRITRUE`]; [`TRIFALSE`]; [`TRIERROR`] if the text has ended before the first character.

### [`CTextParser::GetDigit`]

Two functions.  The public one, GetDigit(pi, uiBase), reads one digit of the base if one is next and writes its value
to pi; it skips nothing.  The protected one, GetDigit(cCurrent, uiBase), reads nothing: it returns the value of a
character as a digit of the base, or [`PARSER_NO_DIGIT`] if it isn't one.  A base over 10 takes letters in either
case, 'A' for 10.

- Returns: the public one [`TRITRUE`], [`TRIFALSE`] if the next character isn't a digit, or [`TRIERROR`] if the text
  has ended.

### [`CTextParser::GetSign`]

Reads a `+` or a `-` if one is next and writes 1 or -1 to pi; with neither it writes 1.

- Returns: [`TRITRUE`] if a sign was read; [`TRIFALSE`] if not; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetDigits`]

Reads a run of digits as an unsigned number, with an optional sign before it, and gives the number, the sign and how
many digits there were.  The other number functions are built on it.

The number isn't checked for overflow: digits past 64 bits wrap round and the function still returns [`TRITRUE`].  A
sign with no digit after it isn't a number, and the position is put back.

Separators: with uiAllowedSeparator one separator may stand between two digits.  Two together, or one after the last
digit, make the whole number [`TRIFALSE`]; one before the first digit is taken.  This is a bug: when both
[`NUMBER_SEPARATOR_APOSTROPHE`] and [`NUMBER_SEPARATOR_UNDERSCORE`] are allowed only the apostrophe is looked for
(GetIntegerSeparator), so `1_000` reads as 1 (tested).

- `pulli`: is set to the number without its sign, and to 0 when there isn't one.
- `piSign`: is set to 1 or -1.  May be NULL.
- `puiNumDigits`: is set to how many digits were read, separators not counted.  May be NULL.
- `bTestSign`: read a `+` or `-` before the digits.
- `uiBase`: 2 to 36.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no digit is next; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetInteger`]

Reads a decimal whole number with an optional sign.  A number with a decimal point after it isn't an integer: `12.`
returns [`TRIFALSE`] with the position put back, even when the point ends a sentence.  Nothing checks that the number
fits the type it is read into.

- GetInteger(pulli, piSign) gives the number and its sign apart.
- GetInteger(int64) and GetInteger(int32) give the number with its sign applied.  They write to pi whatever they
  return, so it is only to be read after [`TRITRUE`]: for a number with a decimal point after it pi gets that number,
  and when the text has ended it gets whatever was in memory.
- GetInteger(pui, piSign) gives the low 32 bits.  This is a bug: it never writes piSign (tested), so its caller can't
  tell -12 from 12.  Nothing calls it.

- Returns: [`TRITRUE`]; [`TRIFALSE`]; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetHexadecimal`]

Reads `0x` or `0X` and the hexadecimal digits after it as a number of up to 16 digits.

`0x` with something other than a digit after it returns [`TRITRUE`] with 0 and no digits (tested), so a caller that
needs digits checks puiNumDigits.  A `0` that is the last character of the text returns [`TRIERROR`], not
[`TRIFALSE`].

- Returns: [`TRITRUE`]; [`TRIFALSE`] if `0x` isn't next, with the position put back; [`TRIERROR`] if the text ends at
  or straight after the `0x`.

### [`CTextParser::GetHexadecimalPart`]

Reads hexadecimal digits with no `0x` before them, stopping at the first character that isn't one or after
uiMaxDigits.  It skips nothing.  [`CGuidClass`] reads a GUID's groups with it, eight digits then four and so on.

- Returns: [`TRITRUE`], with no digits read too (puiNumDigits is then 0); [`TRIERROR`] if the text has ended.

### [`CTextParser::GetOctal`]

Reads a `0` and the octal digits after it.  A `0` with nothing octal after it returns [`TRITRUE`] with 0 and no
digits, but a `0` that is the last character of the text returns [`TRIERROR`] (tested).  Nothing calls it:
GetIntegerLiteral reads octal numbers itself.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no `0` is next; [`TRIERROR`] if the text ends at or straight after the `0`.

### [`CTextParser::GetFloat`]

Reads a decimal number with an optional sign and an optional fraction: `-12`, `3.25`, `.5`.  It reads no exponent, so
`1.5e3` reads as 1.5 with the position at the `e`; GetFloatWithExponent reads one.  GetFloat(float) reads a double and
narrows it.

What it takes that isn't a number, and what it refuses:

- A decimal point must have a digit after it: `5.` returns [`TRIERROR`], at the end of a sentence too.
- White space and a `+` are skipped between the point and the fraction, whatever bSkipWhitespace says: `1. 5` and
  `1.+5` both read as 1.5 (tested).  bSkipWhitespace false doesn't stop white space before the number being skipped
  either.
- `-.5` returns [`TRIFALSE`]: a sign needs a digit before the point.
- The whole part and the fraction are each read as a 64 bit number, so past 19 digits either wraps round.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no number is next; [`TRIERROR`], with the error set to a syntax error and the
  position put back, for a point with no digit after it, and if the text has ended.

### [`CTextParser::GetFloatWithExponent`]

Reads a number as GetFloat reads it, then an optional `e` or `E` and a signed whole number, and multiplies by that
power of ten.  Nothing may stand between the number and the `e`.  The OBJ and VRML readers of SupportLib read their
coordinates with it.

- Returns: as GetFloat; [`TRIERROR`] too for an `e` with no digits after it, with the position put back.

### [`CTextParser::GetNumber`]

Reads a decimal number as a [`CNumber`], which keeps its digits exactly.  It finds where the number ends with
GetFloat, so it takes and refuses what GetFloat does and reads no exponent, then gives those characters to
[`CNumber::Init`].  GetNumber(pcNumber) allows [`DEFAULT_WHOLE_NUMBERS`] whole digits and [`DEFAULT_DECIMALS`]
decimals.  The JSON parser and the calculator read their numbers with it.

- `iMaxWholeNumbers`: how many digits the number may have before its point.
- `iMaxDecimals`: how many after.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no number is next, or [`CNumber::Init`] made it not a number; [`TRIERROR`] as
  GetFloat.

### [`CTextParser::GetIntegerLiteral`]

Reads a whole number as a programming language writes one, with the prefixes, suffixes and separators the caller's
language allows, and says which base and suffix it found.  The Java tokeniser reads its integers with it.

- A `0x` gives base 16 and a `0b` base 2, when uiAllowedPrefix allows them.  A `0` with a digit 0 to 7 after it gives
  base 8 always: [`NUMBER_PREFIX_OCTAL`] isn't looked at.  `08` reads as decimal 8.
- A suffix is read after the digits: `u`, `l`, `ul`, `ll` and `ull` in either case, as uiAllowedSuffix allows.  The
  `u` comes first: `12lu` reads `12l` and leaves the `u` (tested).
- A sign isn't read: the caller's grammar has the minus.
- A prefix with no digit after it returns [`TRIERROR`] if the text ends there.

- `puiBase`: is set to 2, 8, 10 or 16.  May be NULL.
- `puiSuffix`: is set to one of the INTEGER_SUFFIX flags, [`INTEGER_SUFFIX_NONE`] with none.  May be NULL.
- `uiAllowedSeparator`: the separators allowed between digits, as GetDigits takes them.
- `puiNumDigits`: is set to how many digits were read, without the prefix.  May be NULL.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no digit is next; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetCharacterLiteral`]

Two functions.  The public one reads a character in single quotes, `'a'` or `'\n'`, and gives its value and how many
bytes wide it is.  The protected one reads the character itself, with no quotes, and GetStringLiteral calls it for
each character of a string.

A character is itself, or a backslash and:

- one of the letters of [`GetEscapeCode`]'s table;
- octal digits, any number of them, whose value must be under 256;
- `x` and one to four hexadecimal digits, one byte wide if the value is under 256 and two if not;
- `u` and exactly four hexadecimal digits, two bytes wide.

Faults, tested:

- `\x` and `\u` take every hexadecimal digit that follows, and fail if there are too many.  So `\u0042c` in a string
  is an error, because the `c` is read as a fifth digit.
- bAllowUTF16 isn't read: a `\u` character is two bytes wide whether the caller allows it or not.
- `''` returns [`TRIERROR`]: the second quote is read as the character.

- `pc`: is set to the character's value.
- `puiCharacterWidth`: is set to 1 or 2.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no quote is next or the character isn't followed by one; [`TRIERROR`] for an
  escape that is wrong or a text that ends.  The protected one returns [`TRIGNORED`] for a backslash before a line
  feed.

### [`CTextParser::GetStringLiteral`]

Reads a string in double quotes as a programming language writes one, each character read as GetCharacterLiteral reads
it, into pvDest with a zero after it.  The string is one byte a character until a character two bytes wide is read;
the characters before it are then widened where they are and the rest written as 16 bit ones.  The Java tokeniser
reads its strings with it, into 4 KB on its stack.

This is a bug: uiDestByteLength is looked at only when the string is widened.  One-byte characters are written past
the end of pvDest without a check (tested: ten characters and a zero were written into a destination said to be 4
bytes), and the check when widening leaves out the character being added and the zero.

A backslash at the end of a line isn't a continued string: it returns [`TRIERROR`].

- `uiDestByteLength`: how many bytes pvDest holds.
- `bAllowUTF16`: not read (see GetCharacterLiteral).
- `piCharacterCount`: is set to how many characters were read, the zero not counted.  May be NULL.
- `puiCharacterWidth`: is set to 1 or 2, the size of each character written.  May be NULL.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no double quote is next; [`TRIERROR`] for an escape that is wrong or a text
  that ends before the closing quote.  When a string can't be widened for want of room, the two-byte character isn't
  written: the character after it is then a [`TRIERROR`], but a string that ends there returns [`TRITRUE`] without it
  (read from the code).

### [`CTextParser::GetFloatLiteral`]

Reads a floating point number as a programming language writes one: digits, a decimal point, digits, an optional
exponent and an optional suffix, in decimal or (with `0x`, when uiAllowedPrefix allows) in hexadecimal with a `p`
exponent.  The Java tokeniser reads its floats with it.

Faults, tested:

- This is a bug: a decimal exponent's sign is read and dropped, so `1.5e-3` gives 1500.  A hexadecimal float's sign is
  applied.
- This is a bug: a hexadecimal float's exponent is applied as a power of 16 (MakeLongDouble), where it is a power of
  2: `0x1.8p1` gives 24 and should give 3.
- This is a bug: an `L` suffix is reported as [`FLOAT_SUFFIX_D`] (GetFloatSuffix).
- The decimal point is needed: `1e5` and `5` return [`TRIFALSE`], and so does `.5`.  `5.` is read as 5.
- An `e` with no digits after it is taken and the number returned without an exponent, with puiNumExponentDigits not
  set.
- uiAllowedExponent isn't read.

- `puiBase`: is set to 10 or 16.  May be NULL, as may the other outputs.
- `puiSuffix`: is set to [`FLOAT_SUFFIX_F`], [`FLOAT_SUFFIX_D`] or [`FLOAT_SUFFIX_NONE`].
- `puiExponent`: is set to [`FLOAT_EXPONENT_DECIMAL`], [`FLOAT_EXPONENT_BINARY`] or [`FLOAT_EXPONENT_DEFAULT`] with
  none.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no number with a point is next; [`TRIERROR`] if the text ends in the number,
  and for a hexadecimal float with no `p`.

### [`CTextParser::FindExactIdentifier`]

Searches forward from the position for szIdentifier as a whole identifier and stops at its first character.

This is a bug: the pointer is put at the start of the identifier but the line and column are left as they were after
it, so the column is too big by the identifier's length (tested), and stays wrong for everything read after on that
line.  Nothing calls it.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if it isn't found, with the position put back.

### [`CTextParser::FindExactCharacterSequence`]

Searches forward from the position for the characters of szSequence and stops at the first of them.  The XML parser
finds the `-->` that ends a comment with it.

This is a bug: the pointer is put at the start of the sequence but the line and column are left as they were after it,
so the column is too big by the sequence's length (tested).  Every tag after a comment on the same line has a column
three too big for each comment before it.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if it isn't found, with the position put back.

### [`CTextParser::FindStartOfLine`]

Moves the position back to the first character of its line.

- Returns: [`TRITRUE`]; [`TRIERROR`] if the position is off the text.

### [`CTextParser::FindEndOfLine`]

Moves the position on to the line feed that ends its line.  On a last line with no line feed it stops on the text's
last character, not after it, so the two cases differ by one.

- Returns: [`TRITRUE`]; [`TRIERROR`] if the position is off the text.

### [`CTextParser::FindWhitespace`]

Moves the position on to the next space, tab or line feed, or to the first `/` of a `//` or `/*`.  It tests for these
itself: it doesn't ask the config what white space is.  Nothing calls it.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if the text ends first, with the position at the end.

### [`CTextParser::GetHFExactIdentifierAndInteger`]

Reads szIdentifier and then a whole number, as one step: `Width 320`.  The position is put back if either isn't there.
SupportLib's font, cel and RAD readers read their header lines with it.

- Returns: [`TRITRUE`]; [`TRIFALSE`]; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetHFExactIdentifierAndString`]

Reads szIdentifier and then a string in quotes into szString, as one step.  The position is put back if either isn't
there.  The string is written as GetString writes it, with no limit.  Nothing calls it.

- Returns: [`TRITRUE`]; [`TRIFALSE`]; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetHFOpeningQuote`]

Reads a single or a double quote and writes which to pcDestQuoteType, for a value that may be in either.  The XML
parser reads its version's quotes with it.

- Returns: [`TRITRUE`]; [`TRIERROR`] if neither is next or the text has ended.  It never returns [`TRIFALSE`].

### [`CTextParser::GetHFClosingQuote`]

Reads the quote that GetHFOpeningQuote found.

- Returns: [`TRITRUE`]; [`TRIERROR`] if it isn't next.

### [`CTextParser::ReadLine`]

Initialises pcLine as a parser over the line the position is on, without its line feed, and moves the position to the
start of the next line.  The line isn't copied: pcLine reads the same text.  The caller kills pcLine.  Nothing calls
it.

A text that ends in a line feed gives its last line with the line feed in it (tested): FindEndOfLine and SkipNewLine
treat the text's last character as a last line's.

- Returns: [`TRITRUE`]; [`TRIERROR`] at the end of the text, with pcLine initialised with no text.

### [`CTextParser::GetDebugCharacterSequence`]

Whether the characters of szSequence are next, without moving the position: GetExactCharacterSequence, then back.
Nothing calls it.

### [`CTextParser::SkipUTF8BOM`]

Skips a UTF-8 byte order mark (EF BB BF) if the position is at the very start of the text and the text starts with
one.  Nothing is skipped before it, and it takes up no column: the text after it starts at column 0.  The XML, JSON
and YAML parsers call it first.

- Returns: [`TRITRUE`] if one was skipped; [`TRIFALSE`] if not, for an empty text too.  It never returns [`TRIERROR`].

### [`CTextParser::SetErrorEndOfFile`]

Sets the error to TPE_EndOfFile.  The config's functions call it too, since they are the ones that find the text has
ended.

### [`CTextParser::SetErrorSyntaxError`]

Sets the error to TPE_SyntaxError.  [`CBaseParser::Error`] calls it for every error it logs.

### [`CTextParser::AppendError`]

Appends the error to pszDest as text: `parser error [End of File]`, `[Syntax Error]` or `[Not Set]`.

### [`CTextParser::Text`]

Returns the start of the text.

### [`CTextParser::PrintPosition`]

Appends the line the position is on to pszDest, and under it a `^` below the position.  A text of one line is written
whole (PrintPositionSingleLineParser); for one of several lines the line is written after its number in square
brackets, counted from 1 (PrintPositionMultilineParser).  The XML parser's warnings end with it.
GetLineLocationMarkerString is the other way of showing a position, which the JSON and YAML parsers' errors use.

### [`CTextParser::PrintPositionSingleLineParser`]

Appends the whole text, a new line, spaces up to the position, a `^` and a new line.

### [`CTextParser::PrintPositionMultilineParser`]

Appends `[n]: `, the position's line with its line feeds made spaces, a new line, spaces up to the position, a `^` and
a new line.  n is the line counted from 1.  The line is taken from the line feed before it, so it is shown with a
space before it, and the marker allows for that.

### [`CTextParser::IsOutside`]

Whether the position is off the text.

### [`CTextParser::Current`]

Returns the character at the position, or with iIndex the one that many bytes after it (before it, if negative).
Neither checks that it is in the text: the caller tests IsOutside or RemainingLength first.

### [`CTextParser::Start`]

Returns the first character of the text.

### [`CTextParser::End`]

Returns the last character of the text, not one past it.

### [`CTextParser::Position`]

Returns the position as a pointer into the text, or with iIndex the pointer that many bytes after it.

### [`CTextParser::Dump`]

Prints what PrintPosition appends.  Nothing calls it: it is for debugging.

### [`CTextParser::GetLineLocationMarkerString`]

Appends the line the position is on to pszDest, then a new line and a `^` under the position.  The marker's line
copies the line's tabs and makes everything else a space, so the `^` stands under the position however wide a tab is
shown.  A byte order mark at the start of the first line is left out.  [`CBaseParser::Error`] ends its messages with
it.

When the position is past the end of the text, as it is for an error found there, no line is found and it appends `!!
Could not find start of line at parser position [n] !!` instead (tested).

### [`CTextParser::GetLongest`]

Reads whichever of aszNames is next, the longest if several are: it tries every name from the same place, remembers
where the longest one that matched ended, and goes there.  GetLongestIdentifier and GetLongestCharacterSequence call
it.

- `bIdentifier`: match each name with GetExactIdentifier, else with GetExactCharacterSequence.
- Returns: [`TRITRUE`]; [`TRIFALSE`] with puiIndex set to [`ARRAY_ELEMENT_NOT_FOUND`]; [`TRIERROR`] if the text has
  ended.

### [`CTextParser::GetSingleInteger`]

Finishes GetIntegerLiteral for a number of one character: if cCurrent is a digit it gives its value, base 10 and one
digit and keeps the position; if not it puts the position back.

- Returns: [`TRITRUE`] or [`TRIFALSE`].

### [`CTextParser::IsDigit`]

Whether cCurrent is a digit of the base, letters in either case for a base over 10.

### [`CTextParser::GetIntegerSuffix`]

Reads an integer's suffix, if one of those uiAllowedSuffix allows is next, and writes its flag to puiSuffix: `u`, `l`,
`ul`, `ll` or `ull` in either case.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if none is next; [`TRIERROR`] if the text has ended.

### [`CTextParser::GetIntegerSeparator`]

Reads a digit separator if one is next.  This is a bug: when uiAllowedSeparator has both the apostrophe and the
underscore, it returns after testing for the apostrophe and never tests for the underscore.

- Returns: [`TRITRUE`]; [`TRIFALSE`]; [`TRIERROR`] if the text has ended.

### [`CTextParser::ChangeWidth`]

Widens the iLength characters GetStringLiteral has written to pvDest from one byte each to two, when a two-byte
character is to be added to a one-byte string.  A string that is already two bytes wide stays so for a one-byte
character.

- Returns: the width the string now has; 0 if the widened characters wouldn't fit uiDestByteLength; 0xffff, with an
  error logged, for a pair of widths it can't convert.

### [`CTextParser::GetFloatSuffix`]

Reads a float's suffix, if one of those uiAllowedSuffix allows is next: `f`, `d` or `l` in either case.  This is a
bug: for `l` it writes [`FLOAT_SUFFIX_D`] to puiSuffix, not [`FLOAT_SUFFIX_L`].

- Returns: [`TRITRUE`]; [`TRIFALSE`] if none is next; [`TRIERROR`] if the text has ended.

### [`CTextParser::MakeLongDouble`]

Returns the number GetFloatLiteral read: the whole part, the fraction of uiNumDecimalDigits digits, and the exponent.
Base 10 is [`ConvertDecimalFixedPointToLongDouble`]'s.  For base 16 it multiplies by 16 to the exponent, which is a
bug: a hexadecimal float's exponent is a power of 2.  Any other base logs an error and returns 0.
