## [`CIndexTreeWriter`]

Writes a CIndexTreeMemory to a directory as a CIndexTreeFile's files.  It turns a tree built in memory
([`CIndexTreeMemory`]) into a tree on disk in one pass, so that a [`CIndexTreeFile`] initialised over the same
directory later finds every key and its data.  Only its test uses it.

Write makes a [`CIndexTreeFile`] over the directory and builds the whole tree in that tree's memory before it writes
any of it: RecurseAllocate copies each node, parents first, and RecurseWrite then writes them, children first, since
a parent's record holds the places of its children's records.  The class has no fields and needs no Init or Kill.

**Data of 256 bytes or more corrupts the heap.**  RecurseAllocate passes each node's data size to
[`CIndexTreeFile::ParentPut`] as a uint8, so a node is allocated for the size's low 8 bits and the whole data is then
copied into it.  A scratch program that wrote a tree with 300 bytes of data under a key crashed in the allocator;
with 200 bytes it worked.  This is a bug, and one of memory safety.

The keys are stored in the memory tree's byte order ([`CIndexTree::ReverseKeys`]).  The data is copied as bytes: no
[`CIndexTreeFileDataCallback`] is given, so data that needs one to be written can't go this way.

### [`CIndexTreeWriter::Write`]

Writes pcIndexTree under szDirectory.  It makes a [`CDurableFileController`] over the directory itself (it gives
[`CIndexTreeHelper`] no subdirectories, and the directory isn't emptied first), begins it, initialises a
write-through [`CIndexTreeFile`] in it, copies the nodes, writes them, ends the controller and kills both.

If the tree on disk can't be initialised, a node can't be written or the controller can't be ended, it aborts the
controller ([`CDurableFileController::Abort`]) and discards the tree ([`CIndexTreeFile::Discard`]).  Whether it worked
or not, it frees everything it made.  An end that fails part way can leave its marks in the directory, which the next
controller there recovers from.

- `pcIndexTree`: the tree to write; it isn't changed.
- `szDirectory`: the directory the tree's files go in.
- Returns: false if the controller couldn't be initialised, begun or ended, the tree on disk couldn't be initialised,
  or a node couldn't be written.

### [`CIndexTreeWriter::RecurseAllocate`]

Copies pcNode's data into pcFileNode, then for each child of pcNode makes a node of the same range of slots and
data size under pcFileNode ([`CIndexTreeFile::ParentPut`]) and does the same for it.  The new nodes are marked
dirty and are in memory only.  The data size is cut to 8 bits on the way: see the class.

- `pcNode`: the node of the tree in memory.
- `pcFileTree`: the tree on disk being built.
- `pcFileNode`: pcNode's copy in it, already allocated.

### [`CIndexTreeWriter::RecurseWrite`]

Writes pcFileNode's children in memory, each with its own children first, and then pcFileNode itself
([`CIndexTreeFile::Write`]).  A child that is only on disk is an error, logged: every node was just made in memory.

- Returns: false if a node couldn't be written; the nodes after it aren't.
