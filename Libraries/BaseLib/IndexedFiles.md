## [`CIndexedFiles`]

The files of fixed-size slots that a store's records or tree nodes are kept in.  It holds a list of
[`CIndexedFile`]s, generally one for each record size, and finds the file for a record by its size: a record of 24
bytes goes in the 24-byte file, so no slot is ever too small or too large.  A record is then named by a
[`CFileDataIndex`]: the file's place in the list and the slot in that file.

Two classes keep one, each with its own names:

| Owner | Data files | List file |
|---|---|---|
| [`CIndexedFilesEvicting`] (a store's records, for [`CIndexedData`]) | `<size>_<number>.DAT` | `Files.IDX` |
| [`CIndexTreeFile`] (an index tree's nodes) | `<size>_<number>.IDAT` | `Index.IDX` |

All of them are in the owner's subdirectory of the durable file controller's directories, and each has a backup copy
under the same name with a `_` in front.

The list file has an entry of 24 bytes for each data file, in list order.  Every build writes the same bytes, in the
byte order of the machine, so a list written by one build reads in any other:

| Bytes | Holds |
|---|---|
| 4 | The file's place in the list, from 0 |
| 4 | The slot emptied last, and 1 more: 0 if there is none to use again |
| 8 | The size of its records, less than 2 to the power 32 |
| 4 | Its number: how many files of the same record size are before it in the list |
| 4 | How many slots are emptied and to be used again |

Everything that touches a file needs the controller's bracket open ([`CDurableFileController::Begin`]), and
ReadIndexedFileDescriptors says so; Kill needs it closed.

Emptied slots are used again ([`CIndexedFile`] has the list of them), and a file with nothing in it is deleted.  Its
place in the list then goes to the next record size that has no file, from the next bracket on.  So files whose
records keep changing size level off.  Nothing compacts a file: one with a single record left keeps its length.

The two fields for emptied slots were padding, written as 0, before slots were used again.  A list from then has
nothing to use again, and an older build reads a newer list and leaves the emptied slots alone.

### [`CIndexedFiles::mpcDurableFileControl`]

The durable file controller whose directories and bracket the files use.  Init sets it; Kill and
ReadIndexedFileDescriptors check its bracket, and each file is initialised with it.

### [`CIndexedFiles::mcFiles`]

The data files, in the order of their places: the file at position n has place n, which GetFile(uint32) relies on.
ReadIndexedFileDescriptors fills it from the list file and GetOrCreateFile adds to it.

### [`CIndexedFiles::mszDataExtension`]

The data files' extension, `DAT` or `IDAT`.  Init sets it; DataFilename reads it.

### [`CIndexedFiles::mszSubDirectory`]

The directory, inside the controller's, that the files go in; empty for none.  Init sets it; DataFilename reads it.

### [`CIndexedFiles::mcFileDescriptors`]

The list file: what data files there are.  Init names it; ReadIndexedFileDescriptors reads it (or makes it, empty),
and WriteIndexedFileDescriptors writes it.

### [`CIndexedFiles::Init`]

Initialises the files empty, keeps the controller, subdirectory and extension, and names the list file
(szDescriptorName, with szDescriptorRewrite as its backup's name).  It reads nothing: ReadIndexedFileDescriptors does.

- Returns: false, logged, if there is no memory for the whole of a name.  Kill is still called.

### [`CIndexedFiles::Kill`]

Kills every data file and the list file, and frees the names.  It writes nothing.

- Returns: false, killing nothing, if the controller's bracket is open: End must come first.

### [`CIndexedFiles::ReadIndexedFileDescriptors`]

Reads the list file and initialises a [`CIndexedFile`] for each data file it names.  An empty or missing list file is
created, and there are no data files.  The owner calls it once, after Init: [`CIndexedFilesEvicting::Init`] and
[`CIndexTreeFile`]'s Init.

It checks the whole list first (ValidateIndexedFileDescriptors), and initialises no file from one that makes no sense.
A 32 bit build and the HCP65 once wrote entries of 12 bytes.  A list of those is refused: read as entries of 24, either
its size is wrong or its first entry's record size is.

A file whose entry has emptied slots that it can't have ([`CIndexedFile::SetEmpties`]) is logged and only grows from
then on.  Its records are read as before.

- Returns: false, logging an error, if the bracket isn't open, the list file's size isn't a whole number of entries,
  it can't be read or its entries are wrong, a data file's name is too long, a data file isn't a whole number of its
  records long, or there is no memory for them.  False, logging nothing, if files are already listed.

### [`CIndexedFiles::ValidateIndexedFileDescriptors`]

Checks that the entries read from the list file are as WriteIndexedFileDescriptors writes them: each entry's place is
where it is, its record size isn't 0 and fits in 32 bits, and its number is how many files of its record size are
before it.  It doesn't look at the emptied slots, which each file checks.

- Returns: false, logging the first entry that is wrong and why.

### [`CIndexedFiles::WriteIndexedFileDescriptors`]

Writes the list of data files over the list file, from its start.  GetOrCreateFile calls it when it adds a file, and
ReplaceEmptyFile when it replaces one.

- Returns: false if the write fails.

### [`CIndexedFiles::WriteEmpties`]

Writes one file's entry in the list file if its emptied slots have changed.  WriteNew and Delete call it.

- Returns: false if the write fails.

### [`CIndexedFiles::FillDescriptor`]

Sets every field of a list file entry from a data file.

### [`CIndexedFiles::DataFilename`]

The form with two names writes the path of the data file for records of uiDataSize bytes numbered uiFileNum into
szFile1, as `<subdirectory>/<size>_<number>.<extension>`, and the backup's, the same name with a `_` in front, into
szFile2.  Each has room for [`MAX_DIRECTORY_LENGTH`] characters.  It allocates nothing, so ReplaceEmptyFile can always
name a file as it was named before.

- Returns: false, logged and writing neither, if the backup's path is [`MAX_DIRECTORY_LENGTH`] characters or longer.

The form with one name writes one of those paths into szFile, from the two numbers as text.  It doesn't check that there
is room: the other form has.

- `szBefore`: what goes before the file's name, "" or "_".

### [`CIndexedFiles::GetOrCreateFile`]

Returns the first file for records of uiDataSize bytes that isn't full ([`CIndexedFile::IsFull`]).  If there is no file
of that size, it gives the size the place of a file with nothing in it (ReplaceEmptyFile).  If there is no such place,
or the size's files are all full, it adds a file, numbered by how many full files of that size there are, initialises
it and writes the list file.

- Returns: NULL, logging an error, if the durable file controller isn't begun, when nothing could be written to the
  file, or if uiDataSize doesn't fit in 32 bits, which a record's descriptor couldn't hold.  NULL if the new file
  couldn't be named, added, initialised or listed; it isn't kept then.

### [`CIndexedFiles::ReplaceEmptyFile`]

Initialises the first file that has nothing in it ([`CIndexedFile::CanBeReplaced`]) as the file for records of
uiDataSize bytes, at the same place in the list, and writes the list file.  A size that has more than one file keeps
them all, as their numbers must go by their order.

- Returns: NULL if there is no such file, or the new one couldn't be named, initialised or listed.  The empty file
  keeps its place then.

### [`CIndexedFiles::GetFile`]

Finds a data file.  `GetFile(uiDataSize, uiFileNum)` finds it by its record size and number; `GetFile(uiFileIndex)`
by its place in the list, the file a [`CFileDataIndex`] names.

- Returns: NULL if there is no such file.

### [`CIndexedFiles::GetFiles`]

Adds every data file to pac, in list order.  [`CIndexTreeFile::GetFiles`] passes it on for the tests.

### [`CIndexedFiles::GetFileDataSize`]

Returns the record size of the file at place uiFileIndex, or 0 if there is no such file.  The tests use it.

### [`CIndexedFiles::NumDatas`]

How many slots the data files hold, emptied ones included ([`CIndexedFile::NumDatas`]): in every file, or in the
files for records of iDataSize bytes.

### [`CIndexedFiles::NumFiles`]

How many data files there are: all of them, or those for records of iDataSize bytes.

### [`CIndexedFiles::Read`]

Reads the record pcDataIndex names into pvData, which must hold its file's record size.

- Returns: false if there is no such file or the slot can't be read.

### [`CIndexedFiles::ReadPart`]

Reads the first uiMaxSize bytes of the record pcDataIndex names into pvData ([`CIndexedFile::ReadPart`]), or all of
it if uiMaxSize is 0 or at least its size.  [`CIndexedFilesEvicting::GetData`] calls it for a record it can't cache
when the caller has room for less than the whole record.

- Returns: false if there is no such file or the slot can't be read.

### [`CIndexedFiles::Delete`]

Empties the slot pcDataIndex names ([`CIndexedFile::Delete`]), for another record to use, and saves that in the list
file (WriteEmpties).

- Returns: false if there is no such file or the slot can't be written.

### [`CIndexedFiles::WriteNew`]

Writes a record of uiDataSize bytes into an emptied slot of a file for its size, or a new one at its end if there is
none, making the file if there is none (GetOrCreateFile).

- Returns: where it was written, or a [`CFileDataIndex`] with no file if uiDataSize is 0 or the write failed.

### [`CIndexedFiles::WriteExisting`]

Writes a record over the slot pcDataIndex names.

- Returns: false if there is no such file or the write fails, and logs an error if uiDataSize isn't the file's record
  size.

### [`CIndexedFiles::IsDurable`]

Whether the controller keeps backup copies ([`CDurableFileController::IsDurable`]).  Nothing calls it.

### [`CIndexedFiles::Dump`]

Dumps every data file ([`CIndexedFile::Dump`]).  Nothing calls it.
