## [`CSequenceConfig`]

What a sequence is made from: its directory, sync, block size and range.  [`CSequence::Init`] is given one in a
[`CLifeInit`], reads it, and keeps it until its Kill.  The class is the interface; [`CValueSequenceConfig`] is the
one implementation, holding each value in a field.

[`SEQUENCE_BLOCK_SIZE`], 256, is the block size a config has unless it is told another.

### [`CSequenceConfig::Kill`]

Does nothing: the interface holds nothing.

### [`CSequenceConfig::Getdirectory`]

Returns the directory the sequence's `Primary` and `Backup` folders are in.  [`CSequence::Init`] reads it once.

### [`CSequenceConfig::GetSync`]

Returns whether the sequence's file is synced to the disk each time it is written ([`EDurableSync`]).

### [`CSequenceConfig::GetBlockSize`]

Returns how many indices the sequence promises in its file at a time.  [`CSequence::GetNext`] writes the file once
for each block, and the indices of a block not handed out when the process dies are never handed out.

### [`CSequenceConfig::GetFirstIndex`]

Returns the first index a new sequence hands out, which is also the lowest a sequence's file may hold.

### [`CSequenceConfig::GetEndIndex`]

Returns one past the last index the sequence may hand out.  [`MAX_O_INDEX`] means no end.
