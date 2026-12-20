## [`CFileIterator`]

This iterator gives back every file, including duplicates.  It is where a walk of a [`CFiles`]' files has got to,
and CFiles does the walking: [`CFiles::StartIteration`] Inits it and returns the first file, [`CFiles::Iterate`] each
next one, and [`CFiles::StopIteration`] Kills it.  A caller only declares one and reads what it gives back
([`CFileIteratorReturn`]).

The walk goes through the pack files first, in CFiles' order (the longest pack path first), each one's files in its
own order, and then the files on disk under the directory, leaving out the pack files themselves.  A path that is in
two pack files, or in a pack file and on disk, comes back once from each; the rank says which copy it is.

CFiles stops a pack file's walk, or the directory's, when it runs out.  Kill doesn't, so stopping before Iterate has
returned NULL leaves the inner walk then going ([`CFileIterator::mcPackFileIterator`] or
[`CFileIterator::mcFileSystemIterator`]) unfreed.

### [`CFileIterator::muiPackFileIndex`]

The index, in CFiles' list of pack files, of the pack file being walked.  Init sets it to the largest uint32 (it
assigns -1), so that [`CFiles::IterateInPackFiles`] makes it 0 when it moves on to the first.

### [`CFileIterator::mcPackFileIterator`]

The walk within the pack file being walked, which [`CPackFiles::StartIteration`] starts and
[`CPackFiles::StopIteration`] stops.

### [`CFileIterator::mcFileSystemIterator`]

The walk of the files on disk, which [`CFileSystem::StartIteration`] starts and [`CFileSystem::StopIteration`] stops.

### [`CFileIterator::mbMoveOn`]

Whether the next step starts a new source: the next pack file, or the files on disk after the last pack file.  Init
sets it.  [`CFiles::IterateInPackFiles`] clears it when it starts a pack file and sets it when one runs out, and
[`CFiles::IterateOnFileSystem`] clears it when it starts the files on disk.

### [`CFileIterator::mbFileSystem`]

Whether the walk has reached the files on disk.  Init clears it; [`CFiles::StartIteration`] sets it when there are no
pack files, and [`CFiles::IterateInPackFiles`] after the last one.  [`CFiles::Iterate`] reads it to choose where to
look next.

### [`CFileIterator::mcCurrent`]

The file the walk gave back last.  SetCurrent sets it, and CFiles' StartIteration and Iterate return a pointer to it.

### [`CFileIterator::mbHasCurrent`]

Whether mcCurrent holds a file: SetCurrent with a file sets it, and SetCurrent(void), at the end of the walk, clears
it.  GetCurrent reads it.  Init doesn't set it, so GetCurrent before the walk's first step reads a flag nothing has
set.

### [`CFileIterator::Init`]

Initialises the walk to start at the first pack file: the pack index before the first, moving on, not yet on disk,
and an empty current file.  [`CFiles::StartIteration`] calls it.

### [`CFileIterator::Kill`]

Frees the current file's path.  [`CFiles::StopIteration`] calls it.

### [`CFileIterator::GetCurrent`]

Returns the file the walk gave back last.

- Returns: mcCurrent, or NULL once the walk has ended.

### [`CFileIterator::SetCurrent`]

Sets the file the walk gives back.  With a file, it frees the current one's path and makes it the file pcNode is,
then puts szOffset and a '/' in front of its path when szOffset isn't NULL.  [`CFiles::IterateInPackFiles`] gives a
pack file's rank and path; [`CFiles::IterateFileSystemNode`] gives [`FILE_SYSTEM_RANK`] and NULL.  Without
arguments, it marks the walk as having no file; CFiles calls it when the files on disk run out.

- `eType`: [`FIRT_PackFiles`] or [`FIRT_FileSystem`].
- `pcNode`: the file's node in its pack file's or the directory's tree.
- `iFileRank`: the file's rank, kept as a uint32.
- `szOffset`: the pack file's path, or NULL for a file on disk.
- Returns: mcCurrent with a file; NULL without arguments.
