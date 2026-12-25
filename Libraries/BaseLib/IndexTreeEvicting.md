## [`CIndexTreeEvicting`]

An index tree on disk that keeps at most a set amount of its nodes in memory.  It wraps a [`CIndexTreeFile`], whose
nodes are read from its files as keys are used and stay in memory until something frees them, and frees some after
each use so that the memory they take stays near a cutoff given to Init.  The Codabase has two:
[`CIndexedDescriptorsFile`]'s, from each [`OIndex`] to its record's descriptor, and [`CNamedIndexes`]', from each name
to its [`OIndex`].  The compiler's [`CIndexTreeSpillStore`] keeps the assembly it has made in one.

**How eviction runs.**  Get, Put, Remove, HasKey, GetDataSize, StartIteration and Iterate each do their work on the
tree, then call PotentiallyEvict with the key they touched.  While the tree's memory
([`CIndexTreeFile::GetSystemMemorySize`]: what its nodes take, its allocator's headers included) is over the cutoff,
it asks the eviction strategy to evict one node other than the touched key's.  It stops when the memory is at or
under the cutoff, when an eviction didn't make it smaller, or when the strategy finds nothing to evict.  So the
cutoff is a target, not a limit: the memory can stay over it, and the touched key's node is never chosen.  The root is
always in memory, so a cutoff smaller than it is never met: the tree works, but keeps little more than the last key and
logs an error at every touch.

**Evicting a node** ([`CIndexTreeEvicting::EvictNode`]) first tells the eviction callback of its key and data, if it
has data and the tree has a callback; the callback can refuse.  Then [`CIndexTreeFile::Evict`] writes the node if
it has changes, and frees it, with any parents left holding nothing in
memory.  Only a node with no children in memory can be evicted ([`CIndexTreeFile::CanEvict`]).

**A look-up that finds nothing** frees the nodes it read that have no data and nothing in memory below them
([`CIndexTreeEvicting::EvictAfterLookUp`]): a strategy that goes by the data's order would never evict them.

**When changes reach the files.**  A put or a removal stays in memory until Flush, or until its node is evicted.  A
removed key keeps its memory until its removal is written, and a strategy that goes by the data's order doesn't see
it, so when the strategy finds nothing PotentiallyEvict writes the removals ([`CIndexTreeFile::FlushDeleted`]), frees
the nodes left without data and tries again, once.  The files are [`CDurableFile`]s of a [`CDurableFileController`]:
they are written only between its Begin and End.

A tree with no strategy evicts nothing: PotentiallyEvict logs an error at every touch that leaves the memory over the
cutoff.  The key order ([`EIndexKeyReverse`]) is the [`CIndexTreeFile`]'s: [`IKR_Yes`] stores a key's bytes last
first.  [`CIndexedDescriptorsFile`] makes its [`OIndex`] tree so; [`CNamedIndexes`] doesn't.

### [`CIndexTreeEvicting::mcIndexTree`]

The tree on disk whose nodes it evicts, initialised by Init.  Every member passes its work on to it.

### [`CIndexTreeEvicting::muiCutoff`]

The memory, in bytes, PotentiallyEvict brings the tree's nodes down to, compared with
[`CIndexTreeFile::GetSystemMemorySize`].  Init sets it; Print shows it.

### [`CIndexTreeEvicting::mpcIndexTreeEvictionCallback`]

The callback EvictNodeWithObject tells of each node with data before it is evicted, or NULL for none.  Init sets
it.

### [`CIndexTreeEvicting::mcEvictionStrategy`]

Whether Kill and Discard kill and free the strategy, as the [`CLifeInit`] given to Init said.

### [`CIndexTreeEvicting::mpcEvictionStrategy`]

The strategy PotentiallyEvict asks to evict a node, or NULL for none.  Init sets it.

### [`CIndexTreeEvicting::Init`]

Initialises the tree on disk in szSubDirectory of the controller's directories, reading its root from the files if
they are there, then gives the strategy this tree ([`CIndexTreeEvictionStrategy::SetIndexTree`]).  The forms differ
only in what they leave out: without cMalloc the nodes are allocated from the system allocator, and
without cDataOrderer it keeps no order over its data.

- `pcDurableFileControl`: the controller whose directories hold the files and whose Begin and End bracket writes;
  it must be between Begin and End, as reading the root needs.
- `szSubDirectory`: the subdirectory of the files, or NULL for the controller's own directories.
- `uiCutoff`: the memory, in bytes, eviction brings the nodes down to.
- `pcIndexTreeEvictionCallback`: told of each node with data before it is evicted, or NULL.
- `cEvictionStrategy`: chooses the nodes to evict, and whether this tree kills and frees it; a null one for none.
- `pcWriterCallback`: converts each node's data to and from what the files hold, or NULL to keep it as it is
  ([`gcIndexTreeFileDefaultCallback`]).
- `cMalloc`: the allocator for the nodes, counted so that the memory can be measured.
- `eKeyReverse`: whether keys are stored last byte first.
- `cDataOrderer`: an order kept over the data in memory, which a [`CIndexTreeEvictionStrategyDataOrderer`] evicts
  by; it must be that strategy's own.
- Returns: false, logging an error, if the controller hasn't begun or the tree's files couldn't be read.

### [`CIndexTreeEvicting::Kill`]

Kills the tree, then the strategy (KillStrategy).  [`CIndexTreeFile::Kill`] refuses, logging an error and freeing
nothing, while the controller is between Begin and End or the tree has changes not flushed.  The strategy is kept then,
so the tree can be flushed and killed again.

### [`CIndexTreeEvicting::Discard`]

Kills the tree without writing what is still in memory ([`CIndexTreeFile::Discard`]), then the strategy: for a tree
whose files are about to be deleted, such as the compiler's spill store.  It too refuses while the controller is
between Begin and End, and keeps both.

### [`CIndexTreeEvicting::KillStrategy`]

Kills the strategy if the tree has been killed, which [`CIndexTreeFile::GetController`] says by returning NULL.  A tree
that refused still uses the strategy's data orderer.

### [`CIndexTreeEvicting::Get`]

Copies the data of the key into pvData, reading its nodes from the files if they aren't in memory, then evicts
down to the cutoff if the key was found.

- `pvData`: gets the data; NULL not to get it.
- `piDataSize`: gets the data's whole size, if not NULL.
- `uiMaxDataSize`: the most bytes copied; 0 for all.
- Returns: false if the key isn't in the tree or has no data.

### [`CIndexTreeEvicting::Put`]

Sets the key's data, adding the key if it isn't there, then evicts down to the cutoff.

- Returns: false if the key or data is empty or too long, or a node on the key's path couldn't be read.

### [`CIndexTreeEvicting::Remove`]

Removes the key and its data, then evicts down to the cutoff if it was there.  The removal stays in
memory until it is flushed.

- Returns: false if the key wasn't in the tree.

### [`CIndexTreeEvicting::HasKey`]

Whether the key is in the tree, reading its nodes from the files if they aren't in memory; it then evicts down to
the cutoff if the key was found.

### [`CIndexTreeEvicting::GetDataSize`]

How many bytes of data the key has, 0 if it isn't in the tree, reading its nodes if they aren't in memory.  It then
evicts down to the cutoff if the key was found.

### [`CIndexTreeEvicting::Evict`]

Evicts the key's node from memory with EvictNode, if it is in memory: the callback is told, and the node is written
if it has changes and freed.  [`CIndexedDescriptorsFile::Evict`] uses it to drop a record's descriptor.

- Returns: false if the key isn't in memory, the callback refused, or the node couldn't be evicted (it has children
  in memory, or couldn't be written).

### [`CIndexTreeEvicting::Flush`]

Writes changes kept in memory to the files: the key's node's (a change or a removal) with a key, every one without.

- Returns: false if a write failed or the key isn't in memory.

### [`CIndexTreeEvicting::SetDiagnosticCallback`]

Sets a callback the tree tells of each put, get, removal, flush and eviction, with the key and data, for tests that
check what the tree did and in what order (TestIndexTreeEvictingDiagnosticCallback, TestIndexTreeAccess).

### [`CIndexTreeEvicting::NumUnread`]

Returns how many times a node of the tree couldn't be read ([`CIndexTreeFile::NumUnread`]).

### [`CIndexTreeEvicting::IsFlushed`]

Whether the tree has no changes kept in memory.

### [`CIndexTreeEvicting::ValidateIndexTree`]

Checks the tree's nodes are consistent, logging what is wrong ([`CIndexTreeFile::ValidateIndexTree`]).  Without
bReadNodes, or with it true, it reads every node not in memory from the files; it doesn't evict, so the whole tree
can then be in memory, over the cutoff, until the next touch.

- `bReadNodes`: false to check only the nodes already in memory.
- Returns: false if something is wrong.

### [`CIndexTreeEvicting::HasDiagnosticCallback`]

Whether SetDiagnosticCallback has given the tree a callback.  Nothing calls it.

### [`CIndexTreeEvicting::GetDataOrderer`]

Returns the order the tree keeps over its data in memory, or NULL if Init was given none.
[`CIndexTreeEvictionStrategyDataOrderer::SetIndexTree`] checks it is the strategy's own.

### [`CIndexTreeEvicting::NumElements`]

How many keys with data the tree has, counted by iterating over every one with StartIteration and Iterate.  It reads
the whole tree from the files and evicts as it goes, so it is slow on a large tree and leaves the cache holding the
last keys rather than the most used.

### [`CIndexTreeEvicting::StartIteration`]

Starts a walk over the keys in the tree's order and gets the first, reading nodes from the files as it needs them,
then evicts down to the cutoff, keeping the key it is on.

- `psIterator`: where the walk is; Iterate takes it on.  Kill it ([`SIndexTreeFileIterator::Kill`]) if the walk is
  stopped before its end.
- `puiKey`: gets the key's first iMaxKeySize bytes, or all of it if that is 0; NULL not to get it.
- `piKeySize`: gets the key's whole length, if not NULL.
- `pvData`: gets the data's first iMaxDataSize bytes, or all of it if that is 0; NULL not to get it.
- `piDataSize`: gets the data's size, if not NULL.
- Returns: false if the tree has no keys.

### [`CIndexTreeEvicting::Iterate`]

Gets the next key of a walk StartIteration began, as StartIteration does, then evicts down to the cutoff.  At the
end of the walk it evicts without keeping any key.

- Returns: false when there are no more keys.

### [`CIndexTreeEvicting::Print`]

Appends a line naming the tree, then the root's line, then for each key in memory a heading and a line for each node
on its path ([`CIndexTreeFile::PrintChildren`]).  With bShowSize the first line has the tree's memory and the cutoff.
The memory shown is [`CIndexTreeFile::GetUserMemorySize`], without the allocator's headers, so it can read under the
cutoff while eviction, which counts them, sees the tree as over it.

- `bShowFlags`: whether each node's flags are shown.
- `bShowSize`: whether the sizes are shown.

### [`CIndexTreeEvicting::Dump`]

Prints the tree, flags and sizes shown, to the debug output.

### [`CIndexTreeEvicting::GetIndexFiles`]

Returns the files the tree's nodes are written in.  Nothing calls it.

### [`CIndexTreeEvicting::GetIndexTree`]

Returns the tree on disk it wraps.  [`CIndexTreeEvictingAccess`] iterates over it directly.

### [`CIndexTreeEvicting::NumNodes`]

How many nodes the tree has, with and without data, reading every node not in memory from the files and not
evicting.  Nothing calls it.

### [`CIndexTreeEvicting::NumMemoryNodes`]

How many of the tree's nodes are in memory, the root included.

### [`CIndexTreeEvicting::NumMemoryElements`]

How many keys with data are in memory.

### [`CIndexTreeEvicting::DebugKey`]

Appends a description of the nodes along a key's path to pszDest ([`CIndexTreeFile::DebugKey`]).  Nothing calls
it.

- `bKeyAlreadyReversed`: whether puiKey is already in the tree's stored order.

### [`CIndexTreeEvicting::EvictNodeWithObject`]

Tells the eviction callback of a node with data about to be evicted, giving it a copy of the node's key, ended with
a zero, and the node's data.  With no callback it does nothing.

- Returns: the callback's answer, false to keep the node; true with no callback.

### [`CIndexTreeEvicting::GetRoot`]

Returns the tree's root node, which is always in memory.

### [`CIndexTreeEvicting::GetMemoryNode`]

Returns the key's node if it is in memory, without reading anything from the files.

- Returns: NULL if any node on the key's path isn't in memory, or the key is NULL or empty.

### [`CIndexTreeEvicting::EvictNode`]

Evicts pcNode: if it has data, tells the callback (EvictNodeWithObject), then has [`CIndexTreeFile::Evict`] write it if
needed and free it.  A key that was removed has no data ([`CIndexTreeFile::HasData`]), though the node still holds its
bytes until the removal is flushed, so the callback isn't told of it.  The callback is told before the tree checks the
node can go, so it can hear of a node that is then kept.

- Returns: false if the callback refused, or the node couldn't be evicted.

### [`CIndexTreeEvicting::GetNodeKey`]

Copies pcNode's key into puiDestKey, in the order it was put, and ends it with a zero if there is room.  Nothing
calls it; EvictNodeWithObject calls the tree's own.

- Returns: the key's whole length.

### [`CIndexTreeEvicting::GetNodeKeySize`]

How long pcNode's key is, in bytes.  Nothing calls it; EvictNodeWithObject calls the tree's own.

### [`CIndexTreeEvicting::GetSystemMemorySize`]

How many bytes the tree's nodes take in memory, the allocator's headers included: what eviction compares with the
cutoff.

### [`CIndexTreeEvicting::GetUserMemorySize`]

How many bytes the tree's nodes take in memory, without the allocator's headers.

### [`CIndexTreeEvicting::GetRootFlags`]

Returns the root node's flags, for tests to check.

### [`CIndexTreeEvicting::EvictAfterLookUp`]

Evicts down to the cutoff (PotentiallyEvict) after a look-up that found its key.  After one that didn't, it frees the
nodes the look-up read that nothing in memory needs ([`CIndexTreeFile::EvictPathWithoutData`]).

- `bFound`: whether the key was found.

### [`CIndexTreeEvicting::PotentiallyEvict`]

Asks the strategy to evict nodes, one at a time, until the tree's memory is at or under the cutoff, sparing the
key's node.  It stops early when an eviction didn't reduce the memory, and when the strategy finds nothing: it
first writes the removals, frees the nodes without data ([`CIndexTreeFile::EvictNodesWithoutData`]) and tries again,
once.  If the strategy still finds nothing it logs an error naming the key.

- `puiKey`: the key just touched, whose node isn't evicted, or NULL to spare none.
- Returns: how many nodes the strategy evicted.

### [`CIndexTreeEvicting::GetWithoutEviction`]

Copies the key's data into pvObject, as Get does, but doesn't evict afterwards.  [`CIndexedFilesEvicting`] reads a
record's descriptor this way while it evicts records or makes room for one: an eviction from the tree would evict
records too, in the middle of its own.

- Returns: false if the key isn't in the tree.

### [`CIndexTreeEvicting::PutWithoutEviction`]

Sets the key's data, as Put does, but doesn't evict afterwards.  [`CIndexedFilesEvicting::WriteEvictedData2`] sets a
descriptor this way ([`CIndexedDescriptorsFile::Set`]) when it writes a changed record that is leaving the data cache:
an eviction from the tree would evict records too, in the middle of its own.

- Returns: false if the data couldn't be put.
