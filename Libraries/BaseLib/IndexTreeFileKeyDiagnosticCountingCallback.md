## [`CIndexTreeFileKeyDiagnosticCountingCallback`]

A diagnostic callback that counts how many times a tree evicts one key.  Init is given the key; each Evict whose key
is the same bytes adds one to the count, and the tree's other calls do nothing ([`CIndexTreeFileDiagnosticCallback`]
says when a tree makes them).  It keeps a pointer to the key, not a copy, so the key must outlive it.

Nothing can read the count: miCount is protected and the class has no function that returns it, so it can be seen
only in a debugger.  Its one use, TestBaseLib's TestIndexTreeEvictingAccess, counts the key "any", one of
the thousand common words TestIndexTreeAccessString puts, and checks nothing.

### [`CIndexTreeFileKeyDiagnosticCountingCallback::miCount`]

How many times the key has been evicted.  Init and Kill set it to 0 and Evict adds to it; nothing reads it.

### [`CIndexTreeFileKeyDiagnosticCountingCallback::mpvKey`]

The key counted, as Init was given it: a pointer to the caller's bytes, not a copy.  Kill sets it to NULL.

### [`CIndexTreeFileKeyDiagnosticCountingCallback::miKeyLength`]

How many bytes the key has.  Matches compares it with an evicted key's size before comparing the bytes.

### [`CIndexTreeFileKeyDiagnosticCountingCallback::Init`]

Initialises the count at 0 and keeps the key to count.  The first form takes a string, its length without the ending
zero; the second takes any bytes and their length.

- `pvKey`: the key's bytes.
- `iKeySize`: how many bytes the key has.

### [`CIndexTreeFileKeyDiagnosticCountingCallback::Kill`]

Sets the count to 0 and forgets the key.

### [`CIndexTreeFileKeyDiagnosticCountingCallback::Evict`]

Adds one to the count if the evicted key is the one counted.

### [`CIndexTreeFileKeyDiagnosticCountingCallback::Matches`]

Whether a key is the one counted: the same length and the same bytes.
