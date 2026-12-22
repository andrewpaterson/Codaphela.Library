## [`CMapPtrPtr`]

A sorted map from pointer to pointer, ordered by address unless Init says.  It is
[`CMapTemplateTemplate`]`<void*, void*>` with calls that take and return the pointers themselves.  Each key and value
is copied into a node of the map's own; what they point to isn't the map's, and Kill frees nothing of it.

Its main user is StandardLib's [`CMapUnknownUnknown`], the map under the object maps ([`CMapObject`]): it Inits one
with its own compare ([`CEmbeddedObject::CompareIndex`] for CMapObject, by the objects' indexes) and sets itself as
the map's data free and data IO callbacks, and [`CMapObject::Load`] fills one through
[`CMapTemplateTemplate::PutInSorted`].  [`CInputDeviceCopyContext`] maps each input description to its copy in five
of them, and [`SaveSFTContainer`] uses one.

Get, StartIteration and Iterate read the key and value as relaxed atomic loads ([`AtomicLoadPointer`]).  When
StandardLib loads an object that was a hollow, it rewrites, where they are, the keys and values that pointed to the
hollow, so a reader on another thread reads each word whole (StandardLib's `ThreadSafetyPlan.txt`, step 24d).  Put
copies with a plain copy.

Choosing a Collection lists it as a map for keys walked in order; anything else is a [`CHashMapPrimitiveTemplate`].
A walk is in the keys' order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

### [`CMapPtrPtr::Init(void)`]

Initialises the map empty, from [`gcSystemAllocator`], its keys ordered by address ([`ComparePtrPtr`]).  Put
replaces a key the map has.

### [`CMapPtrPtr::Init(CMallocator*)`]

Initialises the map as Init(void) does, from pcMalloc.

### [`CMapPtrPtr::Init(CMallocator*, DataCompare)`]

Initialises the map empty, from pcMalloc, its keys ordered by fKeyCompare.  Put replaces a key the map has.

- `fKeyCompare`: given pointers to two keys, so pointers to the pointers; it may compare what they point to, as
  [`CEmbeddedObject::CompareIndex`] does.

### [`CMapPtrPtr::Get`]

Finds pvKey's value, read as an atomic load.

- Returns: the value, or NULL if the map hasn't the key.  A NULL value looks the same: [`CMapBlock::HasKey`] tells
  them apart.

### [`CMapPtrPtr::Put`]

Puts pvKey in the map with pvData as its value, replacing the value a key it has had.

- Returns: false if the node couldn't be allocated.

### [`CMapPtrPtr::Remove`]

Removes pvKey and frees its node, telling the map's data free callback first if it has one.

- Returns: false if the map hadn't the key.

### [`CMapPtrPtr::StartIteration`]

Starts a walk of the map and gives its first key and value, each read as an atomic load.

- `psIterator`: where the walk has got to, for Iterate.
- `ppvKey`: gets the key; it mustn't be NULL.
- `ppvValue`: gets the value; it mustn't be NULL.
- Returns: false if the map is empty, leaving ppvKey and ppvValue as they were.

### [`CMapPtrPtr::Iterate`]

Moves the walk psIterator holds to the next key and gives it and its value, as StartIteration does.

- Returns: false when there are no more keys.
