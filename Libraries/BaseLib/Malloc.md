## [`CMalloc`]

The mallocator a collection allocates through, kept as its base class.  The collections that allocate derive from
it ([`CArrayBlockBase`], [`CBaseLinkedListBlock`], [`CMapBlock`], [`CSetBlock`], [`CTreeTemplate`],
[`CHashBlockBase`], [`CArrayBit`], [`CArrayBlockSorted`], [`CMemoryBlock`]): each one's Init passes the
[`CMallocator`] it was given to Init here and its code allocates with Malloc, Realloc and Free.  Each one's Kill
calls Kill, but for [`CTreeTemplate`]'s, which leaves the pointer as it was.

It holds the pointer and nothing else.  It doesn't own the mallocator: Kill forgets it without killing or freeing
it, so a mallocator outlives the collections that use it and is killed by whoever made it.  Malloc, Realloc and Free
don't check the pointer; a collection used before Init or after Kill calls through a wild or NULL one.

### [`CMalloc::mpcMalloc`]

The mallocator every allocation goes through.  Init sets it and Kill sets it to NULL.

### [`CMalloc::Init`]

Sets the mallocator to pcMalloc.  A NULL pcMalloc is logged as an error and kept all the same.

### [`CMalloc::Kill`]

Sets the mallocator to NULL.  It doesn't kill or free it.

### [`CMalloc::Malloc`]

Returns uiSize bytes from the mallocator's [`CMallocator::Malloc`], or the NULL it returned.

### [`CMalloc::Realloc`]

Returns what the mallocator's [`CMallocator::Realloc`] returns for pv and iMemSize bytes.

### [`CMalloc::Free`]

Frees pv with the mallocator's [`CMallocator::Free`], and drops what that returned.

### [`CMalloc::IsMallocInitialised`]

Whether there is a mallocator: the pointer isn't NULL.  It is only an answer for memory that started as zeros or
that Kill has been called on; [`CConstructors::ValidateMemoryInitialised`] asks it of its map.

### [`CMalloc::IsMalloc`]

Whether the mallocator is pcMalloc.  [`CCharsBase::KeepsArray`] asks whether a string's is [`gcSystemAllocator`]
or [`gcNullAllocator`], and [`CArrayChars::StringMallocator`] whether an array's is [`gcSystemAllocator`].

### [`CMalloc::GetMallocator`]

Returns the mallocator.
