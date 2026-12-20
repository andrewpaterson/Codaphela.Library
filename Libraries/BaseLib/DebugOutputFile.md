## [`CDebugOutputFile`]

A write-only file that passes text to the debug output (EngineOutput).  [`CLogger::Init`] makes one with the helper
[`DebugOutputFile`] on Windows, as the logger's console output: what is logged appears in the debugger's output
window when built with MSVC (OutputDebugString), and on standard output when built with MinGW (printf).  On Linux and
the HCP65 the logger uses a [`CStdErrFile`] instead.  EngineOutput is defined in [`BaseLib/DebugOutput.h`]; on the
HCP65 it is empty.

It is only as much of a file as the logger needs.  [`CLogger::Add`] opens each output, seeks to its end, writes the
message and closes it, for every message; so Seek succeeds only to the end, and Open and Close only mark it open or
closed.  It counts the bytes written as its position and size, and reads nothing.

Write ignores the sizes it is given: it passes the buffer on as text that ends with a zero.  A buffer that doesn't end
with one is read past its end, and one with a zero inside is cut there; the logger's messages are zero-ended text, so
they come out whole.  The code's own comment says this is to be fixed.

Init doesn't initialise [`CAbstractFile::mbBasicFileMustFree`]: only the helper sets it.  A CDebugOutputFile
initialised without the helper has the flag unset, so a holder that frees helper-made files may free it or not.

### [`CDebugOutputFile::miPos`]

How many bytes Write has been asked to write since Init, which Tell and Size return.  Init and Kill set it to 0.
Opening and closing don't reset it, so for the logger it grows with every message.

### [`CDebugOutputFile::mbOpen`]

Whether it is open, which IsOpen returns.  Open sets it, and Init, Kill and Close clear it.

### [`CDebugOutputFile::Init`]

Initialises it closed, with nothing written.

### [`CDebugOutputFile::Kill`]

Marks it closed and sets the count of bytes written to 0.  It holds nothing to free.

### [`CDebugOutputFile::Open`]

Marks it open, whatever eFileMode is.

- Returns: true.

### [`CDebugOutputFile::Close`]

Marks it closed.

- Returns: true.

### [`CDebugOutputFile::Read`]

Reads nothing: the debug output can't be read.

- Returns: 0.

### [`CDebugOutputFile::Seek`]

Seeks nothing, but succeeds for a seek to the end (an offset of 0 from EFSO_END), which is what [`CLogger::Add`] does
before each message.

- Returns: true for a seek to the end; false for any other.

### [`CDebugOutputFile::Write`]

Passes pvBuffer to EngineOutput as text ending with a zero, and adds iSize times iCount to the bytes written.  It
doesn't use iSize and iCount to say how much is written: the text ends at its zero.

- Returns: iSize times iCount, the bytes it was asked to write, not the elements as other files return; the same
  when iSize is 1.  The logger ignores it.

### [`CDebugOutputFile::Tell`]

Returns how many bytes have been written since Init.

### [`CDebugOutputFile::IsOpen`]

Whether it is open.

### [`CDebugOutputFile::Size`]

Returns how many bytes have been written since Init, as Tell does.

### [`CDebugOutputFile::Truncate`]

Truncates nothing.

- Returns: false.

### [`CDebugOutputFile::Flush`]

Does nothing.  Built with MinGW, EngineOutput is printf, whose standard output may keep text back; Flush
doesn't flush it.

- Returns: true.

### [`CDebugOutputFile::Delete`]

Deletes nothing.

- Returns: false.

### [`CDebugOutputFile::GetFilename`]

Returns "DebugOutput" as its name.
