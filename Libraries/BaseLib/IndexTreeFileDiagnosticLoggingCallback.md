## [`CIndexTreeFileDiagnosticLoggingCallback`]

A diagnostic callback that writes a line of text for each call a tree makes.  Each line is the operation, padded to
eight characters, the key and the data's size in brackets; the data itself isn't written.  Print copies what it has
written so far, and Dump prints it, so a test can check the order in which a tree put, flushed and evicted its keys.
TestBaseLib's TestIndexTreeFileKeyDiagnosticCallback does that for a [`CIndexTreeEvicting`] with room for three keys:

```text
Put:    D0000004 [1024]
Flush:  A0000001 [1024]
Evict:  A0000001 [1024]
Remove: B0000002 [1024]
Flush:  B0000002 [0]
```

[`CIndexTreeFileDiagnosticCallback`] says when a tree makes each call.

### [`CIndexTreeFileDiagnosticLoggingCallback::szLog`]

The lines written so far.  Log appends to it, Print and Dump read it, and Init and Kill make and free it.

### [`CIndexTreeFileDiagnosticLoggingCallback::Init`]

Initialises the log empty.

### [`CIndexTreeFileDiagnosticLoggingCallback::Kill`]

Frees the log.

### [`CIndexTreeFileDiagnosticLoggingCallback::Put`]

Writes a line for a key put, "Put:".

### [`CIndexTreeFileDiagnosticLoggingCallback::Get`]

Writes a line for a key found, "Get:".

### [`CIndexTreeFileDiagnosticLoggingCallback::Remove`]

Writes a line for a key removed, "Remove:".

### [`CIndexTreeFileDiagnosticLoggingCallback::Flush`]

Writes a line for a key's change written to its file, "Flush:".  A removal written by the whole tree's flush has a
data size of 0.

### [`CIndexTreeFileDiagnosticLoggingCallback::Evict`]

Writes a line for a key's node freed from memory, "Evict:".

### [`CIndexTreeFileDiagnosticLoggingCallback::Print`]

Appends the lines written so far to psz.

### [`CIndexTreeFileDiagnosticLoggingCallback::Dump`]

Prints the lines written so far, through [`CChars::Dump`].  Nothing calls it: it is for a debugger.

### [`CIndexTreeFileDiagnosticLoggingCallback::Log`]

Appends one line to the log: szOperation and a colon, spaces to fill eight characters, the key, then the data size
in brackets and a new line.  The key is written as text if nine in ten of its bytes are printable, and otherwise as
"0x" and its bytes in hexadecimal, a space between each ([`CChars::AppendData2`]).  An empty key writes nothing.
pvData isn't used.

- `szOperation`: the operation's name.  It must be at most seven characters: the padding is 7 less its length.
