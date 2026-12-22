## [`CIndexTreeNodeDebug`]

Text of a bad node and its key, for the errors an index tree's checks log.  [`CIndexTreeRecursor`] is made from it:
as the checks of [`CIndexTreeMemory`] and [`CIndexTreeFile`] walk the tree with a recursor (ValidateLimits,
ValidateParentIndex and the others), one that finds a node wrong calls [`CIndexTreeRecursor::GenerateBad`], which
passes this the current node and the key down to it.  The check then logs GetBadNode and GetBadKey in its error, and
stops.

The key is written as its bytes, or as hexadecimal bytes after `0x` if fewer than nine in ten of them are printable
([`CChars::AppendData2`]).  It is the key as the tree holds it, so a tree that reverses its keys gives it last byte
first.  The node is written as [`CIndexTreeNode::Print`] writes it: its first and last index, in hexadecimal if the
key was, and its data's size in brackets, or `Empty`.  That Print isn't virtual, so a node's slots aren't shown.

Two traps:

- GenerateBadNode appends to the node's text and never clears it, so a second GenerateBad on the same object gives
  both nodes run together.  The checks stop at the first bad node, so call it once.
- GenerateBadKey leaves the key's text as it was for an empty key (the root's), and the node is then written in
  hexadecimal.

### [`CIndexTreeNodeDebug::mszBadKey`]

The bad node's key, as text.  Empty until GenerateBad.

### [`CIndexTreeNodeDebug::mszBadNode`]

The bad node, as text.  Empty until GenerateBad, and added to by each GenerateBad after.

### [`CIndexTreeNodeDebug::Init`]

Initialises the key's and node's text empty.

### [`CIndexTreeNodeDebug::Kill`]

Frees the key's and node's text.

### [`CIndexTreeNodeDebug::GenerateBad`]

Writes the key's text (GenerateBadKey) and appends the node's (GenerateBadNode), in hexadecimal if the key was.

- `pcCurrent`: the bad node.
- `acKey`: the bytes of the path from the root to it.

### [`CIndexTreeNodeDebug::GetBadKey`]

Returns the key's text as GenerateBad wrote it.

### [`CIndexTreeNodeDebug::GetBadNode`]

Returns the node's text as GenerateBad wrote it.

### [`CIndexTreeNodeDebug::GenerateBadNode`]

Appends pcCurrent to the node's text ([`CIndexTreeNode::Print`]).

- `bHex`: whether the node's indexes are written in hexadecimal.

### [`CIndexTreeNodeDebug::GenerateBadKey`]

Replaces the key's text with the bytes of acKey, as text or in hexadecimal.  An empty key leaves the text as it was.

- Returns: whether the key was written in hexadecimal; true for an empty key.
