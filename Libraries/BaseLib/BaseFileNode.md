## [`CBaseFileNode`]

A file or directory in a tree of names: its name, its type and its parent.  It is the part of a [`CFileNode`] that
doesn't depend on what a file holds, so code that only needs a node's name or path, such as [`CFileIteratorReturn`],
can keep a CBaseFileNode pointer whatever the tree.  A [`CFilenames`] makes the nodes: its root is a directory with an
empty name and no parent, and every other node is added under a directory, which becomes its parent.

The type is an [`EFileNodeType`]: FNT_Directory or FNT_File while the node is alive, FNT_Unknown once it is killed.
A name is one part of a path, with no '/' in it; [`CFilenames`] splits a path at each '/' to find or add its nodes.

### [`CBaseFileNode::mszName`]

The node's own name, without the names of the directories above it.  Init copies it in, Kill frees it; Is compares
with it and GetName returns it.  The root's name is empty.

### [`CBaseFileNode::meType`]

Whether the node is a directory or a file.  Init sets it and Kill sets it to FNT_Unknown.  IsDirectory and IsFile
read it, and [`CFileNode::Kill`] reads it to know which member of its union to free.

### [`CBaseFileNode::mpcParent`]

The directory the node is in, or NULL for the root.  Init sets it; [`CFileNodeDirectory::FixParents`] sets it again
after the tree has moved in memory ([`CFilenames`] says when).  GetParent returns it and GetFullName follows it up to
the root.  Kill leaves it as it is.

### [`CBaseFileNode::Init`]

Initialises the node with a copy of its name, its type and its parent.  [`CFileNode::InitFile`] and
[`CFileNode::InitDirectory`] call it.

- `szName`: the node's own name, one part of a path.
- `pcParent`: the directory the node is added to, NULL for the root.
- Returns: false if there is no memory for the name.  Kill is still owed.

### [`CBaseFileNode::Kill`]

Frees the name and sets the type to FNT_Unknown.  [`CFileNode::Kill`] calls it after freeing what the node holds.

### [`CBaseFileNode::GetName`]

Returns the node's own name, as its text.

### [`CBaseFileNode::GetFullName`]

Appends the node's path to pszDest: the names from the top of the tree down to this node, joined by '/', with no '/'
at the start.  It builds the path by following the parents up, putting a '/' before each name, and then drops the
first two characters, the '/' put before the root's empty name and the '/' after it.  So the path is right only when
the topmost node is a root with an empty name, as a [`CFilenames`]'s is; on a node with no parent it drops the first
character of the node's own name.  The root's own path is empty.  [`CFileIteratorReturn::Init`],
[`CPackFiles::RecurseUnpack`] and [`CPackFilePacker`] call it.

- Returns: pszDest's text; NULL, with pszDest as it was, if there is no memory for the whole path.

### [`CBaseFileNode::Is`]

Whether the node's name is szName, compared exactly, case included.  [`CFileNodeDirectory::Get`] calls it to find a
child by name.

### [`CBaseFileNode::IsDirectory`]

Whether the node is a directory.

### [`CBaseFileNode::IsFile`]

Whether the node is a file.

### [`CBaseFileNode::GetParent`]

Returns the directory the node is in, or NULL for the root.  The parent may be out of date if the tree has moved in
memory since it was set ([`CFilenames`] says when).
