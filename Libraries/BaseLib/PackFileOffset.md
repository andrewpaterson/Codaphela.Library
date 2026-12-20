## [`CPackFileOffset`]

A pack file and the path its files are found under.  [`CFiles`] keeps one for each pack file under its directory
([`CFiles::AddPackFile`]), so that a file in a pack file has a path as if it were on disk.  The path is the pack
file's own, relative to CFiles' directory, without its extension and with '/' between names: the pack file
Hello/World/Directory.PAK has the offset "Hello/World/Directory", and the file Stuff/File.txt inside it is found as
"Hello/World/Directory/Stuff/File.txt".

The rank is the number of '/' in the offset: 0 for a pack file in the directory itself, 1 one level down, and so on.
CFiles gives each file in the pack file that rank ([`CFileIteratorReturn::GetFileRank`]).

Init opens the pack file and reads its list of files, and the pack file stays open until Kill.

### [`CPackFileOffset::mcPackFiles`]

The pack file, open for reading.  [`CFiles::GetPackFile`] finds a file in it, [`CFiles::IterateInPackFiles`] walks
its files, and [`CFiles::GetPackFiles`] returns it.

### [`CPackFileOffset::mszOffset`]

The path the pack file's files are found under, as the class section says.  [`CFiles::GetPackFile`] takes the pack
file whose offset a path starts with, and [`ComparePackFileOffset`] orders the pack files by it.

### [`CPackFileOffset::muiFileRank`]

The pack file's rank: the number of '/' in its offset.  CFiles gives it to each file the walk returns from this pack
file.

### [`CPackFileOffset::Init`]

Initialises the offset and rank, and opens the pack file for reading ([`CPackFiles::Init`], which reads its list of
files).

- `szPackFileOffset`: the path the pack file's files are found under.
- `szPackFileDirectory`: despite its name, the pack file's own path on disk, as [`CFiles::AddPackFile`] passes it.
- `uiFileRank`: the pack file's rank.
- Returns: false if the pack file couldn't be read.

### [`CPackFileOffset::Kill`]

Frees the offset and closes and frees the pack file ([`CPackFiles::Kill`]).
