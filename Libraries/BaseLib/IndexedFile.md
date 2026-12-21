## [`CIndexedFile`]

One file of records all the same size, each in its own numbered slot.  Slot n starts at byte n times the size, so a
record is found by its slot alone.  [`CIndexedFiles`] makes and lists them, one or more for each record size, and
the Codabase keeps two sets: its records' bytes (`.DAT` files, [`CIndexedFilesEvicting`]) and its index trees' nodes
(`.IDAT` files, [`CIndexTreeFile`], which also reads and writes the slots itself).

The file is a [`CDurableFile`], so every call that touches it (Init too, which measures it) needs the durable file
controller's bracket open ([`CDurableFileController::Begin`]): outside it, the file's size is -1 and reads and writes
fail.  Its name, given by [`CIndexedFiles::DataFilename`], is the record size and the file's number, as
`24_0.DAT`, and its rewrite name, the copy in the backup directory, the same with a `_` in front.

The file only grows.  Delete fills slots with [`INDEX_FILE_EMPTY_CHAR`] (0x55) bytes rather than removing them, and
nothing reuses a slot it emptied: [`CIndexedFiles::WriteNew`] always writes a new one at the end.  So the count of
slots, NumDatas, counts emptied slots too.  GetUsedDataIndices tells the emptied ones by their bytes, so a record
whose bytes are all 0x55 counts as empty there.

A file holds at most 16,777,215 slots (IsFull); [`CIndexedFiles::GetOrCreateFile`] then starts another file of the
same size with the next number.

### [`CIndexedFile::muiFileIndex`]

The file's place in its [`CIndexedFiles`]' list, which a record's [`CFileDataIndex`] names it by.  Init sets it;
GetFileIndex and IsFileIndex read it, and [`CIndexedFiles::WriteIndexedFileDescriptors`] saves it.

### [`CIndexedFile::mcFile`]

The durable file the slots are in.  Init opens it by name; every read, write and size goes through it.

### [`CIndexedFile::muiDataSize`]

The size of each slot in bytes.  Init sets it; every position is a slot times it.

### [`CIndexedFile::miNumDatas`]

How many slots the file holds, emptied ones included.  Init measures it from the file's size; the writes raise it
and Kill sets it to 0.  Read refuses a slot at or past it.

### [`CIndexedFile::muiFileNumber`]

Which file of its record size this is, 0 for the first, a part of its name.  Init sets it; GetFileNumber reads it.

### [`CIndexedFile::Init`]

Initialises the file: keeps its place, record size and number, initialises the durable file under the names given,
and counts its slots from its size.

- Returns: false if the file's size can't be read (the bracket isn't open) or isn't a whole number of slots.

### [`CIndexedFile::Kill`]

Kills the durable file and sets the count of slots to 0.

### [`CIndexedFile::CalculateNumDatas`]

Returns how many slots the file's size holds, read from the file, not from the count kept.

- Returns: -1 if the size can't be read or isn't a whole number of slots.

### [`CIndexedFile::IsFull`]

Whether the file holds 16,777,215 slots or more, so [`CIndexedFiles::GetOrCreateFile`] starts another.  Nothing
stops a write past it.

### [`CIndexedFile::Write`]

Writes records into slots.  The overloads differ in where:

- `Write(pvData)` adds one record in a new slot at the end and returns that slot, or [`INDEXED_FILE_WRITE_ERROR`] if
  the file's size isn't a whole number of slots, the write fails, or the slot would be past what a uint32 holds (the
  record is then written all the same).
- `Write(iIndex, pvData)` and `Write(iIndex, pvData, iCount)` write one record, or iCount records from pvData, over
  the slots from iIndex, and return false if the write fails or iCount is 0.  A write past the end makes the file
  longer, and the count of slots is measured again from its size.
- The protected `Write(pvData, iCount)` adds iCount records at the end, as the first does, and returns the first new
  slot; given 0 records it returns 0.

### [`CIndexedFile::Read`]

Reads the record in slot iIndex, or iCount records from it, into pvData, which must hold that many slots.

- Returns: false if iCount is 0, the slots run past the count of slots, or the read fails.

### [`CIndexedFile::ReadPart`]

Reads the first uiMaxSize bytes of the record in slot iIndex into pvData, or the whole record if uiMaxSize is 0 or
at least the slot's size.  [`CIndexedFiles::ReadPart`] calls it, for a caller with room for only part of a record.

- Returns: false if iIndex is past the count of slots or the read fails.

### [`CIndexedFile::Delete`]

Empties the slot iIndex, or iCount slots from it: fills them with [`INDEX_FILE_EMPTY_CHAR`] bytes, 2 KB at a time.
It doesn't shorten the file or change the count of slots.  Slots past the end are left alone.

- Returns: true if the slots are emptied or all past the end; false if iCount is 0 or a write fails.

### [`CIndexedFile::GetFileIndex`]

Returns the file's place in its [`CIndexedFiles`]' list.

### [`CIndexedFile::IsFileIndex`]

Whether the file's place in its list is uiFileIndex.  [`CIndexedFiles::GetFile(uint32)`] checks with it that the
list's entry is the file asked for.

### [`CIndexedFile::DumpGetPrimaryFile`]

Returns the primary disk file under the durable file, to read what is on disk past the bracket's log.  Nothing calls
it: Dump asks the durable file itself ([`CDurableFile::DumpGetPrimaryFile`]).

### [`CIndexedFile::GetFilename`]

Returns the file's path in the primary directory.

### [`CIndexedFile::GetFileNumber`]

Returns which file of its record size this is, 0 for the first.

### [`CIndexedFile::GetRewriteName`]

Returns the file's path in the backup directory, or "" when the controller isn't durable.  Nothing calls it.

### [`CIndexedFile::GetDataSize`]

Returns the size of each slot in bytes.

### [`CIndexedFile::NumDatas`]

How many slots the file holds, emptied ones included: the count kept, not measured.

### [`CIndexedFile::GetUsedDataIndices`]

Adds a bit to pab for each slot, in order: set if it holds a record, clear if it is filled with
[`INDEX_FILE_EMPTY_CHAR`] bytes.  A record whose bytes are all 0x55 reads as empty.  The tests use it.

- Returns: how many slots hold a record, or -1 if a slot can't be read.  On -1 it doesn't free its two buffers, which
  are on the heap when a slot is larger than 2 KB.

### [`CIndexedFile::GetFileSize`]

Returns the file's size in bytes, read from the durable file, or -1 outside the bracket.  The tests use it.

### [`CIndexedFile::Dump`]

Prints the file's place, names and durability, three counts of slots (the count kept, the durable file's size and the
primary disk file's size, each in slots), and the first 80 bytes of each slot on the primary disk file; then dumps
the durable file.
