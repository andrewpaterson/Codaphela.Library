## [`CPackFilePacker`]

Packs a folder into a pack file on disk, unpacks one, or lists its files.  Each call makes its own [`CPackFiles`] over
a [`CDiskFile`], does its work and kills it, so a packer holds nothing and needs no Init or Kill.  The
[`PackDirectory`] function in this header packs with a packer of its own.  TestPackFilesPacker packs folders and
compares each result with a .PAK file kept as test input, byte for byte, then unpacks one.

Pack, Unpack and the List that takes a path make the pack file's path full against the current directory
([`CFileUtil::FullPath`]).  None of them checks what [`CPackFiles::Init`] returns:

- Unpack and List open a file that isn't a pack (or whose names were never written) as an empty pack, so Unpack
  unpacks nothing and returns true, and List lists nothing; [`CPackFiles::Init`]'s failure is all there is to see.
- Pack goes on to add the folder after a failed Init.  What that does isn't settled: the files are copied into a
  file that may not be open.

### [`CPackFilePacker::Pack`]

Packs every file under szSourceDirectory, its subdirectories' too, into a new pack file at szDestPakFile.  It deletes
any file at szDestPakFile first, then adds the folder's files ([`CPackFiles::AddDirectory`]) and kills the pack,
which writes its names.  A failure to write the names isn't seen, since [`CPackFiles::Kill`] returns nothing.

- `szSourceDirectory`: the folder to pack; each file's path in the pack is its path under it.
- `szPackDirectory`: the directory in the pack to put the files under, or NULL for the pack's root.
- Returns: false if the folder can't be listed or a file can't be added, logging "Failed to pack.".  An empty folder
  makes a pack with no files.

### [`CPackFilePacker::Unpack`]

Writes every file in the pack file at szSourcePakFile under szDestDirectory ([`CPackFiles::Unpack`]), replacing
files already there.

- `bRemoveDestDir`: removes szDestDirectory first, with everything in it.
- Returns: false, logging an error, if there is no file at szSourcePakFile or a file can't be unpacked.  When there
  is no file, the [`CDiskFile`] it made for it isn't freed.

### [`CPackFilePacker::List`]

The List with a path opens the pack file at szSourcePakFile and lists it with the other List.  It returns false,
logging "File does not exist.", if there is no file there, and then the [`CDiskFile`] it made for it isn't freed.

The List with a [`CPackFiles`] appends a line to pszDest for each file in pcPackFiles, in the order
[`CPackFiles::GetFiles`] gives them: its size in kilobytes, rounded down but at least 1 (so an empty file shows as
1), right aligned in ten characters, then "KB  " and its path in the pack.
