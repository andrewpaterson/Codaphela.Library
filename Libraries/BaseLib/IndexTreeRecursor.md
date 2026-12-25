## [`CIndexTreeRecursor`]

The node a recursive walk of an index tree is at, and the key down to it.  The index trees' checks are recursive
functions that pass one of these along: [`CIndexTreeMemory`]'s ValidateLimits, ValidateParentIndex and
ValidateNodeTree, and [`CIndexTreeFile`]'s.  Each makes a recursor at the tree's root (Init), calls its recursive
function and kills the recursor.  A walk that has no use for the key, such as [`CIndexTreeFile::FlushDirty`]'s, passes
the node itself.

The recursive function reads the current node (GetNode), and for each slot of it calls Push with the child and the
slot's byte, calls itself, and so comes back with the recursor where it was: every call ends with Pop, on each of
its ways out.  A slot that is empty is pushed too, as a NULL node, and the call for it only pops.  The Pop that ends
the root's call does nothing.

It keeps the key because a node doesn't: a node knows only the byte that leads to it from its parent.  The key is
the bytes of the slots taken from the root, in that order, so in a tree that walks its keys backwards
([`IKR_Yes`]) it is the key last byte first: [`CIndexTreeFile::RecurseValidateKeys`] reverses it before it looks the
key up.

A check that finds a node wrong calls GenerateBad and then logs the node's and key's text
([`CIndexTreeNodeDebug::GetBadNode`], [`CIndexTreeNodeDebug::GetBadKey`]), which is what the base class is for.

The key and the stack of nodes are arrays from the system allocator, made for [`INDEX_TREE_RECURSOR_KEY_CHUNK_SIZE`]
(64) entries at a time.  Pop keeps their memory, so a walk that goes up and down allocates only when it goes deeper
than it has been.  When there is no memory to go deeper, Push says so and the check fails.

### [`CIndexTreeRecursor::macKey`]

The bytes of the slots taken from the root down to the current node.  Push adds one and Pop takes one off.

### [`CIndexTreeRecursor::mapcParents`]

The node each Push left, so the last one is the current node's parent.  It has as many entries as macKey.

### [`CIndexTreeRecursor::mpcCurrent`]

The node the walk is at, NULL in the call for an empty slot.  Init sets it to the root, Push to the child, and Pop
back to the node the last Push left.

### [`CIndexTreeRecursor::Init`]

Initialises the recursor at pcRoot with an empty key, and the base class's texts empty.

### [`CIndexTreeRecursor::Kill`]

Frees the key, the stack of nodes and the base class's texts.

### [`CIndexTreeRecursor::Push`]

Goes down to pcChild: adds c to the key, keeps the node it was at, and makes pcChild the current node.

- `pcChild`: the child in the slot, or NULL for an empty slot.
- `c`: the slot's byte.
- Returns: false, logged, if there is no memory for the key or the node, when the recursor stays where it was.

### [`CIndexTreeRecursor::Pop`]

Goes back to the node the last Push left and takes the last byte off the key.  It does nothing at the root, where
the key is empty.

### [`CIndexTreeRecursor::GenerateBad`]

Writes the current node and the key down to it as text ([`CIndexTreeNodeDebug::GenerateBad`]), for the error a check
is about to log.

### [`CIndexTreeRecursor::GetNode`]

Returns the node the walk is at, NULL in the call for an empty slot.

### [`CIndexTreeRecursor::GetKey`]

Copies the key down to the current node to pc, at most uiMaxKeySize bytes of it; a uiMaxKeySize of 0 copies it all.
It adds no terminating zero.

- `piKeySize`: where the key's whole length is put; may be NULL.

### [`CIndexTreeRecursor::GetKeySize`]

Returns how many bytes the key down to the current node has, which is how deep the walk is.
