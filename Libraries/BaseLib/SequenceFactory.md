## [`CSequenceFactory`]

Makes a sequence over a directory, whole or limited to a range.  It has no fields: its two functions each make a
[`CValueSequenceConfig`], allocate a [`CSequence`] and initialise it with the config, which the sequence then owns.
The caller kills and frees the sequence ([`SafeKill`]).

The directory is usually a Codabase's own: the sequence's file is `Sequence.DAT` in its `Primary` folder, beside the
Codabase's `Index` and `Names`.

### [`CSequenceFactory::Create`]

Makes a sequence that hands out indices from [`FIRST_O_INDEX`] with no end.

- `szDirectory`: the directory the sequence's `Primary` and `Backup` folders are in.
- `eSync`: whether each write of the sequence's file is synced to the disk ([`EDurableSync`]).
- `uiBlockSize`: how many indices the sequence promises in its file at a time.
- Returns: the sequence, or NULL if [`CSequence::Init`] failed.

### [`CSequenceFactory::CreateRange`]

Makes a sequence that hands out indices only from oiFirst up to, and not including, oiEnd: a range another sequence
gave up with [`CSequence::ReserveRange`].  A directory that already holds a sequence's file must hold one whose next
index is in the range.  Only the tests call it.

- Returns: the sequence, or NULL if [`CSequence::Init`] failed.
