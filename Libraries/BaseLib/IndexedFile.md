## [`CIndexedFile`]

One file of records all the same size, each in its own numbered slot.  Slot n starts at byte n times the size, so a
record is found by its slot alone.  [`CIndexedFiles`] makes and lists them, one or more for each record size, and
the Codabase keeps two sets: its records' bytes (`.DAT` files, [`CIndexedFilesEvicting`]) and its index trees' nodes
(`.IDAT` files, [`CIndexTreeFile`], which also reads and writes the slots itself).

The file is a [`CDurableFile`], so every call that touches it (Init too, which measures it) needs the durable file
controller's bracket open ([`CDurableFileController::Begin`]): outside it, the file's size is -1 and reads and writes
fail.  Its name, given by [`CIndexedFiles::DataFilename`], is the record size and the file's number, as
`24_0.DAT`, and its rewrite name, the copy in the backup directory, the same with a `_` in front.

Delete empties slots, and the next write uses the last one emptied before it adds a slot at the end.  An emptied slot
holds the number of the one emptied before it in its first 4 bytes, and [`INDEX_FILE_EMPTY_CHAR`] (0x55) in the rest,
so the file itself has the list.  The list's start and length are kept here, and [`CIndexedFiles`] saves them in its
list file.  The count of slots, NumDatas, counts emptied slots too.

- **A file with only emptied slots is deleted** when the bracket ends, and has no slots from then on.
- **A slot is looked at before it is used again.**  One that doesn't look emptied means the list is damaged and could
  name a slot in use.  Then the list is dropped, with an error: the emptied slots stay empty and the file grows.
- **Records of less than 4 bytes** have no room for a slot's number.  Their slots are filled with 0x55 and never used
  again.  A Codabase has none that small.

Using a slot again in the bracket that emptied it is safe.  Nothing is written to the disk until the bracket ends, and
a crash then leaves the files as they were before it or as they are after it ([`CDurableSet`]).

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

How many slots the file holds, emptied ones included.  Init measures it from the file's size; the writes raise it,
and Kill and DeleteFile set it to 0.  Read refuses a slot at or past it.

### [`CIndexedFile::miNumEmpties`]

How many of the slots are emptied and in the list to be used again.  Delete raises it, TakeEmpty lowers it, SetEmpties
sets it and ForgetEmpties sets it to 0.

### [`CIndexedFile::muiFirstEmpty`]

The slot emptied last, which the next write uses, or [`INDEXED_FILE_NOT_FOUND`] if there is none.

### [`CIndexedFile::mbEmptiesChanged`]

Whether miNumEmpties or muiFirstEmpty has changed since they were last saved.  TakeEmptiesChanged reads and clears it.

### [`CIndexedFile::muiFileNumber`]

Which file of its record size this is, 0 for the first, a part of its name.  Init sets it; GetFileNumber reads it.

### [`CIndexedFile::Init`]

Initialises the file: keeps its place, record size and number, initialises the durable file under the names given,
and counts its slots from its size.

- Returns: false if the durable file can't be initialised ([`CDurableFile::Init`]), or its size can't be read (the
  bracket isn't open) or isn't a whole number of slots.

### [`CIndexedFile::Kill`]

Kills the durable file and sets the count of slots to 0.

### [`CIndexedFile::CalculateNumDatas`]

Returns how many slots the file's size holds, read from the file, not from the count kept.

- Returns: -1 if the size can't be read or isn't a whole number of slots.

### [`CIndexedFile::IsFull`]

Whether the file holds 16,777,215 slots or more, none of them emptied, so [`CIndexedFiles::GetOrCreateFile`] starts
another.  Nothing stops a write past it.

### [`CIndexedFile::SetEmpties`]

Sets the list of emptied slots from what the list file says.  It reads the first of them to see that it is one.  A
store from before slots were used again may have anything there.

- `uiFirstEmpty`: the first emptied slot, or [`INDEXED_FILE_NOT_FOUND`] if there is none.
- Returns: false, with no slot to be used again, if the file can't have such a list.

### [`CIndexedFile::TakeEmptiesChanged`]

Whether the list of emptied slots has changed since the last call.  [`CIndexedFiles::WriteEmpties`] saves it if so.

### [`CIndexedFile::CanBeReplaced`]

Whether the file has no slots and wasn't used in this bracket, so that [`CIndexedFiles::ReplaceEmptyFile`] can give its
place in the list to another.  A file emptied in this bracket has its deletion in its log still.

### [`CIndexedFile::KeepsEmpties`]

Whether a slot has room for another's number: 4 bytes or more.

### [`CIndexedFile::TakeEmpty`]

Takes the first emptied slot out of the list and returns it, for a write to use.  If it doesn't look emptied
(ReadFirstEmpty) it logs an error and drops the list.

- Returns: [`INDEXED_FILE_NOT_FOUND`] if there is none.

### [`CIndexedFile::ReadFirstEmpty`]

Reads the number of the slot after the first emptied one into puiNext.  It checks that the first slot's next 60 bytes,
or as many as it has, are [`INDEX_FILE_EMPTY_CHAR`], and that the number agrees with how many there are.

- Returns: false if either is wrong or the slot can't be read.

### [`CIndexedFile::ForgetEmpties`]

Drops the list: the emptied slots are left as they are and never used again.

### [`CIndexedFile::ClearEmpties`]

Goes through the list and clears each emptied slot's bit in pab.

- Returns: false if a bit is clear already, which means that the slot is in the list twice, or a slot can't be read.

### [`CIndexedFile::AreAllEmpties`]

Whether every slot is in the list of emptied ones, found by going through it.  The count alone would be wrong if one
was deleted twice.

### [`CIndexedFile::DeleteFile`]

Has the file deleted when the bracket ends ([`CDurableFile::DeleteAtCommit`]) and sets the counts to 0.  A write
before then, or later, makes it again.

### [`CIndexedFile::Write`]

Writes records into slots.  The overloads differ in where:

- `Write(pvData)` writes one record in the slot emptied last (TakeEmpty), or in a new one at the end if there is none,
  and returns that slot, or [`INDEXED_FILE_WRITE_ERROR`] if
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

Empties the slot iIndex, or iCount slots from it, and puts them in the list to be used again.  It fills them with
[`INDEX_FILE_EMPTY_CHAR`] bytes, each with the number of the slot emptied before it at its start.  It writes as many
whole slots at a time as fit in 2 KB, or one if a slot is larger.  Slots past the end are left alone.  If every slot is
then an emptied one, the file is deleted (DeleteFile).

A slot mustn't be deleted twice.  That is found only when the count says that every slot is empty, or when the slot is
used a second time; the list is then dropped, and no slot in use is written over.

- Returns: true if the slots are emptied or all past the end; false if iCount is 0, there is no memory for a slot larger
  than 2 KB, a write fails, or, logged, a slot is found to have been deleted twice.

### [`CIndexedFile::GetFileIndex`]

Returns the file's place in its [`CIndexedFiles`]' list.

### [`CIndexedFile::IsFileIndex`]

Whether the file's place in its list is uiFileIndex.  [`CIndexedFiles::GetFile(uint32)`] checks with it that the
list's entry is the file asked for.

### [`CIndexedFile::DumpGetPrimaryFile`]

Returns the file the durable file's reads and writes go through, over the log
([`CDurableFile::DumpGetPrimaryFile`]).  Nothing calls it: Dump asks the durable file itself.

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

### [`CIndexedFile::NumEmpties`]

Returns how many slots are emptied and in the list to be used again.

### [`CIndexedFile::GetFirstEmpty`]

Returns the slot the next write uses, or [`INDEXED_FILE_NOT_FOUND`].

### [`CIndexedFile::GetUsedDataIndices`]

Adds a bit to pab for each slot, in order: set if it holds a record, clear if it is in the list of emptied ones or is
filled with [`INDEX_FILE_EMPTY_CHAR`] bytes.  A record whose bytes are all 0x55 reads as empty.  The tests use it.

- Returns: how many slots hold a record, or -1 if a slot can't be read, there is no memory to read it into, or it
  is in the list twice.

### [`CIndexedFile::GetFileSize`]

Returns the file's size in bytes, read from the durable file, or -1 outside the bracket.  The tests use it.

### [`CIndexedFile::Dump`]

Prints the file's place, names and durability, two counts of slots (the count kept, and the file's size in slots), how
many are emptied, and the first 80 bytes of each slot; then dumps the durable file.  It reads through the bracket's log,
so inside a bracket it shows what has been written and not what is on disk.  At a slot that can't be read it says so and
prints no more.
