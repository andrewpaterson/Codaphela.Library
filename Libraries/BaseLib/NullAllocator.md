## [`CNullAllocator`]

A mallocator that allocates nothing: Malloc and Realloc return NULL.  There is one, [`gcNullAllocator`].  It is
the mallocator of a collection that must never allocate or free: [`CArrayBlockBase::Fake`] gives it to an array
laid over memory that isn't the array's, so the array frees nothing when it is killed and gets NULL if it tries to
grow.

[`CMalloc::IsMalloc`] asks whether a collection's mallocator is this one, which is how a string finds that its
characters are borrowed ([`CCharsBase::WriteString`]).  [`CMallocators::InitSystem`] registers it under the short name
"Nul", so a collection written with it reads back with it.

### [`CNullAllocator::Kill`]

Does nothing: there is nothing to free.

### [`CNullAllocator::Malloc`]

Returns NULL.  In a debug build it first writes a line and breaks if uiSize is more than
[`guiMaxDebugAllocatorSize`], as the other mallocators do.

### [`CNullAllocator::Realloc`]

Returns NULL and leaves pv alone.  In a debug build it first writes a line and breaks if iMemSize is more than
[`guiMaxDebugAllocatorSize`].

### [`CNullAllocator::Free`]

Returns false and leaves pv alone.

### [`CNullAllocator::GetName`]

Returns "CNullAllocator", as ClassName does.  Nothing calls it.

### [`CNullAllocator::IsLocal`]

Returns false: the one null allocator is global.

### [`CNullAllocator::SizeOffset`]

Returns 0: there are no allocations to keep a size for.

### [`CNullAllocator::ShortName`]

Returns "Nul", the name a file names it by.
