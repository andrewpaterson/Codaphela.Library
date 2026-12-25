## [`CPackFilePacker`]

Packs a folder into a pack file on disk, unpacks one, or lists its files.  Each call makes its own [`CPackFiles`] over
a [`CDiskFile`], does its work and kills it, so a packer holds nothing and needs no Init or Kill.  The
[`PackDirectory`] function in this header packs with a packer of its own.  TestPackFilesPacker packs folders and
compares each result with a .PAK file kept as test input, byte for byte, then unpacks one.

Pack, Unpack and the List that takes a path make the pack file's path full against the current directory
([`CFileUtil::FullPath`]).  Each returns false if the file can't be opened as a pack ([`CPackFiles::Init`]): one that
isn't a pack or whose names were never written, or, for Pack, one that can't be made.

### [`CPackFilePacker::Pack`]

Packs every file under szSourceDirectory, its subdirectories' too, into a new pack file at szDestPakFile.  It deletes
any file at szDestPakFile first, then adds the folder's files ([`CPackFiles::AddDirectory`]) and closes the pack,
which writes its names ([`CPackFiles::Close()`]).  A file that failed part way is left there.

- `szSourceDirectory`: the folder to pack; each file's path in the pack is its path under it.
- `szPackDirectory`: the directory in the pack to put the files under, or NULL for the pack's root.
- Returns: false if the pack can't be made, the folder can't be listed, a file can't be added or the names can't be
  written, logging "Failed to pack.".  An empty folder makes a pack with no files.

### [`CPackFilePacker::Unpack`]

Writes every file in the pack file at szSourcePakFile under szDestDirectory ([`CPackFiles::Unpack`]), replacing
files already there.

- `bRemoveDestDir`: removes szDestDirectory first, with everything in it, once the pack is open.
- Returns: false, logging an error, if there is no pack file at szSourcePakFile or a file can't be unpacked.

### [`CPackFilePacker::List`]

Appends a line to pszDest for each file in a pack: its size in kilobytes and its path.

The files are in the order [`CPackFiles::GetFiles`] gives them.  The size is rounded down but at least 1, so an empty
file shows as 1.  It is right aligned in ten characters, and "KB  " and the file's path in the pack follow it.

One form lists pcPackFiles, a pack that is open for reading or writing.  The other opens the pack file at
szSourcePakFile, lists it and closes it.

- Returns: from the form with a path, false, logging an error, if there is no file there or it isn't a pack file.
