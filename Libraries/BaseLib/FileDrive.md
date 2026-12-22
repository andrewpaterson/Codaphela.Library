## [`CFileDrive`]

A drive of fixed-size sectors, which a FAT volume reads and writes.  [`CFatVolume`] is mounted on one
([`CFatVolume::Mount`]), and it, its sector cache ([`CFatInfoSectorCache`]), its cluster cache ([`CFatClusterCache`])
and [`FatFormat`] reach the storage only through it: they read, write and erase whole sectors by number.

A drive is made by a class derived from it, which says where the sectors are:

- [`CMemoryDrive`] holds them in one block of memory, for tests and for a card the HCP65 emulator is given as bytes.
- [`CImageFileDrive`] reads them from a disk image file and keeps the ones written in memory until it is saved.
- HCP65's kernal's [`CKernalSDCard`] reads and writes a real SD card.
- The FAT tests have a drive of their own that keeps only the sectors written.

A derived Init calls [`CFileDrive::Init`] for the sector size, then sets muiMaxSector to how many sectors it has.

### [`CFileDrive::muiMaxSector`]

How many sectors the drive has, so one more than the last sector's number (the header's "Not inclusive").  Init sets
it to 0; a derived Init sets it once it knows the size, and the derived Read, Write and Erase check sector numbers
against it.  GetTotalSectors returns it less one, and SetMaxSectorForTesting replaces it.

### [`CFileDrive::muiSectorSize`]

How many bytes a sector holds, set by Init and returned by GetSectorSize.  The derived drives copy this many bytes a
sector.

### [`CFileDrive::Init`]

Sets the sector size and leaves the drive with no sectors (muiMaxSector 0).  It is not virtual: each derived class has
an Init of its own, with its own arguments, which calls this one first.

### [`CFileDrive::Kill`]

Frees what the drive holds; each derived class says what that is.

### [`CFileDrive::Read`]

Reads sectors into pvData: Read(uiSector, pvData) reads one, Read(uiSector, uiNumSectors, pvData) reads uiNumSectors
from uiSector on. pvData must hold that many sectors' bytes.

- Returns: false if a sector is past the drive's end or can't be read.

### [`CFileDrive::Write`]

Writes sectors from pvData: Write(uiSector, pvData) writes one, Write(uiSector, uiNumSectors, pvData) writes
uiNumSectors from uiSector on.

- Returns: false if a sector is past the drive's end or can't be written.

### [`CFileDrive::Erase`]

Erases the sectors from uiStartSector to uiStopSectorInclusive, both included.  [`CFatVolume::EraseClusterContents`]
and [`CFatVolume::InitializeDirectoryCluster`] erase a cluster's sectors this way.  [`CMemoryDrive`] and
[`CImageFileDrive`] fill an erased sector with zeros; what a real card's erase leaves is the card's.

- Returns: false if the range is past the drive's end, backwards, or can't be erased.

### [`CFileDrive::GetTotalSectors`]

Returns muiMaxSector less one, which is the last sector's number, not how many sectors there are.  [`FatFormat`]
and [`FatFormatPartitioned`] take it as the drive's size, so a volume they format leaves the last sector unused.
[`CFatVolume::FindBiosParameterBlock`] skips a partition that would reach past it, so one that ends on the drive's last sector is skipped.  HCP65's kernal
adds the one back to show a card's sectors ([`KernalStartUp`]), and TestImageFileDrive checks for the last sector's
number, so the one less is known; whether FatFormat and the partition check mean to use it the code doesn't say.  On a
drive with no sectors it wraps round to the largest uint64.

### [`CFileDrive::GetSectorSize`]

Returns how many bytes a sector holds.

### [`CFileDrive::GetPageSize`]

Returns the drive's page size in sectors: 1 here, and no drive overrides it.  What a page is to a drive (a flash
device's erase unit, say) the code doesn't say.  [`CFatVolume::AllocateClusters`] (through
[`CFatVolume::GetPageSize`]) rounds a cluster allocation up to whole pages when a page is larger than a cluster.

### [`CFileDrive::SetMaxSectorForTesting`]

Replaces muiMaxSector, so the drive claims another size, and returns what it was.  TestFat32 sets its test drive, made
for 4 MB, to claim 4 GB while [`FatFormat`] formats it, and then puts its own size back.  The derived Read and Write
check sector numbers against the new size: [`CMemoryDrive`], given a size larger than its memory, would read and write
past the end of its block.

- Returns: the size it replaced, to put back afterwards.
