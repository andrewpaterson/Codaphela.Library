## [`CDurableFile`]

A file changed only in a durable bracket, kept as a primary and a backup.  It is a file in a
[`CDurableFileController`]'s directory.  Its reads and writes go through a [`CLogFile`]: between the controller's Begin
and End, writes are kept in memory as commands and reads see them over what is on disk.  At End,
[`CDurableSet::WriteFiles`] writes each file that was changed: WritePrimary writes the commands to the primary, and
after the rewrite mark WriteBackup writes the same commands to the backup (the rewrite file) in the controller's rewrite
directory.  So the disk sees either all of a bracket's changes or, after [`CDurableSet::Recover`], none.

Both write through a handle of their own and leave the log as it is until Abort.  So another thread can read the file
while it is written, and sees what the log has over what the primary had.  It can't be changed meanwhile (IsEnding).

A controller with no rewrite directory makes its files not durable: they have no backup, and WriteBackup does
nothing.  The Codabase's files are durable files: [`CIndexedFile`]'s data files, [`CIndexTreeFile`]'s root,
[`CIndexedFiles`]' and [`CIndexedMap`]'s descriptors, and [`CSequence`]'s next index.

A file joins the controller's set the first time it is read, written, sought in, truncated, created or deleted in a
bracket (AddFile), or when it is given to [`CDurableFileController::Begin`] or [`CDurableFileController::Recover`].
Reads, writes, Tell, Size, Truncate and DeleteAtCommit fail, logged, outside a bracket; Create and Exists don't check.

### [`CDurableFile::mszFilename`]

The primary's path: the controller's directory joined with the name Init was given.  GetFilename returns it, and the
start mark lists it ([`CDurableSet::MarkStart`]).

### [`CDurableFile::mszRewriteName`]

The backup's path: the controller's rewrite directory joined with the rewrite name Init was given, or with the file's
name if it was given none.  Empty if the file isn't durable.  GetRewriteName returns it.

### [`CDurableFile::mcPrimaryFile`]

A [`CFileBasic`] over the log file, which every read, write, seek and truncate goes through.

### [`CDurableFile::mcRewriteFile`]

A [`CFileBasic`] over the backup's disk file, which nothing opens: Kill only asks whether it is open, and
WriteBackup writes to the backup's disk file directly.

### [`CDurableFile::mcPrimaryDiskFile`]

The primary on disk, under the log file, which only reads it: WritePrimary writes through another.  IsOpen asks it, and
Size reads its size before the file is used in a bracket.

### [`CDurableFile::mcRewriteDiskFile`]

The backup on disk, which WriteBackup gives the log file to write the commands to.

### [`CDurableFile::mpcController`]

The controller.  IsDurable, IsSync and IsBegun ask it, and AddFile adds the file to it.

### [`CDurableFile::mcLogFile`]

The log over the primary's disk file: the commands written since the bracket began, and what reads see.

### [`CDurableFile::meOpenMode`]

How the primary is open through the log in this bracket: [`EFM_Unknown`] before it is opened, [`EFM_Read`] or
[`EFM_ReadWrite`] after.  OpenPrimaryForRead and OpenPrimaryForWrite set it, and InitBasic sets it back.

### [`CDurableFile::mbLogFileBegun`]

Whether the log has been begun ([`CLogFile::Begin`]) in this bracket.  BeginLog sets
it, and InitBasic clears it; Size reads it, and TestGetOpenedSinceBegin returns it.  OpenPrimaryForWrite sets it again
to whether the primary opened, whatever Begin did.

### [`CDurableFile::Init`]

Initialises the file: the primary's path in the controller's directory, the log over it and, if the controller is
durable, the backup's path in its rewrite directory.  It opens nothing, and doesn't add the file to the controller.

- `szRewriteName`: the backup's name; NULL or empty to use szFilename.
- Returns: false, logged, if szFilename is empty, pcController is NULL or there is no memory for the whole of a path.
  The file is then set up with no names (InitError), so Kill still works.

### [`CDurableFile::Kill`]

Frees the files and the names.  A file still open in a bracket is logged as an error ([`CFileBasic::Kill`]); its changes
are dropped and its disk file is closed.

- Returns: false if the primary was still open through the log (used in a bracket not ended), or, for a durable file,
  the backup was open.

### [`CDurableFile::InitBasic`]

Marks the file as not yet used in this bracket: no open mode, the log not begun.  Init and Abort call it.

### [`CDurableFile::InitError`]

Initialises the names empty and the files over disk files with no name.  Init calls it when it fails.

### [`CDurableFile::HasChanges`]

Returns whether the bracket has changed the file ([`CLogFile::HasChanges`]).  [`CDurableSet::StartEnd`] writes only the
files that were.

### [`CDurableFile::PrepareToWrite`]

Makes the primary ready to be written through another handle.  It passes the controller's syncing to the log, and has
the log close the primary or, with bKeepReading, open it in a way that lets it be written meanwhile
([`CLogFile::ReleaseBackingFile`]).  [`CDurableSet::StartEnd`] calls it for each file that was changed.

- Returns: false, logged, if the primary couldn't be opened again.

### [`CDurableFile::WritePrimary`]

Writes the bracket's changes to the primary, through a [`CDiskFile`] of its own.  Nothing in this object is changed, so
that another thread can read it meanwhile.  [`CDurableSet::WriteFiles`] calls it for each changed file after the start
mark.

- Returns: false, logged, if it couldn't be written.

### [`CDurableFile::WriteBackup`]

Writes the same changes to the backup.  It does nothing for a file that isn't durable.  [`CDurableSet::WriteFiles`]
calls it for each changed file after the rewrite mark.

- Returns: false, logged, if it couldn't be written.

### [`CDurableFile::WriteLog`]

Has the log carry its commands out on pcFile ([`CLogFile::WriteTo`]), and closes pcFile if that left it open.  When the
controller syncs, the log flushes the file.  It syncs the file's directory too if the file was deleted, or was opened in
a mode that can make it, as the first write of a bracket does unless the file was read first.

- Returns: false, logged, if a command, a flush or the close failed.

### [`CDurableFile::Abort`]

Throws the log's commands away ([`CLogFile::Abort`], which closes the primary's disk file if the log opened it) and
marks the file as unused.  Before the files are written the file is then as it was at Begin; once they are, it has what
the log had.  [`CDurableSet::Abort`] calls it, for both.

### [`CDurableFile::IsDurable`]

Whether the controller has a rewrite directory, so the file has a backup.  False without a controller.

### [`CDurableFile::IsSync`]

Whether the controller writes commits through to the disk ([`CDurableFileController::SetSync`]).  True without a
controller.  PrepareToWrite passes it to the log.

### [`CDurableFile::IsBegun`]

Whether the controller's bracket is open ([`CDurableSet::HasBegun`]).  True without a controller.

### [`CDurableFile::IsEnding`]

Returns whether the controller's bracket is being written ([`CDurableSet::IsEnding`]).  The file can be read then and
not changed: a write, a truncation, Create and DeleteAtCommit fail, with an error logged.  False without a controller.

### [`CDurableFile::Write`]

Writes iCount items of iSize bytes into the log.  With iDistance it first seeks to iDistance from the start; with
eOrigin too, to iDistance from eOrigin; without either it writes where the file is (CFileIO's typed writes call that
one).  Each opens the primary for writing through the log (OpenPrimaryFile, which adds the file to the controller, and
refuses while the bracket is being written), so a file that doesn't exist is created when it is committed.

- Returns: how many items were written; 0, logged, outside a bracket or if the seek failed.

### [`CDurableFile::Read`]

Reads iCount items of iSize bytes, as the log sees the file: its writes in this bracket over what is on disk.  With
iDistance it first seeks to iDistance from the start; with eOrigin too, to iDistance from eOrigin; without either it
reads where the file is (CFileIO's typed reads call that one).  Each opens the primary for reading through the log,
adding the file to the controller.

- Returns: how many items were read; 0, logged, outside a bracket; 0, not logged, if the file doesn't exist.  If fewer
  items are left in the file than were asked for, it is 0 when the bracket has written nothing to the file, and the
  number left when it has ([`CLogFile::Read`]).

### [`CDurableFile::Create`]

Opens the primary for writing through the log, adding the file to the controller, so the file is created at End if
it isn't there.  It doesn't check for a bracket.  [`CIndexedFiles`] calls it for an empty descriptors file.

- Returns: false, logged, if the file can't be opened (OpenPrimaryForWrite).

### [`CDurableFile::Exists`]

Whether the primary exists as the log sees it, so a file created in this bracket exists.  It opens the primary for
reading through the log (OpenPrimaryForRead), beginning the log, but doesn't add the file to the controller or check
for a bracket.  [`CIndexedMap`] and [`CSequence`] call it before reading.

- Returns: true if the file was already open in this bracket.  False if it isn't there, or is there and can't be opened,
  which IsUnopenable tells apart.

### [`CDurableFile::IsUnopenable`]

Whether a primary that couldn't be opened is on the disk all the same: another program has it, this one mayn't read it,
or too many files are open.  It is asked after an opening has failed, by Size and BeginLog and by the owners of a file
that start again when there isn't one ([`CSequence::ReadIndex`], [`CIndexedMap::InitIndices`]), so that a file that
can't be read isn't taken for one that was never written, and written over.

- Returns: true, logged, if it is there, or if the file has no name because its Init failed.

### [`CDurableFile::Tell`]

Returns where the file is, as the log sees it.

- Returns: -1, logged, outside a bracket.

### [`CDurableFile::Size`]

Returns the file's size.  Once the file is used in the bracket it is the log's size, the writes included; before
that, the size of the primary on disk, opening and closing it if it isn't open.

- Returns: 0 if the primary doesn't exist and the file isn't used yet; -1, logged, outside a bracket, or if the primary
  is there and can't be opened (IsUnopenable).

### [`CDurableFile::Truncate`]

Truncates the file to iSize bytes in the log: it opens the primary for writing (adding the file to the controller)
and logs a truncate, which reaches the disk at End.  Only the tests call it.

- Returns: false, logged, outside a bracket; false if the log refused.

### [`CDurableFile::GetNumWrites`]

How many writes the log holds ([`CLogFile::GetNumWrites`]).  The log joins writes that touch or overlap, so two
writes one after the other count once.

### [`CDurableFile::GetWriteData`]

Returns the bytes of the log's write at iWrite.  The tests use it.  It doesn't check iWrite: past the last write the
log returns NULL, and what this returns isn't NULL but isn't valid either.

### [`CDurableFile::AddFile`]

Adds the file to the controller's set ([`CDurableSet::Add`], which keeps each file once), if it has a controller.
OpenPrimaryFile calls it at every read, write, seek, truncate and Create, and DeleteAtCommit calls it too.

- Returns: false, logged, if there is no memory to add it.

### [`CDurableFile::CheckIdentical`]

Whether the primary and the backup are the same, byte for byte ([`CFileUtil::Compare`]: two missing files are the
same; one missing and one not differ).  [`CDurableSet::CheckFilesIdentical`] calls it.  A file that isn't durable has
no backup path, so it matches only if its primary doesn't exist either.

- `bThorough`: unused: every byte is compared.
- `bLogError`: whether to log a mismatch.
- Returns: false inside a bracket.

### [`CDurableFile::Delete`]

Deletes the primary and, if the file is durable, the backup, from the disk at once, not through the log.  Nothing
calls it.

- Returns: false inside a bracket, or if a deletion failed.

### [`CDurableFile::DeleteAtCommit`]

Has the primary and the backup deleted when the bracket ends: it closes the primary through the log and logs a delete
([`CLogFile::Delete`]).  Until then the file reads as one that isn't there.  A write makes it again, empty.
[`CIndexedFile::DeleteFile`] calls it.

- Returns: false, logging an error, outside a bracket or while it is ending, or if the file couldn't be added or
  the log couldn't begin (BeginLog).

### [`CDurableFile::TestGetOpenedSinceBegin`]

Whether the log has been begun in this bracket (mbLogFileBegun).  The tests ask it.

### [`CDurableFile::IsOpen`]

Whether the primary's disk file is open.  The log opens it when it begins, if the file exists, and
[`CLogFile::ReleaseBackingFile`] (at End) or [`CLogFile::Abort`] closes it.  Only the tests ask it.

### [`CDurableFile::GetFilename`]

Returns the primary's path.

### [`CDurableFile::GetRewriteName`]

Returns the backup's path, empty if the file isn't durable.

### [`CDurableFile::Dump`]

Prints the log's commands ([`CLogFile::Dump`]).  [`CIndexedFile::Dump`] calls it.

### [`CDurableFile::DumpGetPrimaryFile`]

Returns the [`CFileBasic`] the reads and writes go through, over the log.  [`CIndexedFile`] uses it to dump its data.

### [`CDurableFile::Seek`]

Moves to iDistance from eOrigin, opening the primary through the log for writing if bSeekForWrite and otherwise for
reading (OpenPrimaryFile, which adds the file to the controller).  The positioned Write and Read call it.

- Returns: false outside a bracket, or if the primary couldn't be opened.

### [`CDurableFile::OpenPrimaryForRead`]

Begins the log if it isn't begun in this bracket, then, if the primary isn't open, opens it for reading through the
log.

- Returns: true if it was already open, for reading or for writing; false if the log couldn't begin (BeginLog) or the
  file doesn't exist.

### [`CDurableFile::OpenPrimaryForWrite`]

Begins the log if it isn't begun in this bracket, then opens the primary through the log for reading and writing:
creating it if it wasn't open, or closing and opening it again if it was open for reading, which leaves its position
where it was.

- Returns: false, logged, if it can't be opened, and the open mode is then left unknown; false if the log couldn't begin
  (BeginLog); false, not logged, if the open mode is none of the three.

### [`CDurableFile::BeginLog`]

Begins the log over the primary ([`CLogFile::Begin`]), if it isn't begun in this bracket.  The log takes a primary it
can't open for one that isn't there, and starts empty.  If the primary is there after all (IsUnopenable) the log is
ended again, as what was written at its end would be written over the primary's start.

- Returns: whether the log is begun; false, logged, if it still held commands or the primary can't be opened.

### [`CDurableFile::OpenPrimaryFile`]

Adds the file to the controller (AddFile), then opens the primary for writing or for reading.

- Returns: what OpenPrimaryForWrite or OpenPrimaryForRead returns; false if it is to be written and the bracket is
  ending (logged), or it couldn't be added.
