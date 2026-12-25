## [`CDurableSet`]

The files in a durable bracket, and the marks that let a crash be recovered.  Each [`CDurableFileController`] holds
one and passes its Begin, End, Abort, Recover and Check on to it.  Between Begin and End, the durable files written or
read ([`CDurableFile`]) keep their changes in memory and join the set ([`CDurableFile::AddFile`]); End writes those
changes to each file's primary and then to its backup, and Abort throws them away.

End has three parts, which a caller can call by themselves so that other threads read the files during the second, the
only one that waits for the disk ([`CCodabase::EndBracketLocked`]):

- StartEnd finds the files that were changed.  From then on none can be changed, and all can be read.
- WriteFiles writes them.  It uses nothing that a read changes.
- FinishEnd drops the changes kept in memory, which the files now have, and closes the bracket.

WriteFiles writes in five steps, so that a crash at any point leaves marks on disk that say how far it got:

1. [`CDurableSet::MarkStart`] writes the start mark, a file listing each changed file's primary and backup paths and
   ending with a line "#End".
2. [`CDurableFile::WritePrimary`] writes each file's changes to its primary.
3. [`CDurableSet::MarkRewrite`] creates the rewrite mark, an empty file.
4. [`CDurableFile::WriteBackup`] writes the same changes to each file's backup.
5. [`CDurableSet::MarkFinish`] deletes the rewrite mark, then the start mark.

[`CDurableSet::Recover`] reads the marks a crash left.  With only the start mark, a primary may be half written, so it
copies each backup over its primary; with both, the primaries are whole, so it copies each primary over its backup.
Either way the files end up as they were before End or as End would have left them, and the marks are deleted.  The
files to copy are those the start mark lists, with those in the set ([`CDurableFileController::Recover`] can be given
them).  BaseLib's Codabase page says how the Codabase uses it.

The two mark files' paths come from the controller: by default Mark1.Write in its directory and Mark2.Rewrite in its
rewrite directory (or in its directory when it has none).  When syncing is on, the marks, the files Recover copies,
and their directories are written through to the disk (fsync) before the next step.

### [`CDurableSet::mapcFiles`]

The files in the bracket, each once and sorted by address.  Add adds one; End, when it succeeds, and Abort empty it.
It holds pointers to the files, which it doesn't own.

### [`CDurableSet::mapcChanged`]

The files that StartEnd found changed, which WriteFiles writes and the start mark lists.  It is a list of its own
because a file that is read during WriteFiles joins mapcFiles.  FinishEnd and Abort empty it.

### [`CDurableSet::mszMarkStart`]

The start mark's path, from Init.

### [`CDurableSet::mszMarkRewrite`]

The rewrite mark's path, from Init.

### [`CDurableSet::mbBegun`]

Whether the bracket is open.  Begin sets it; FinishEnd and Abort clear it.  HasBegun returns it, and each
durable file asks it through its controller ([`CDurableFile::IsBegun`]).

### [`CDurableSet::mbEnding`]

Whether the bracket is being written: StartEnd sets it, and FinishEnd and Abort clear it.  It stays set when WriteFiles
fails.

### [`CDurableSet::mbSync`]

Whether Mark, Unmark and CopyRecoveredFile write through to the disk.  Init sets it and SetSync changes it.  The
files' own commits ask their controller instead ([`CDurableFile::IsSync`]).

### [`CDurableSet::mbStopping`]

Whether WriteFiles is to stop part way.  StopEndAfter sets it; FinishEnd and Abort clear it.

### [`CDurableSet::muiStepsLeft`]

How many more steps WriteFiles takes before it stops.  StopEndAfter sets it and Step counts it down.  It is used only
while mbStopping is true.

### [`CDurableSet::Init`]

Initialises the set empty and closed, with syncing on, keeping the two marks' paths.

- Returns: false if the set doesn't have both paths (HasMarks).  It can't begin or recover then, but Kill is still
  called.

### [`CDurableSet::HasMarks`]

Whether the set has a path for each of its two marks.  A path that was given as NULL or empty, or that there was no
memory to copy, is empty.  Begin and Recover do nothing without both, since a commit without marks couldn't be
recovered.

### [`CDurableSet::Kill`]

Frees the list of files and the marks' paths.  It doesn't touch the files.

### [`CDurableSet::HasBegun`]

Whether the bracket is open.

### [`CDurableSet::IsEnding`]

Returns whether the bracket is being written, so that no file in it may be changed ([`CDurableFile::IsEnding`]).

### [`CDurableSet::SetSync`]

Sets whether the marks and recovered files are written through to the disk.  [`CDurableFileController::SetSync`]
calls it.

### [`CDurableSet::Recover`]

Finishes or undoes an End a crash interrupted, as the class section says, then deletes the marks (MarkFinish).  With
no marks, nothing was interrupted, and it checks that each file in the set matches its backup (CheckFilesIdentical,
logging a mismatch).

- Returns: false, logged, if the bracket is open, if the set has no paths for its marks, if a copy or a mark's deletion
  failed, or if only the rewrite mark exists; with no marks, whether every file matched.

### [`CDurableSet::Begin`]

Opens the bracket, unless it is open already, the set has no paths for its marks (HasMarks) or a mark exists: a mark
means an End was interrupted, and Recover must run first.

- Returns: whether the bracket opened.  Each refusal is logged.

### [`CDurableSet::End`]

Writes every file that was changed, then closes the bracket and empties the set: StartEnd, WriteFiles and FinishEnd,
with no reads meanwhile.

- Returns: false, logged, if the bracket isn't open.  A step that fails also returns false, leaving the bracket open,
  the files in the set and the marks on disk, for Recover.

### [`CDurableSet::StartEnd`]

Adds each file of the set that was changed ([`CDurableFile::HasChanges`]) to mapcChanged, makes it ready to be written
([`CDurableFile::PrepareToWrite`]) and marks the bracket as ending.

- `bKeepReading`: whether the files are to be read until FinishEnd.
- Returns: false, logged, if the bracket isn't open or is ending already, or if a file couldn't be made ready; false if
  there is no memory to list one.

### [`CDurableSet::WriteFiles`]

Writes the files StartEnd found, in the five steps the class section lists.  Each file is written even if one before it
failed; then it stops.  Other threads may read the files meanwhile, one at a time and not beside a StartEnd or a
FinishEnd: [`CCodabase`] keeps its store mutex for each read.

- Returns: false, logged, if a step failed or was stopped (StopEndAfter).  The marks are on the disk, for Recover, and
  the files still read as they were left.

### [`CDurableSet::FinishEnd`]

Drops the changes the files kept in memory, now that they are on the disk, and closes the bracket (Abort).  Only for a
WriteFiles that returned true.

### [`CDurableSet::Abort`]

Throws away every file's changes ([`CDurableFile::Abort`]), empties the set and closes the bracket.  The files are left
as they are on the disk: as they were at Begin, unless WriteFiles was called.  The marks aren't touched.

### [`CDurableSet::StopEndAfter`]

Makes the next End return false after uiSteps of its steps, leaving on the disk what a crash there would.  Only tests
of a crash use it: they abort the set and recover from the disk.

The steps are the start mark, each changed file's primary, the rewrite mark, each one's backup, and the deletion of each
of the two marks.  With as many steps as End has, or more, End isn't stopped.  Abort, or an End that succeeds, cancels
it.

### [`CDurableSet::Step`]

Counts one of WriteFiles' steps.  WriteFiles and MarkFinish call it before each.

- Returns: false if it is to stop here (StopEndAfter); always true otherwise.

### [`CDurableSet::Check`]

Checks that nothing needs recovering: with no marks, that each file in the set matches its backup
(CheckFilesIdentical); with a mark, it fails (CheckWriteStatus).

- `bThorough`: passed on to [`CDurableFile::CheckIdentical`], which doesn't use it.
- `bLogError`: whether to log what is wrong.
- Returns: whether nothing needs recovering.

### [`CDurableSet::Add`]

Adds a file to the set, where the sorted order puts it, unless it is there already.

- Returns: whether the set has the file; false, logged, if there is no memory to add it.  Its changes would be left out
  of the commit then, so the file isn't used ([`CDurableFile::OpenPrimaryFile`]).

### [`CDurableSet::Num`]

How many files are in the set.

### [`CDurableSet::Get`]

Returns the file at iIndex in the set, sorted by address.  It doesn't check iIndex.

### [`CDurableSet::MarkStart`]

Writes the start mark: for each durable file that was changed ([`CDurableFile::IsDurable`]), its primary's path on one
line and its backup's on the next, then "#End".  A file without a backup isn't listed.

- Returns: false, logged, if the mark couldn't be written, or there is no memory for the whole list, when no mark is
  made: a file it left out wouldn't be put right after a crash.

### [`CDurableSet::AddMarkLine`]

Appends szLine and a line end to the start mark's list.  MarkStart adds up what it returns, to know that the whole list
is there.

- Returns: how many characters the two are, whether or not there was memory to append them.

### [`CDurableSet::MarkRewrite`]

Creates the rewrite mark, empty.

- Returns: false, logged, if it couldn't be created.

### [`CDurableSet::MarkFinish`]

Deletes the rewrite mark and then the start mark.  In that order a crash between the two leaves the start mark alone,
which Recover takes as "copy the backups over the primaries", and the backups are already written; the other order
would leave the rewrite mark alone, which Recover refuses.

- Returns: false, logged, if a mark couldn't be deleted.

### [`CDurableSet::Mark`]

Creates the directory szMarkFile is in if it isn't there, then writes the mark: empty if pszContents is NULL,
otherwise pszContents' text, replacing the file and flushing it if syncing.  If syncing, it then syncs the mark's
directory, so that the new file's entry is on disk.

- Returns: false, logged, if the mark couldn't be written or its directory synced.

### [`CDurableSet::ReadMarkedFiles`]

Reads the start mark's lines into paszFiles, up to the "#End" line.  A mark without that line was cut short by a crash
while it was being written, before any primary was: its lines are left in paszFiles and pbComplete is false.  An empty
mark (one written before the list was added to it, or by hand) is complete and lists no files.

- `pbComplete`: set to whether the mark ends with "#End".
- Returns: false, logged, if the mark couldn't be read, if there is no memory for all of its lines, or if a complete
  mark has a primary without a backup (an odd number of lines).

### [`CDurableSet::CopyRecoveryFiles`]

Copies each file the start mark lists, and each durable file in the set the mark doesn't list, backup over primary if
bBackupToPrimary, primary over backup if not.  If the mark is incomplete, only the set's files are copied; that is
refused when copying primary over backup, since the rewrite mark can't exist without a complete start mark.

- Returns: false, logged, at the first file that couldn't be copied, or if the mark couldn't be read or there is no
  memory to list the set's files.  The marks are left then, for a later Recover.

### [`CDurableSet::ContainsPair`]

Whether paszFiles, read as pairs of a primary and a backup, has szPrimary as a primary, compared with case.

### [`CDurableSet::GetMarks`]

Sets whether the start mark and the rewrite mark exist.

### [`CDurableSet::CopyRecoveredFile`]

Copies szSource over szDest and compares the two, or, if szSource doesn't exist, deletes szDest: a file missing on
one side was deleted, or never made, in the commit.  If syncing, it then syncs szDest and its directory.

- Returns: false, logged, if the copy, the compare, the deletion or a sync failed.

### [`CDurableSet::Unmark`]

Deletes a mark and, if syncing, syncs its directory.

- Returns: false, logged, if it couldn't.

### [`CDurableSet::CheckFilesIdentical`]

Whether each file in the set matches its backup ([`CDurableFile::CheckIdentical`]), stopping at the first that
doesn't.  A file that isn't durable has no backup and is passed over.

### [`CDurableSet::CheckWriteStatus`]

Whether no mark exists.  With the marks given, it judges those; with bLogError only, it looks for them on disk
(GetMarks).  For each case with a mark it logs, if bLogError, what that case means: only the start mark, the primaries
weren't all written; both, the backups weren't; only the rewrite mark, a rewrite without a write.  Its last line,
returning true, is never reached.
