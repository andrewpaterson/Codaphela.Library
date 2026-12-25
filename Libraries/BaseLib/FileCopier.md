## [`CFileCopier`]

Copies one file's bytes to another, a megabyte at a time.  The files are [`CAbstractFile`]s, so either can be on
disk, in memory or inside a pack file.  [`CFileUtil::Copy`] copies a disk file with it, [`CPackFiles::AddFile`]
copies a file into a pack file with it, and unpacking copies each file out.

It has no fields and needs no Init or Kill: declare one and call Copy.

### [`CFileCopier::Copy`]

Copies all of pcSource into pcDest.  It opens pcSource for reading, takes its length as it is then, and allocates a
buffer of that length or of [`FILE_COPIER_BLOCK_SIZE`] (a megabyte), whichever is less.  Only then does it open pcDest
for writing, which empties it, so pcDest ends up with exactly pcSource's bytes, and is left as it was if there is no
memory for the buffer.  It reads and writes a buffer at a time until that many bytes are copied.

Neither file may be open when it is called.  It closes both when it is done, and each file that is marked to be
freed ([`CAbstractFile::mbBasicFileMustFree`], which [`DiskFile`], [`MemoryFile`] and their like set) is killed and
freed, as [`CFileBasic::Kill`] does it.  A file that isn't marked is left closed and not killed: its owner kills it.

A NULL pcSource or pcDest, as [`DiskFile`] gives when there is no memory, is a file that couldn't be opened: the other
is killed as above.

- `pcSource`: the file to read, closed.
- `pcDest`: the file to write, closed; what it held is replaced.
- `pbReplaced`: gets whether pcDest was opened, which emptied it.  When a copy fails with it false, pcDest still holds
  what it held; with it true, pcDest holds part of a copy.  [`CFileUtil::Copy`] deletes the destination only then.
- Returns: false if a file is NULL or couldn't be opened, there was no memory for the buffer, a read or a write failed,
  or pcDest couldn't be closed.
  An empty source is copied as an empty file and returns true.
