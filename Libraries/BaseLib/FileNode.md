## [`CFileNode`]

A node of a CFilenames tree: a directory, or a file holding an object of type M.  M is the class template's
parameter.  A [`CFilenames`] is built of these: its root is one, and every directory holds its children in a
[`CFileNodeDirectory`].  The name, the type and the parent are in the base class, [`CBaseFileNode`]; CFileNode
adds what the node holds.

A node holds either a directory or an M, never both, so the two share the memory of one union, u.  The type set at
Init says which is there.  Directory and File don't check it: each returns its member of the union whatever the node
is, so calling the wrong one reads the other's bytes as if they were its own.  Callers check IsDirectory or IsFile
first, as [`CFilenames`] and [`CFileSystem::Iterate`] do; [`CFileSystem::GetFilename`] doesn't.

M is what a file holds, and needs an Init(void) and a Kill(void).  Two are used: [`CFileNodeSystemFile`], a
file's path on disk ([`CFileSystem`], whose nodes are the [`CSystemFileNode`] typedef), and [`CPackFileNode`], where
a file is in a pack file ([`CPackFiles`]).

A node is made in place: [`CFileNodeDirectory::AddFile`] and [`CFileNodeDirectory::AddDirectory`] take memory for it
from the directory's free list and call InitFile or InitDirectory on it, and [`CFilenames::Init`] calls InitDirectory
on its root.

### [`CFileNode::msDirectory`]

The node's children, when it is a directory.  It is a member of the union u, sharing its memory with msFile.
InitDirectory initialises it, Kill frees it, and Directory returns it.

### [`CFileNode::msFile`]

What the file holds, when the node is a file.  It is a member of the union u, sharing its memory with msDirectory.
InitFile initialises it, Kill frees it, and File returns it.

### [`CFileNode::u`]

The union of msDirectory and msFile: the node holds one or the other, as its type says.  Nothing outside CFileNode
names it; [`CFileNodeDirectory`] is a friend, but reaches the node only through its public methods and mpcParent.

### [`CFileNode::InitFile`]

Initialises the node as a file named szName in the directory pcParent, and initialises the M it holds.

- `szName`: the file's own name, one part of a path.
- `pcParent`: the directory the file is added to.
- Returns: false if there is no memory for the name.  Kill is still owed.

### [`CFileNode::InitDirectory`]

Initialises the node as a directory named szName in the directory pcParent, with no children.

- `szName`: the directory's own name, one part of a path; empty for a tree's root.
- `pcParent`: the directory it is added to; NULL for a tree's root.
- Returns: false if there is no memory for the name.  Kill is still owed.

### [`CFileNode::Kill`]

Frees what the node holds, then its name ([`CBaseFileNode::Kill`]).  A directory frees every node under it
([`CFileNodeDirectory::Kill`]); a file kills its M.  It doesn't free the node's own memory, which belongs to its
parent's free list or, for a root, to the [`CFilenames`] holding it.

### [`CFileNode::Directory`]

Returns the node's children, without checking that the node is a directory.

### [`CFileNode::File`]

Returns what the node holds, without checking that the node is a file.
