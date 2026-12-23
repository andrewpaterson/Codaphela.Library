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
under the same name with a `_` in front.  The list file holds, for each data file in list order, its place in the
list, its record size and its number.  It is written as the raw structs, so the record size's width and the struct's
padding follow the build: a list written by a 64-bit build doesn't read in a 32-bit one.

Everything that touches a file needs the controller's bracket open ([`CDurableFileController::Begin`]), and
ReadIndexedFileDescriptors says so; Kill needs it closed.  A record is never moved into a slot another record left:
WriteNew always adds a slot at the end of its file, and Delete only fills a slot with
[`INDEX_FILE_EMPTY_CHAR`] bytes.  So the files only grow, and nothing compacts them.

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

### [`CIndexedFiles::Kill`]

Kills every data file and the list file, and frees the names.  It writes nothing.

- Returns: false, killing nothing, if the controller's bracket is open: End must come first.

### [`CIndexedFiles::ReadIndexedFileDescriptors`]

Reads the list file and initialises a [`CIndexedFile`] for each data file it names.  An empty or missing list file is
created, and there are no data files.  The owner calls it once, after Init: [`CIndexedFilesEvicting::Init`] and
[`CIndexTreeFile`]'s Init.

- Returns: false if the bracket isn't open, files are already listed, the list file's size isn't a whole number of
  entries or it can't be read, or a data file's name is too long.  It doesn't check whether each data file's own
  Init succeeded.

### [`CIndexedFiles::WriteIndexedFileDescriptors`]

Writes the list of data files over the list file, from its start, the structs' padding zeroed so that the same files
always give the same bytes.  GetOrCreateFile calls it when it adds a file.

- Returns: false if the write fails.

### [`CIndexedFiles::DataFilename`]

Writes the path of the data file for records of uiDataSize bytes numbered uiFileNum into szFile1, as
`<subdirectory>/<size>_<number>.<extension>`, and the backup's, the same name with a `_` in front, into szFile2.

- Returns: false, writing neither, if the backup's path is [`MAX_DIRECTORY_LENGTH`] characters or longer.

### [`CIndexedFiles::GetOrCreateFile`]

Returns the first file for records of uiDataSize bytes that isn't full ([`CIndexedFile::IsFull`]).  If there is none,
it adds one, numbered by how many full files of that size there are, initialises it and writes the list file.

- Returns: NULL if the durable file controller isn't begun, when nothing could be written to the file, or if the new
  file couldn't be added, initialised or listed.  A file whose Init failed is left in the list all the same.

### [`CIndexedFiles::GetFile`]

Finds a data file.  `GetFile(uiDataSize, uiFileNum)` finds it by its record size and number; `GetFile(uiFileIndex)`
by its place in the list, the file a [`CFileDataIndex`] names.

- Returns: NULL if there is no such file.

### [`CIndexedFiles::GetUniqueFileNumber`]

Returns the number of the one file for records of uiDataSize bytes.  Its comment says it is for the tests, but
nothing calls it.

- Returns: [`INDEXED_FILE_NOT_FOUND`] if there is no such file or more than one.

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

Empties the slot pcDataIndex names ([`CIndexedFile::Delete`]).

- Returns: false if there is no such file or the slot can't be written.

### [`CIndexedFiles::WriteNew`]

Writes a record of uiDataSize bytes into a new slot at the end of a file for its size, making the file if there is
none (GetOrCreateFile).

- Returns: where it was written, or a [`CFileDataIndex`] with no file if uiDataSize is 0 or the write failed.

### [`CIndexedFiles::WriteExisting`]

Writes a record over the slot pcDataIndex names.

- Returns: false if there is no such file or the write fails, and logs an error if uiDataSize isn't the file's record
  size.

### [`CIndexedFiles::IsDurable`]

Whether the controller keeps backup copies ([`CDurableFileController::IsDurable`]).  Nothing calls it.

### [`CIndexedFiles::Dump`]

Dumps every data file ([`CIndexedFile::Dump`]).  Nothing calls it.
