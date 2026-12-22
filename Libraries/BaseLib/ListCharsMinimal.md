## [`CListCharsMinimal`]

A fixed number of strings packed into one block the caller allocates.  It is a [`CListTemplateMinimal`]`<char>`: the
block holds the list's counts, then an offset for each string, then the strings themselves, each with its terminating
zero.  It is never constructed: the caller asks [`CListCharsMinimal::TotalSize`] how big the block must be,
allocates it with `#!text malloc`, calls [`CListCharsMinimal::Init`] on it and adds the strings in order; it frees
the block with `#!text free`.  The strings are read back by index with [`CListTemplateMinimal::Get`].

The block holds what Init sized it for and no more: an Add past that does nothing.  Nothing is ever removed.

Two classes make one:

- [`CCSVFileImmutable::AllocateRow`] packs a row of a delimited text file into one, a string a cell, as an
  [`SCSVRowImmutable`], which derives from it.  MicroprocessorLib's [`CFamilyVoltageConfigurationStore`] reads its
  configuration rows through that.
- [`CIndexTreeFile::GetNodesStringKeys`] packs a list of an index tree's keys into one; only the tests call it.

### [`CListCharsMinimal::TotalSize`]

Returns how many bytes a block must have to hold iNumElements strings of iRowLength characters in all, the strings'
terminating zeros not counted: [`CListTemplateMinimal::TotalSize`], with a byte more a string for its zero.

### [`CListCharsMinimal::Init`]

Initialises the block empty, to hold iNumElements strings of iRowLength characters in all, their terminating zeros
not counted.  The block must have [`CListCharsMinimal::TotalSize`] bytes for the same two numbers.

### [`CListCharsMinimal::IndexOf`]

Finds the first string equal to szString ([`StringCompare`], case counted), looking at each in turn.  Nothing calls
it.

- Returns: its index; ARRAY_ELEMENT_NOT_FOUND (MAX_SIZE) if no string is equal.

### [`CListCharsMinimal::Add`]

Adds a string after the last.  Given only sz it adds all of it; given iSize it adds sz's first iSize characters and
a terminating zero.  It does nothing if the block already holds as many strings as Init said, or hasn't room left
for this one, and says nothing to tell the caller.

It copies iSize + 1 bytes from sz and then writes the zero over the last, so the byte after the characters is read:
sz must have one.  [`CCSVFileImmutable::AllocateRow`] passes each cell where it is in the row, and the byte read is
the separator or the end of the line.
