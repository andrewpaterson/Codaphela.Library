## [`CLogFileCommand`]

One file operation in a CLogFile's list, to be made at Commit.  A [`CLogFile`] doesn't change the file under it when
it is opened, written, truncated, closed or deleted: it adds a command to its list for each.
[`CLogFile::Commit`] then goes down the list and has each command do its operation on the file it is given, the
backing file or, for a durable file's backup, another.  This class is what the five kinds of command share: the
field that says which kind a command is.

A command is a block in the log's list, the command's own class at its start.  The log reads eCommand and casts the
block to that class ([`ELogFileCommand`]: LFC_Open, LFC_Write, LFC_Close, LFC_Delete or LFC_Truncate).  The classes
have no virtual functions and nothing to free.

The commands' functions return false when the file refuses the operation, and [`CLogFile::Commit`] stops at the first
that does, with the commands before it already made.

### [`CLogFileCommand::eCommand`]

Which kind of command the block is.  Each kind's Init sets it.

### [`CLogFileCommand::Init`]

Sets the command's kind.  The five classes' own Inits call it.

### [`CLogFileCommand::IsWrite`]

Whether the command is a write.  The log asks it of each command when it looks for the logged writes a read or a
new write touches.

### [`CLogFileCommand::IsOpen`]

Whether the command is an open.

### [`CLogFileCommand::IsClose`]

Whether the command is a close.  Nothing calls it.

### [`CLogFileCommand::IsDelete`]

Whether the command is a delete.  Nothing calls it.

### [`CLogFileCommand::IsTruncate`]

Whether the command is a truncate.

### [`CLogFileCommand::GetType`]

Returns the kind's name, "Open", "Write", "Close", "Delete" or "Truncate", for the log's error messages and its
print.

- Returns: the name, or NULL if eCommand is none of the five.

## [`CLogFileCommandOpen`]

A logged open of the file, in a given mode.  [`CLogFile::Open`] adds one ([`CLogFile::AddOpenCommand`]).

### [`CLogFileCommandOpen::eMode`]

The mode the file was opened in ([`EFileMode`]), which is the mode Open opens it in.

### [`CLogFileCommandOpen::Init`]

Makes the command an open in mode eMode.

### [`CLogFileCommandOpen::Open`]

Opens pcFile in the command's mode.  If the mode is one that makes the file, it first makes the folders of the
file's path that aren't there ([`CFileUtil::TouchDir`]), for a file that has a name.

- Returns: false if the file couldn't be opened.

## [`CLogFileCommandWrite`]

A logged write: a position and a size, the bytes to write after it.  The bytes are in the same block, straight after
the command.  The log keeps its writes merged, so it also changes a write command in place: it grows one when a new
write carries on from it and cuts one short when the file is truncated.

### [`CLogFileCommandWrite::iPosition`]

Where in the file the write starts, in bytes from the file's start.

### [`CLogFileCommandWrite::iSize`]

How many bytes the write is.

### [`CLogFileCommandWrite::Init`]

Makes the command a write of iSize bytes at iPosition.  The form with pvSource also copies the bytes into the block
after the command, which must have room for them; the form without leaves the bytes for the caller to fill.

### [`CLogFileCommandWrite::Write`]

Seeks pcFile to the write's position and writes its bytes there as one element of iSize bytes.  It doesn't check
the seek.

A write of no bytes fails here: the file reports no element written, which is taken as a failure.
[`CLogFile::Write`] logs such a command when it is asked to write nothing at a place no logged write touches, and
the log's Commit then fails at it.  This is a bug.

- Returns: false if the file didn't write the element.

### [`CLogFileCommandWrite::GetData`]

Returns the write's bytes: the memory straight after the command.

## [`CLogFileCommandClose`]

A logged close of the file.  It has no fields of its own.

### [`CLogFileCommandClose::Init`]

Makes the command a close.

### [`CLogFileCommandClose::Close`]

Closes pcFile.  It doesn't flush it first: [`CLogFile::Commit`] does, when it syncs and something was written.

- Returns: false if the file couldn't be closed.

## [`CLogFileCommandDelete`]

A logged delete of the file.  It has no fields of its own.

### [`CLogFileCommandDelete::Init`]

Makes the command a delete.

### [`CLogFileCommandDelete::Delete`]

Deletes pcFile.

- Returns: false if the file couldn't be deleted.

## [`CLogFileCommandTruncate`]

A logged change of the file's length.

### [`CLogFileCommandTruncate::iSize`]

The length the file is given, in bytes.

### [`CLogFileCommandTruncate::Init`]

Makes the command a truncate to iSize bytes.

### [`CLogFileCommandTruncate::Truncate`]

Sets pcFile's length to the command's.

- Returns: false if the file couldn't be truncated.
