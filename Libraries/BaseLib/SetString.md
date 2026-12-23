## [`CSetString`]

A sorted set of strings, compared with or without regard to case.  It is a [`CSetBlock`] whose elements are strings
with their terminating 0, compared by [`StringCompare`] or [`StringInsensitiveCompare`].  Each string is copied into a
node of its own, and the set owns the copies.  An empty string can't be put in it.

It is not for new code: [`CHashSetString`] does the same with one hash and one compare a look-up, where this set
searches its sorted array and then each of its four holding arrays, comparing strings through a function pointer at
each step.  HCP65-IDE's NotForNewCode check reports a use of it on a line a commit changes.  Nothing outside
BaseLib's tests uses it (TestSet.cpp, TestSetBlock.cpp).

Put overwrites by default (Init's bOverwrite): a string put again replaces the copy that was there, so a pointer to
the old copy is left dangling.  A walk ([`CSetBlock::StartIteration`], [`CSetString::GetKeysAsString`]) is in order
only once nothing is held outside the sorted array ([`CSetBlock::Pack`]).

The file Write writes is a bool, whether the set is case sensitive, then the set as [`CSetBlock::Write`] writes it.
Read takes the compare function from that bool.

### [`CSetString::Init`]

Initialises the set empty, comparing with or without regard to case.  The form without a mallocator uses
[`gcSystemAllocator`].

- `pcMalloc`: allocates the copies and the arrays.
- `bCaseSensitive`: true to compare with [`StringCompare`], false with [`StringInsensitiveCompare`].
- `bOverwrite`: whether Put replaces a string already there (true) or refuses it.

### [`CSetString::Kill`]

Frees every copy and the arrays ([`CSetBlock::Kill`]).

### [`CSetString::Get`]

Finds the copy of szKey in the set.

- Returns: the copy, or NULL if it isn't there or szKey is NULL.

### [`CSetString::Put`]

Copies szKey, with its terminating 0, into the set.  If it is there already, an overwriting set replaces the old copy
with a new one, and one that doesn't overwrite logs an error.

- Returns: the copy in the set; NULL if szKey is NULL or empty, already there in a set that doesn't overwrite, or
  longer than [`MAX_KEY_SIZE`].

### [`CSetString::Remove`]

Takes szKey out of the set and frees its copy.

- Returns: false if it wasn't there, or szKey is NULL or empty.

### [`CSetString::Has`]

Whether szKey is in the set; false for NULL or an empty string.

### [`CSetString::WriteCaseSensitivity`]

Writes whether the set is case sensitive, as a bool.

- Returns: false if the write failed.

### [`CSetString::Write`]

Writes whether the set is case sensitive, then the set ([`CSetBlock::Write`]).  It writes the set even if the bool
couldn't be written.

- Returns: false if either write failed.

### [`CSetString::ReadCaseSensitivity`]

Reads the bool WriteCaseSensitivity wrote.

- Returns: the compare function it stands for, or NULL if the read failed.

### [`CSetString::Read`]

Reads a set Write wrote: the case sensitivity, then the set, with the compare function the bool stands for
([`CSetBlock::Read(CFileReader*, DataCompare, CDataIO*, CDataFree*)`]).  The set must not be initialised: Read
initialises it.  The form without callbacks reads the strings itself and has no free callback.

- `pcFileReader`: the file.
- `pcDataIO`: reads each string; it is handed the node, not the string.
- `pcDataFree`: told of each node as it is freed; NULL for nothing.
- Returns: false if the file couldn't be read, or one of the strings doesn't end in its zero, which the compares would
  read past.  The set is killed then, and needn't be killed again.

### [`CSetString::IsCaseSensitive`]

Whether the set compares with [`StringCompare`].

### [`CSetString::SetCaseSensitive`]

Sets the compare function new nodes and look-ups use.  Strings already in the set keep the function they were put
with ([`SSNode::fCompare`]) and aren't sorted again, so on a set that isn't empty the two functions are mixed and a
look-up can miss.  Call it only while the set is empty.

### [`CSetString::GetKeysAsString`]

Appends every string to pszDest, szSeparator between each two, in the order a walk visits them: the sorted array's,
then each holding array's.

### [`CSetString::CalculateCompareFunc`]

Returns [`StringCompare`] for a case sensitive set, else [`StringInsensitiveCompare`].
