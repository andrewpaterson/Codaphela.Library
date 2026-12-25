## [`SLogFileWrite`]

Where a logged write starts, which it is looked up by.  [`CLogFile::mcWrites`] has one for each write command, with a
pointer to the command.

### [`SLogFileWrite::iPosition`]

The write's position, the same as its command's.

### [`SLogFileWrite::psWrite`]

The write command, in [`CLogFile::mllcCommands`].

## [`CLogFile`]

A file whose changes wait in memory until Commit makes them to another file.  It is a [`CAbstractFile`] over a
backing file, another CAbstractFile, and what it logs is file operations: it isn't a logger of messages
([`CLogger`]).  Each open, write, truncate, close and delete made through it is added to a list of commands
(mllcCommands), and the backing file isn't changed.  A read sees the backing file as it was at Begin with the logged
writes on top.  Commit carries the commands out on the backing file, in order; End or Abort throws them away.

[`CDurableFile`] is the one user outside the tests.  It holds a CLogFile over its primary [`CDiskFile`] and reads and
writes it through a [`CFileBasic`], so nothing reaches the disk until
[`CDurableFile::WritePrimary`] carries the commands out on the primary, and [`CDurableFile::WriteBackup`] on the backup.
Both use WriteTo, which leaves the log as it is, so that it can be read meanwhile.  The order a caller drives it in:

1. Begin, which reads the backing file's length and opens it for reading if it wasn't open.
2. Open, then Read, Write, Seek and Truncate, then Close, as on any file; Delete while it is closed.
3. Commit, once or more, to the backing file or another; or ReleaseBackingFile and WriteTo.
4. End, which empties the log; or Abort instead of Commit, which closes the backing file and Ends.

Writes are kept merged: a write that overlaps or touches logged writes goes into the one it lies in or makes longer
(OverwriteInPlace), or is merged with them into a new write command (AmalgamateTouchingWrites), so the logged writes
don't overlap and a run of appends is one command.  A Truncate that grows the file logs a write of zeros, which isn't
merged.

As no two overlap, the writes a read or a write touches are found by position in a tree (mcWrites): the last to start
at or before it, and those after that start before its end.  A large commit has hundreds of thousands of writes in one
file, too many to look through for each.

The length is kept as the log has it (miLength): the backing file's at Begin, grown by writes and Truncate, cut by
Truncate.

Commit syncs by default: it flushes the file before a Close, and at the end, if anything was written or truncated since
the last flush, and syncs the directory of a file it made or deleted ([`CFileUtil::SyncParentDirectory`]).
SetSync(false) leaves both to the operating system; [`CDurableFile`] sets it from its controller.

The function [`LogFile`] makes one on the heap over the file it is given, and marks it to be freed by the
[`CFileBasic`] holding it ([`CFileBasic::Kill`]); Kill frees the backing file in turn if it is marked so, as
[`DiskFile`] and [`MemoryFile`] mark theirs.  The tests make theirs this way.

Some of its behaviour differs from a disk file's, and some is a trap:

- A Read with no writes logged returns 0 unless every byte asked for is in the file; with writes logged it
  returns the whole items there are, as a disk file does.
- Flush flushes the backing file only: nothing logged is written.
- Seek takes any position, even a negative one, and Truncate doesn't move the position back inside the file.
- Begin opens the backing file for reading if it wasn't open, and only Commit with no file, ReleaseBackingFile and Abort
  close it again; End and Kill don't.  A Begin after such an End finds it open and keeps the old mbBackingFileExists.

### [`CLogFile::mllcCommands`]

The commands, in the order Commit carries them out: each a [`CLogFileCommand`] of one of the kinds in
[`BaseLib/LogFileCommands.h`], held by value in a [`CLinkedListBlock`], a write's bytes straight after its
[`CLogFileCommandWrite`].  The Add...Command methods and LogWriteCommand add to its end.  Truncate removes writes from
it, AmalgamateTouchingWrites the writes it merges, and OverwriteInPlace replaces the last one when it needs more room.
End and Delete empty it; Commit, HasChanges and the test methods go through it.

### [`CLogFile::mcWrites`]

The write commands in mllcCommands by where they start, a [`SLogFileWrite`] each.  AddWriteCommand adds to it; Truncate
and AmalgamateTouchingWrites remove from it, and AmalgamateTouchingWrites moves a start back to where the merged write
begins, which passes no other write's start.  Reads only look in it, so one thread may read while another carries the
commands out.

### [`CLogFile::miPosition`]

Where the next read or write is, in the file as the log has it.  Begin, Open, Close and End set it to 0, Seek sets
it, and Write and Read move it on past what they wrote or read.  Tell returns it.

### [`CLogFile::miLength`]

The file's length as the log has it.  Begin sets it to the backing file's length, 0 if there is none; Write grows it
(UpdateLength), Truncate sets it, and Delete and End set it to 0.  Size returns it; Read stops at it, and Seek from
the end counts from it.

### [`CLogFile::miBackingFileLength`]

How much of the backing file a read may still see.  Begin sets it to the backing file's length; Truncate cuts it to
the new length, so that bytes cut off and grown again read as zeros, not as the old bytes; Delete and End set it to 0.
Commit sets it to miLength, the length the backing file has once the commands are carried out.  ReadFromBackingFile
reads nothing past it.

### [`CLogFile::mpcBackingFile`]

The file the log describes, which Commit with no file changes.  Init sets it.  Begin opens it for reading and reads
its length, the reads read from it, GetFilename and Flush pass on to it, and Kill frees it if it is marked to be
freed.

### [`CLogFile::meFileMode`]

The mode the file is open in as the log has it, EFM_Unknown when it is closed.  Open sets it, and Close and End set it
to EFM_Unknown.  IsOpen reads it; Write and Truncate need a mode that writes, and Read one that reads.

### [`CLogFile::mbOpenedBackingFile`]

Whether the log has the backing file open for reading, so that it closes it before it is written to.  Begin sets it;
Commit with no file, ReleaseBackingFile and Abort close the backing file and clear it, and ReleaseBackingFile sets it
again if it opens the file again.

### [`CLogFile::mbBegun`]

Whether Begin has been called since the last End.  Begin sets it and End clears it.  Commit, End and AddOpenCommand
fail without it, and IsBegun returns it; the other Add...Command methods don't check it.

### [`CLogFile::mbBackingFileExists`]

Whether the file exists as the log has it.  Begin sets it to whether the backing file could be opened for reading, but
only when the backing file wasn't open already.  Open sets it when it opens the file in a mode that makes it, and
Delete clears it.  Open fails in a mode that doesn't make the file while it is false.

### [`CLogFile::mbSync`]

Whether Commit flushes the file and syncs its directory.  Init sets it, SetSync changes it, and Commit reads it.

### [`CLogFile::Init`]

Initialises the log over pcBackingFile, empty, closed, not begun and syncing.  If pcBackingFile is NULL it logs an
error, and the log is only to be killed.

- `pcBackingFile`: the file the log describes and Commit changes; it must stay alive while the log does.

### [`CLogFile::Kill`]

Frees the commands, and frees the backing file if it is marked to be freed (mbBasicFileMustFree, as [`DiskFile`]
marks it).  It doesn't close the backing file if Begin left it open, nor does it free the CLogFile's own memory: a
[`CFileBasic`] holding a log made by [`LogFile`] frees that.

### [`CLogFile::Begin`]

Starts a log: reads the backing file's length and sets the position to 0.  If the backing file isn't open, it opens it
for reading to find out whether it exists, and keeps it open for the reads; if it can't be opened, the file is taken
to be empty and not there.  If the backing file is open already, it is read as it is, and mbBackingFileExists is left
as it was.

- Returns: true, whether or not the backing file exists; false, with an error logged, if the log still has commands
  (from a Commit not yet Ended).

### [`CLogFile::Commit`]

Carries the logged commands out, in order, on a file.  The overload with no file first closes the backing file if Begin
opened it for reading, then carries them out on the backing file.  The overload taking pcFile carries them out on
pcFile, which may be another file.  WriteTo does the writing; Commit then sets miBackingFileLength to miLength, as the
file is that long now.

It doesn't End the log: the commands stay, for another Commit.

- `pcFile`: the file to change, opened and closed by the logged Open and Close.
- Returns: true if every command, flush and sync succeeded; false, with an error logged, if one failed or the log
  isn't begun.

### [`CLogFile::WriteTo`]

Carries the logged commands out, in order, on a file, and changes nothing in the log.  Another thread may read the log
meanwhile, even when the file is the backing file: every byte a command writes is one that a read takes from the log,
and a read takes nothing from the backing file past the shortest it was truncated to.  The two must use handles of
their own, as a file has one position.

An Open in EFM_Read and its Close are passed over, as nothing is written between them.  Each other command calls the
file ([`CLogFileCommandOpen::Open`] makes the file's directory first for a mode that makes the file, and
[`CLogFileCommandWrite::Write`] seeks then writes).  With syncing on, it flushes the file before a Close if anything
was written or truncated since the last flush, and again at the end, and then syncs the file's directory if a command
opened the file in a mode that makes it, or deleted it, and the file has a name.  It stops at the first command that
fails, logging an error; the commands before it have been carried out.

- `pcFile`: the file to change.  It is left open if the log's last Open has no Close.
- Returns: true if every command, flush and sync succeeded; false, with an error logged, if one failed or the log
  isn't begun.

### [`CLogFile::ReleaseBackingFile`]

Closes the backing file if Begin opened it, so that another handle can write to it.  With bKeepReading it opens it
again in EFM_ReadWrite, for the reads that go on meanwhile: Windows lets nobody else write a file that is open in
EFM_Read.  A backing file of which no read may see anything (miBackingFileLength is 0) stays closed, as it may be about
to be deleted.

- `bKeepReading`: whether the log is still to be read.  Without it, a read of what isn't in the log fails.
- Returns: false if the file couldn't be opened again.

### [`CLogFile::HasChanges`]

Returns whether carrying the commands out could change a file: whether there is one that writes, truncates, deletes, or
opens in a mode that makes the file.

### [`CLogFile::End`]

Ends the log: empties the commands and sets the position and lengths to 0, the file closed and not begun.  It doesn't
close the backing file if Begin opened it.

- Returns: true; false, with an error logged, if the log wasn't begun.

### [`CLogFile::Abort`]

Throws the log away without changing the backing file: closes the backing file if Begin opened it, then Ends the log
if it was begun.

### [`CLogFile::Open`]

Opens the file as the log has it: logs an Open command in eFileMode, and sets the mode and the position to 0.  It
opens only a file that exists (mbBackingFileExists) or a mode that makes it; such a mode marks the file as existing.
EFM_Write_Replace is logged as an Open in EFM_Write_Create and a Truncate to 0, so the file is open for writing only.
It doesn't check that the file is closed.

- Returns: true; false if the file doesn't exist and the mode doesn't make it, or, with an error logged, if the log
  isn't begun.

### [`CLogFile::Close`]

Closes the file as the log has it: logs a Close command, and sets the mode to closed and the position to 0.  It
doesn't check that the file is open.

- Returns: true; false if the command couldn't be added.

### [`CLogFile::Write`]

Logs a write of iSize times iCount bytes from pvSource at the position, and moves the position past them, growing the
length if they end past it.  If the bytes overlap or touch logged writes, they go into the one they lie in, or the
last command if they make it longer (OverwriteInPlace), else into a new write at the end of the log that replaces all
they touch (AmalgamateTouchingWrites).  Otherwise they are a new write command.  If the command can't be added, the
bytes aren't logged and the position stays where it was.  A write of no bytes logs nothing.

- Returns: iCount; 0 if the file isn't open for writing or there is no memory for the write.

### [`CLogFile::Read`]

Reads iSize times iCount bytes at the position into pvDest, as the file is with the logged writes, and moves the
position past the whole items it returns.  The file must be open in a mode that reads.

With no writes logged, it reads from the backing file and counts all or nothing: it returns iCount if every byte is
before the end of the file as the log has it, else it returns 0 and moves nowhere, though pvDest has the bytes the
backing file had.  A hole a truncation left past the end of the backing file reads as zeros.

With writes logged, it builds the bytes: where the writes don't cover them all, it fills pvDest with zeros and reads
what the backing file has under them, then copies the writes over it (ReadTouchingWrites, CopyWritesToRead).  It then
counts only the whole items before the end of the file, though it has filled all of pvDest.

- Returns: how many items were read; 0 if the file isn't open for reading, the position is at or past the end, the
  backing file can't be read, or (with no writes logged) the end of the file comes before the last byte asked for.

### [`CLogFile::Tell`]

Returns the position, in the file as the log has it.

### [`CLogFile::Size`]

Returns the file's length as the log has it.

### [`CLogFile::Truncate`]

Sets the file's length as the log has it to iSize.  Growing it logs a write of zeros from the old end to the new, as
a disk file fills the space with zeros.  Shrinking it cuts back or removes the logged writes past iSize, stops reads
from seeing the backing file past iSize, and logs a Truncate command.  The same length changes nothing.  It doesn't
move the position, which may be left past the new end.

- Returns: true; false if the file isn't open for writing, iSize is negative, or a command couldn't be added.

### [`CLogFile::Seek`]

Sets the position: to iOffset from the start, from the position, or from the end (the log's length).  It doesn't
check the result, which may be past the end or negative.

- Returns: true.

### [`CLogFile::IsOpen`]

Whether the file is open as the log has it.  It says nothing of the backing file.

### [`CLogFile::Flush`]

Flushes the backing file.  It doesn't write anything logged: only Commit does.

- Returns: what the backing file's Flush returns.

### [`CLogFile::Delete`]

Logs a delete of the file: empties the log first, as nothing before a delete matters, sets the lengths to 0 and logs
a Delete command.  It refuses while the file is open.  The log then takes the file not to exist (mbBackingFileExists),
so it opens again only in a mode that makes it.

- Returns: true; false if the file is open or the command couldn't be added.

### [`CLogFile::GetFilename`]

Returns the backing file's name; NULL if it has none, as a memory file hasn't.

### [`CLogFile::Print`]

Appends a listing of the log to psz: a line naming the backing file and how many commands there are, then a line a
command with its kind.  A write shows its position, its size and its bytes as they are, up to the first zero and 80 at
most; an Open its mode, as a number; a Truncate its length.

### [`CLogFile::Dump`]

Writes Print's listing to the debug output.  [`CDurableFile::Dump`] calls it.

### [`CLogFile::GetNumWrites`]

How many write commands the log holds.  [`CDurableFile::GetNumWrites`] passes it on, and the tests use it to see how
writes were merged.

### [`CLogFile::GetWriteSize`]

Returns the size in bytes of the write at iIndex, counting write commands only.

- Returns: the size; [`ARRAY_ELEMENT_NOT_FOUND`] if there are not that many writes.

### [`CLogFile::GetNumCommands`]

How many commands the log holds.

### [`CLogFile::GetWriteData`]

Returns the write command at iWrite, counting write commands only; its bytes follow it
([`CLogFileCommandWrite::GetData`]).  [`CDurableFile::GetWriteData`] returns those bytes, without checking for NULL.

- Returns: the command; NULL if there are not that many writes.

### [`CLogFile::TestFindHoles`]

Counts the logged writes that overlap the range, and says whether they leave part of it uncovered (FindFirstWrite,
FindNextWrite and HasHoles), for the tests.

- `puiNumWrites`: gets how many overlap the range.
- Returns: whether part of the range is uncovered; false if it is empty.

### [`CLogFile::IsValid`]

Checks, for the tests, that mcWrites has the writes of mllcCommands and no others, that none is empty or overlaps
another, and that none passes the end of the file.

### [`CLogFile::IsBegun`]

Whether Begin has been called since the last End.

### [`CLogFile::SetSync`]

Sets whether Commit flushes the file and syncs its directory.

### [`CLogFile::FindFirstWrite`]

Finds the first logged write that has a byte from iStart to before iEnd.  Write asks for a byte more at each end, to
find those its bytes only touch.  It changes nothing and needs no memory.

- Returns: the write; NULL if there is none.

### [`CLogFile::FindNextWrite`]

Returns the write that follows psTouching in the file, or NULL if it starts at iEnd or later.  After FindFirstWrite it
gives the rest of the writes in the range, in the order of their positions.

### [`CLogFile::OverwriteInPlace`]

Writes the bytes into psTouching, the first write they touch.  They must start in it or just after it.  If they end past
it, it grows, which it does only if it is the last command, as a Truncate after it would cut it, and the one write they
touch.  When it must grow past the memory it has, it at least doubles it, so a run of appends is copied only a few
times.

- Returns: true if it wrote the bytes; false if the conditions don't hold or the memory couldn't be had, and Write
  then amalgamates.

### [`CLogFile::AmalgamateTouchingWrites`]

Merges the new bytes and every write they touch, of which psTouching is the first, into one write: logs a write command
covering all of them at the end of the log, copies the old writes into it and the new bytes over them, then removes the
old writes.  The merged write goes after any command between, which leaves the result the same: a write before a later
Truncate lies inside the truncated length (Truncate cuts it).

- Returns: true; false if the new command couldn't be added, which changes nothing.

### [`CLogFile::HasHoles`]

Whether a byte from iStart to before iEnd is in no logged write.

- `psTouching`: the first write in the range (FindFirstWrite), NULL if there are none.

### [`CLogFile::ClearCommands`]

Frees every command and forgets the writes.  End and Delete call it.

### [`CLogFile::UpdateLength`]

Grows the length to the position if the position is past it.  Write calls it.

### [`CLogFile::NumBackingFileBytes`]

Returns how many of the iByteSize bytes at the position come before miBackingFileLength: the ones a read takes from
the backing file.

### [`CLogFile::ReadFromBackingFile`]

Reads iSize times iCount bytes at the position from the backing file into pvDest, stopping at miBackingFileLength.
It seeks the backing file but doesn't move the position.

- Returns: how many bytes it read, not items; 0 if the position is at or past miBackingFileLength or the read failed.

### [`CLogFile::ReadTouchingWrites`]

Builds the bytes of a read at the position from the logged writes and the backing file.  If the writes leave some
uncovered, it fills pvDest with zeros and reads what the backing file has under them; then it copies the writes over
it.  So bytes past the backing file's end and not written read as zeros, as in a disk file.

- Returns: iCount, which Read limits to the file's length; 0 if the backing file has bytes under the read and they
  can't be read.

### [`CLogFile::CopyWritesToRead`]

Copies the part of each write from psTouching on that lies between the position and iEnd into pvDest, at its offset
from the position.

### [`CLogFile::FailBegun`]

Logs an error that szTask can't be done before Begin, naming the file, and returns false.

### [`CLogFile::FailFlush`]

Logs an error that the file couldn't be flushed to disk, naming it, and returns false.

### [`CLogFile::GetSafeFilename`]

Appends pcFile's name to pszDest, or "Without Name" if it has none.

### [`CLogFile::CommandErrorString`]

Initialises pszDest with an error about a command: the method, szCouldNot (what couldn't be done, up to the
command's kind), the kind, szOnFile (what follows it, up to the file's name) and the name.  The caller kills
pszDest.

### [`CLogFile::ExecuteCommandErrorString`]

Initialises pszDest with the error for a command Commit couldn't carry out: the method, the command's kind and the
file's name (CommandErrorString).  The caller kills pszDest.

### [`CLogFile::AddCommandErrorString`]

Initialises pszDest with the error for a command that can't be logged before Begin: the method, the command's kind
and the file's name (CommandErrorString).  The caller kills pszDest.

### [`CLogFile::AddOpenCommand`]

Adds an Open command in eFileMode to the end of the log.  It is the only one of the Add...Command methods that checks
the log is begun.

- Returns: the command; NULL, with an error logged, if the log isn't begun, or if it couldn't be added.

### [`CLogFile::AddWriteCommand`]

Logs a write of iByteLength bytes at iPosition that touches no other: LogWriteCommand, and mcWrites gets it.  Write and
Truncate fill its bytes in.

- Returns: the command; NULL if it couldn't be added, which changes nothing.

### [`CLogFile::LogWriteCommand`]

Adds a write command of iByteLength bytes at iPosition to the end of the log, its bytes unset, and leaves mcWrites to
the caller (AddWriteCommand, AmalgamateTouchingWrites).

- Returns: the command; NULL if it couldn't be added.

### [`CLogFile::AddCloseCommand`]

Adds a Close command to the end of the log.

- Returns: the command; NULL if it couldn't be added.

### [`CLogFile::AddDeleteCommand`]

Adds a Delete command to the end of the log.

- Returns: the command; NULL if it couldn't be added.

### [`CLogFile::AddTruncateCommand`]

Adds a Truncate command to iSize to the end of the log.

- Returns: the command; NULL if it couldn't be added.
