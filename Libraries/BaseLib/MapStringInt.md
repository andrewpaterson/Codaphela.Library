## [`CMapStringInt`]

A sorted map from text to int32, not for new code (Collection Choice).  It is [`CMapStringPrimitive`]`<int32>` and
declares nothing of its own: Put takes the number itself and Get returns a copy of it, or -1, or a value the caller
names, for a key the map hasn't ([`CMapStringPrimitive::Get`]).  The keys are copied into the map and compared by
[`StringCompare`], or without regard to case if Init says ([`CMapStringBlock::Init`]); an empty text can't be a key.

It is not for new code.  [`CHashMapString`]`<int32>` finds a key by hashing it once and comparing it once, where this
map makes a binary search of string compares through a function pointer, and it allocates no key apart, where this map
allocates a node for each.  The Collection Choice page says so, and the HCP65 IDE's analysis reports one used on a line
a change touches ([`CNotForNewCode`]).  It is kept where the keys are walked in order, and where code that has one
hasn't been changed for another reason.

Many classes still keep one.  In BaseLib, [`CChunkFile`] numbers its chunk names with one and [`CTypeNames`] finds a
type by its name; StandardLib counts in them ([`CObjects`]), and most of the rest are the HCP65 IDE's inspections.

A walk ([`CMapBlock::StartIteration`]) hands back each key's text and a pointer to its number; it is in the keys'
order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.
