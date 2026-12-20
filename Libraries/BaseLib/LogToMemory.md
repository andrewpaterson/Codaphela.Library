## [`CLogToMemory`]

Catches what the logger writes between Start and Stop, for a test to check.  Start adds a memory file to the global
logger's outputs (gcLogger, a [`CLogger`]), so that everything logged from then on is written to it as well.  Stop
takes it off again and copies what it caught into a buffer.  Only tests use it, in TestThreadLib, TestRasterLib,
TestSceneViewLib and TestVulkanWindowLib: TestThreadLib's channel tests, for example, check that connecting logs
nothing.

Start can also make the logger silent until Stop ([`CLogger::SetSilent`]): no debug output, and no break into the
debugger at an error or a warning.  A test that expects an error is then caught without stopping.  Stop puts back the
settings the logger had before.

### [`CLogToMemory::mcMemoryFile`]

The file the logger writes to between Start and Stop.

### [`CLogToMemory::msSilentConfig`]

The logger's settings from before Start made it silent, which Stop puts back.

### [`CLogToMemory::mbSetSilent`]

Whether Start made the logger silent, so that Stop puts its settings back.

### [`CLogToMemory::Start`]

Initialises the memory file and adds it to the logger's outputs.

- `bSetSilent`: whether to make the logger silent until Stop, keeping its settings to put back.

### [`CLogToMemory::Stop`]

Takes the memory file off the logger's outputs, copies what was written to it into szOutput, and frees it.  If Start
made the logger silent, it puts the logger's settings back.

- `szOutput`: gets what was logged, ended with a zero, and cut short if it doesn't fit.
- `uiOutputSize`: szOutput's size in bytes, the ending zero included.
