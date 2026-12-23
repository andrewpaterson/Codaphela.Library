## [`CIndexTreeEvictionCallbackWrapper`]

Passes each eviction to two callbacks; the node goes only if both agree.  A [`CIndexTreeEvicting`] takes one
[`CIndexTreeEvictionCallback`], which it tells of each key and its data before it drops the key's node from memory.
The wrapper is such a callback made of two others, for a tree that has two things to tell.

[`CIndexedDescriptorsFile`] is its only user.  That class is itself the callback of its tree, the Codabase's tree
from [`OIndex`] to descriptor: when a descriptor is evicted it evicts the record's data from the data cache.  When
[`CIndexedDescriptorsFile::Init`] is also given a callback of the caller's, which the tests do to see what is evicted,
it initialises its wrapper with the caller's callback first and itself second, and gives the wrapper to the tree.
Given none, it initialises the wrapper with two NULLs and gives the tree itself, so that wrapper is never called.

The wrapper owns neither callback and has no Kill.  It doesn't check either pointer: one initialised with a NULL
crashes when the tree calls it.

### [`CIndexTreeEvictionCallbackWrapper::mpcCallback1`]

The callback told first.  Init sets it and IndexTreeNodeEvicted calls it; it isn't owned.

### [`CIndexTreeEvictionCallbackWrapper::mpcCallback2`]

The callback told second, whatever the first returned.  Init sets it and IndexTreeNodeEvicted calls it; it isn't
owned.

### [`CIndexTreeEvictionCallbackWrapper::Init`]

Sets the two callbacks.  Neither may be NULL if the wrapper is going to be called.

- `pcCallback1`: the callback IndexTreeNodeEvicted calls first.
- `pcCallback2`: the callback it calls second.

### [`CIndexTreeEvictionCallbackWrapper::IndexTreeNodeEvicted`]

Calls the first callback and then the second with the same key and data, and returns whether both returned true.
The second is called even when the first has returned false, so a callback that acts on the eviction, as
[`CIndexedDescriptorsFile`]'s does by evicting the record's data, has acted even though the wrapper then refuses and
the node stays in memory.

- `pvKey`: the evicted node's key, as [`CIndexTreeEvictionCallback::IndexTreeNodeEvicted`] describes it.
- `iKeySize`: the key's length in bytes.
- `pvData`: the node's data.
- `iDataSize`: the data's size in bytes.
- Returns: false, which keeps the node in memory, if either callback returned false.
