## [`STextPosition`]

A place in a text: a pointer to it, and its line and column.  The line and column are counted from 0, and the column
in bytes.  A [`CTextParser`] keeps its saved positions as these ([`CTextParser::PushPosition`]), gives its own as one
([`CTextParser::GetPosition`]), and the Java tokeniser stamps each token with the one it started at so that a later
error can show the place.

It points into a text it doesn't own, and it doesn't say which: whoever keeps one keeps the text too.

Two free functions of this header find the ends of a line for the code that prints a position.  [`FindLineFeedBefore`]
returns the index of the last line feed before an index, and [`FindLineFeedFrom`] the index of the first at or after
one, each looking only at the first iSearchLength bytes and returning [`ARRAY_LARGE_ELEMENT_NOT_FOUND`] when there is
none.  FindLineFeedBefore also finds nothing for an index more than one past iSearchLength.

A third, [`AppendMarkedLine`], appends a line after its prefix and under it a `^` below one of the line's characters.
[`CTextParser::PrintPosition`] calls it too.

### [`STextPosition::szPos`]

The place: a pointer to a character of the text.  NULL in a cleared position.

### [`STextPosition::iLine`]

The line the place is on, from 0.

### [`STextPosition::iColumn`]

How many bytes the place is from the start of its line, from 0.

### [`STextPosition::Init`]

Initialises the position.  Three forms:

- Init() clears it.
- Init(szPos, iLine, iColumn) sets the three fields as given.
- Init(szStartOfText, iLength, szPosition) works the line and column out, by walking the text from its start and
  counting line feeds up to szPosition.

A szPosition that points at a line feed is on the line it ends.

### [`STextPosition::Clear`]

Sets szPos to NULL and the line and column to 0.

## [`CTextPositionPrinter`]

Prints the line of a text a position is on, with a marker under the position.  It is given a text, a position in it
and optionally a file's name, and PrintPosition appends two lines to a string: the line, then a `^` under the place.
It is [`CTextParser::PrintPosition`] for code that has kept an [`STextPosition`] and no longer has the parser:
JavaParserLib's syntax parser shows where a token was with it.

It keeps pointers to the text and the file name and a copy of the position; it owns none of them, and Kill frees
nothing.

The line's number is shown from 1, where [`STextPosition::iLine`] counts from 0.

### [`CTextPositionPrinter::msTextPosition`]

A copy of the position to show.  The pointer says where the marker goes and the line what number to print; the column
isn't read.

### [`CTextPositionPrinter::mszText`]

The start of the text the position is in.

### [`CTextPositionPrinter::miTextLength`]

How many bytes the text has.

### [`CTextPositionPrinter::mszFilename`]

The file's name to print before the line's number, or NULL for none.  Only a text of several lines shows it.

### [`CTextPositionPrinter::Init`]

Initialises the printer with a text, a position in it and a file name.  Init(pcText, ...) takes the text and its
length from a [`CExternalString`].  The position is copied; the text and the name are pointed at.

- `szFilename`: printed before the line's number.  May be NULL.

### [`CTextPositionPrinter::Kill`]

Clears the fields.  There is nothing to free.

### [`CTextPositionPrinter::PrintPosition`]

Appends the position's line and a marker under the position to pszDest.

- A text with no line feed round the position is written whole, with the `^` on the next line
  (PrintPositionSingleLineParser).  If the text ends in a line feed that is written too, so a blank line comes before
  the `^`.
- Otherwise the position's line is written after `[file:n]: `, or `[n]: ` with no file name
  (PrintPositionMultilineParser).
- A position past the end of the text, or before its start, appends the text's first line and ` [^ OUT OF BOUNDS]`.

A line feed that is the text's last character isn't looked for, so a one-line text that ends in one is still written
whole.

### [`CTextPositionPrinter::PrintPositionSingleLineParser`]

Appends the whole text, a new line, as many spaces as the position is from the start, a `^` and a new line.

### [`CTextPositionPrinter::PrintPositionMultilineParser`]

Appends `[file:n]: ` and the position's line, then under it a `^` below the position, each with a new line after it.  n
is the position's line counted from 1.  The line is taken from the line feed before it to the one after, both made
spaces, so it is shown with a space before it; the marker allows for that and for the width of the prefix.  The text's
first line has no line feed before it and is shown without the space.

### [`CTextPositionPrinter::UsedLength`]

How many bytes the position is from the start of the text.  A position before the start gives a huge number, which
PrintPosition treats as out of bounds.

### [`CTextPositionPrinter::SearchLength`]

How many bytes are searched for line feeds: the text's length less one, or 0 for an empty text.
