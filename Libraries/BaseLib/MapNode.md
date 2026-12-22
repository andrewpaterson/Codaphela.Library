## [`SMNode`]

The header of a CMapBlock node: its key and its value follow it in one block.  [`CMapBlock::AllocateNode`] allocates
the header, the key's bytes and the value's bytes together, and the map's sorted array holds a pointer to the block.
So the key is straight after the header ([`CMapBlock::GetKey`]) and the value after the key
([`CMapBlock::GetValue`]).  A [`CDataFree`] or [`CDataIO`] given to a map is handed a node, not a value, and finds
both from it.

The header also declares the two compares a map's sorted array is given.  Each takes two elements of the array,
which are pointers to nodes:

- [`CompareMNode`] calls the first node's KeyCompare on the two keys.  It is the compare of a map Init'd with a key
  compare.
- [`CompareMNodeKey`] compares the two keys' bytes with [`MemCmp`], their sizes given, and reads no function from
  the node.  It is the compare of a map Init'd without one.

In a look-up the first of the two is a stand-in: [`CMapBlock::GetNode(const void*, size)`] builds a node on the
stack around the key it wants, and gives it the map's compare too.  [`SSNode`] is the same for [`CSetBlock`].

### [`SMNode::iKeySize`]

How many bytes the key has.  The value starts that many bytes after the header.

### [`SMNode::iValueSize`]

How many bytes the value has; [`CMapBlock::DataSize`] returns it.

### [`SMNode::fKeyCompare`]

The map's key compare, copied in when the node is made, or NULL in a map that compares its keys' bytes.  Every node
of a map has the same one.

### [`SMNode::KeyCompare`]

Calls fKeyCompare on two keys and returns what it returns: less than, equal to or more than 0.  fKeyCompare must not
be NULL; [`CompareMNode`], its only caller, is used only by maps that have one.

- `pv1`: the first key's bytes.
- `pv2`: the second key's bytes.
