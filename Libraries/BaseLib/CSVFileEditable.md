## [`SCSVRowEditable`]

One row of a CCSVFileEditable: its cells as separate strings.  Each cell is a [`CChars`] in an [`CArrayChars`], so a
cell can be changed, and cells added or taken out, after the row is read.  Nothing writes a row back to a file.
[`CCSVFileEditable::ReadLine`] fills it, splitting a line at the file's separator; an empty cell, as between two
separators next to each other, is an empty string.

### [`SCSVRowEditable::iFileOffset`]

Meant for where the row starts in the file, but nothing sets it to that: Init and Kill set it to -1, and
[`CCSVFileEditable::ReadLine`] leaves it, so every row read has -1.

### [`SCSVRowEditable::aszData`]

The row's cells, in the order they are in the line.  [`CCSVFileEditable::ReadLine`] adds them, and Get, NumCells,
IndexOf and Dump read them.

### [`SCSVRowEditable::Init`]

Initialises the row with no cells and a file offset of -1.

### [`SCSVRowEditable::Kill`]

Frees the cells and sets the file offset to -1.

### [`SCSVRowEditable::Dump`]

Writes the row as one line to the debug output ([`CChars::Dump`]): each cell padded with spaces to 15 characters,
or cut to 15, with "| " between cells.

### [`SCSVRowEditable::IndexOf`]

Finds the first cell equal to szString, case included.  Nothing calls it.

- Returns: the cell's index; ARRAY_ELEMENT_NOT_FOUND if no cell is equal to it.

### [`SCSVRowEditable::NumCells`]

How many cells the row has.

### [`SCSVRowEditable::Get`]

Returns the cell at iIndex.

- Returns: NULL if the row has no cell at iIndex.

## [`CCSVFileEditable`]

Reads a delimited text file into rows of cells, each cell its own string.  Each row is an [`SCSVRowEditable`], whose
cells are [`CChars`] that can be changed after reading; [`CCSVFileImmutable`] packs a row into one allocation
instead, which is smaller but can't be changed.  Only TestCSVFileEditable uses this class.

It is driven as [`CCSVFile`] is: Init with the separator, Open with the file, then ReadAllLines (or ReadLine a row at
a time), NumRows and Get to read the rows, Close, then Kill.  Reading inherits CCSVFile's traps: an empty line reads
as the end of the file, so ReadAllLines stops at the first blank line, and a last line with no line ending can gain
bytes that aren't in the file.  The separator splits every line; quotes mean nothing.

Its ReadLine overloads hide [`CCSVFile::ReadLine`]'s, as C++ hides a base's functions of the same name:
ReadLine(CChars*) is declared again to call the base's, but CCSVFile's ReadLine into a char buffer can't be called
on a CCSVFileEditable.

### [`CCSVFileEditable::masCSVRows`]

The rows read, in the order they were read.  ReadLine adds to it, Get, NumRows and Dump read it, and Kill frees it.

### [`CCSVFileEditable::Init`]

Initialises the reader as [`CCSVFile::Init`] does, with the separator cSeparator, and with no rows.

### [`CCSVFileEditable::Kill`]

Kills every row, frees the rows, then kills the reader as [`CCSVFile::Kill`] does.

### [`CCSVFileEditable::ReadLine`]

Reads the next line.  The three overloads differ in what they do with it:

- ReadLine() adds a new row to the rows and reads the next line into it.  If there is no line, it takes the row out
  again.
- ReadLine(CChars*) appends the next line to pszString, as [`CCSVFile::ReadLine`] does; it is here only so that the
  others don't hide it.
- ReadLine(filePos, SCSVRowEditable*) seeks to iFileOffset first, unless it is -1, then reads the line and splits it
  at the separator into psCSVRow's cells.  It doesn't set the row's iFileOffset, and it adds to the cells the row
  already has, so psCSVRow is given initialised and empty.

- `iFileOffset`: where in the file to read the line from, or -1 to read on from where the last read ended.
- `psCSVRow`: an initialised row, which gets the cells.
- Returns: false at the end of the file, or at an empty line.

### [`CCSVFileEditable::ReadAllLines`]

Reads rows with ReadLine until it returns false: to the end of the file, or to the first empty line.

### [`CCSVFileEditable::Dump`]

Writes every row to the debug output, a line each ([`SCSVRowEditable::Dump`]).  Nothing calls it.

### [`CCSVFileEditable::NumRows`]

How many rows have been read.

### [`CCSVFileEditable::Get`]

Returns the row at iRowNum.  It doesn't check iRowNum: one past the rows read gives a pointer past the end of the
array.
