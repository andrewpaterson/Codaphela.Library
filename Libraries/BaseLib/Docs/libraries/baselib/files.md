# Files

BaseLib reads and writes everything through one small interface, [`CAbstractFile`]: a file on disk, a block of
memory, a file kept inside another file.  A wrapper that buffers or hashes is a file too and holds the file under
it, so files stack; this page calls the stack a file chain.

Over a chain sit the typed reads and writes, the classes that read a whole file at once, a few file formats, and the
helpers for paths and folders.  Files kept inside other files are on the [Chunk and Pack Files](pack-files.md)
page, the durable and indexed files on the [Codabase](codabase.md) page, and a FAT volume's files on the
[FAT File System](fat.md) page.

## File chain

[`CAbstractFile`] is thirteen virtual functions: Open, Close, Read, Write, Seek, Tell, Size, Truncate, Flush,
Delete, IsOpen, GetFilename and Kill.  Read and Write take an element's size and a count, as `#!text fread` does,
and return how many whole elements they read or wrote.  A position in a file is a [`filePos`], 64 bits on every
target.

| File | What it is |
|---|---|
| [`CDiskFile`] | A file of the operating system, by its name.  It has one source for each platform: [`DiskFile_Windows.cpp`], [`DiskFile_Linux.cpp`], and [`DiskFile_65C64.cpp`] for programs built with Libc65.  Libc65's file calls reach the simulator's host file device, or the SD card's files when the HCP65's kernal runs the program. |
| [`CMemoryFile`] | A file in memory. |
| [`CBufferedFile`] | Another file, its reads and writes gathered in a buffer. |
| [`CMD5HashFile`] | Another file, hashing what is read or written through it.  [`CHashFile`] is the interface it implements. |
| [`CStdErrFile`] | Write only: the process's standard error. |
| [`CDebugOutputFile`] | Write only: the debug output ([`EngineOutput`]). |

The logger ([`CLogger`]) writes to a [`CStdErrFile`] on Linux and under Libc65, and to a [`CDebugOutputFile`] on
Windows.  A chunk of a chunk file, a file of a pack file and the Codabase's [`CLogFile`] are files of this kind
too.

### Who frees a file

A wrapper is given the file under it when it is initialised, and each kind of file has a helper function that
allocates one: [`DiskFile`], [`MemoryFile`], [`BufferedFile`], [`MD5HashFile`], [`StdErrFile`] and
[`DebugOutputFile`].  The helper sets [`CAbstractFile::mbBasicFileMustFree`] on the file it makes.

Whatever holds a file so marked kills and frees it in its own Kill ([`SafeKill`]): a [`CFileBasic`], a
[`CBufferedFile`] and a [`CMD5HashFile`] all do.  So a chain is made in one expression, a buffered file given a disk
file and the pair given to a [`CFileBasic`], and killing the [`CFileBasic`] frees all of it.

A file that is a local variable or a member, initialised with its own Init, isn't marked.  Its owner kills it.

### Opening

[`EFileMode`] says how a file is opened.

| Mode | Reads | Writes | A file that isn't there | A file that is |
|---|---|---|---|---|
| [`EFM_Read`] | yes | no | fails | kept |
| [`EFM_Read_Create`] | yes | no | is made | kept |
| [`EFM_Write_Create`] | no | yes | is made | kept |
| [`EFM_ReadWrite`] | yes | yes | fails | kept |
| [`EFM_ReadWrite_Create`] | yes | yes | is made | kept |
| [`EFM_Write_Replace`] | no | yes | is made | emptied |

The Create modes keep what the file holds, so writing less than it held leaves the rest of it.  A file that is
written whole is opened with [`EFM_Write_Replace`].

[`FileMode.h`] has a function for each question a file class asks of its mode, so none lists the modes itself:

| Function | True for |
|---|---|
| [`IsFileModeReadable`] | the modes whose Reads is yes |
| [`IsFileModeWritable`] | the modes whose Writes is yes |
| [`IsFileModeReadOnly`] | [`EFM_Read`] and [`EFM_Read_Create`] |
| [`IsFileModeCreate`] | the modes that make a file that isn't there |
| [`IsFileModeReplace`] | [`EFM_Write_Replace`] |

### Seeking

Seek takes an offset and where it is from ([`EFileSeekOrigin`]): the start, the current position or the end.  The
comment on [`EFSO_END`] warns against seeking from the end; the disk and memory files both implement it.

A position is 64 bits, but a file on the SD card is a FAT file.  Under the HCP65's kernal a seek past 4GB returns
false.

### CFileBasic

Most code doesn't call a [`CAbstractFile`] itself.  It holds a [`CFileBasic`], which is given the top of a chain,
passes every call down to it, and adds the typed reads and writes described below.  [`CFileBasic::Kill`] logs an error
if the file is still open.

### Memory file

A [`CMemoryFile`] keeps its bytes in a [`CArrayLargeChar`], which grows as the file is written.  It can also be
given a block of memory to start with ([`CMemoryFile::Init(void*, lsize)`]), and what it does with the block depends
on how it is opened:

- Opened to read, it reads the block where it is.  Nothing is copied.
- Opened to write, it copies the block into its own array first.
- Opened with [`EFM_Write_Replace`], it drops the block and starts empty.

A seek past either end stops at that end and returns true.  A disk file moves past its end, and a seek to before its
start returns false.

[`CMemoryFile::GetBufferPointer`] and [`CMemoryFile::GetBufferSize`] give the bytes written, for code that builds a
file in memory and hands it on.  [`CMemoryFile::Delete`] empties a file that is closed.

### Buffered file

A [`CBufferedFile`] has one buffer, 64KB ([`BUFFERED_FILE_CACHE_SIZE`]) unless its Init is given another size.  The
buffer holds either bytes read ahead or bytes not yet written, never both.

- A read or a write bigger than the buffer goes straight to the file under it.
- Bytes not yet written are written when the buffer fills, and before a Read, a Seek, a Truncate, a Flush or a
  Close.  [`CBufferedFile::Kill`] doesn't write them: close the file first.
- It keeps the file's length itself, read once when it is opened and grown as it writes, so
  [`CBufferedFile::Size`] doesn't ask the file under it.

The buffer comes from `#!text malloc`, not from a [`CMallocator`].

### Hashing file

A [`CMD5HashFile`] passes each read and write to the file under it and adds the bytes to an MD5 hash
([`SMD5Context`]; [`MD5Init`], [`MD5Update`] and [`MD5Final`] in [`MD5.h`] are RSA's reference code).
[`CMD5HashFile::CopyDigestToDest`] copies the 16 byte digest out.

The hash starts again when the file is opened, on every Seek, and when reads change to writes or writes to reads.
The last two can be turned off ([`CMD5HashFile::mbResetMD5OnSeek`],
[`CMD5HashFile::mbResetMD5OnOperationChange`]).  [`CMD5HashFile::StopHashing`] finishes the hash,
[`CMD5HashFile::StartHashing`] starts a new one, and a hash's state can be copied out and put back
([`CMD5HashFile::CopyContextToDest`], [`CMD5HashFile::CopyContextFromSource`]).  A hashing file can't be truncated.

A [chunk file](pack-files.md#hashes) hashes its chunks through a [`CHashFile`].

[`Sha512`] in [`BaseLib/Sha512.h`] writes the 64 byte SHA-512 hash of a block of memory.  It takes all of the bytes in one
call, and no file hashes with it.

## Typed reads and writes

[`CFileWriter`] and [`CFileReader`] are each a set of functions over one virtual Write or Read: a function for each
primitive type, for strings, and for a block of bytes.  [`CFileIO`] is both together, and [`CFileBasic`] is a
[`CFileIO`] whose Read and Write are its chain's.  Other classes that are read and written the same way inherit them
too.

Each function returns false if the bytes couldn't all be read or written ([`CheckRead`], [`CheckWrite`]).  A value
is written as its bytes in memory, in the target's own byte order.  Where a format fixes the order there are
functions that put the bytes in it whatever the target: [`CFileWriter::WriteLittleEndianInt16`],
[`CFileWriter::WriteBigEndianInt32`] and their like, and the readers to match.

### Sizes and ints

A file written on one target is read on another, so a value whose width differs between targets is written at one
width.

- A [`size`] or an [`lsize`] is written as four bytes ([`CFileWriter::WriteSize`]) and sign extended when it is
  read ([`CFileReader::ReadSize`]).  So all ones, which is [`MAX_SIZE`], reads back as [`MAX_SIZE`] on a target
  whose sizes are wider or narrower.
- A 64 bit target doesn't write a size that wouldn't read back the same, which is nearly every one from 2GB up.  A
  size that doesn't fit the reader's [`size`] isn't read.  Each returns false.
- An `int` is written as 32 bits.  On the W65C816, where it is 16, `WriteInt32` widens it, and `ReadInt32` into an
  `int` reads 32 bits and fails if the value doesn't fit.
- [`CFileWriter::WriteInt`] and [`CFileWriter::WriteSInt`] do the same as `WriteInt32`.  Both are read with
  [`CFileReader::ReadSInt`]: there is no ReadInt.

### Strings

[`CFileWriter::WriteString`] writes the string's length with its terminating zero as a size, then its characters
and the zero.  [`CFileReader::ReadString`] reads one into a buffer of a given length.  A string too long for the
buffer is cut short and terminated, and the rest of it is read past, so the next read starts after the string.

### File header

[`CFileHeader`] is 256 bytes at the start of a file ([`FILE_HEADER_SIZE`]) saying what wrote it: the name "Codaphela",
the engine's version ([`ENGINE_VERSION`]), the writer's type and the writer's version.  Each is a fixed length string,
of 10, 30, 108 and 108 bytes ([`FILE_HEADER_CODAPHELA_SIZE`], [`FILE_HEADER_ENGINE_VERSION_SIZE`],
[`FILE_HEADER_WRITER_TYPE_SIZE`] and [`FILE_HEADER_WRITER_VERSION_SIZE`]).

[`CFileHeader::Load`] reads one and logs an error if the type or the version isn't the one it was told to expect.
[Pack files](pack-files.md#pack-files) are the only files that have one.

## Whole files

These read or write a whole file in one go, or work on two files from start to end.

| Class or function | What it does |
|---|---|
| [`CTextFile`] | A text file read whole into a [`CLargeChars`], or a text written as a file, replacing what was there.  [`CTextFile::PassifyNewlines`] makes every line end a `\n` alone, which the text parser needs: `\r\n` and a `\r` by itself both become one. |
| [`CNaiveFile`] | A file read whole into memory from `#!text malloc`, as bytes.  [`CompareFileToMemory`] reads a file with one and compares it with a block of memory. |
| [`CFileUtil::ReadAll`] | The same in one call: the file's bytes in memory the caller frees. |
| [`CFileUtil::WritePrivate`] | Bytes written as a file only the user can read, in one step. |
| [`CFileCopier`] | Copies one file to another, 1MB at a time.  The destination is replaced.  Both files are closed when it is done, and one that a helper made for the copy is freed. |
| [`CFileCompare`], [`MemCompare`] | Compares two files, or a file and a block of memory, and says how they differ in two strings, one for each side. |

[`CFileUtil::Copy`] copies a file by name with a [`CFileCopier`], and deletes the destination if the copy fails part
way, so that no part of a copy is left behind.  If either file can't be opened the destination is left as it was.

What [`MemCompare`] says is the two lengths if they differ.  If they are the same, it gives the position and value
of each of the first 16 bytes that differ, on each side, and then how many more there are.

## Formats

The XML and YAML files are on the [Parsers and Markup](parsers-and-markup.md) page.

### Delimited text

[`CCSVFile`] reads a file of rows, one a line, whose cells are separated by one character given to its Init.  It reads
a line at a time, in pieces of 256 bytes ([`CSV_FILE_LINE_BUFFER_LENGTH`]), and takes a `\r` before the `\n` off the
line.  Empty lines are skipped.  Two classes built on it keep the rows:

- [`CCSVFileEditable`] keeps each row as an array of strings ([`SCSVRowEditable`]), a [`CChars`] for each cell.
- [`CCSVFileImmutable`] packs each row into one allocation ([`SCSVRowImmutable`], a [`CListCharsMinimal`]) and
  keeps the row's position in the file beside its pointer.

A cell is whatever is between two separators.  Quotes mean nothing, so a cell can't hold the separator.

### Properties

A [`CPropertiesFile`] is lines of `name = value`, kept in a [`CMapStringString`].  The name is an identifier and the
value is the rest of the line.  A name with no `=` is a property whose value is empty.  Any other line, such as a
comment, is skipped.

[`CPropertiesFile::Write`] writes the properties in the map's order, which is sorted by name.  A property whose value
is empty is written as its name alone.

### Intel HEX

[`CIntelHex`] reads an Intel HEX file into segments ([`SIntelHexSegment`]), each a run of bytes at addresses that
follow one another.

- It reads data records, the end of file record, and the extended segment and extended linear address records.
  The two kinds of start address record are ignored.
- The segments are kept in address order and joined where they touch.
- A byte given twice, a bad checksum, bad hex or a missing end record is an error.  [`CIntelHex::GetError`] says
  what, with the line for a bad record and the address for a byte given twice.
- [`CIntelHex::Fill`] copies a range of addresses out, with a fill byte where the file has none.

[`CIntelHex::WriteFile`] writes a block of memory as a file, 32 bytes a record.  A record whose bytes are all the
fill byte, an erased ROM's `0xFF`, is left out.  HCP65's assembler reads these files and writes its images as them.

### Recent files

[`CRecentFiles`] is the list of files an application opened last, latest first, and the file that was open when it
closed.  It keeps full paths, treats two paths that differ only in case as one file, and drops the oldest past its
limit (10 unless told otherwise).  It is read from and written to an XML file: a `RecentFiles` element with an
`Open` attribute and a `File` element with a `Path` for each file.

## Paths and folders

[`CFileUtil`] has no fields: one is declared where it is needed.  Its functions are in three groups.

- **The disk.**  Whether a file is there, its size, making and removing folders, deleting, copying and renaming
  files, and copying a folder with everything in it.
- **Path names.**  Joining, splitting and collapsing paths, a path's file name and extension, the current, home and
  desktop folders, and the root folders.
- **Finding.**  A folder's files: all of them, those with an extension, or those with some text in their names, with
  or without the files of its sub-folders.  And a folder's own folders.

[Existing Facilities](../facilities.md#paths-and-files) lists which function to reach for.  What isn't obvious
from their names:

- A path's separator is the platform's ([`FILE_SEPARATOR`]).  [`CFileUtil::FixSeparators`] changes the other
  platform's into it, and the rest of the class expects that to have been done.  The free functions
  ([`IsPathSeparator`], [`FindPathFileName`], [`FindPathExtension`] and their neighbours) take either slash and
  look into a path where it is, copying nothing.
- [`CFileUtil::CollapsePath`] takes `.` and `..` out of a path.  [`CFileUtil::FullPath`] makes a path absolute from
  the current folder and collapses it.
- [`CFileUtil::FullPath`], [`CFileUtil::CollapsePath`], [`CFileUtil::CurrentDirectory`] and [`CFileUtil::AppendToPath`]
  return false, with the path as it was, if there is no memory for all of it.  A path cut short names another folder, so
  [`CFileUtil::RemoveDir`], [`CFileUtil::CopyDir`] and [`CFileUtil::TouchDir`] stop rather than use one.
- [`CFileUtil::RelativePath`] makes a full path one from a full folder, with a `..` for each folder left, and leaves
  it as it is when they have nothing in common, as on two drives.
- [`CFileUtil::TouchDir`] makes a folder and every folder above it that isn't there.  It looks first with one
  `stat`, since most calls are for a folder that exists, and returns true only if it made the last folder.
- [`CFileUtil::Rename`] replaces a file that already has the new name.
- [`CFileUtil::SyncFile`] and [`CFileUtil::SyncDirectory`] ask the operating system to put a file, or a folder's
  list of files, on the disk, so that it survives a power loss.  The durable files use them.  Under Libc65 they only
  say whether the file or folder is there.
- The finders give full paths, in the order NTFS lists a folder: names compared in upper case
  ([`CompareFileNamesNTFS`]).  Linux sorts its entries that way, so a folder lists the same on both.  A hidden file
  is one with the hidden attribute on Windows and one whose name starts with a dot on Linux.
- Paths are [`CChars`] of any length.  The few fixed buffers, such as the current folder's, are [`MAX_PATH`]: 4,096
  characters on Linux, and 260 on Windows and under Libc65.  [`MAX_DIRECTORY_LENGTH`] is only for the names of the
  Codabase's indexed files.
- Under Libc65 the files are the host's, or the SD card's when the HCP65's kernal runs the program.
  [`CFileUtil::HomeDirectory`] and [`CFileUtil::DesktopDirectory`] return false.

[`CFilePathBuilder`] joins the names it is given into one path with the separator between them, and keeps the
result until it is killed.  Its list of names ends with a [`NULL`].

## Watching folders

A [`CDirectoryWatcher`] tells a program that files have changed in folders it watches.  A thread of its own waits
on the operating system: `ReadDirectoryChangesW` on Windows and inotify on Linux.

- [`CDirectoryWatcher::Watch`] and [`CDirectoryWatcher::Unwatch`] say which folders.  A folder's own files are
  watched, not those of its sub-folders.
- A file written, made, deleted or renamed is a changed path.  The thread keeps each changed path once until
  [`CDirectoryWatcher::TakeChanges`] hands them over, so the program asks when it suits it: a window does on its
  tick.
- A changed path is only a hint.  A file written twice before the program asks is reported once, and one written and
  put back is reported though it is as it was.  The program reads the file's stamp to know what happened.

A stamp ([`SFileStamp`], read by [`ReadFileStamp`]) is a file's size and when it was last written, as finely as the
platform keeps the time: 100 nanoseconds on Windows, a nanosecond on Linux.  A stamp in whole seconds would miss a
file written twice in one second.

### Tracked files

The files a program holds open are tracked ([`CDirectoryWatcher::Track`]).  The watcher's thread reads each one's
stamp, and reads it again when the file is reported as changed.

[`CDirectoryWatcher::CompareTracked`] asks the thread to read every tracked file's stamp again and report those that
differ.  It is the backstop for whatever wasn't reported, used when a window becomes active after a while away.  The
thread does it so that the program's own thread isn't held up by thousands of `stat` calls.

### Lost changes

Changes can be lost.  The platform's queue of them overflows when thousands of files are written at once, as a
checkout does, or a folder can't be watched, or is deleted.  The thread then compares the tracked files by itself, and
[`CDirectoryWatcher::TakeChanges`] says that changes were lost.

### Threads

Watch, Unwatch, Track, CompareTracked and TakeChanges are called from one thread, the program's.  They leave
requests under a mutex for the watcher's thread, which makes every call to the operating system about the folders.
On Windows a read of a folder is cancelled when the thread that issued it ends, which is why one thread issues them
all.

## Tests

The tests are in TestBaseLib, mostly a file for a class: [`Tests/TestBaseLib/TestBaseLib/TestBufferedFile.cpp`] and its
neighbours.  [`CFileCopier`], [`CFileCompare`], [`CFileHeader`] and [`CFilePathBuilder`] have none of their own.

## Not done

- No CSV file is written, and quoted cells aren't read.
- The directory watcher isn't built for the HCP65: [`DirectoryWatcher.cpp`] compiles to nothing there, so a program
  that uses one doesn't link.
- [`CAbstractFile::Read`] and [`CAbstractFile::Write`] of elements of no bytes return 0 on a [`CDiskFile`], and the
  count they were given on a [`CMemoryFile`].  The typed reads and writes don't ask a file for no bytes.
- If the directory watcher's wait on the operating system fails, its thread ends, [`CDirectoryWatcher::IsRunning`]
  says so, and what is asked of it afterwards is never done.  This is read from the code.
- No file of the chain compresses or encrypts what passes through it.
