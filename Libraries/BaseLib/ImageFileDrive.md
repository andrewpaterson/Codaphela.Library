## [`CImageFileDrive`]

A disk image file as a drive, its written sectors kept in memory until saved.  The image is an SD card's, a file of
whole sectors one after another, and the drive is a [`CFileDrive`], so a [`CFatVolume`] is mounted on it as on any
other.

The image is never held whole.  A sector is read from the file each time it is asked for, unless it was written or
erased since: a sector written is kept in memory, a block each, in a map from its number (mmChanged), and an erased
one is kept there as no block and reads as zeros.  So a 512 MB card costs what was written to it, not 512 MB in one
piece, which a 32-bit process, its address space broken up by threads, often hasn't.  [`CMemoryDrive`] is the drive
that holds everything.

How it is driven:

- Init opens the image file to be read, and keeps it open until Kill.  The file is never opened to be written
  through that handle.
- Read, Write and Erase are the volume's, through [`CFileDrive`].  Nothing they do reaches the file.
- Save writes the changed sectors: into the drive's own file, which then holds them and the drive forgets them, or
  into another file, made a copy of the drive's first, and the drive keeps them.
- Kill frees the changed sectors.  What wasn't saved is dropped.

Who uses one:

- [`CFatImage`] opens a card's image with one and mounts its volume, to put files on the card.  The functions of
  [`FatImageFile.h`] that read one file, entry or free count from an image use one too, and save nothing.
- HCP65's emulator puts an image file in a card socket as one ([`CHCP65SDCard::InsertCard`]) and saves the card with
  Save ([`CHCP65SDCard::SaveCard`]).
- TestImageFileDrive tests it alone.

A part sector at the end of the file isn't one of the drive's sectors: Init divides the file's size by the sector
size and drops the remainder.

### [`CImageFileDrive::mcImage`]

The image file, open to be read from Init until Kill.  Read seeks and reads it.  Save closes it while it writes the
changes into the same file through another handle, and opens it again.

### [`CImageFileDrive::mszImage`]

The image file's name as a full path, which Init makes from the name it is given ([`CFileUtil::FullPath`]).  Save
compares the name it is given with it, to tell the drive's own file from another, and copies the file by it.

### [`CImageFileDrive::mmChanged`]

The sectors written or erased since the image was opened, or since it was last saved over its own file: a map from
a sector's number to its bytes.  The bytes are a block of one sector, allocated by Write (`#!text malloc`); an
erased sector has its number in the map with NULL for its block.  FreeChanged frees the blocks and empties the map.

### [`CImageFileDrive::mbOpen`]

Whether the image file is open.  Init sets it from opening the file, Kill clears it, and Save sets it again from
opening the file after writing into it.  Read, Write, Erase and Save return false while it is false.

### [`CImageFileDrive::Init`]

Initialises the drive over the image file szImage, in sectors of uiSectorSize bytes, and opens the file to be read.
It sets the sector count to the file's size divided by the sector size.  Kill the drive whether Init returns true
or false: the name, the map and the file object are initialised before the file is opened.

- `szImage`: the image file's name; it is kept as a full path.
- `uiSectorSize`: bytes a sector, 512 if not given.
- Returns: false if the file can't be opened, or is empty.

### [`CImageFileDrive::Kill`]

Frees the changed sectors and the map, closes the image file if it is open, and frees the file object and the name.
Changes that weren't saved are lost.

### [`CImageFileDrive::Read`]

Reads sectors into pvData: Read(uiSector, pvData) reads one, by calling the other with a count of 1;
Read(uiSector, uiNumSectors, pvData) reads uiNumSectors from uiSector on.  It reads them all from the file in one
read, and then, if any sector at all has changed, looks each of them up in mmChanged: a sector written has its
block copied over what the file gave, and an erased one is filled with zeros.

- Returns: false if the image isn't open, a sector is past the drive's end, or the file can't be read.

### [`CImageFileDrive::Write`]

Keeps sectors from pvData in memory: Write(uiSector, pvData) keeps one, by calling the other with a count of 1;
Write(uiSector, uiNumSectors, pvData) keeps uiNumSectors from uiSector on.  Each sector gets a block in mmChanged,
allocated if it has none (it is new, or was erased), and its bytes are copied into the block.  Nothing is written
to the file; Save does that.

- Returns: false if the image isn't open, a sector is past the drive's end or there is no memory for one, when the
  sectors before it are kept.

### [`CImageFileDrive::Erase`]

Marks the sectors from uiStartSector to uiStopSectorInclusive, both included, as erased: each gets an entry in
mmChanged with no block, and a block it had is freed.  An erased sector reads as zeros and Save writes it as zeros,
as [`CMemoryDrive`]'s erase leaves it.  It takes an entry a sector, so erasing a large range costs a map entry for
each sector of it.

- Returns: false if the image isn't open, either sector is past the drive's end, or the range is backwards; false too,
  with the sectors before it erased, if there was no memory for a sector's entry.

### [`CImageFileDrive::Save`]

Writes the image as it is now to the file szImage.  It makes szImage a full path and compares it with the drive's
own, so `Output/Card.img` and `./Output/Card.img` are known as the same file.

- The drive's own file: it closes the file, writes the changed sectors into it through a handle of its own
  (WriteChanges), frees them if they were all written (FreeChanged), and opens the file to be read again.  If a
  write fails, the file is left partly written and the drive keeps every change.
- Another file: it copies the drive's file to szImage ([`CFileUtil::Copy`]), replacing what is there, and writes the
  changed sectors into the copy.  The drive keeps the changes and goes on reading its own file, so a later Save
  writes them again.  The drive's own file can't be copied over itself, which is why the names are compared.

- Returns: false if the image isn't open, the file can't be copied or written, or the drive's own file can't be
  opened again (the drive then answers nothing until it is killed).

### [`CImageFileDrive::NumChanged`]

How many sectors were written or erased since the image was opened or last saved over its own file: the entries in
mmChanged.  TestImageFileDrive checks with it that a sector written twice is kept once, and that a save to another
file keeps the changes.

### [`CImageFileDrive::WriteChanges`]

Opens the file szImage to be read and written, and writes each sector in mmChanged at its place in it: the sector's
block, or a sector of zeros for an erased one.  It stops at the first seek or write that fails.  The file must be
as big as the drive already: the drive's own file, or a copy of it.  It doesn't change mmChanged.

- Returns: false if the file can't be opened, there is no memory for the sector of zeros, a sector can't be written, or
  the file can't be closed.

### [`CImageFileDrive::FreeChanged`]

Frees every changed sector's block and empties mmChanged, so every sector is read from the file again.  Kill calls
it, and Save after it has written the changes into the drive's own file.
