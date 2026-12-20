## [`CStdErrFile`]

Writes to the process's standard error.  [`CLogger::Init`] makes one with the helper [`StdErrFile`] as the logger's
console output on Linux and on the HCP65 (the 65C64 and the W65C816, where standard error is the console).  On Linux
that keeps the log apart from a program's own output on standard output.  On Windows the logger uses a
[`CDebugOutputFile`] instead.

It is only as much of a file as the logger needs.  [`CLogger::Add`] opens each output, seeks to its end, writes the
message and closes it, for every message; so Seek succeeds only to the end, Open only marks it open, and Close
flushes standard error and marks it closed.  It counts the bytes written as its position and size, and reads
nothing.

### [`CStdErrFile::miPos`]

How many bytes have been written since Init, which Tell and Size return.  Init and Kill set it to 0.  Opening and
closing don't reset it, so for the logger it grows with every message.

### [`CStdErrFile::mbOpen`]

Whether it is open, which IsOpen returns.  Open sets it, and Init, Kill and Close clear it.

### [`CStdErrFile::Init`]

Initialises it closed, with nothing written, and not marked for its holder to free; the helper [`StdErrFile`] marks
it.

### [`CStdErrFile::Kill`]

Marks it closed and sets the count of bytes written to 0.  It holds nothing to free, and leaves standard error open.

### [`CStdErrFile::Open`]

Marks it open, whatever eFileMode is.

- Returns: true.

### [`CStdErrFile::Close`]

Flushes standard error and marks it closed.  Standard error itself stays open.

- Returns: true.

### [`CStdErrFile::Read`]

Reads nothing: standard error can't be read.

- Returns: 0.

### [`CStdErrFile::Seek`]

Seeks nothing, but succeeds for a seek to the end (an offset of 0 from EFSO_END), which is what [`CLogger::Add`] does
before each message.

- Returns: true for a seek to the end; false for any other.

### [`CStdErrFile::Write`]

Writes iCount elements of iSize bytes from pvBuffer to standard error (fwrite), and adds the bytes written to the
count.

- Returns: how many whole elements were written.

### [`CStdErrFile::Tell`]

Returns how many bytes have been written since Init.

### [`CStdErrFile::IsOpen`]

Whether it is open.

### [`CStdErrFile::Size`]

Returns how many bytes have been written since Init, as Tell does.

### [`CStdErrFile::Truncate`]

Truncates nothing.

- Returns: false.

### [`CStdErrFile::Flush`]

Flushes standard error.

- Returns: whether the flush succeeded.

### [`CStdErrFile::Delete`]

Deletes nothing.

- Returns: false.

### [`CStdErrFile::GetFilename`]

Returns "StdErr" as its name.
