## [`CIndexTreeFileDiagnosticCallback`]

Hooks a test into each Put, Get, Remove, Flush and Evict of a CIndexTreeFile.  A test gives one to a tree with
[`CIndexTreeFile::SetDiagnosticCallback`] (or [`CIndexTreeEvicting::SetDiagnosticCallback`], which passes it on) to
see what the tree does with its keys and when.  The tree doesn't own it: the test makes, Inits and Kills it, and
must keep it alive while the tree can call it, Kill included.  A tree has none unless given one.

Every function here does nothing.  A class derived from it overrides those it wants:
[`CIndexTreeFileDiagnosticLoggingCallback`] writes each call down, and
[`CIndexTreeFileKeyDiagnosticCountingCallback`] counts one key's evictions.

Each call gives the key's bytes as the caller of Put gave them (the tree undoes its own reversing of them,
[`EIndexKeyReverse`]), and the key's data and its size.  The data is the caller's buffer in Put and Get, and a copy
the tree made in the others.  Each function's section says when CIndexTreeFile calls it.

### [`CIndexTreeFileDiagnosticCallback::Init`]

Does nothing: the class holds nothing.  A derived class's Init calls it.

### [`CIndexTreeFileDiagnosticCallback::Kill`]

Does nothing.

### [`CIndexTreeFileDiagnosticCallback::Put`]

Does nothing.  [`CIndexTreeFile::Put`] calls it last, with the caller's data, even when writing the change failed.  A
put refused earlier, for a key or data too long or a node that couldn't be made, doesn't call it.

### [`CIndexTreeFileDiagnosticCallback::Get`]

Does nothing.  [`CIndexTreeFile::Get`] calls it when it finds the key, with the data it copied out.

### [`CIndexTreeFileDiagnosticCallback::Remove`]

Does nothing.  [`CIndexTreeFile::Remove`] calls it when the key is there, before removing it, with the data it had.

### [`CIndexTreeFileDiagnosticCallback::Flush`]

Does nothing.  A tree that isn't write through calls it as it writes a key's change to its file:

- For a changed key, with its data, as [`CIndexTreeFile::Flush`] writes it.
- For a removed key, with NULL and 0, as the whole tree's Flush writes the removal ([`CIndexTreeFile::FlushDeleted`]).
- For a removed key, with the data it had, as Flush given that one key writes the removal.

A write through tree writes at each change and never calls it.

### [`CIndexTreeFileDiagnosticCallback::Evict`]

Does nothing.  [`CIndexTreeFile::Evict`] calls it before freeing the key's node from memory.
[`CIndexTreeFile::Kill`] and [`CIndexTreeFile::Discard`] call it too, for each key whose node is still in memory, as
they free the nodes.
