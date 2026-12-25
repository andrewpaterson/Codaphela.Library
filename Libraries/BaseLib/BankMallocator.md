## [`CBankSource`]

Where a bank heap's banks come from, and where they go back to.  A [`CBankMallocator`] given one owns none of its
memory to begin with: it asks the source for each bank before it first uses it and tells the source when it is
done with it.  Libc65's heap under the HCP65's kernal has a source that maps a bank into the program with a
system call and unmaps it, and the kernal's main memory heap has one that takes banks no process has.

A bank is named by its address, a multiple of the bank size; for a heap whose memory starts part way through a
bank that is before the heap's first byte.  The heap doesn't give banks back in the pieces it took them in.  It asks
for a large allocation's banks a stretch at a time, leaving out the spares among them, which it has already.  It gives
them back in one call, or all but the first, and [`CBankMallocator::Kill`] gives every bank back one at a time.  The
heap doesn't own its source or free it.

### [`CBankSource::Acquire`]

Asks for uiCount neighbouring banks, the first at pvBank; each source writes its own.  The heap asks for one bank for
small blocks, and for each stretch of banks it hasn't got yet for a large allocation.

- Returns: true if all of them are the heap's now; false if not, with none of them taken.  The heap then tries
  another bank or run.

### [`CBankSource::Release`]

Gives back uiCount neighbouring banks, the first at pvBank, that the heap was given and no longer uses; each
source writes its own.

## [`CBankMallocator`]

A heap over banks of memory that come and go as it needs them.  On the W65C816 a bank is the 64KB that an index
register reaches all of from its start, so memory that code indexes mustn't cross one.  The heap is given a
range of memory and treats it as banks: the bank sized pieces that each start at a multiple of the bank size, of
which the first and the last can be parts of a bank.

- What fits in a bank, up to MaxSmall bytes, is a small block.  A [`CTrueMallocator`] allocates them, with a
  region for each bank the heap holds for them, so no small block crosses a bank.
- Anything larger has a run of whole neighbouring banks to itself and starts at the first one's start.  It has no
  header: which banks are its own is in the heap's table of banks.

A bank is asked of the [`CBankSource`] before it is used and given back when it empties, but for a number of
spares, which are kept so that a heap whose use rises and falls across a bank's end doesn't take and give back a
bank each time.  A heap with no source has all of its memory from the start, and its banks only change their
marks.

Each bank is one of six things ([`BANK_MALLOCATOR_FREE`] and the macros after it): free, which is not the heap's;
small, a region with blocks in it; spare, a region with none; large, a large allocation's first bank; more, one
of its banks after the first; and reserved, never the heap's.

Its two users, both on the W65C816:

- Libc65's heap, which `#!text malloc32`, `#!text realloc32` and `#!text free` call under a lock: 64KB banks,
  one spare, small blocks' banks lowest first.  Under the HCP65's kernal its source maps banks in and out and
  the banks of the kernal's maths tables are reserved; elsewhere it has no source.
- The kernal's main memory heap: one spare, banks highest first, over the banks no process has.

Sizes are lsize, and there are at most [`BANK_MALLOCATOR_MAX_BANKS`] banks.  Like [`CTrueMallocator`] it uses
nothing else of BaseLib, so a program that only uses Libc65 links it; it isn't a [`CMallocator`].  It isn't safe
between threads.  It doesn't check the pointers it is given: one that isn't in its memory indexes past its table
of banks.

### [`CBankMallocator::mcSmall`]

The allocator of the small blocks, with a region for each small or spare bank.

### [`CBankMallocator::mpcSource`]

Where banks are asked for and given back, or NULL for a heap whose memory is all there already.  Init sets it;
the heap doesn't own it.

### [`CBankMallocator::muiBankSize`]

A bank's size in bytes, a power of two.

### [`CBankMallocator::miBankShift`]

The power of two that muiBankSize is, for turning an address into a bank's number with a shift.

### [`CBankMallocator::muiFirst`]

The address the first bank starts at: a multiple of muiBankSize at or before muiStart.

### [`CBankMallocator::muiStart`]

The address of the first byte of the memory given to Init.

### [`CBankMallocator::muiEnd`]

The address after the last byte of the memory given to Init.

### [`CBankMallocator::muiNumBanks`]

How many banks the memory is, a part of a bank at either end counted.  It is 0 after Kill or an Init that
failed.

### [`CBankMallocator::muiSpares`]

How many empty banks the heap keeps and doesn't give back.  Init sets it.

### [`CBankMallocator::muiNumSpare`]

How many empty banks are kept now: the banks marked spare.

### [`CBankMallocator::mbHighFirst`]

Whether a new bank for small blocks is the highest free one, not the lowest.  Init sets it.

### [`CBankMallocator::muiNumLarge`]

How many large allocations there are.

### [`CBankMallocator::muiLargeBytes`]

The sizes of the large allocations' banks added up: whole banks, not the bytes asked for.

### [`CBankMallocator::muiPeakBytes`]

The most AllocatedBytes has been since Init.  UpdatePeak raises it.

### [`CBankMallocator::mauiBanks`]

What each bank is: one of the BANK_MALLOCATOR values, [`BANK_MALLOCATOR_FREE`] to
[`BANK_MALLOCATOR_RESERVED`].

### [`CBankMallocator::mauiBlocks`]

How many small blocks each bank has.  BlockCame adds one and BlockGone takes one off; it is 0 for a bank that
isn't small.

### [`CBankMallocator::Init`]

Initialises the heap over uiBytes of memory from pvMemory, in banks of uiBankSize, every bank free.  It takes no
bank from the source yet.

- `uiBankSize`: a power of two, of at most 65,535 of [`CTrueMallocator`]'s smallest blocks
  ([`TRUE_MALLOCATOR_MIN_BLOCK`]), as [`CBankMallocator::mauiBlocks`] counts a bank's in 16 bits: 512KB in a 32 bit
  build and 1MB in a 64 bit one.
- `pcSource`: where banks come from, or NULL if all the memory is the heap's already.
- `uiSpares`: how many empty banks to keep.
- `bHighFirst`: true to take small blocks' banks highest first, false for lowest first.
- Returns: false if uiBytes is 0, uiBankSize isn't a power of two or is too big, or the memory is more than
  [`BANK_MALLOCATOR_MAX_BANKS`] banks; the heap then has no banks and every Malloc returns NULL.

### [`CBankMallocator::Kill`]

Gives every bank the heap holds back to the source, one bank at a time, and marks them all free; then kills the
small blocks' allocator and sets the counts to 0.  It doesn't matter what is still allocated.

### [`CBankMallocator::Reserve`]

Marks the banks that uiBytes from pvMemory touch as reserved, so the heap never takes them.  Libc65 reserves the
banks of the kernal's maths tables in a process this way.  A range that runs past the heap's end is cut off
there.

- Returns: false, with nothing reserved, if uiBytes is 0, pvMemory isn't in the heap's memory, or one of the banks
  is the heap's already.

### [`CBankMallocator::Malloc`]

Allocates uiBytes: as a small block if they are no more than MaxSmall (MallocSmall), else as a run of whole banks
(MallocLarge).  It then raises the peak.

- Returns: the memory; NULL if no bank or run that the source gives holds it.

### [`CBankMallocator::Realloc`]

Changes pv's memory to uiBytes, keeping what fits.

- A small block that stays small is reallocated by the small blocks' allocator, in place if it can be and
  otherwise elsewhere in the banks the heap holds, the banks' block counts following it.
- A large allocation that still needs more than MaxSmall and fits the banks it has stays as it is; it keeps all
  its banks.
- Anything else is allocated afresh with Malloc, copied, and the old memory freed.  A large allocation never
  grows into the banks after it.

A NULL pv is Malloc.

- Returns: the memory, which may have moved; NULL, with pv as it was, if there is no room.

### [`CBankMallocator::Free`]

Gives pv's memory back.  A large allocation's banks go back to the source, but for the first if the heap is short
of spares (FreeLarge).  A small block is freed in its bank, and a bank left with no blocks becomes a spare or
goes back to the source (BlockGone).  A NULL pv is ignored.

### [`CBankMallocator::Size`]

Returns how many bytes pv's memory can hold: all of its banks for a large allocation, and what the small blocks'
allocator says for a small block ([`CTrueMallocator::Size`]).

### [`CBankMallocator::MaxSmall`]

Returns the most bytes a small block can be: the bank size less [`BANK_MALLOCATOR_OVERHEAD`], which covers a
region's and a block's headers.  The kernal asks it to refuse an allocation that must be in one bank and can't be.

### [`CBankMallocator::NumBanks`]

Returns how many banks the heap's memory is.

### [`CBankMallocator::NumHeld`]

How many banks are the heap's now: small, spare, or a large allocation's.  The tests check with it that banks go
back.

### [`CBankMallocator::GetBank`]

Returns what bank uiBank is, a BANK_MALLOCATOR value.  It doesn't check uiBank; the tests call it.

### [`CBankMallocator::NumAllocations`]

Returns how many allocations there are: the small blocks and the large allocations.

### [`CBankMallocator::AllocatedBytes`]

Returns the bytes allocated: the small blocks with their headers and the large allocations' whole banks.  The
kernal reports it as its heap's use.

### [`CBankMallocator::PeakBytes`]

Returns the most AllocatedBytes has been since Init, as Malloc and Realloc saw it.  The kernal reports it.

### [`CBankMallocator::Contains`]

Whether pv is in the heap's memory and in a bank the heap holds now.  It says nothing of whether pv is an
allocation.  Nothing calls it.

### [`CBankMallocator::IsValid`]

Whether the small blocks' allocator is valid and the table of banks agrees with it: every small bank has blocks
and the blocks add up to the allocator's count, every spare is empty and counted and there are no more than
asked for, each bank marked more follows a large allocation's bank, and the large allocations are counted.  For
tests.

### [`CBankMallocator::BankOf`]

Returns the number of the bank pv is in.  It doesn't check that pv is in the heap's memory.

### [`CBankMallocator::BankAddress`]

Returns the address bank uiBank starts at, which for the first bank can be before the heap's memory.

### [`CBankMallocator::BankStart`]

Returns where bank uiBank's memory starts: the bank's address, or the heap's first byte if that is later.

### [`CBankMallocator::BankEnd`]

Returns where bank uiBank's memory ends: the next bank's address, or the heap's end if that is sooner.

### [`CBankMallocator::IsWhole`]

Whether all of bank uiBank is in the heap's memory.  Only whole banks hold large allocations.

### [`CBankMallocator::Acquire`]

Asks the source for uiCount banks from bank uiBank ([`CBankSource::Acquire`]).

- Returns: what the source said; true when there is no source.

### [`CBankMallocator::Release`]

Gives uiCount banks from bank uiBank back to the source ([`CBankSource::Release`]).  It does nothing with no
source or for no banks.

### [`CBankMallocator::AcquireRun`]

Takes the uiCount banks from uiFirst for a large allocation, each of which is free or a spare.  It asks the
source for the free ones, each stretch of neighbours in one call, and then takes the spares out of the small
blocks' allocator and marks them free too.  It doesn't mark the run large; MallocLarge does.

- Returns: false if the source refused a stretch; the stretches it had given are given back first.

### [`CBankMallocator::ReleaseRun`]

Gives back the free banks from uiFirst up to uiEnd, each stretch of neighbours in one call: what AcquireRun had
been given when a later stretch was refused.

### [`CBankMallocator::TakeSmall`]

Makes the free bank uiBank a bank for small blocks: asks the source for it, adds its memory to the small blocks'
allocator as a region and marks it small, with no blocks yet.

- Returns: false if the source refused it, or if it is a part of a bank too small to be a region, in which case
  it is given back.

### [`CBankMallocator::BlockCame`]

Counts a small block that was put in pv's bank.  A spare bank becomes a small one.

### [`CBankMallocator::BlockGone`]

Counts a small block that left bank uiBank.  If it was the bank's last, the bank is marked spare when the heap
has fewer spares than it keeps; otherwise its region is taken out of the small blocks' allocator and the bank
goes back to the source.

### [`CBankMallocator::MallocSmall`]

Allocates uiBytes as a small block.  It tries the banks the heap holds first, any of them.  If none has room it
takes free banks one at a time, the highest first if mbHighFirst and else the lowest, and tries again in each; a
bank the block still doesn't fit, a part of a bank, is given back.

- Returns: the block, counted in its bank; NULL if no bank the source gives holds it.

### [`CBankMallocator::MallocLarge`]

Allocates uiBytes as whole banks: the highest run of enough neighbouring banks that are whole and free or spare,
and that the source gives.  It marks the first large and the rest more.  When the source refuses a run it tries
the run one bank lower.

- Returns: the first bank's address; NULL if there is no such run.

### [`CBankMallocator::LargeBytes`]

Returns how many bytes the large allocation that starts at bank uiBank has: that bank and the banks marked more
after it.

### [`CBankMallocator::FreeLarge`]

Frees the large allocation that starts at bank uiBank: marks its banks free and gives them back to the source.
If the heap has fewer spares than it keeps, it keeps the first bank as a spare, a region with no blocks, and
gives back the rest.

### [`CBankMallocator::UpdatePeak`]

Raises the peak to AllocatedBytes if that is more.
