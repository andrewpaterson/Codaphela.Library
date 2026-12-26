## [`CSafeLinkedListBlock`]

A CLinkedListBlock that locks a mutex around each call.  Each member locks [`CSafeLinkedListBlock::mcMutex`], calls
the [`CLinkedListBlock`] member of the same name on [`CSafeLinkedListBlock::mcList`], and unlocks; so one call never
sees another thread's call half done.  It holds the list rather than deriving from it, so only these members reach
it.

Only each call is safe, not a run of them.  A walk by GetHead and GetNext can be given an element another thread
removes before the next call, and every member returns pointers into elements that another thread may free.
[`CSafeLinkedListBlock::DetachHead`] and [`CSafeLinkedListBlock::DetachTail`] take an element and unlink it in one
call, so that two threads can't both take the same one.

[`CThreadPool`] keeps its threads in one: [`CThreadPool::Add`] makes each thread object in it, and
[`CThreadPool::ThreadStateChanged`], told a thread has stopped, detaches it, kills it and frees it.  Nothing else uses
the class.

It has the trap of the list it wraps: inserting before an element inserts after it
([`CBaseLinkedListBlock::InsertDetachedBeforeNode`]).  A member that allocates an element returns NULL if there is no
memory for it.

### [`CSafeLinkedListBlock::mcMutex`]

The mutex every member locks around its call to the list.

### [`CSafeLinkedListBlock::mcList`]

The list.

### [`CSafeLinkedListBlock::Init`]

Initialises the mutex, then the list empty, to allocate its elements from pcMalloc, or from the system allocator
([`gcSystemAllocator`]) if none is given.

### [`CSafeLinkedListBlock::Kill`]

Frees every element in the list, under the mutex, then kills the mutex.  Detached elements aren't freed.  No other
thread may be using the list by then.

### [`CSafeLinkedListBlock::InsertAfterTail`]

Allocates an element of uiDataSize bytes and links it in last, under the mutex
([`CLinkedListBlock::InsertAfterTail`]).

- Returns: the element's bytes, not cleared.

### [`CSafeLinkedListBlock::InsertBeforeHead`]

Allocates an element of uiDataSize bytes and links it in first, under the mutex.

- Returns: the element's bytes, not cleared.

### [`CSafeLinkedListBlock::InsertBeforeNode`]

Allocates an element of uiDataSize bytes and links it in after pvPos, under the mutex, though its name says before
([`CLinkedListBlock::InsertBeforeNode`]).

- Returns: the element's bytes, not cleared.

### [`CSafeLinkedListBlock::InsertAfterNode`]

Allocates an element of uiDataSize bytes and links it in after pvPos, under the mutex.

- Returns: the element's bytes, not cleared.

### [`CSafeLinkedListBlock::Add`]

Allocates an element of uiDataSize bytes and links it in last, under the mutex.  [`CThreadPool::Add`] makes each
thread in one.

- Returns: the element's bytes, not cleared.

### [`CSafeLinkedListBlock::ByteSize`]

How many bytes the elements take, headers included ([`CLinkedListBlock::ByteSize`]), counted under the mutex.

### [`CSafeLinkedListBlock::Write`]

Writes the list to a file under the mutex, as [`CLinkedListBlock::Write`] does.

- Returns: false if a write failed.

### [`CSafeLinkedListBlock::Read`]

Initialises the mutex, then reads a list [`CSafeLinkedListBlock::Write`] wrote, under it, as
[`CLinkedListBlock::Read`] does.  The list must not have been initialised: Read initialises it.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the list.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the read failed.  The mutex is killed then, and the list mustn't be used or killed before an Init
  or another Read.

### [`CSafeLinkedListBlock::InsertDetachedAfterTail`]

Links a detached element in last, under the mutex.

- `pvData`: the element's bytes.

### [`CSafeLinkedListBlock::Detach`]

Unlinks pvData's element without freeing it, under the mutex.  [`CThreadPool::ThreadStateChanged`] detaches a stopped
thread before killing and freeing it.

### [`CSafeLinkedListBlock::DetachHead`]

Unlinks the first element, without freeing it, in one call under the mutex.

- Returns: the element's bytes, or NULL if the list was empty.

### [`CSafeLinkedListBlock::DetachTail`]

Unlinks the last element, without freeing it, in one call under the mutex.

- Returns: the element's bytes, or NULL if the list was empty.

### [`CSafeLinkedListBlock::GetHead`]

Returns the first element's bytes, or NULL if the list is empty, read under the mutex.

### [`CSafeLinkedListBlock::GetTail`]

Returns the last element's bytes, or NULL if the list is empty, read under the mutex.

### [`CSafeLinkedListBlock::GetNext`]

Returns the bytes of the element after pvData, or NULL if it is the last, read under the mutex.  pvData must still be
in the list.

### [`CSafeLinkedListBlock::GetPrev`]

Returns the bytes of the element before pvData, or NULL if it is the first, read under the mutex.  pvData must still
be in the list.

### [`CSafeLinkedListBlock::RemoveTail`]

Unlinks and frees the last element, under the mutex; nothing if the list is empty.

### [`CSafeLinkedListBlock::Remove`]

Unlinks and frees pvData's element, under the mutex.

### [`CSafeLinkedListBlock::MoveToHead`]

Moves pvData's element to the front of the list, under the mutex.

### [`CSafeLinkedListBlock::MoveToTTail`]

Moves pvData's element to the end of the list, under the mutex.  The name's double T is in the code.

### [`CSafeLinkedListBlock::NumElements`]

How many elements are in the list, counted by walking it under the mutex.

### [`CSafeLinkedListBlock::FreeDetached`]

Frees an element that isn't in the list, under the mutex: it touches no link of the list, but the mallocator the list
was given may not be safe to call from two threads at once.

### [`CSafeLinkedListBlock::Get`]

Returns the bytes of the element at iNum, 0 being the head, walking the list under the mutex; NULL past the end.

### [`CSafeLinkedListBlock::IndexOf`]

Finds pvData's element by walking the list under the mutex.

- Returns: its position, 0 being the head; ARRAY_ELEMENT_NOT_FOUND (MAX_SIZE) if it isn't in the list.

### [`CSafeLinkedListBlock::IsInList`]

Whether pvData's element is in the list, found by walking it under the mutex.

### [`CSafeLinkedListBlock::BubbleSort`]

Sorts the list by fCompare, which is given two elements' bytes, under the mutex ([`CLinkedList::BubbleSort`]).

### [`CSafeLinkedListBlock::InsertDetachedIntoSorted`]

Links a detached element in before the first element fCompare says is greater, or last, under the mutex
([`CLinkedList::InsertIntoSorted`]).
