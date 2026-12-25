## [`CMemoryDrive`]

A drive whose sectors are one block of memory, all zeros to start with.  Sector n is the bytes from n times the sector
size; reading and writing copy them (memcpy), and erasing fills them with zeros.  It is a [`CFileDrive`], so a
[`CFatVolume`] can be formatted and mounted on it with no disk.

Who uses one:

- BaseLib's FAT tests format and mount volumes on it, and give it to the caches they test.
- HCP65's emulator puts a card in a socket from bytes ([`CHCP65SDCard::InsertCard`]): it copies the bytes into the
  block through GetMemory, and writes the block out to save the card ([`CHCP65SDCard::SaveCard`]).
- HCP65's assembler and compiler tests give one to the simulated computer their programs run on, as its storage device
  ([`CAsm65Memory::SetDrive`] keeps it), and the IDE's build tests use one too.

The block is allocated whole when the drive is made, so a large drive costs its whole size at once;
[`CImageFileDrive`] is the drive that keeps only what was written.

### [`CMemoryDrive::mpvData`]

The block: muiDataSize bytes, malloc'ed by Init and freed by Kill.  NULL if Init couldn't allocate it.  GetMemory
returns it.

### [`CMemoryDrive::muiDataSize`]

The block's size in bytes, a whole number of sectors.  Init sets it and allocates that much; nothing else reads it
(Erase without arguments works its size out from the sector count).

### [`CMemoryDrive::Init`]

Initialises the drive for uiSizeInBytes bytes in sectors of uiSectorSize bytes: rounds the size up to whole sectors,
allocates the block and fills it with zeros.  It doesn't free a block an earlier Init allocated.

- `uiSizeInBytes`: the drive's size; a part sector at the end becomes a whole one.
- `uiSectorSize`: how many bytes a sector holds.
- Returns: false if the block couldn't be allocated, or is 4GB or more on a 32 bit target; the drive then has no
  sectors.

### [`CMemoryDrive::Kill`]

Frees the block.  It leaves the sector count as it was, so a Read or Write after Kill would copy to or from a NULL
block.

### [`CMemoryDrive::Read`]

Copies sectors out of the block into pvData: one sector, or uiNumSectors from uiSector on.  Asking for no sectors
copies nothing and succeeds if uiSector is on the drive.

- Returns: false if uiSector, or the last sector asked for, is past the drive's end.

### [`CMemoryDrive::Write`]

Copies sectors from pvData into the block: one sector, or uiNumSectors from uiSector on.  Asking for no sectors copies
nothing and succeeds if uiSector is on the drive.

- Returns: false if uiSector, or the last sector asked for, is past the drive's end.

### [`CMemoryDrive::Erase`]

Fills sectors with zeros.  Erase(uiStartSector, uiStopSectorInclusive) fills that range, both ends included.
Erase(void) fills every sector, as many as muiMaxSector says: after [`CFileDrive::SetMaxSectorForTesting`] has made it
larger than the block, that writes past the block's end.

- Returns: Erase(void) always true; the range's false if either end is past the drive's end or the range is backwards.

### [`CMemoryDrive::GetMemory`]

Returns the block, so a caller can fill the drive with an image or write it out whole.  NULL if Init failed or after
Kill.

### [`CMemoryDrive::AreOnDrive`]

Whether uiSector, and the uiNumSectors sectors from it on, are all below the drive's end.  With no sectors only
uiSector is asked about.  Read and Write call it.
