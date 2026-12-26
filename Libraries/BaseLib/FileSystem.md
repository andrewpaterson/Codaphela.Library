## [`CFileSystem`]

The files under a folder on disk, read once into a tree of names.  Init lists every file under the folder, in its
subfolders too, and adds each to a [`CFilenames`] tree under its path relative to the folder, written with '/'
between the names on every platform.  Each file's node holds a [`CFileNodeSystemFile`] with the file's path on disk,
the folder's full path then the file's.  The folder isn't read again: files made or deleted on disk afterwards aren't
seen, and a folder with no files under it isn't in the tree.

[`CFiles`] is what keeps one, for the folder it reads files from ([`CFiles::Init`]): it finds the pack files in it
with GetFiles, opens a file named by its path with GetFileNode ([`CFiles::GetSystemFile`]), and walks the files with
StartIteration and Iterate ([`CFiles::IterateOnFileSystem`]).

Names are found as [`CFilenames`] finds them: compared exactly, case included, even on Windows, where the disk's names
aren't.  Hidden files are left out: dot files on Linux, files with the hidden attribute on Windows
([`CFileUtil::FindAllFiles`]).

### [`CFileSystem::mcNames`]

The tree of the files' names, each file holding its path on disk.  Init fills it (ReadDirectory) and Kill frees it.
GetFilename, GetFileNode and the iteration read it.

### [`CFileSystem::mszDirectory`]

The folder Init was given, made a full path ([`CFileUtil::FullPath`]).  ReadDirectory lists the files under it, and
GetFullDirectoryName returns it.

### [`CFileSystem::Init`]

Initialises the tree empty, keeps the folder's full path, and reads the names of the files under it (ReadDirectory).
A folder that isn't there gives an empty tree, and isn't an error.

- `szDirectory`: the folder, relative to the working directory or full.
- Returns: false if the folder is there and can't be listed, or there is no memory for its files.  The tree is then empty,
  and Kill is still owed.

### [`CFileSystem::Kill`]

Frees the folder's path and the tree.

### [`CFileSystem::GetFilename`]

Finds the file szFilename names, a path relative to the folder, and returns its path on disk.  Only the tests call it.

- Returns: the file's path on disk; NULL if nothing has the name or a folder has it.

### [`CFileSystem::GetFileNode`]

Finds the file at the end of the path szName, or the file the path goes on past ([`CFilenames::GetNearestFile`]).  In
the second case it appends the rest of the path, after the file's name, to pszRemainingName.
[`CFiles::GetSystemFile`] takes the file only when nothing remains.

- Returns: what the file's node holds; NULL if a name on the way isn't there, or if the path ends at a folder.

### [`CFileSystem::GetFullDirectoryName`]

Returns the folder's full path.  [`CFiles`] cuts it off the front of a pack file's path to name the pack file.

### [`CFileSystem::GetFiles`]

Adds the files' nodes to pcSystemFiles, in the order Iterate gives them, without emptying it first.  The overload with
szExtension adds only the files whose name has that extension ([`CFileUtil::IsExtension`]): "rar", not ".rar", case
included.  [`CFiles::AddPackFiles`] calls it with the pack files' extension; only the tests call the overload without
one.

- `pcSystemFiles`: an initialised array the nodes are added to.
- `szExtension`: the extension to keep, without its '.'.

### [`CFileSystem::StartIteration`]

Initialises psIter, starts it at the root and returns the first file (Iterate).  It initialises the iterator itself,
so the caller doesn't; StopIteration frees it.

- Returns: the first file's node; NULL if there are no files.

### [`CFileSystem::Iterate`]

Moves psIter on to the next file and returns it.  The walk is depth first: a directory's children in the order they
were added, going down into each directory as it comes to it, so its files come before the next child's.  Only files
are returned, never directories.  The iterator keeps a stack of the directories it is in, each with the
child it is at ([`SFileSystemIteratorPosition`]): Iterate moves the top one on, pushes a directory it comes to, and
pops one it has finished.  It calls itself after each push and pop, so one call goes as deep as the directories it
enters and leaves.

- Returns: the next file's node; NULL once every file has been returned, and at every call after.

### [`CFileSystem::StopIteration`]

Frees psIter ([`CFileSystemIterator::Kill`]).

### [`CFileSystem::ReadDirectory`]

Lists every file under the folder, subfolders included and hidden files left out, and adds each to the tree under its
path relative to the folder ([`CFileUtil::MakeNameFromDirectory`]), setting its node's path on disk
([`CFileNodeSystemFile::SetFullName`]).  Init calls it.

- Returns: false, with the tree emptied, if the folder is there and can't be listed or there is no memory for its files.
