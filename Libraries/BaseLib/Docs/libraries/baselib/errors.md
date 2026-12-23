# Errors and Logging

BaseLib has no exceptions.  A function that fails says so in what it returns, and most write a line to the logger
first.  This page is about that line and what follows it: the logger and where it writes, the strings a message is
built from, how a test catches the log, the one error kept for the user, results with three values, and how a
program is stopped on the line where something went wrong.

## Logger

There is one logger, [`gcLogger`], a [`CLogger`].  A program initialises it when it starts and kills it when it
ends.  TestLib does both for a test program.

**Where it writes.**  The logger holds a list of [`CAbstractFile`]s and writes every message to each.

- [`CLogger::Init(const char*)`] makes the log file of that name, deleting one that is there.  With no name it is
  `Log.txt` in the current folder, and with [`NULL`] there is no file.
- It always adds the console: standard error on Linux and on the HCP65 ([`CStdErrFile`]), and the debugger's output
  window on Windows ([`CDebugOutputFile`]).
- [`CLogger::AddOutput`] and [`CLogger::RemoveOutput`] add and take away any other file.  The logger isn't meant
  to own a file added this way, and yet frees some when it is killed: see Not done.

Each message opens every output, seeks to its end, writes and closes it again.  So a log file is whole on disk after
every message, whatever happens next, and logging is slow.

**The levels.**  A message is a line: its level, a colon and the text.

| Function | Line starts | Then |
|---|---|---|
| [`CLogger::Error`] | `ERROR:` | Breaks, if the logger is set to on an error.  Returns false. |
| [`CLogger::Warning`] | `WARNING:` | Breaks, if the logger is set to on a warning.  Returns false. |
| [`CLogger::Info`] | `INFO:` | |
| [`CLogger::Debug`] | `DEBUG:` | |
| [`CLogger::Add(const char*)`] | nothing | Writes the text as it is, with no newline added. |

Error and Warning return false so a function that returns a bool can fail in one line: `return
gcLogger.Error(...)`.  The levels are only words at the start of a line.  None is filtered out.

**Messages in parts.**  [`CLogger::Error2`], [`CLogger::Warning2`], [`CLogger::Info2`] and [`CLogger::Debug2`] take
any number of strings and join them.  The last argument must be [`NULL`], which ends the list.  Every argument is a
string: a number is turned into one first, with the functions of the next section.

[`LOG_ERROR`] is Error2 with where it was called in front: [`__METHOD__`] gives the file's name, the line and the
function, as `(Logger.cpp:27) void CLogger::Init()`.

**What it does with a message** is its [`SLogConfig`]: whether it logs at all ([`CLogger::Enable`],
[`CLogger::Disable`]), whether the console is one of its outputs, and whether it breaks on an error and on a warning.
[`CLogger::GetConfig`] and [`CLogger::SetConfig`] read and set all four.

[`CLogger::SetSilent`] is for a test that expects an error.  It takes the console out of the outputs, turns the
breaks off and returns the configuration as it was, for SetConfig to put back.

**Threads.**  A recursive lock is held while a message is written, so two threads' messages don't mix.  It is
recursive because an output can log an error of its own while the logger is writing to it.

## Strings for a message

[`LogString.h`] turns a value into a string without the caller holding a buffer: [`IntToString`], [`LongToString`],
[`SizeToString`], [`FloatToString`], [`DoubleToString`], [`PointerToString`], [`BoolToString`], [`CharToString`],
[`IntToFlags`], [`ShortToFlags`] and their like.  The integer ones take a base.  `#!text SIntToString` takes an
`#!text int`, whatever its size on the target.  [`MethodToString`] makes `(File.cpp:12) Name` from a file, a line and
a function, leaving out the file's path.

```text
gcLogger.Error2(__METHOD__, " Could not read [", IntToString(iCount), "] bytes.", NULL);
```

Each call writes into the next of a ring of buffers and returns it: 32 buffers of 512 characters, a ring for each
thread ([`gaszLogToStringScratchPad`]), and [`IncrementLogToStringCount`] moves to the next.  So a string is good for
the message being built and no longer.  The thirty-third call writes over the first.

A W65C816 program's threads keep their rings in bank 0, beside their stacks, where there isn't room for 16 KB each.
There a ring is 8 buffers of 256 characters.

[`LinuxErrorCodeToString`], and `WindowsErrorCodeToString` on Windows, give the system's words for one of its
error codes the same way.

## Catching the log in a test

A [`CLogToMemory`] catches what the logger writes between [`CLogToMemory::Start`] and [`CLogToMemory::Stop`].  Start
adds a memory file to the logger's outputs and, if asked, makes the logger silent.  Stop takes the file away, copies
its text into the caller's buffer, cut to fit, and puts the logger's configuration back.

A test that expects a failure uses it to check the message the failure logs, without the message reaching the
console or the break stopping the run.

## User's error

[`gcUserError`], a [`CUserError`], keeps one message for the program to show its user.

[`CUserError::Set`] logs the text as `FATAL ERROR:`.  The first one set is kept, up to 4,096 characters, and the
logger breaks if it is set to on an error.  A later one is logged and not kept: the first failure is the one that
matters, and what follows it is usually its consequence.  [`CUserError::Get`] returns the message kept, or [`NULL`] if
none was set.  [`CUserError::Set2`] takes its text in parts, as Error2 does.

## Results with three values

Some functions have three answers: yes, no, and something went wrong.  They return an [`ETristate`]:
[`TRITRUE`], [`TRIFALSE`] or [`TRIERROR`].  The parsers use it throughout.  [`CTextParser::GetExactCharacter`],
asked for a character, answers [`TRITRUE`] and steps over it if it is next, [`TRIFALSE`] if something else is, and
[`TRIERROR`] if the text has ended.  A fourth value, [`TRIGNORED`], is returned in one place only, by the text
parser for an escaped end of line.

[`ErrorTypes.h`] has a macro for each way of passing an answer on, so a parser's steps read as a list:

- [`ReturnOnError`], [`ReturnOnFalse`], [`ReturnOnTrue`] and [`ReturnOnErrorAndFalse`] return the answer from the
  calling function when it is the one named.
- [`ReturnErrorOnFalse`], [`ReturnFalseOnError`], [`ReturnNullOnFalse`], [`ReturnErrorOnErrorAndFalse`] and
  [`ReturnFalseOnErrorAndFalse`] return a different answer from the one they got.
- [`BreakOnError`], [`BreakOnFalse`], [`BreakOnTrue`], [`BreakOnErrorAndFalse`] and [`ContinueOnTrue`] leave or go
  round a loop.
- [`ReturnOnErrorBreakOnFalse`], [`ReturnOnErrorBreakOnTrue`] and [`ContinueOnTrueReturnOnError`] do both: an error
  returns, and the other answer named leaves or goes round the loop.

Two more aren't about an [`ETristate`]: [`ReturnZeroOnZero`] and [`ReturnMinusOneOnMinusOne`] pass on a number that
means failure.

Three functions work on an answer.  [`Negate(ETristate)`] turns yes to no and no to yes, and keeps an error an error.
[`Fix(ETristate)`] makes anything that is neither yes nor no an error.  [`NotTrue`] is true for all but a yes.  The
macro [`InvertTrueAndFalse`] does Negate's work on a variable in place.

Several of the macros keep the answer in one global, [`gTriState`], between testing it and returning it.  It isn't one
a thread: see Not done.

## Stopping on an error

Two things stop a program where something went wrong, each with a breakpoint (`int3`: in a debugger it stops on the
line, and with none the run ends, on Linux with SIGTRAP):

- The logger, on an error or a warning it is given ([`CLogger::Break`]), when its configuration says so.  A build
  with `BREAK_ON_ERROR` or `BREAK_ON_WARNING` defined starts with it on; [`CLogger::SetBreakOnError`],
  [`CLogger::SetBreakOnWarning`] and [`CLogger::SetSilent`] change it while the program runs, as a test that expects
  an error does.
- A failed test assert: every `Assert...` of TestLib is a [`Validate`] ([`Validation.h`]), in every build.

The environment variable `BASELIB_BREAK` decides for one run without building again.  [`GetBreakSwitch`] reads it
once, and [`ParseBreakSwitch`] turns its text into an [`EBreakSwitch`]; any text but `0` and `1` counts as not set:

| `BASELIB_BREAK` | The logger | A failed assert |
|---|---|---|
| not set | as built | breaks |
| `0` | doesn't break | is counted, and the run goes on to its totals |
| `1` | breaks on errors and warnings | breaks |

So a run that has to get through its failures (a sweep, `ctest`) sets `BASELIB_BREAK=0`, and one that should stop at
the first is left alone.  A program for the HCP65 has no environment and breaks as built, but a TestLib program
([`InitTotalStatistics`]) asks Libc65 for a failed assert to stop only under a debugger: run without one, its
failures are counted and the run goes on to its totals, as with `BASELIB_BREAK=0`.

## Output that isn't the log

[`DebugOutput.h`] has two macros for text that goes straight to the developer.  [`EngineOutput`] writes to standard
output, or to the debugger's output window in a Visual Studio build.  [`EngineError`] is for a message a break
follows: built with GCC it goes to standard error, which isn't buffered, so a run the break ends still shows it.  On
the HCP65 both do nothing.

[`eprintf`] is a `#!text printf` whose output a program can take: [`SetPrintFunction`] gives it a function to hand
the text to, and with none it goes to [`EngineOutput`].  Only its test uses it.

## Tests

TestBaseLib's TestLogger checks the levels' lines, the outputs and the configuration.  TestLogString checks each
value's string, and TestReditectPrintf checks [`eprintf`].  The logger's breaks and `BASELIB_BREAK` are used by every
test run, and have no test of their own.

## Not done

- The levels aren't filtered: a program can't ask for errors only.  A message has no time and no thread on it.
- [`CLogger::Init(CAbstractFile*, const char*)`], which takes the log's file from the caller, doesn't set the breaks
  from the build or from `BASELIB_BREAK`.  Only the Init that takes a name does.
- A string from [`LogString.h`] is written over after 32 more calls on its thread (8 on a W65C816 program's
  threads).  Nothing says so when it happens: a message built from more values than that shows the wrong ones.
- [`gTriState`] is one global for every thread, and the macros that use it write it and read it back.  Two threads
  parsing at once can each read the other's answer.  This is read from the code, not seen in a test.
- [`eprintf`] takes every argument as a string, whatever the format asks for, so only `%s` is right.  This is read
  from the code.
- [`CLogger::Kill`] kills and frees every output whose file is marked to be freed, and a file made by
  [`DiskFile`], [`MemoryFile`] or [`StdErrFile`] is marked so.  One of those given to [`CLogger::AddOutput`] and
  still there at the kill is freed under its owner.  This is read from the code.
- [`CLogger::Error2`] looks at each argument for a pointer too low to be text before it uses it.
  [`CLogger::Warning2`], [`CLogger::Info2`] and [`CLogger::Debug2`] don't.  This is read from the code.
- An error has no number and no type: it is a line of text, and a caller learns only that the call failed.
