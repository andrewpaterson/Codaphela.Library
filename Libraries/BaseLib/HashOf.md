## [`SHashOf`]

The default HASH of a hash map or set: for a key whose bytes are all it is.  A `HASH` is a template parameter of the
hash maps and sets, the third of [`CHashMapTemplate`] and the second of [`CHashSetTemplate`]: a struct of two static
functions that says what a key hashes to and how two keys are compared.  The templates call `HASH::Hash` inline on
every look-up and give `HASH::Equals()` to the table once, at Init ([`CHashBlockBase::Init`]).  SHashOf is the one
used when none is named, and is right for an integer, an enum, a pointer, or a struct with no padding.

A key needs a `HASH` of its own in two cases.  A struct with padding does: the padding's bytes aren't cleared, so two
equal keys can hash and compare differently.  So does a key that points at what it means, as [`SHashText`] points at
its text ([`SHashOfText`]).  Such a struct declares the same two functions.

The header also has the pieces a `HASH` is made of:

- [`HashEquals`] is the type of the compare: it is given the key the map was asked about and the key kept in an
  entry, and returns whether they are the same key.
- [`HashMix32`] and [`HashMix64`] multiply a number by a constant and fold its high bits into its low ones.  The table
  takes a hash's low bits, and an address's low bits are always 0, so a key used unmixed would crowd a few slots.
- [`HashBytes`] is FNV-1a over a run of bytes ([`FNVHash32`]) finished by [`HashFNVFinish`], which folds the high bits
  down: FNV-1a's low bits depend only on the low bits of each byte.

The hash is a [`uint32`] on every target, and depends only on the key's bytes, so it is the same in every build of
one byte order.

### [`SHashOf::Hash`]

Returns the hash of the key pKey points to, chosen by the key's size, which the compiler knows.  A key of up to 4
bytes is copied into a zeroed [`uint32`] and mixed by [`HashMix32`]; one of up to 8 into a zeroed [`uint64`] and
mixed by [`HashMix64`]; a longer one is hashed byte by byte ([`HashBytes`]).  Every byte of the key counts, padding
included.

### [`SHashOf::Equals`]

Returns NULL, which tells the table to compare keys by their bytes ([`CHashBlockBase::KeysEqual`]).
