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

Does nothing.  [`CIndexTreeFile::Put`] calls it last, with the caller's data, once the key has it.  A put that is
refused, for a key or data that is empty or too long or a node that couldn't be made, doesn't call it.

### [`CIndexTreeFileDiagnosticCallback::Get`]

Does nothing.  [`CIndexTreeFile::Get`] calls it when it finds the key, with the caller's buffer, which is NULL if the
caller gave none, and the data's whole size.  That is more than the buffer holds if the caller asked for less.

### [`CIndexTreeFileDiagnosticCallback::Remove`]

Does nothing.  [`CIndexTreeFile::Remove`] calls it when the key is there, before removing it, with the data it had.

### [`CIndexTreeFileDiagnosticCallback::Flush`]

Does nothing.  [`CIndexTreeFile::Flush`] calls it before it writes a key's change to its file:

- For a changed key, with its data.  The whole tree's Flush also calls it for each key with data on the path to a
  changed one, though that key itself hasn't changed.
- For a removed key, with a size of 0.  The data is NULL from the whole tree's Flush
  ([`CIndexTreeFile::FlushDeleted`]), and a pointer to nothing useful from Flush given that one key.
- For a removed key, with the data it had, as Flush given that one key writes the removal.

### [`CIndexTreeFileDiagnosticCallback::Evict`]

Does nothing.  [`CIndexTreeFile::Evict`] calls it before freeing the key's node from memory, for a node with no data
too: it then gives the bytes that lead to the node and a size of 0.  [`CIndexTreeFile::Kill`] and
[`CIndexTreeFile::Discard`] call it too, for each key whose node is still in memory, as they free the nodes.
