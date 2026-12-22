## [`SIndexBlockNode`]

What CIndexBlock's trie keeps for a key: its value's block and its size.  [`CIndexBlock`] puts one in its
[`CIndexTreeMemory`] as each key's data, so the tree holds the same few bytes whatever the value's size, and the value
stays where it was allocated as the tree's nodes are made and freed around it.

### [`SIndexBlockNode::pvData`]

The value's block, allocated by [`CIndexBlock::Put`] from the tree's allocator and freed by [`CIndexBlock::FreeData`].

### [`SIndexBlockNode::iDataSize`]

The value's size in bytes, as Put was given it.

## [`CIndexBlock`]

A trie from keys of bytes to values of any size, each in a block of its own.  A key is any run of bytes: the
[`CIndexTreeMemory`] inside has a node for each byte of it, and the node of its last byte holds an
[`SIndexBlockNode`], the value's block and size.  So each key's value can have its own size, and a value doesn't move
while the tree's nodes are made and freed: a pointer to it lasts until its key is put again or removed, or the index
is killed.  A look-up reads a node for each byte of the key and compares nothing.

It is the trie to use when keys share long beginnings or the longest key that starts a text is wanted
([`CIndexBlock::GetLongestPartial`]); for an ordinary key a hash map takes far less memory.  Its keys are walked in
the order of their bytes, so on a little-endian machine integer keys, their lowest byte first, aren't walked in the
integers' order.

Its typed forms name the key and value types: [`CIndexPrimitiveBlock`] and [`CIndexPrimitiveTemplate`] (keys of a type
M), [`CIndexStringBlock`], [`CIndexStringTemplate`], [`CIndexStringPrimitive`] and [`CIndexStringInt`] (keys of text),
[`CIndexTemplate`] and [`CIndexPtr`] (keys of bytes).  [`CIndexMapAccess`] gives it the typed calls of [`CMapAccess`].
Outside BaseLib's tests, CppCompilerLib's [`CASCIITree`] keeps names in a CIndexStringBlock and [`CNameMap`] its
values in a CIndexPrimitiveTemplate, and SupportLib's [`CFontDescription`] its glyphs in a CIndexTemplate.

The blocks come from the tree's allocator, the system's unless Init is given another.  CIndexBlock gives itself to the
tree as its [`CDataFree`], so the tree calls [`CIndexBlock::FreeData`], which frees a block, whenever it drops a
value: a key put again, a key removed, and every key at Kill.  A value's own contents aren't killed:
[`CNameMap::Kill`] kills each value before it kills the index.  It also gives itself as the tree's [`CDataIO`] and
[`CIndexTreeDataSize`], so that Write writes each value's bytes and Read makes a block for each.

There are two ways to walk it.  The [`SIndexTreeMemoryUnsafeIterator`] forms of StartIteration and Iterate keep a
pointer to the node they are at and hand back each value's block.  The [`SIndexTreeMemoryIterator`] forms keep a copy
of the key and find its node again at each step, but hand back the pointer stored at the start of each value, not the
block: right for [`CIndexPtr`] only.  [`CFontDescription::CalculateWidths`] says so and uses the other.

Dump prints nothing.  The header names a friend class, `#!text CIndexBlockDataFree`, that nothing declares.

### [`CIndexBlock::mcIndex`]

The trie the keys are in.  Its data for each key is an [`SIndexBlockNode`], not the value, and CIndexBlock is its data
IO, data size and data free callbacks.

### [`CIndexBlock::Init`]

Initialises the index empty.  `Init()` takes its nodes and blocks from the system allocator ([`gcSystemAllocator`]);
`Init(cMalloc)` from cMalloc.  Both take keys of up to [`MAX_KEY_SIZE`] bytes in their own order, with no data
orderer.  `Init(pcConfig)` takes the allocator, key order, most key size and data orderer from pcConfig.  Given NULL
it calls [`CIndexTreeMemory::Init`] with no arguments, which doesn't make CIndexBlock the tree's callbacks: the blocks
are then never freed, and Write writes each [`SIndexBlockNode`] rather than its value.  Nothing calls the pcConfig
form.  cMalloc says too whether the index frees and kills the allocator ([`CLifeInit`]); pcConfig isn't kept.

### [`CIndexBlock::Kill`]

Frees every value's block ([`CIndexBlock::FreeData`], called by the tree for each key) and the tree's nodes.

### [`CIndexBlock::Get`]

Finds the value of the key iKeySize bytes long at puiKey.  The value isn't copied: what is handed back is its block in
the index.

- `ppvData`: gets the block, or NULL.
- `piDataSize`: gets the value's size, or NULL.
- Returns: the four argument form, whether the key has a value; the two argument form, the block, or NULL if the key
  has no value.

### [`CIndexBlock::GetLongestPartial`]

Finds the value of the longest key that starts the iKeySize bytes at puiKey: the whole of them if they are a key, else
the longest of their beginnings that is.  [`CIndexStringBlock::GetLongestPartial`] calls it with text.

- `ppvData`: gets the value's block, or NULL.
- `piDataSize`: gets the value's size, or NULL.
- Returns: the four argument form, whether any beginning is a key; the two argument form, the block, or NULL.

### [`CIndexBlock::Put(uint8*, size, size)`]

Allocates a block of iDataSize bytes, uninitialised, and puts it in the tree as the key's value.  A value the key had
is freed ([`CIndexBlock::FreeData`]).

It returns the block even when the tree didn't take it: an empty key, or one longer than the tree's most, is refused
by [`CIndexTreeMemory::Put`], and the block is then held by nothing.  The caller can't tell, and the block leaks.

- Returns: the block, for the caller to fill; NULL only if it couldn't be allocated.

### [`CIndexBlock::Put(uint8*, size, const void*, size)`]

Puts a copy of the iDataSize bytes at pvData as the key's value, replacing any it had, through the form above.

- Returns: false only if the block couldn't be allocated; true when the tree refused the key, as above.

### [`CIndexBlock::Remove`]

Removes the key and frees its value's block.

- Returns: false if the key had no value.

### [`CIndexBlock::DataSize`]

Returns the size of the key's value, or 0 if it has none.

### [`CIndexBlock::HasKey`]

Whether the key has a value.

### [`CIndexBlock::NumElements`]

How many keys have values.

### [`CIndexBlock::SetDataFreeCallback`]

Sets what the tree calls to free a value, in place of the index itself.  The replacement is given each
[`SIndexBlockNode`] and must call [`CIndexBlock::FreeData`] itself, or the blocks leak; TestIndexBlock's
CTestIndexBlockDataFree does, to see which value was freed.  NULL frees no blocks.

### [`CIndexBlock::Dump`]

Does nothing: its body is empty.

### [`CIndexBlock::StartIteration`]

Starts a walk of the keys in the order of their bytes, and hands back the first key's value.

The [`SIndexTreeMemoryUnsafeIterator`] form keeps a pointer to the node in psIterator, and gives the value's block in
ppvData.  [`CIndexMapIterator`], [`CASCIITree`] and the typed forms use it.

The [`SIndexTreeMemoryIterator`] form keeps a copy of the key, so that Iterate finds the node again.  It gives in
ppvData the pointer stored at the start of the value, not the value's block: right only when the values are pointers
([`CIndexPtr`]).  uiMaxDataSize isn't used.  The copy of the key is freed when the walk reaches its end.

- `pvDestKey`, `puiKey`: gets the key's bytes, ended with a 0 if there is room, or NULL.  A key longer than the room
  given is cut.
- `puiKeySize`, `piKeySize`: gets the key's size, or NULL.
- `uiMaxKeySize`, `iMaxKeySize`: the room at the key's destination.
- `ppvData`: gets the value, as above, or NULL.
- `puiDataSize`: gets the value's size, or NULL.
- Returns: false if the index is empty.

### [`CIndexBlock::Iterate`]

Moves the walk StartIteration started on to the next key, and hands back its value as StartIteration does.  The unsafe
form's walk breaks if keys are put or removed between steps; it isn't clear from CIndexBlock whether the other form's
survives it.

- Returns: false when there are no more keys.

### [`CIndexBlock::Write`]

Writes the tree's configuration, the number of keys, and each key with its value's bytes ([`CIndexTreeMemory::Write`],
which calls back [`CIndexBlock::AdjustDataSize`] and [`CIndexBlock::WriteData`]).

- Returns: false if a write failed.

### [`CIndexBlock::Read`]

Reads an index Write wrote into an index that isn't initialised: it initialises it from the configuration in the file,
then puts each key with a block of its value's bytes ([`CIndexBlock::ReadData`]).  An index already initialised is
overwritten, its blocks leaked.  [`CIndexTreeMemory::ReadElement`] reads each key into 1024 bytes on the stack, so a
key longer than that, which [`MAX_KEY_SIZE`] allows, overruns it.

- Returns: false if a read failed.

### [`CIndexBlock::WriteData`]

Writes one value's bytes, for [`CIndexTreeMemory::WriteElement`].  pvData is the tree's [`SIndexIOElement`], whose
data is the key's [`SIndexBlockNode`].

- Returns: false if the write failed.

### [`CIndexBlock::ReadData`]

Reads one value, for [`CIndexTreeMemory::ReadElement`]: puts the element's key with a new block of its size, and reads
the value's bytes into it.

- Returns: false if the block couldn't be allocated or the read failed.

### [`CIndexBlock::ValidateIndexTree`]

Checks the tree's nodes ([`CIndexTreeMemory::ValidateIndexTree`]).

- Returns: whether they are sound.

### [`CIndexBlock::AdjustDataSize`]

Returns the size of the value an [`SIndexBlockNode`] holds, for [`CIndexTreeMemory::WriteElement`] to write in place
of the node's own size.

### [`CIndexBlock::FreeData`]

Frees the block of the [`SIndexBlockNode`] at pvData, to the tree's allocator.  The tree calls it when it drops a
value; a replacement set by SetDataFreeCallback calls it too.

### [`CIndexBlock::Malloc`]

Allocates uiSize bytes from the tree's allocator.  Put allocates each value's block with it.

### [`CIndexBlock::Realloc`]

Resizes a block from the tree's allocator.  Nothing calls it.

### [`CIndexBlock::Free`]

Frees a block to the tree's allocator.  FreeData calls it.
