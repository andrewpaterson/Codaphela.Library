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

The traps in reading lines, all in the protected ReadLine:

- An empty line reads as the end of the file: ReadLine returns false, so ReadAllLines in either reader stops at the
  first blank line.  The blank line's '\n' has been read past, so a further ReadLine goes on with the line after it.
- The last line, if it has no line ending, can come back with bytes that aren't in the file.  ReadLine looks for
  the '\n' in all 256 bytes of its buffer, not only in those the read filled, so what the buffer held before counts
  as part of the line.  In one run through CCSVFileImmutable, "xyzzy,b\nc" gave a second row of "cyzzy" and "b",
  and "c,d" alone gave three cells; what it gives depends on what was in memory.  A file whose every line ends with a
  line ending reads correctly.
- For an empty line it reads the byte before its buffer, to see whether it is a '\r'.  Were it one, the length
  returned would be far too large; whether that ever happens depends on what is on the stack.
- A "\r\n" that falls across the end of a 256 byte chunk leaves the '\r' at the end of the line.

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

Reads the next line, without its line ending.  The three overloads differ in where the line goes:

- ReadLine(CChars*) appends the line, however long, to pszString, chunk by chunk.  It appends rather than replaces, so
  the caller gives an empty string for the line alone.
- ReadLine(char*, size) copies the line into szString and ends it with a zero.  A line longer than iMaxLength - 1
  characters is cut short there, and the rest of it is read past, so the next call reads the next line.
- The protected ReadLine(char*) reads one chunk.  It reads up to 256 bytes into snz from the file's position and
  looks for a '\n' among them.  If there is one, it seeks to just after it and returns the length before it, less a
  '\r' just before it.  If there isn't, it leaves the file after the bytes it read and returns 256, so its caller
  reads another chunk of the same line.  snz must hold 256 bytes; its callers' buffers hold one more, for the zero
  they end it with.

The class's section lists the traps, all in the protected overload: an empty line reads as the end of the file, and
a last line with no line ending may gain bytes that aren't in the file.

- `szString`: gets the line, ended with a zero, and cut short if it doesn't fit.
- `iMaxLength`: szString's size in bytes, the ending zero included.  0 reads nothing and returns false.
- Returns: for the public two, false at the end of the file or at an empty line, and szString is left as it was;
  for the protected one, the length of the chunk's part of the line, and 0 at the end of the file or an empty line.
