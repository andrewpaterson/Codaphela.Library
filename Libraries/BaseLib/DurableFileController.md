## [`CDurableFileController`]

The durable files of a directory, changed together at End or not at all.  What is written to its files
([`CDurableFile`]) between Begin and End, a durable bracket, reaches the disk at End, all of it or none of it, and
Recover finishes or undoes an End that a crash interrupted.  It is the Codabase's storage: [`CCodabase`] has one for
its records, index and names, and [`CSequence`] has one for its next index.

The controller itself is thin.  It keeps the two directories, whether there is a backup and whether to sync, and
hands everything else to the [`CDurableSet`] it holds, which has the bracket, the list of files and the marks.  A
durable file is initialised with the controller ([`CDurableFile::Init`]): it takes its directories from it, asks it
whether the bracket is open, and adds itself to it the first time it is used in a bracket.

How it is driven:

- Init with the directory the files are in (the primary) and, for a backup of each file, a second directory (the
  rewrite directory).  It reads and writes nothing on disk.  SetSync, if wanted, comes straight after.
- Recover before the first Begin, since Begin refuses while a mark from an interrupted End is on disk.
  [`CCodabase::Start`] and [`CSequence::Init`] do.
- Begin, then read and write the files, then End.  [`CCodabase`] keeps a bracket open all the time it is started,
  because its files can't be read outside one: each commit is End then Begin ([`CCodabase::CommitLocked`]).
- Abort instead of End throws the bracket's changes away.
- Kill frees the controller.  It doesn't end or abort an open bracket, and it doesn't kill the files, which belong
  to whatever declared them.

Without a rewrite directory the controller isn't durable: its files have no backup, End writes each file once, and a
crash during End can leave some files changed and others not, or one half written, with nothing to copy them back
from.  [`CIndexTreeWriter::Write`] and the compiler's spill store ([`CppCompilerLib/SpillStore.h`]) use one so.

Nothing here is thread safe.  The Codabase calls it under its store mutex, but for WriteFiles, during which other
threads may read the files.

### [`CDurableFileController::mcDurableSet`]

The bracket: the files used in it, whether it is open, and the two marks' paths.  Init initialises it with the marks'
paths, and nearly every other function passes its call on to it.

### [`CDurableFileController::mszDirectory`]

The directory the files' primaries are in, as Init was given it.  [`CDurableFile::Init`] joins it with the file's
name (GetDirectory).

### [`CDurableFileController::mszRewriteDirectory`]

The directory the files' backups are in, as Init was given it; empty when the controller isn't durable.
[`CDurableFile::Init`] joins it with the backup's name (GetRewriteDirectory).

### [`CDurableFileController::mbDurable`]

Whether Init was given a rewrite directory, so each file has a backup.  Init sets it and IsDurable returns it.

### [`CDurableFileController::mbSync`]

Whether commits are written through to the disk (fsync).  Init sets it true and SetSync changes it.  It is the files'
copy of the setting ([`CDurableFile::IsSync`] asks IsSync); the set keeps its own for the marks and recovered files,
which SetSync sets too.

### [`CDurableFileController::Init`]

Initialises the controller for szDirectory, with syncing on and the bracket closed.  Init(szDirectory) makes one
that isn't durable.  It makes no directory and looks at no file: whether a commit needs recovering is found by Check
and put right by Recover.

The set is given the two marks' paths: szMarkWrite in szDirectory and szMarkRewrite in szRewriteDirectory, or both in
szDirectory when there is no rewrite directory.  Two controllers sharing a directory need marks of their own names,
or each would take the other's mark for its own.

- `szDirectory`: where the primaries are.
- `szRewriteDirectory`: where the backups are; NULL or empty for a controller that isn't durable.
- `szMarkWrite`: the start mark's file name; NULL for "Mark1.Write".
- `szMarkRewrite`: the rewrite mark's file name; NULL for "Mark2.Rewrite".
- Returns: false, logged, if szDirectory is empty, the two directories are the same name (compared without case), or
  there is no memory for the whole of a path; the set then has no marks, and its Begin and Recover fail.  The fields are
  initialised all the same, so Kill is still called.

### [`CDurableFileController::Kill`]

Frees the set's list and the directories' names.  It doesn't touch the files or the disk: a bracket still open is
neither ended nor aborted, and the changes its files hold stay in them until they are killed.

### [`CDurableFileController::Begin`]

Opens the bracket ([`CDurableSet::Begin`]).  Begin(pcFirst, ...) first adds each file in its list to the set
([`CDurableFile::AddFile`]), as using them in the bracket would; End still writes only those that were changed.  The
files stay in the set if the bracket doesn't open.  Only tests call that form.

- `pcFirst`: the first of a list of files that ends with NULL.
- Returns: false, logged, if the bracket is open already, a mark exists and Recover is needed first, the marks have no
  paths, or there is no memory to add a file.

### [`CDurableFileController::End`]

Commits the bracket ([`CDurableSet::End`]): writes the start mark, each changed file's changes to its primary, the
rewrite mark, the same changes to each backup, then deletes the marks, closes the bracket and empties the set.

- Returns: false, logged, if the bracket isn't open or a step failed.  After a failed step the bracket is still open
  and the marks are on disk, for Recover; Recover refuses while the bracket is open, so it runs after Abort or when
  the program next starts.

### [`CDurableFileController::StartEnd`]

Starts the end of the bracket ([`CDurableSet::StartEnd`]): the files can't be changed any more, and with bKeepReading
they can be read.  [`CCodabase::EndBracketLocked`] calls it and the next two instead of End.

- Returns: false, logged, if the bracket isn't open or is ending already, or if a file couldn't be made ready.

### [`CDurableFileController::WriteFiles`]

Writes the changed files and the marks ([`CDurableSet::WriteFiles`]).

- Returns: false, logged, if a step failed.

### [`CDurableFileController::FinishEnd`]

Closes the bracket once WriteFiles has returned true ([`CDurableSet::FinishEnd`]).

### [`CDurableFileController::Abort`]

Throws away the changes of every file in the set, empties the set and closes the bracket ([`CDurableSet::Abort`]).
[`CCodabase::Kill`] calls it, so what wasn't committed is lost as it would be in a crash.

### [`CDurableFileController::StopEndAfter`]

Makes the next End stop after uiSteps of its steps ([`CDurableSet::StopEndAfter`]).
[`CCodabase::StopCommitAfter`] calls it, for the tests of a crash.

### [`CDurableFileController::Recover`]

Finishes or undoes an End that a crash interrupted ([`CDurableSet::Recover`]).  With only the start mark on disk it
copies each backup over its primary; with both marks, each primary over its backup; then it deletes the marks.  With
no marks it only checks that each file in the set matches its backup.  The files copied are those the start mark
lists and those in the set.

Recover(pcFirst, ...) first adds each file in its list to the set ([`CDurableFile::AddFile`]), so that they are
copied or checked too.  The set isn't emptied afterwards: the files are still in it at the next Begin.

- `pcFirst`: the first of a list of files that ends with NULL.
- Returns: false, logged, if the bracket is open, a copy failed, only the rewrite mark exists, the marks have no paths,
  or there is no memory to add or list a file; with no marks, whether every file in the set matched its backup.

### [`CDurableFileController::Check`]

Checks that nothing needs recovering ([`CDurableSet::Check`]): no mark is on disk, and each file in the set matches
its backup.  Only tests call it.

- `bThorough`: passed down to [`CDurableFile::CheckIdentical`], which doesn't use it.
- `bLogError`: whether to log what is wrong.
- Returns: whether nothing needs recovering.

### [`CDurableFileController::AddFile`]

Adds a file to the set ([`CDurableSet::Add`]), so that End writes it if it was changed.  [`CDurableFile::AddFile`]
calls it.

- Returns: whether the set has the file; false, logged, if there is no memory to add it.

### [`CDurableFileController::NumFiles`]

How many files are in the set: those used since Begin, or added by hand.  It is 0 again after End or Abort.

### [`CDurableFileController::GetFile`]

Returns the file at iIndex in the set, which keeps its files sorted by address.  It doesn't check iIndex.  Only a
test calls it.

### [`CDurableFileController::IsBegun`]

Whether the bracket is open.  The durable files ask it before each read and write.  [`CIndexTreeFile::Init`] and
[`CIndexedFiles::ReadIndexedFileDescriptors`] refuse outside a bracket, and [`CIndexTreeFile::Kill`] and
[`CIndexedFiles::Kill`] refuse inside one.

### [`CDurableFileController::IsEnding`]

Returns whether the bracket is being written ([`CDurableSet::IsEnding`]).  The durable files refuse to be changed then.

### [`CDurableFileController::GetDirectory`]

Returns the directory the primaries are in.

### [`CDurableFileController::GetRewriteDirectory`]

Returns the directory the backups are in; an empty string when the controller isn't durable.

### [`CDurableFileController::IsDurable`]

Whether the controller has a rewrite directory, so each file has a backup.

### [`CDurableFileController::SetSync`]

Sets whether commits are written through to the disk, for the files and for the set's marks.  Any value but
[`DS_No`] turns it on, [`DS_Unknown`] too.  Without it a commit is still marked and can still be recovered after the
program crashes, but a power failure can lose it or leave it half written.

Init turns syncing on, so SetSync is called after Init.

### [`CDurableFileController::IsSync`]

Whether commits are written through to the disk.

### [`CDurableFileController::GetDurableSet`]

Returns the set.  Only the crash tests call it, to run End's steps one at a time and stop part way.

### [`CDurableFileController::AddFiles`]

Adds pcFile and each file left in vaMarker, up to the first NULL, to the controller each was made with
([`CDurableFile::AddFile`]).  Begin(pcFirst, ...) and Recover(pcFirst, ...) call it.

- Returns: false if there was no memory to add one of them.
