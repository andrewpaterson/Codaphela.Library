## [`CDataFree`]

What a collection calls on an element's data as the element is freed.  It is an interface of one function, for
values that own memory of their own: a collection frees an element's bytes, and what those bytes point at is the
value's to free, which only the collection's holder knows how to do.

The holder gives the collection a CDataFree, and the collection calls it for each element it removes and for every
element left when it is killed:

- [`CHashBlock`], [`CMapBlock`] and [`CSetBlock`] take one through SetDataFreeCallback
  ([`CMapBlock::SetDataFreeCallback`]), the map and the set through Read too.  [`CIndexTreeMemory`] takes one through
  its Init and Read, or SetDataFreeCallback.  With none given, nothing is called.
- [`CIndexBlock`] is one itself: its values are blocks it allocated, and its FreeData frees a node's block.
- StandardLib's maps and indexes of objects ([`CMapCommonUnknown`], [`CIndexUnknown`]) are ones too: theirs kills the
  object an entry holds, when the collection was told to kill its elements.

### [`CDataFree::FreeData`]

Frees what an element's data owns.  The collection calls it before it frees the element itself, so the data is
still whole.  It must not free pvData: that is the collection's.

- `pvData`: the element's data as the calling collection keeps it, which differs: [`CMapBlock`] passes the map's
  node (the key and value follow it), [`CSetBlock`] the set's node (the element follows it), [`CHashBlock`] the value,
  and [`CIndexTreeMemory`] the data of the tree's node.
