## [`CLogger`]

Writes messages to a log file, the console and any other file added.  There is one, [`gcLogger`], which a program
initialises when it starts and kills when it ends (TestLib does both for a test program).  A function that fails
writes a line to it and returns: BaseLib has no exceptions.

A message is a line: its level, a colon, a space, the text and a newline.  Error, Warning, Info and Debug write the
levels `ERROR`, `WARNING`, `INFO` and `DEBUG`; none is filtered out.  Error2, Warning2, Info2 and Debug2 join any
number of C strings into the text, and [`LOG_ERROR`] is Error2 with where it was called in front
([`__METHOD__`]).  Error and Warning return false, so a function that returns a bool fails in one line:
`return gcLogger.Error2(__METHOD__, " Could not open [", szName, "].", NULL)`.

Where a message goes:

- The outputs are [`CAbstractFile`]s in mapcFiles ([`CArrayFile`]).  Init adds the log file, if it is given one,
  and always the console: standard error on Linux and on the HCP65 ([`CStdErrFile`]), the debugger's output window
  on Windows ([`CDebugOutputFile`]).  AddOutput and RemoveOutput add and take away others.
- Add(szText) writes the text to every output in turn: it opens the file, seeks to its end, writes and closes it.
  So a log file is whole on disk after every message, whatever the program does next, and logging is slow.
- Nothing is written while the logger is disabled (Disable, Enable).

After it has logged, Error stops in the debugger ([`BREAK`]) if the logger is set to break on an error, and
Warning if it is set to break on a warning.  With no debugger the break ends the run.  Init(szName) sets the two
from the build (`BREAK_ON_ERROR`, `BREAK_ON_WARNING`) and then from the environment variable `BASELIB_BREAK`
([`GetBreakSwitch`]); SetBreakOnError, SetBreakOnWarning, SetSilent and SetConfig change them as the program runs.
The breaks don't depend on the logger being enabled.

The four settings are an [`SLogConfig`].  A test that expects an error calls SetSilent, which takes the console
out of the outputs and turns the breaks off, and gives what it returns to SetConfig afterwards
([`CLogToMemory`] does this and catches the text too).

A recursive lock is held while a message is written, so two threads' lines don't mix.  It is recursive because an
output can log an error of its own while the logger is writing to it.

What isn't done, or is a trap:

- Init(pcFile, szName) doesn't set the breaks: they are whatever msConfig held, false in a global never initialised
  before.  Only Init(szName) and Init() set them.
- Kill kills and frees every output that says it must be freed ([`CAbstractFile::mbBasicFileMustFree`], which
  [`DiskFile`], [`StdErrFile`] and [`MemoryFile`] set), one added with AddOutput included.  An output that doesn't
  say so is left to its owner.
- Init doesn't look for an earlier Init: a second one without a Kill between loses the first's outputs.
- Init(pcFile, szName) builds its heading in 512 bytes on the stack without measuring the name: a name of more
  than 375 characters is written past the buffer's end.  This is a bug.
- A message has no time and no thread on it.

### [`CLogger::mapcFiles`]

The outputs, in the order they were added: each message is written to each.  Init initialises it and adds the log
file and the console; AddOutput, RemoveOutput, SetSilent and SetConfig change it; Kill frees it.

### [`CLogger::msConfig`]

The settings: whether the logger writes, whether the console is an output, and whether it breaks on an error and
on a warning.  The Init functions, Enable, Disable, SetBreakOnError, SetBreakOnWarning, ApplyBreakSwitch, SetSilent
and SetConfig set its fields.

### [`CLogger::mpcDebugOutputFile`]

The console's file, which Init makes.  The logger keeps it apart from mapcFiles so that SetSilent can take it out
of the outputs and SetConfig can put it back, and so that Kill can free it when it isn't among them.

### [`CLogger::mcLock`]

The lock held while a message is written or the outputs or settings change.  It is a [`CRecursiveMutex`] because
the logger is entered again from its own outputs: a file that fails to open logs an error while Add holds the lock.

### [`CLogger::Init`]

Initialises the logger.

- Init() is Init("Log.txt"): the log file is `Log.txt` in the current folder.
- Init(szName) deletes any file of that name, makes a [`CDiskFile`] for it and calls Init(pcFile, szName); with a
  NULL szName it calls Init(NULL, NULL), so there is no log file.  Then it sets the breaks: off, on for errors if
  the build defines `BREAK_ON_ERROR`, on for both if it defines `BREAK_ON_WARNING`, and last as `BASELIB_BREAK`
  says (ApplyBreakSwitch).
- Init(pcFile, szName) initialises the lock and the outputs, adds pcFile if it isn't NULL, makes the console's file
  and adds it, and enables logging.  If szName isn't NULL it writes a heading of three lines with the name in it.
  The heading is made with `#!text sprintf` in a buffer of 512 bytes, 136 of them the heading's own, and the
  name's length isn't checked: a longer name overruns the stack.  This is a bug.  It doesn't touch the breaks.

The log file isn't opened here: each message opens it.

- `pcFile`: the log's file, not open; NULL for none.  Kill kills and frees it if it says it must be freed.
- `szName`: the log file's name; in Init(pcFile, szName) it is only the name in the heading.

### [`CLogger::Kill`]

Kills and frees each output that says it must be freed, the console's file too even when SetSilent had taken it
out of the outputs, then frees the list and kills the lock.  The outputs are closed already: each message closes
them.

### [`CLogger::Add`]

Writes text to the outputs.

Add(szText) writes szText as it is, with no level and no newline added, to each output: open, seek to the end,
write, close.  It holds the lock while it does, and writes nothing if the logger is disabled.  What an output's
Open or Write returns isn't looked at, so a file that can't be written is passed over silently.

Add(szErrorLevel, szText) writes one line: the level, `: `, the text and a newline, or the text and a newline
when szErrorLevel is NULL.  It builds the line in a buffer on the stack of 1 KB and writes it with one Add.  A
line too long for that (the level and text together more than 944 characters) is written as its parts instead,
with the lock held across them, which opens and closes every output for each part.  A NULL szText logs the error
`Tried to log NULL message` and nothing else.

### [`CLogger::Error`]

Writes the line `ERROR: ` and szText, then calls Break, which stops in the debugger if the logger is set to break
on an error.

- Returns: false, always.

### [`CLogger::Error2`]

Joins its arguments into one text and calls Error with it.  Every argument is a C string and the last must be
[`NULL`], which ends the list: a number is turned into a string first ([`IntToString`] and the others of
[`LogString.h`]).  An argument whose pointer is at or below [`CORRUPT_MEMORY`] ends the list too, with
`:Error args corrupt!` in its place.  A NULL szText logs an empty error.

- Returns: false, always.

### [`CLogger::Warning`]

Writes the line `WARNING: ` and szText, then stops in the debugger if the logger is set to break on a warning.

- Returns: false, always.

### [`CLogger::Warning2`]

Joins its arguments, C strings ended by a [`NULL`], into one text and calls Warning with it.  Unlike Error2 it
doesn't check the pointers: an argument that isn't a string is read as one.

- Returns: false, always.

### [`CLogger::Info`]

Writes the line `INFO: ` and szText.

### [`CLogger::Info2`]

Joins its arguments, C strings ended by a [`NULL`], into one text and calls Info with it.  It doesn't check the
pointers.

### [`CLogger::Debug`]

Writes the line `DEBUG: ` and szText.  It is written in every build: the level is only a word.

### [`CLogger::Debug2`]

Joins its arguments, C strings ended by a [`NULL`], into one text and calls Debug with it.  It doesn't check the
pointers.

### [`CLogger::Disable`]

Stops the logger writing: messages are dropped until Enable.  Errors and warnings still break.

### [`CLogger::Enable`]

Lets the logger write again.

### [`CLogger::SetBreakOnError`]

Sets whether Error stops in the debugger.  The parsers that report bad input as errors (the Gerber and KiCad
readers, [`CBaseParser`]) turn it off.

### [`CLogger::SetBreakOnWarning`]

Sets whether Warning stops in the debugger.

### [`CLogger::ApplyBreakSwitch`]

Sets both breaks as `BASELIB_BREAK` asked: off for [`BSW_Off`], on for [`BSW_On`], and unchanged for
[`BSW_AsBuilt`].  Init(szName) calls it with [`GetBreakSwitch`]'s answer.

### [`CLogger::SetSilent`]

Makes the logger quiet for code that is expected to fail: it takes the console out of the outputs and turns the
break on a warning off, and the break on an error to bBreakOnError.  It also enables logging, whether or not it
was enabled, so the other outputs still get the messages.

- `bBreakOnError`: whether an error should still break; false by default.
- Returns: the settings as they were, for SetConfig to put back.

### [`CLogger::SetConfig`]

Sets the four settings from psConfig, and makes the console an output or not as it says.  The console's file is
taken out and, if wanted, added again at the end, so it becomes the last output.

### [`CLogger::GetConfig`]

Copies the four settings into psConfig.

### [`CLogger::AddOutput`]

Adds pcFile to the outputs: every message is written to it from now on.  The file must not be open, as each
message opens and closes it.  Take it out with RemoveOutput before it is killed; one still there at Kill is killed
and freed by the logger if it says it must be freed.

### [`CLogger::RemoveOutput`]

Takes pcFile out of the outputs, without killing it.  A file that isn't an output is ignored.

### [`CLogger::Break`]

Stops in the debugger ([`BREAK`]) if the logger is set to break on an error.  Error calls it after logging, and
[`CUserError::Set`] for the first error it keeps.  Warning doesn't: it tests the break on a warning itself.

### [`CLogger::Lock`]

Takes the logger's lock; the thread that holds it may take it again.

### [`CLogger::Unlock`]

Lets the logger's lock go, once for each Lock.
