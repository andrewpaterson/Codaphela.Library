## [`CFileNodeSystemFile`]

What a CFileSystem keeps for each file: its full path and its extension.  A [`CFileSystem`] holds the files under a
folder on disk as a tree of names, and the tree's node for a file ([`CFileNode`]) carries one of these as its
payload ([`CSystemFileNode`]).  The node has the file's name within the tree; this has the path to open it by.

[`CFileSystem::ReadDirectory`] adds a node for each file it finds and calls SetFullName on it once.  [`CFiles`]
opens a disk file, or a pack file, by GetFullName, and [`CFileSystem::GetFiles`] picks the files of one extension
by GetExtension.  The node's template calls Init and Kill.

### [`CFileNodeSystemFile::mszFullPath`]

The file's full path on disk, copied by SetFullName.  It is empty until then.

### [`CFileNodeSystemFile::miExtensionIndex`]

Where in mszFullPath the dot before the extension is, or [`ARRAY_ELEMENT_NOT_FOUND`] if the name has no extension, which
Init sets it to.  SetFullName sets it.

### [`CFileNodeSystemFile::Init`]

Sets the path to an empty string that owns no memory, and miExtensionIndex to none.

### [`CFileNodeSystemFile::Kill`]

Frees the path.

### [`CFileNodeSystemFile::GetFullName`]

Returns the file's full path, as the text this object holds.

### [`CFileNodeSystemFile::SetFullName`]

Copies szFullName as the path and records where its extension starts ([`CFileUtil::FindExtension`]: the last dot,
unless a file separator comes after it).  It initialises the path without freeing the one it had, so it is to be
called once.

### [`CFileNodeSystemFile::GetExtension`]

Returns the file's extension: the text after the dot, within the path this object holds, or an empty text for a file
with no extension.  It is not to be called before SetFullName.  Only the tests call it.
