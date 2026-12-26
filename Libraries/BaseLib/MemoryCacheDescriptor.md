## [`SMemoryCacheDescriptor`]

The header before each element of a circular memory list: its links and size.  A [`CCircularMemoryList`] writes one
in its block before every element's bytes, and the two links join the descriptors into a circle from the oldest
element to the newest and back.

The links aren't addresses.  Each is the other descriptor's offset from the block's first element byte, plus one
([`SCircularMemoryList`] says why), and only the list can turn one into an address
([`CCircularMemoryList::MapFromZeroBasedToCacheBased`]).  The descriptor itself only stores and compares them.

A user of the list may keep more before each element by deriving from this and giving the list the larger size, as
[`SIndexedCacheDescriptor`] does for [`CIndexedCache`].  It is declared as a class with private fields, though its
name says struct.

### [`SMemoryCacheDescriptor::mpsNext`]

The next newer element's descriptor, as an offset plus one; the newest element's names the oldest.

### [`SMemoryCacheDescriptor::mpsPrev`]

The next older element's descriptor, as an offset plus one; the oldest element's names the newest.

### [`SMemoryCacheDescriptor::miSize`]

How many bytes the element has, not counting the descriptor.

### [`SMemoryCacheDescriptor::SetNext`]

Sets the next link.  NULL is logged as an error through [`gcLogger`] and set all the same.

### [`SMemoryCacheDescriptor::SetPrev`]

Sets the previous link.  NULL is logged as an error through [`gcLogger`] and set all the same.

### [`SMemoryCacheDescriptor::SetSize`]

Sets the element's size in bytes.  0 is logged as an error through [`gcLogger`] and set all the same.

### [`SMemoryCacheDescriptor::Clear`]

Sets both links to NULL and the size to 0.  Nothing calls it.

### [`SMemoryCacheDescriptor::ClearNext`]

Sets the next link to NULL without the error SetNext logs.  [`CCircularMemoryList::RemapDifferentMemory`] clears a
copied descriptor's link this way before it knows the next one's place.

### [`SMemoryCacheDescriptor::ClearPrev`]

Sets the previous link to NULL without the error SetPrev logs.  Nothing calls it.

### [`SMemoryCacheDescriptor::GetSize`]

Returns how many bytes the element has, not counting the descriptor.

### [`SMemoryCacheDescriptor::GetNext`]

Returns the next link as it is stored: an offset plus one, not an address.

### [`SMemoryCacheDescriptor::GetPrev`]

Returns the previous link as it is stored: an offset plus one, not an address.

### [`SMemoryCacheDescriptor::IsSize`]

Whether the element has exactly iSize bytes.

### [`SMemoryCacheDescriptor::IsPrev`]

Whether the previous link equals psDesc, which must be an offset plus one as the link is.
[`CCircularMemoryList::RemapSameMemory`] asks it with the list's tail to tell the head.

### [`SMemoryCacheDescriptor::Print`]

Appends the element's line in the dumps of the list and of what was evicted: its length, the descriptor's address and
its links in hexadecimal, four bytes of each, then up to 80 of the element's bytes and a new line.

- `uiDescriptorSize`: the list's descriptor size, which may be more than this class's, to find the element's bytes.
