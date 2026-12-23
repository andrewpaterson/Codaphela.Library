## [`CValueSequenceConfig`]

A sequence config that holds its values in fields.  Create and CreateRange each allocate one, initialise it and
return it in a [`CLifeInit`] marked to be killed and freed by whatever takes it, which is the [`CSequence`] it is
given to.  [`CSequenceFactory`] makes its sequences this way.

The directory is kept as the pointer it was given, not copied.  [`CSequence::Init`] is the only reader, so the
string must last until then.

### [`CValueSequenceConfig::mszDirectory`]

The directory the sequence's folders are in: the caller's string, not a copy.

### [`CValueSequenceConfig::meSync`]

Whether the sequence's file is synced to the disk each time it is written.

### [`CValueSequenceConfig::muiBlockSize`]

How many indices the sequence promises in its file at a time.

### [`CValueSequenceConfig::moiFirst`]

The first index a new sequence hands out.

### [`CValueSequenceConfig::moiEnd`]

One past the last index the sequence may hand out.

### [`CValueSequenceConfig::Init`]

Sets the fields from its arguments.  The form without a range sets the range to all the indices: from
[`FIRST_O_INDEX`] with [`MAX_O_INDEX`] as its end.

- `szSubDirectory`: the directory, kept as this pointer.
- `uiBlockSize`: how many indices to promise at a time, [`SEQUENCE_BLOCK_SIZE`] if not given.

### [`CValueSequenceConfig::Kill`]

Calls [`CSequenceConfig::Kill`], which does nothing: the config owns nothing.

### [`CValueSequenceConfig::Getdirectory`]

Returns mszDirectory.

### [`CValueSequenceConfig::GetSync`]

Returns meSync.

### [`CValueSequenceConfig::GetBlockSize`]

Returns muiBlockSize.

### [`CValueSequenceConfig::GetFirstIndex`]

Returns moiFirst.

### [`CValueSequenceConfig::GetEndIndex`]

Returns moiEnd.

### [`CValueSequenceConfig::Create`]

Allocates a config for a sequence over all the indices and returns it in a [`CLifeInit`] that says its taker kills
and frees it.

### [`CValueSequenceConfig::CreateRange`]

Allocates a config for a sequence that hands out indices only from oiFirst up to, and not including, oiEnd, and
returns it as Create does.
