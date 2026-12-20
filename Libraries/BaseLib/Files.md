## [`CFiles`]

A directory's files and the files in its pack files, found by one path.  Init reads the names of the files under a
directory on disk ([`CFileSystem`]) and opens every file with the pack extension it is given as a pack file
([`CPackFileOffset`]).  A file is then named by its path relative to the directory, with '/' between names, whether it
is on disk or in a pack file: the file Moose.txt in Sounds/Cheese.PAK is "Sounds/Cheese/Moose.txt", as if the pack
file were a directory named Sounds/Cheese.  So data can be shipped in pack files and a loose file on disk can stand
in for one of them.

[`CFiles::GetFile`] looks on disk first, then in the pack files in their order: the longest pack path first, and
those of one length alphabetically, case ignored ([`ComparePackFileOffset`]).  Paths are compared with case, on disk
as in the pack files and in the pack paths a name must start with.

The walk ([`CFiles::StartIteration`], [`CFiles::Iterate`], [`CFiles::StopIteration`], with a [`CFileIterator`]) gives
back every copy of every file, the pack files' first; [`CFiles::GetFilenames`] counts the copies of each path.

Only TestBaseLib's TestFiles.cpp uses a CFiles.  [`CObjectsSource`] declares one, which it never initialises or uses.

### [`CFiles::mcFileSystem`]

The names of the files under the directory, read by Init.  GetSystemFile finds a file on disk in it, and the walk
walks it.

### [`CFiles::mcPackFilesArray`]

The pack files, sorted by [`ComparePackFileOffset`] once they are all added.  The array is of the CPackFileOffsets
themselves, so they move when it grows; [`CFiles::IterateInPackFiles`] calls [`CPackFiles::FixParents`] before
walking one for that reason ([`CFilenames`] says why).

### [`CFiles::mszPackFilesExtension`]

The extension that makes a file a pack file, without its '.', compared with case: "PAK" doesn't match "pak".  Init
sets it; AddPackFiles finds the pack files by it, and the walk of the files on disk leaves out the files that have it.

### [`CFiles::Init`]

Initialises the files: keeps the pack extension, reads the names of the files under szDirectory
([`CFileSystem::Init`]), and opens each pack file among them (AddPackFiles).

- `szPackFilesExtension`: the pack files' extension, without its '.'.
- Returns: false if a pack file couldn't be read.  The pack files added before it stay, and Kill frees them.

### [`CFiles::Kill`]

Closes and frees every pack file, and frees the extension and the names of the files on disk.

### [`CFiles::GetNumPackFiles`]

How many pack files Init found and opened.

### [`CFiles::GetFile`]

Finds the file a path names: on disk (GetSystemFile), and if it isn't there, in the pack files (GetPackFile).

- Returns: a new file, not yet open, or NULL if no file has that path.  It is freed by the [`CFileBasic`] it is
  given to, when that is Killed (mbBasicFileMustFree); a file from a pack file reads through this CFiles' pack file,
  so it mustn't outlive it.

### [`CFiles::StartIteration`]

Initialises pcIter and returns the first file: from the first pack file, or from the disk if there are no pack
files.

- Returns: the iterator's file ([`CFileIterator::mcCurrent`]), or NULL if there are no files.

### [`CFiles::Iterate`]

Returns the next file: from the pack files until the last has run out, then from the disk.

- Returns: the iterator's file, set again for this one, or NULL at the end.

### [`CFiles::StopIteration`]

Frees pcIter ([`CFileIterator::Kill`]).  A walk stopped before Iterate returned NULL leaves the pack file's or the
disk's walk then going unfreed.

### [`CFiles::GetFilenames`]

Walks every file and puts each path in cFilenames, counting its copies.  The value kept for a path holds the
highest rank among its copies in its top 16 bits and the number of copies in its low 16 bits: a file on disk and in
two pack files is ([`FILE_SYSTEM_RANK`] << 16) + 3.  A path cFilenames already holds is added to, not replaced.

- `cFilenames`: an initialised map, from path to rank and count.

### [`CFiles::GetPackFiles`]

Returns the pack file at iIndex in the sorted order.  It doesn't check iIndex: it must be less than GetNumPackFiles.

### [`CFiles::GetSystemFile`]

Finds the file a path names on disk ([`CFileSystem::GetFileNode`]).

- Returns: a new [`CDiskFile`] on it ([`DiskFile`]), or NULL if the path doesn't name a file, or goes on past one.

### [`CFiles::GetPackFile`]

Finds a file in the pack files.  With a path only, it tries, in order, each pack file whose path szFullName starts
with, and returns the first that has the file.  With a pack file too, it looks for the rest of the path, after the
pack file's path and one more character (the '/'), in that pack file alone.

The first doesn't check that a '/' follows the pack file's path: "Sounds/CheeseCake.txt" starts with
"Sounds/Cheese", so Sounds/Cheese.PAK is asked for "ake.txt".

- Returns: a new [`CPackFile`] on the file ([`PackFile`]), or NULL.

### [`CFiles::AddPackFile`]

Adds a pack file on disk to the pack files: its path is its full name less the directory's and the extension, with
'\\' made '/', and its rank the number of '/' in that path.  It constructs the new element in place (CPostMalloc),
since the array's new elements are raw memory, then Inits it ([`CPackFileOffset::Init`]).

- Returns: false if the pack file couldn't be read.  Its element stays in the array.

### [`CFiles::AddPackFiles`]

Initialises the pack files' array, then adds every file under the directory with the pack extension
([`CFileSystem::GetFiles`]) and sorts them.

- Returns: false at the first pack file that couldn't be read, leaving the array unsorted.

### [`CFiles::IterateOnFileSystem`]

Steps the walk of the files on disk: it starts it if the iterator is moving on (mbMoveOn), or takes the next file,
and hands it to IterateFileSystemNode.

### [`CFiles::IterateInPackFiles`]

Steps the walk of the pack files.  With the iterator only: if it is moving on, it starts the next pack file's walk
(after [`CPackFiles::FixParents`]), or once past the last pack file starts the files on disk; otherwise it takes the
next file of the pack file being walked.  With a node and a pack file too: it gives the node back with the pack
file's rank and path ([`CFileIterator::SetCurrent`]), or if the node is NULL, stops that pack file's walk and moves
on.

### [`CFiles::IterateFileSystemNode`]

Gives back a file on disk with [`FILE_SYSTEM_RANK`], or steps on past it if it has the pack extension.  When the
node is NULL it stops the walk of the disk and marks the iterator as having no file.

- Returns: the iterator's file, or NULL at the end.
