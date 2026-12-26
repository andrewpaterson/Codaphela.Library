## [`CSetTemplate`]

A sorted set of elements of type M, its calls typed.  It is a [`CSetBlock`] whose elements are all sizeof(M) bytes:
each function passes that size to CSetBlock's.  It is initialised, walked, written and killed through CSetBlock's
functions.  Init with a compare function compares two Ms with it; Init without one compares their bytes, which for an
M with padding compares the padding too.

Each M is copied with `#!text memcpy` into a node of its own, which the set owns: nothing is called on it when it is
copied in or freed, so M is a plain struct or number.  Put overwrites by default, replacing the copy that was there.

A walk is in key order only once nothing is held outside the sorted array ([`CSetBlock::Pack`]).  For a set that is
not walked in order, [`CHashSetTemplate`] is the one to use.  Nothing outside BaseLib's tests uses it (TestSet.cpp,
a set of ints compared by [`CompareInt`]).

### [`CSetTemplate::Get`]

Finds the element equal to psKey.

- Returns: the copy in the set, or NULL if it isn't there.

### [`CSetTemplate::Put`]

Copies psKey into the set ([`CSetBlock::Put`]).  An overwriting set replaces a copy already there with a new one.

- Returns: the copy in the set; NULL if it is already there in a set that doesn't overwrite.

### [`CSetTemplate::HasKey`]

Whether an element equal to psKey is in the set.

### [`CSetTemplate::Remove`]

Takes the element equal to psKey out of the set and frees its copy.

- Returns: false if it wasn't there.

### [`CSetTemplate::PutInSorted`]

Allocates a node for an M at iIndex of the sorted array, for the caller to fill through ppsKey
([`CSetBlock::PutInSorted`]).  An iIndex just past the last place adds one; at any other the node goes over the one
there, which isn't freed.  The order isn't checked.

- Returns: false if iIndex is further past the end of the sorted array, or there isn't the memory.

### [`CSetTemplate::Read`]

Reads a set [`CSetBlock::Write`] wrote, as [`CSetBlock::Read(CFileReader*, DataCompare, CLifeInit<CMallocator>*)`]
does, but refuses a file in which an element isn't `sizeof(M)` bytes.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the set.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read or a size was refused.  The set holds nothing then and needn't be
  killed.
