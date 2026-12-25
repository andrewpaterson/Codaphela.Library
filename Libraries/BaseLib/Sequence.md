## [`CSequence`]

Hands out new indices in order, keeping its place in a durable file.  A Codabase's records are kept by index
([`OIndex`]) and the Codabase hands out none: [`CObjects`] takes each new object's index from a sequence it is given
beside its data connection ([`ObjectsInit(CDataConnection*, CSequenceConnection*)`]).  [`CSequenceFactory::Create`]
makes one over a directory, which is usually the Codabase's own.

The sequence hands out the indices from its config's first index ([`CSequenceConfig::GetFirstIndex`]) up to, and not
including, its end index ([`CSequenceConfig::GetEndIndex`]).  The usual config starts at [`FIRST_O_INDEX`] and has no
end ([`MAX_O_INDEX`]).

Its file is `Sequence.DAT` in the directory's `Primary` folder, with a backup `_Sequence.DAT` in `Backup`, written
through a [`CDurableFileController`] of the sequence's own.  The controller's marks have names of their own,
`Sequence_Mark1.Write` and `Sequence_Mark2.Rewrite`, so a Codabase in the same directory can commit on one thread
while the sequence writes on another.  The file holds one 64 bit number: the first index the sequence
hasn't promised.  The file isn't written for every index.  GetNext promises a block of them at a time (the config's
block size, [`SEQUENCE_BLOCK_SIZE`] unless told otherwise) and hands those out from memory.  So:

- After a crash the sequence starts from the number in the file.  The indices of the block that weren't handed out
  are never handed out, and none is handed out twice.
- Kill writes the next index to the file, so closing a sequence leaves no gap.
- Init recovers a write of the file that a crash interrupted before it reads it.

Two functions move the sequence forward by more than one.  ReserveRange takes a run of indices out of the sequence for
something else to hand out, such as a sequence limited to that range ([`CSequenceFactory::CreateRange`]).  Only the
tests use those two.  AdvanceTo starts the sequence above indices already in use: [`CLayeredConnection::AddReadOnly`]
calls it with each read-only layer's own next index.

A sequence whose Init failed hands out nothing: its fields are [`INVALID_O_INDEX`] and GetNext returns that.

If the file can't be written when GetNext needs a new block, GetNext fails: an index past what the file promises would
be handed out again by a sequence opened over the same directory later.

It isn't thread safe.

### [`CSequence::mcFileController`]

The durable file controller of the sequence's own `Primary` and `Backup` folders.  Init initialises it and recovers
through it, each write of the file is one of its brackets (Reserve), and Kill kills it.

### [`CSequence::moiNext`]

The index GetNext hands out next.  Init reads it from the file, or takes the config's first index when there is no
file.  GetNext adds one to it, and MoveNext sets it.  It is [`INVALID_O_INDEX`] if Init failed.

### [`CSequence::moiReserved`]

The number in the file: the first index not yet promised.  The indices from moiNext up to it can be handed out
without writing the file.  Reserve sets it when it has written the file.

### [`CSequence::moiEnd`]

One past the last index the sequence may hand out, taken from the config by Init.  [`MAX_O_INDEX`] means no end.

### [`CSequence::mcFile`]

The durable file that holds moiReserved, `Sequence.DAT` and its backup `_Sequence.DAT`.

### [`CSequence::mpcConfig`]

The config Init was given: where the directory, the sync setting, the block size and the range are read from.

### [`CSequence::mcConfig`]

Who frees the config.  Init takes that over from the [`CLifeInit`] it is given, and Kill kills and frees the config if
it was made to be.

### [`CSequence::Init`]

Initialises the sequence from cConfig and reads where it had got to.  It initialises the file controller over the
config's directory with the config's sync setting, recovers an interrupted write, and reads the next index from the
file in a bracket of its own.  With no file yet, the next index is the config's first.

It fails, logged, if the controller or the file can't be initialised, the recovery or the read fails, or the index read
is outside the config's range, as it is when a range-limited sequence is opened over another sequence's directory.  The
sequence then hands out nothing, and still needs Kill.

- Returns: false if the sequence can't be used.

### [`CSequence::Kill`]

Writes the next index to the file if indices of the last block are left over, so they are handed out next time, then
kills the file, the controller and the config.  A failed write is logged and those indices are lost.

### [`CSequence::GetNext`]

Returns the next index and moves on by one.  When that passes what the file promises, it first writes the file with
the next block promised (Reserve), a block being the config's block size, cut short at the end of the range.  If the
write fails it doesn't move on, and the next call tries the write again.

- Returns: the index, or [`INVALID_O_INDEX`], logged, when the range is used up, the file can't be written or Init
  failed.

### [`CSequence::PeekNext`]

Returns the index GetNext would hand out, without handing it out.

### [`CSequence::GetEnd`]

Returns one past the last index the sequence may hand out.  The tests read it.

### [`CSequence::ReserveRange`]

Takes iCount indices out of the sequence, starting at the next one: GetNext never hands them out.  The file is
written first when the range passes what it promises (MoveNext), so the range isn't handed out after a crash either.
Only the tests call it.

- Returns: the first index of the range, or [`INVALID_O_INDEX`] if iCount isn't positive, the range doesn't fit
  before the end, Init failed, or the file couldn't be written.

### [`CSequence::AdvanceTo`]

Makes the next index at least oiNext, writing the file first when that passes what it promises (MoveNext).  It never
moves the sequence back: an oiNext at or below the next index changes nothing and returns true.

- Returns: false, logged, if oiNext is past the sequence's end, Init failed, or the file couldn't be written.

### [`CSequence::ReadIndex`]

Reads the number in the file.  It must be called in a bracket of the controller.

- Returns: the number; the config's first index if there is no file; [`INVALID_O_INDEX`] if the file is there and can't
  be opened or read, as starting again would give indices that are used.

### [`CSequence::WriteIndex`]

Writes oi to the file as its 64 bit number.  It must be called in a bracket of the controller.

- Returns: false if the write failed.

### [`CSequence::Reserve`]

Writes oiReserved to the file in a bracket of its own, and makes it moiReserved once the bracket has ended.  A number
below the next index is raised to it, so the file never promises less than was handed out.  It can lower what the
file promises, which is how Kill gives back a block's unused part.

- Returns: false if the bracket or the write failed; moiReserved is then unchanged.

### [`CSequence::MoveNext`]

Sets the next index to oiNext and, if that passes what the file promises, writes the file with exactly oiNext
(Reserve).  If the write fails it puts the next index back and logs the error.

- Returns: false if the file couldn't be written.
