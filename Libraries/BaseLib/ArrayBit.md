## [`CArrayBit`]

An array of bits, 96 held in the object, with scans for set and clear bits.  It is for the seen-or-not of small
integer keys and for flags that run beside another array (a row's selected flag, a mesh's selected faces), where an
array of bool would take eight times the memory.  Bits are counted in [`lsize`], so on the W65C816 an array can hold
more bits than a [`size`] counts.

Bit number n is bit n modulo 8 of byte n divided by 8, the lowest bit first.  Up to 96 bits are kept in twelve bytes
of the object itself (u.aSmall), so a small array allocates nothing.  Past 96 the bits are in one block from the
array's mallocator (u.aLarge), exactly as many bytes as the bits need; the two share a union, and IsLarge says which
is in use from the count alone.  GetData returns the bytes either way.

How it is driven:

- Init makes it empty.  Read initialises it from a file instead, and must not follow an Init.
- It grows at the end only: Add adds one bit or a run of bits with their values, GrowBy and GrowTo add bits without
  giving them values.  Nothing removes a bit; ReInit empties the array.
- Get and Set read and write one bit by number and are checked: a bit past the end reads as false and isn't set.
  The forms that copy a run of bits (Get into a buffer, Set from one) aren't checked.
- CountSet, CountClear, FindSet and FindClear go over the bytes with the bit scans of [`IntegerHelper.h`]
  ([`CountBits`], [`FindNextSetBitLarge`], [`FindNextClearBitLarge`]), not a Get for each bit.
- Kill frees the block, if there is one.

Three things to know before using it:

- Bits added by GrowBy and GrowTo aren't cleared.  While the array is in the object they are zero, because Init
  zeroed the twelve bytes, but once it is in a block they are whatever the memory held.  Call Zero after growing, or
  set every bit before reading it.
- The block is never bigger than the bits need, so an array grown a bit at a time is reallocated at every eighth
  bit.  Grow it once with GrowTo where the size is known.
- No allocation is checked.  If the mallocator returns NULL the array writes through it.

There is no AND, OR or XOR of two arrays.

### [`CArrayBit::miNumBits`]

How many bits the array holds.  Init sets it to 0 and GrowBy adds to it; nothing lowers it.  Whether the bits are in
the object or in a block follows from it alone (IsLarge), which is why GrowBy moves the bits as it passes 96.

### [`CArrayBit::u`]

The bits, or where they are: a union of aSmall, the bits themselves while there are 96 or fewer, and aLarge, a
pointer to the block that holds them once there are more.  The two overlap, so writing one destroys the other;
GetData picks between them by IsLarge.

### [`CArrayBit::aLarge`]

The form of u for an array of more than 96 bits: a struct, SLarge, of one pointer, mpvData, to the block the bits
are in.  GrowBy allocates the block as the array passes 96 bits, copying the twelve bytes of aSmall into it before
it overwrites them with the pointer, and reallocates it after that.  Kill frees it.

### [`CArrayBit::aSmall`]

The form of u for an array of 96 bits or fewer: a struct, SSmall, of three uint32, ui, whose twelve bytes are the
bits themselves.  Init sets them to 0.

### [`CArrayBit::Init`]

Initialises the array with no bits and its twelve bytes zeroed.  Init(void) will allocate from
[`gcSystemAllocator`]; Init(pcMalloc) from pcMalloc.  Nothing is allocated until the array passes 96 bits.

### [`CArrayBit::Kill`]

Frees the block if the array has more than 96 bits, and forgets the mallocator.

### [`CArrayBit::Zero`]

Sets every byte the array's bits take to 0, which clears every bit (and the unused bits of the last byte).

### [`CArrayBit::ReInit`]

Kills the array and initialises it again with the same mallocator, leaving no bits.

### [`CArrayBit::GrowBy`]

Adds iNumBits bits at the end without giving them values.  It works out the bytes needed before and after:

- If the bits still fit in the object, or need no more bytes than before, it only adds to the count.
- If they fitted in the object and no longer do, it allocates a block for all of them and copies the old bytes into
  it.
- Otherwise it reallocates the block to the new size.

The bytes a new block or a reallocation adds aren't cleared, so the new bits hold whatever was there.  It doesn't
check the allocation: after a failed one the array's count is the new one and its block is NULL (the old block is
lost if it was a reallocation).

### [`CArrayBit::GrowTo`]

Grows the array to iNumBits bits with GrowBy, if it has fewer; it never shrinks it.  The new bits aren't given
values.

### [`CArrayBit::Get`]

Reads bits.  Get(iBit) returns whether bit iBit is set, and false for a bit past the end.  Get(pvDest, iDestOffset,
iOffset, iNumBits) copies a run of bits into the caller's buffer with [`CopyBits`], a bit at a time, and then clears
the buffer's bits from the end of the run up to the next whole byte.  The run isn't checked against the array's
size: one that passes the end reads outside the array.

- `pvDest`: the buffer the bits are copied to.
- `iDestOffset`: the bit of pvDest the first one goes to.
- `iOffset`: the first bit of the array to copy.
- `iNumBits`: how many bits.
- Returns: Get(iBit) whether the bit is set.

### [`CArrayBit::Add`]

Adds bits at the end with their values.  Add(bBit) grows the array by one bit and sets it to bBit.
Add(pvSource, iSourceOffset, iNumBits) grows it by iNumBits and copies that many bits into the new ones from
pvSource, starting at its bit iSourceOffset.

### [`CArrayBit::Set`]

Writes bits.  Set(iBit, bBit) sets bit iBit to bBit, and does nothing for a bit past the end.  Set(iOffset,
pvSource, iSourceOffset, iNumBits) copies a run of bits from the caller's buffer over the array's from bit iOffset
on, with [`CopyBits`], a bit at a time, leaving the others as they were.  The run isn't checked against the array's
size: one that passes the end writes outside the array, which in a small array is the rest of the object's twelve
bytes and then whatever follows the object.

- `iOffset`: the first bit of the array to write.
- `pvSource`: the buffer the bits are copied from.
- `iSourceOffset`: the bit of pvSource the first one comes from.
- `iNumBits`: how many bits.

### [`CArrayBit::CountSet`]

Returns how many of the array's bits are 1.  It counts with [`CountBits`], 32,768 bits a call, since CountBits
takes its length in a [`size`], which is 16 bits on the W65C816.  Unused bits of the last byte aren't counted.

### [`CArrayBit::CountClear`]

Returns how many of the array's bits are 0: the number of bits less CountSet.

### [`CArrayBit::FindSet`]

Returns the number of the first set bit at or after iStart ([`FindNextSetBitLarge`]).  A walk over the set bits
calls it again with the bit after the one returned.

- Returns: the bit's number; [`ARRAY_LARGE_ELEMENT_NOT_FOUND`] if no bit from iStart on is set, or iStart is past the
  end.

### [`CArrayBit::FindClear`]

Returns the number of the first clear bit at or after iStart ([`FindNextClearBitLarge`]): the first free slot, where
a set bit means a slot in use.

- Returns: the bit's number; [`ARRAY_LARGE_ELEMENT_NOT_FOUND`] if every bit from iStart on is set, or iStart is past
  the end.

### [`CArrayBit::Read`]

Reads an array that Write wrote.  It initialises the array itself, with the mallocator the file names
([`ReadMallocator`]), so it is called on one that isn't initialised: called on one that holds a block, it loses the
block.  It then reads the number of bits ([`CFileReader::ReadSize`], four bytes), grows to it and reads the bits'
bytes over the array's.

The number of bits is taken from the file as it is.  This is a bug, and a security risk if the file isn't trusted.
ReadSize sign extends the four bytes, so a count of 0xfffffff9 or more becomes a number so large that ByteSize wraps
round to 0.  The array then claims nearly every bit an lsize can count while its data pointer is NULL (the zeroed
twelve bytes, read as a pointer), Read returns true, and a later Get or Set of bit n reads or writes the byte at
address n divided by 8.  A count from 0x80000000 up is also sign extended, to a size no mallocator can give, and
GrowBy doesn't check the allocation.  SupportLib reads meshes' selections and tile layers from files this way.

- Returns: false if the file names no known mallocator, in which case the array isn't initialised, or if a read
  failed.

### [`CArrayBit::Write`]

Writes the array: its mallocator's name ([`WriteMallocator`]), the number of bits in four bytes
([`CFileWriter::WriteSize`]), then the bits' bytes ([`CFileWriter::WriteBits`]), the last byte whole.

- Returns: false if a write failed.

### [`CArrayBit::NumElements`]

How many bits the array holds.

### [`CArrayBit::GetData`]

Returns the bytes the bits are in: the object's own twelve when the array has 96 bits or fewer, else the block.  The
pointer changes when the array grows past 96 bits and may change at any growth after that.

### [`CArrayBit::ByteSize`]

Returns how many bytes iNumBits bits take: iNumBits plus 7, divided by 8.  It is about its argument, not the array.
Within 7 of the largest lsize the sum wraps round and the result is 0.

### [`CArrayBit::IsLarge`]

Whether the bits are in an allocated block: the array has more than 96 bits.

### [`CArrayBit::Print`]

Appends the bits to psz as the characters 1 and 0, the last bit first and bit 0 last, as a binary number is
written.  An empty array appends nothing.

### [`CArrayBit::Dump`]

Prints the bits as Print writes them, through a [`CChars`] it makes and kills ([`CCharsBase::DumpKill`]).  Nothing
calls it: it is for debugging.
