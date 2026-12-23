## [`CCSVFile`]

Reads a delimited text file a line at a time, the base of the CSV readers.  CCSVFile itself only reads lines: it keeps
the separator for the classes built on it, which split each line into cells.  [`CCSVFileImmutable`] packs each row
into one allocation and is the one a library uses ([`CFamilyVoltageConfigurationStore`] reads its table of logic
families with it); [`CCSVFileEditable`] keeps each cell as a [`CChars`] of its own, and only its test uses it.

It is driven in this order: Init with the separator, Open with the file, ReadLine until it returns false, Close, then
Kill.  Open is given a [`CAbstractFile`] and keeps it in a [`CFileBasic`], which frees it at Kill if a helper made it
(DiskFile or MemoryFile, which set [`CAbstractFile::mbBasicFileMustFree`]).

A line ends at a '\n', and a '\r' just before it is dropped, so both line endings read the same.  Lines are read in
chunks of [`CSV_FILE_LINE_BUFFER_LENGTH`] (256) bytes, and a longer line is put together from its chunks.  Nothing
understands quotes: a separator inside a quoted cell still splits it, and the quotes stay in the cell
(CFamilyVoltageConfigurationStore takes them off itself).

An empty line isn't a row: ReadLine goes on to the next that has something on it.  The file's last line needs no line
ending.

Open doesn't check that the file opened.

### [`CCSVFile::mcFile`]

The file lines are read from: a [`CFileBasic`] around the file Open was given.  Init sets it to no file, and Open to
the file given.  [`CCSVFileEditable::ReadLine`] and [`CCSVFileImmutable::ReadLine`] seek it when they are given a
position to read from, and CCSVFileImmutable's ReadLine without parameters reads its position before each row.

### [`CCSVFile::miFileSize`]

The file's length in bytes, which Open sets and Init and Kill set to 0.  Nothing reads it.

### [`CCSVFile::mcSeparator`]

The character between cells, which Init sets.  CCSVFile doesn't use it: [`CCSVFileEditable::ReadLine`] splits each
line at it, and [`CCSVFileImmutable::AllocateRow`] counts and splits at it.

### [`CCSVFile::Init`]

Initialises the reader with no file, a size of 0 and the separator cSeparator.

### [`CCSVFile::Kill`]

Kills the file wrapper and sets the size to 0.  [`CFileBasic::Kill`] frees the file if a helper made it, and logs an
error if it is still open, so Close goes first.

### [`CCSVFile::Open`]

Takes pcFile as the file to read, opens it for reading (EFM_Read) and keeps its length.  It doesn't check whether the
file opened.  It doesn't kill a file opened before, so a second Open without Kill loses the first one.

### [`CCSVFile::Close`]

Closes the file.  It keeps the file, which Kill frees.

### [`CCSVFile::ReadLine`]

Reads the next line that isn't empty, without its line ending.  The two overloads differ in where the line goes:

- ReadLine(CChars*) appends the line, however long, to pszString.  It appends rather than replaces, so the caller
  gives an empty string for the line alone.
- ReadLine(char*, size) copies the line into szString and ends it with a zero.  A line longer than iMaxLength - 1
  characters is cut short there, and the rest of it is read past, so the next call reads the next line.

- `szString`: gets the line, ended with a zero, and cut short if it doesn't fit.
- `iMaxLength`: szString's size in bytes, the ending zero included.  0 reads nothing and returns false.
- Returns: false at the end of the file, and szString is then left as it was.

### [`CCSVFile::ReadPart`]

Reads as much of the line at the file's position as [`CSV_FILE_LINE_BUFFER_LENGTH`] characters hold, and moves the
file past it and past the line ending if that is reached.  The two ReadLines put a line together from its parts.  A
'\r' at the end of a full part is left for the next, since the '\n' after it may be there.

- `szPart`: gets the characters, with no zero after them.  It must hold [`CSV_FILE_LINE_BUFFER_LENGTH`].
- `puiLength`: is set to how many there are, the line ending not counted; 0 for an empty line.
- `pbLineEnd`: is set to whether the line ends with this part.
- Returns: false at the end of the file.
