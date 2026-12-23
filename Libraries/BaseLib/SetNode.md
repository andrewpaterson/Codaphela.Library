## [`SSNode`]

The header of a CSetBlock node: its element's size and compare function.  [`CSetBlock::AllocateNode`] allocates the
header and the element's bytes as one block, the bytes straight after the header, and the set's sorted array
([`CSetBlock::mapArray`]) holds a pointer to each node.

The header also declares the two functions that array sorts and searches the nodes with.  Each is handed two pointers
to node pointers, as the array holds them:

- [`CompareSNodeData`] compares the two elements' bytes with [`MemCmp`]: byte by byte, a shorter element that starts
  like a longer one coming first.  A set made without a compare function uses it, and never calls fCompare.
- [`CompareSNode`] calls the first node's Compare on the two elements' bytes.  A set made with a compare function
  uses it.

A look-up has no node to compare with, so [`CSetBlock::GetNode`] builds one on the stack: a header, given the set's
function and the key's size, and a copy of the key's bytes after it.  Either of the two nodes a compare is handed can
be that one.

### [`SSNode::iDataSize`]

How many bytes the element after the header has.  [`CSetBlock::AllocateNode`] sets it, and [`CSetBlock::GetNode`]
sets it in the node it searches with.  [`CompareSNodeData`] compares that many bytes, the set's walks hand it back as
the element's size, and [`CSetBlock::WriteSizes`] writes it before each element.

### [`SSNode::fCompare`]

The function that compares two elements' bytes: the set's ([`CSetBlock::mfCompare`]) when the node was made, or NULL
in a set that compares bytes.  [`CSetBlock::AllocateNode`] and [`CSetBlock::GetNode`] set it; nothing changes it
afterwards, so a node keeps the function it was put with if the set's is changed ([`CSetString::SetCaseSensitive`]).

### [`SSNode::Compare`]

Calls fCompare on the two elements' bytes and returns what it returns.  It doesn't check fCompare: on a node of a
set that compares bytes it calls NULL.  Only [`CompareSNode`] calls it, with the first node's function for both
elements.

- `pv1`: the first element's bytes.
- `pv2`: the second element's bytes.
- Returns: less than 0, 0 or more than 0, as fCompare orders the two.
