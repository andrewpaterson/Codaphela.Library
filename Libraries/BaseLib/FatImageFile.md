## [`CFatImage`]

A disk image file's FAT volume, changed in memory and saved to a file.  The image is an SD card's, as an emulator
uses it.  Open mounts its volume, the Put functions write files and folders on the volume, and Save writes the
image to a file: the one it came from, or another, as when a card a run starts from is copied to the card it runs
on.  Close drops what wasn't saved.

It is for putting many files on a card at once: the image is opened and saved once, not once a file.  It is
driven so:

1. Init.
2. Open, with the image file's name.
3. PutFile, PutDiskFile, PutDiskFolder and MakeFolder, any number of times.
4. Save, with the name of the file to write.  The image stays open, for more Puts and another Save.
5. Kill, or Close to open another image.

The image is never held whole.  Its sectors are read from the file as the volume asks for them, and only the
sectors written are kept in memory, until Save ([`CImageFileDrive`]).

A name on the volume is a FAT path: its parts separated by backslashes, starting with one, as in
`\Games\modplay.exe`.  It is given in UTF-8 and is Latin-1 on the volume ([`UTF8ToLatin1`]), and one with a character
Latin-1 hasn't is refused.  The folders a file is in are made if they aren't there.  A forward slash doesn't work as a
separator (MakeFolders).

The header's functions do one thing to an image file each and need no object:

- [`FatPutFileOnImage`] and [`FatPutDiskFileOnImage`] open the image, put one file on it and save it back, with
  one of these.  They leave the image as it was if the file can't be written.
- [`FatGetFileFromImage`] returns a file's bytes, allocated with `#!text malloc`, [`FatGetEntryFromImage`] a file's
  or folder's directory entry, and [`FatGetSpaceFromImage`] how many clusters the volume has, how many are free
  (counted from the FAT) and their size.  They read only the sectors they need and save nothing.

The HCP65 IDE's build makes a solution's card with one: it opens the card's base image, puts the programs and
their folders on it, and saves it as the card.  HCP65's emulator tests put their programs on a card with the
functions.  TestFatImageFile tests both.

### [`CFatImage::mcDrive`]

The image file as a drive ([`CImageFileDrive`]): it reads sectors from the file and keeps the written ones in
memory.

### [`CFatImage::mcVolume`]

The FAT volume mounted on the drive while the image is open.

### [`CFatImage::mbOpen`]

Whether an image is open: the drive initialised and its volume mounted.  Every other function returns false, or
does nothing, without it.

### [`CFatImage::Init`]

Marks no image open.  Call it before anything else.

### [`CFatImage::Kill`]

Closes the image, if one is open.  What wasn't saved is dropped.

### [`CFatImage::Open`]

Closes the image that is open, if any, then initialises the drive on the file szImage and mounts its volume.  If
the volume can't be mounted it unmounts, which frees what the failed mount made, and kills the drive.

- `szImage`: the image file's name.  It is only read, until Save.
- Returns: false if the file can't be read or has no FAT16 or FAT32 volume.  No image is open then.

### [`CFatImage::PutFile`]

Writes uiSize bytes as the file szName on the volume: makes the folders it is in (MakeFolders), opens the file
with a [`CFatFile`] to be made or emptied, writes the bytes and closes it.  A file that was there is replaced.
Nothing reaches the image file until Save.

This is a trap: when the folders can't be made, the file is closed without having been opened, and
[`CFatFile::Close`] then frees a cluster cache that was never initialised.

- `szName`: the file's path on the volume, as `\Games\modplay.exe`.
- `pvData`: the bytes.
- `uiSize`: how many.  With 0 the file is made empty.
- Returns: false if no image is open or the file can't be written: the volume is full, a folder it is in is a
  file, the name isn't one FAT takes.  Folders made before it failed stay, and the file's entry may.

### [`CFatImage::PutDiskFile`]

Reads the whole file szFile of this computer into memory ([`CFileUtil::ReadAll`]) and writes its bytes as szName
with PutFile.

- `szName`: the file's path on the volume.
- `szFile`: the file's name on this computer.
- Returns: false if szFile can't be read, or as PutFile.

### [`CFatImage::PutDiskFolder`]

Copies the folder szFolder of this computer, with every file and folder in it, onto the volume as the folder
szName.  It makes szName (MakeFolder), puts each of szFolder's files in it with PutDiskFile, then calls itself for
each of szFolder's folders.

The files go on in the order this computer lists them, which is by name ([`CFileUtil::FindAllFiles`]), so the
volume's directory lists them in that order too.  This computer's names are taken as UTF-8 on Linux and as Latin-1
elsewhere.  Files already on the volume with the same names are replaced,
and others are left.

- `szName`: the folder's path on the volume.
- `szFolder`: the folder's name on this computer.
- Returns: false if szFolder isn't a folder, if no image is open, or as soon as one folder or file can't be put;
  what was put before that stays.

### [`CFatImage::MakeFolder`]

Makes the folder szName on the volume, and the folders it is in, if they aren't there
([`CFatVolume::CreateDirectory`]).

- `szName`: the folder's path on the volume.
- Returns: false if no image is open or a folder can't be made.  True also if a file has the folder's name: the
  volume says only that the name is there.

### [`CFatImage::Save`]

Writes the image as it is now to the file szImage.  It unmounts the volume, which writes a FAT32 volume's free
cluster count and every changed sector to the drive, has the drive save ([`CImageFileDrive::Save`]), and mounts
the volume again for more Puts.

The file the image came from gets the changed sectors written into it.  Another file is made a copy of that one
with the changed sectors in it.

- `szImage`: the file to write.
- Returns: false if no image is open, or the volume couldn't be unmounted, saved or mounted again.  If it can't be
  mounted again the image is closed.

### [`CFatImage::Close`]

Unmounts the volume, kills the drive and marks no image open, if one was.  Changes not saved are dropped: the
drive only kept them in memory.

### [`CFatImage::MakeFolders`]

Makes each folder that szName is in, the outermost first: for `\Games\Mod\song.mod`, `\Games` then `\Games\Mod`.
It calls [`CFatVolume::CreateDirectory`] for the path up to each separator after the first character, and takes
both made and already there as done.  It doesn't make szName itself.  szName is in Latin-1 here, already converted.

It has two traps:

- It cuts the path at forward slashes as well as backslashes, but the volume separates a path's parts at
  backslashes only and takes no slash in a name.  A path with a forward slash so fails.
- A file with a folder's name counts as the folder being there.  The failure comes later, when something is put
  in it.

- `szName`: a file's or folder's path on the volume.
- Returns: false if the path is longer than [`FAT_MAX_PATH`] or a folder can't be made.
