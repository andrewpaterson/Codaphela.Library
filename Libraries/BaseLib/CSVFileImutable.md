## [`SCSVRowImmutable`]

One row of a CCSVFileImmutable: its cells packed in one allocation.  It is a [`CListCharsMinimal`] made larger than
the struct: one malloc'd block holds the list's counts, each cell's offset, then each cell's text with a zero after
it.  [`CCSVFileImmutable::AllocateRow`] makes it the size its line needs and [`CCSVFileImmutable::FreeRow`] frees it,
so a cell can't be made longer and no cell can be added.  Its cells are read with what it inherits:
[`CListCharsMinimal::IndexOf`], and its base's NumElements and Get, which doesn't check the index it is given.
[`CFamilyVoltageConfigurationStore`] reads its rows this way, checking the index against NumElements first.

### [`SCSVRowImmutable::Dump`]

Writes the row as one line to the debug output ([`CChars::Dump`]): each cell padded with spaces to 15 characters,
or cut to 15, with "| " between cells.  An empty cell isn't padded, so the cells after it don't line up with other
rows' ([`SCSVRowEditable::Dump`] pads one).

## [`CCSVFileImmutable`]

Reads a delimited text file into rows, each packed into one allocation.  Each row is an [`SCSVRowImmutable`]: its
cells' text and where each starts, in one block of the line's size, so a file of many rows costs one allocation a
row.  [`CCSVFileEditable`] keeps each cell as a string of its own instead, which can be changed.
[`CFamilyVoltageConfigurationStore`] reads its table of logic families with this class, and TestCSVFileImmutable
tests it.

It is driven as [`CCSVFile`] is: Init with the separator, Open with the file, then ReadAllLines (or ReadLine a row at
a time), NumRows and Get to read the rows, Close, then Kill.  Reading inherits CCSVFile's traps: an empty line reads
as the end of the file, so ReadAllLines stops at the first blank line, and a last line with no line ending can gain
bytes that aren't in the file.  The separator splits every line; quotes mean nothing, and
CFamilyVoltageConfigurationStore takes them off its cells itself.

Its ReadLine overloads hide [`CCSVFile::ReadLine`]'s, as C++ hides a base's functions of the same name: ReadLine into
a char buffer is declared again to call the base's, but CCSVFile's ReadLine(CChars*) can't be called on a
CCSVFileImmutable.

### [`CCSVFileImmutable::mapsCSVRows`]

The rows read, in the order they were read, each with the position in the file its line started at.  ReadLine()
adds to it, Get, NumRows and Dump read it, and Kill frees its rows.  The positions are kept in each entry's type, cut
to 32 bits, and nothing reads them.

### [`CCSVFileImmutable::Init`]

Initialises the reader as [`CCSVFile::Init`] does, with the separator cSeparator, and with no rows.

### [`CCSVFileImmutable::Kill`]

Frees every row (FreeRow), then the list of rows, then kills the reader as [`CCSVFile::Kill`] does.

### [`CCSVFileImmutable::ReadLine`]

Reads the next line.  The three overloads differ in what they do with it:

- ReadLine() notes the file's position, reads the next line as a row and adds it to the rows with that position.
- ReadLine(char*, int32) copies the next line into szString and ends it with a zero, as [`CCSVFile::ReadLine`]
  does, cutting it short to fit iMaxLength bytes, the zero included; it is here only so that the others don't hide
  it.
- ReadLine(filePos, SCSVRowImmutable**) seeks to iFileOffset first, unless it is -1, then reads the line, however
  long, and makes a row of it with AllocateRow.  The row is the caller's: it isn't added to the rows, so the caller
  frees it with FreeRow.

- `iFileOffset`: where in the file to read the line from, or -1 to read on from where the last read ended.
- `ppsCSVRow`: gets the new row; left as it was if there is no line.
- Returns: false at the end of the file, or at an empty line.

### [`CCSVFileImmutable::AllocateRow`]

Makes a row of szText's cells.  It counts the separators up to the line's end (a zero, a '\n' or a '\r'), allocates
one block for that many cells plus one and the text's length, and copies each cell into it.

- `szText`: the line, which ends at a zero, a '\n' or a '\r'.
- Returns: the new row, which the caller frees with FreeRow.

### [`CCSVFileImmutable::FreeRow`]

Frees a row AllocateRow made.

### [`CCSVFileImmutable::ReadAllLines`]

Reads rows with ReadLine() until it returns false: to the end of the file, or to the first empty line.

### [`CCSVFileImmutable::Dump`]

Writes every row to the debug output, a line each ([`SCSVRowImmutable::Dump`]).  Nothing calls it.

### [`CCSVFileImmutable::NumRows`]

How many rows have been read.

### [`CCSVFileImmutable::Get`]

Returns the row at iRowNum.

- Returns: NULL if fewer rows than that have been read.
