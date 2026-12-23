## [`SLogConfig`]

A [`CLogger`]'s settings: whether it logs, writes to the console and breaks.  It says what the logger does with
a message: whether it logs at all, whether the console (the debugger's output window on Windows, standard error
elsewhere) is one of its outputs, and whether it stops in the debugger on an error or on a warning.

It is a plain value so that the settings can be taken and put back as one.  [`CLogger::GetConfig`] copies the
logger's into one, [`CLogger::SetConfig`] sets the logger from one, and [`CLogger::SetSilent`] returns the settings
as they were before it changed them.  [`CLogToMemory`] and TestLib keep one over a test that expects an error and
put it back afterwards.

### [`SLogConfig::bEnabled`]

Whether the logger writes messages at all.  [`CLogger::Add(const char*)`] writes nothing while it is false.  It
doesn't stop the breaks: an error still breaks with logging off.

### [`SLogConfig::bDebugOutput`]

Whether the console is one of the logger's outputs.  [`CLogger::SetConfig`] adds or takes away the console's file
to match it, and [`CLogger::SetSilent`] clears it.

### [`SLogConfig::bBreakOnError`]

Whether [`CLogger::Error`] stops in the debugger ([`BREAK`]) after it has logged.  [`CUserError::Set`] breaks by
it too, through [`CLogger::Break`].

### [`SLogConfig::bBreakOnWarning`]

Whether [`CLogger::Warning`] stops in the debugger after it has logged.
