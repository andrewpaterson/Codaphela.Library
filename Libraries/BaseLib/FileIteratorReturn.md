## [`CFileIteratorReturn`]

One file a CFileIterator gives back: its path, its node and its rank.  [`CFiles::StartIteration`] and
[`CFiles::Iterate`] return a pointer to the iterator's own one ([`CFileIterator::mcCurrent`]), set again at each step,
so what it holds lasts only until the next Iterate.

The path is relative to the directory [`CFiles`] was given, with a '/' between names, whether the file is on disk or
in a pack file: Moose.txt in the pack file Sounds/Cheese.PAK is "Sounds/Cheese/Moose.txt".  The same path can come
back more than once, from the disk and from several pack files.  The rank tells those copies apart: a file on disk has
[`FILE_SYSTEM_RANK`] (8192), and a file in a pack file has its pack's rank, the number of '/' in the pack's path
([`CPackFileOffset::muiFileRank`]), so a file in Sounds/Cheese.PAK ranks 1 and one in Sounds.PAK ranks 0.
[`CFiles::GetFilenames`] keeps the highest rank each path has.

### [`CFileIteratorReturn::meType`]

Where the file is: [`FIRT_FileSystem`] for a file on disk, [`FIRT_PackFiles`] for one in a pack file, and
[`FIRT_Unknown`] after Init(void) or Kill.  Init sets it and GetType returns it.

### [`CFileIteratorReturn::mszFullName`]

The file's path.  Init sets it from the names of the node and the directories above it within its own tree (the
directory's, or the pack file's); for a file in a pack file, [`CFileIterator::SetCurrent`] then puts the pack's path
and a '/' in front (InsertInName).

### [`CFileIteratorReturn::mpsNode`]

The file's node in its tree: a [`CSystemFileNode`] for a file on disk, a [`CFileNodePackFileNode`] for one in a pack
file.  Init sets it; Kill leaves it as it was.

### [`CFileIteratorReturn::muiFileRank`]

Which copy of a path this is: the number of '/' in its pack file's path, or [`FILE_SYSTEM_RANK`] for a file on disk.
Init(void) sets it to the largest uint32 (it assigns -1).

### [`CFileIteratorReturn::Init`]

Initialises the return.  Init(void) makes it empty: no type, an empty path, no node and the largest rank.  Init with
a node makes it the file pcNode is, setting its path from the node's names ([`CBaseFileNode::GetFullName`]).

- `eType`: [`FIRT_FileSystem`] or [`FIRT_PackFiles`].
- `pcNode`: the file's node; it must not be NULL.
- `uiFileRank`: the file's rank.

### [`CFileIteratorReturn::Kill`]

Frees the path and sets the type back to [`FIRT_Unknown`].

### [`CFileIteratorReturn::InsertInName`]

Inserts szText into the path before the character at iIndex.  [`CFileIterator::SetCurrent`] calls it twice, with 0,
to put a pack's path and a '/' in front of the path within the pack.

### [`CFileIteratorReturn::GetType`]

Returns where the file is ([`CFileIteratorReturn::meType`]).

### [`CFileIteratorReturn::GetFullName`]

Returns the file's path.  It is the return's own text, changed when the iterator moves on.

### [`CFileIteratorReturn::GetNode`]

Returns the file's node in its tree.  Nothing calls it.

### [`CFileIteratorReturn::GetFileRank`]

Returns the file's rank.
