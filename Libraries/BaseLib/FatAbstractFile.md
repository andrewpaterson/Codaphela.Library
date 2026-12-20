## [`CFatAbstractFile`]

An open CFatFile as a CAbstractFile, so file readers can read it off a volume.  A [`CFileBasic`] or a [`CChunkFile`]
given one reads and writes the FAT file directly, through [`CFatFile::Read`], [`CFatFile::Write`] and
[`CFatFile::Seek`], with nothing copied into memory first.

It doesn't own the file.  Whoever opened the [`CFatFile`] closes it: Open and Close here only set whether the abstract
file is in use, and Kill only forgets the pointer.  Read, Write and the rest don't check that it was opened, so it can
be read without Open, as HCP65's kernal does.

Who uses one:

- HCP65's kernal loads programs and driver modules off the card through one ([`KernalLoadExecutable`],
  [`KernalLoadPlacedHere`], [`KernalReadModuleFile`]): it opens the FAT file by path, wraps it, and hands it to a
  [`CChunkFile`] or reads it straight into a process's memory ([`KernalReadFatToUser`]).
- TestFatImageFile checks that opening it to replace empties the FAT file and frees its clusters.

What a FAT file can't do shows through: it can't seek past its end, so Seek fails there and Truncate can only shorten
it; and it has no name to give (GetFilename) and can't be deleted from here (Delete).

### [`CFatAbstractFile::mpcFile`]

The FAT file read and written, which its opener owns.  Init sets it and Kill sets it to NULL.  Every method but Open,
Close, IsOpen, Delete and GetFilename uses it without checking it, so they must not be called after Kill.

### [`CFatAbstractFile::mbOpen`]

Whether the abstract file is open: set by Open, cleared by Init and Close, returned by IsOpen.  Nothing else reads it.

### [`CFatAbstractFile::Init`]

Initialises it over pcFile, an already open FAT file, and marks it not open.  It also clears
[`CAbstractFile::mbBasicFileMustFree`], so a [`CFileBasic`] over it won't free it.

### [`CFatAbstractFile::Kill`]

Forgets the FAT file.  It doesn't close it, and doesn't clear mbOpen.

### [`CFatAbstractFile::Open`]

Marks it open, if it has a FAT file.  It doesn't open the FAT file, which must be open already, and doesn't check that
eFileMode matches the access it was opened with, except that EFM_Write_Replace empties it (Truncate(0)), which fails
on a FAT file not opened to write.

- Returns: false if there is no FAT file or emptying it failed.

### [`CFatAbstractFile::Close`]

Marks it not open.  It doesn't close or flush the FAT file.

- Returns: true.

### [`CFatAbstractFile::Read`]

Reads iCount elements of iSize bytes from the FAT file's position into pvBuffer, and moves the position on past them.
An element read only in part at the end of the file has its bytes read but isn't counted.

- Returns: how many whole elements were read; 0 if iSize is 0 or the FAT file reports an error.

### [`CFatAbstractFile::Seek`]

Moves the FAT file's position to iOffset from its start, its position or its end (eSeekOrigin).

- Returns: false if that is before the start or past the end, or the FAT file can't seek there.

### [`CFatAbstractFile::Write`]

Writes iCount elements of iSize bytes from pvBuffer at the FAT file's position, growing the file as needed.  Whether a
write that fails part way has written some bytes is the FAT file's, and not settled here.

- Returns: iCount if the FAT file took it all; 0 if iSize is 0 or the write failed.

### [`CFatAbstractFile::Tell`]

Returns the FAT file's position, in bytes from its start.

### [`CFatAbstractFile::IsOpen`]

Whether Open has marked it open since Init or Close.

### [`CFatAbstractFile::Size`]

Returns the FAT file's size in bytes.

### [`CFatAbstractFile::Truncate`]

Cuts the FAT file to iSize bytes: seeks there, then has the FAT file drop everything after its position
([`CFatFile::Truncate`]), freeing the clusters it no longer needs.  It leaves the position at iSize.  It can't make
the file longer, as a seek past the end fails.

- Returns: false if iSize is past the end, or the FAT file couldn't be truncated (one not opened to write can't).

### [`CFatAbstractFile::Flush`]

Has the FAT file write what it holds in its cache to the drive ([`CFatFile::Flush`]).

- Returns: false if the FAT file reported an error.

### [`CFatAbstractFile::Delete`]

Deletes nothing: a FAT file is deleted through its volume ([`CFatVolume::Delete`]).

- Returns: false.

### [`CFatAbstractFile::GetFilename`]

Returns "": it doesn't know the FAT file's name.
