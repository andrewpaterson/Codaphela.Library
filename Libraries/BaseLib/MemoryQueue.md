## [`CMemoryQueue`]

A first in, first out queue of variable-sized elements in one block of memory.  It is a [`CCircularMemoryList`]
with the adding and taking a queue needs: Push adds an element after the newest, Peek returns the oldest, and Drop
or Pop takes the oldest off.  The block is the caller's, and everything about the queue's contents is in it, so it
can be shared memory: ThreadLib's [`CSharedMemoryQueue`] keeps one in memory several processes map, under a mutex.

Push doesn't copy anything.  It returns the new element's bytes for the caller to fill, as Peek returns the oldest
element's bytes to read in place.  Unlike [`CMemoryCache`] it never evicts: when the new element would lie over one
still queued, Push returns NULL and the caller waits or gives the queue a larger block.  [`CSharedMemoryQueue::Push`]
grows the shared memory, calls Remap with the new size and pushes again.

The elements go round the block as the list's section says.  A new element goes straight after the newest when it
fits before the block's end, and at the block's start otherwise, so the room at the block's end is wasted when an
element doesn't fit there, and a queue can refuse an element smaller than its free bytes.

The base class's public members are all still there, Deallocate among them, which would take an element from the
middle; FindOverlapping relies on elements leaving only from the head.

### [`CMemoryQueue::Init`]

Sets the queue up empty in pvMemory, with the list's header at its start and plain descriptors
([`CCircularMemoryList::Init`]).

- `pvMemory`: the block, which the queue doesn't own.
- `uiByteSize`: the whole block's size; the elements have this less an [`SCircularMemoryList`].

### [`CMemoryQueue::Kill`]

Sets the queue's pointers to NULL.  It doesn't free or change the block.

### [`CMemoryQueue::Push`]

Adds an element of uiDataSize bytes as the newest and returns its bytes for the caller to fill.  The bytes hold
whatever was there before.

- Returns: the element's bytes; NULL if the queue has no block, if the element and its descriptor are larger than
  the whole queue, or if it would lie over an element still queued.

### [`CMemoryQueue::Peek`]

Returns the oldest element's bytes without taking it off the queue.

- `puiDataSize`: if not NULL, set to the element's size in bytes, or 0 if the queue is empty.
- Returns: the oldest element's bytes; NULL if the queue is empty.

### [`CMemoryQueue::Drop`]

Takes the oldest element off the queue, if pvHead is its bytes.  A caller that has read an element in place from
Peek drops it with the pointer Peek gave.

- Returns: false if pvHead isn't the oldest element, in which case nothing changes.  On an empty queue NULL
  returns true.

### [`CMemoryQueue::Pop`]

Takes the oldest element off the queue without returning it.

- Returns: false if the queue was empty.

### [`CMemoryQueue::GetFirst`]

Returns the oldest element's bytes, or NULL if the queue is empty.  It does what the base's GetFirst does.

### [`CMemoryQueue::GetLast`]

Returns the newest element's bytes, or NULL if the queue is empty.  It does what the base's GetLast does.

### [`CMemoryQueue::FindOverlapping`]

Whether uiNewSize bytes at pvCacheBasedNew would lie over an element.  It looks only at the head and the tail.
Elements are added after the tail or at the block's start and taken only from the head, so they fill one span from
the head to the tail's end, or two when the tail is below the head.  Walking every element instead made each Push
cost the queue's length.

- `uiNewSize`: the new element's size with its descriptor.
