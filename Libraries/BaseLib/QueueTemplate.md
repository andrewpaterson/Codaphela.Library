## [`CQueueTemplate`]

A queue of M: pushed at the back, taken at the front, cut from the back.  It is first in, first out, and can also be
cut from the back, as a history that goes back, or an undo stack's redo end, needs.  Its users are bounded
histories and event queues: [`CUndoStack`]'s snapshots, the HCP65 IDE's and LogiCim's navigation histories, and
the events of the HCP65 emulator's debug port.

The queue is an array ([`CArrayTemplateBase`]`<M, BLOCK>`, maElements) and a front index (muiFront).  The elements
from the front index to the array's end are the queue, oldest first; the elements before the front index are dead,
taken already but still in the array.  Push adds at the array's end.  Pop moves the front index on by one, which
moves nothing.  After every element taken, Taken tidies up:

- When the queue is empty, it empties the array, which frees its block, and the front index goes back to 0.
- When there are at least [`QUEUE_TEMPLATE_MIN_COMPACT`] (8) dead elements and more of them than live ones, it
  removes the dead ones, which moves the live ones down once.

So taking the front costs a move of the queue only once in as many takes as the queue is long, and the queue stays
one array in order.  It isn't a ring: nothing pushes at the front.  It has no maximum: a bounded history drops its
own front when it is full, since the caller knows what dropping an element costs.

BLOCK is [`CArrayBlock`] (the default, counted in [`size`]) or [`CArrayLargeBlock`] (counted in [`lsize`]), as the
arrays'; a Count is the block's.  An index given to Get or RemoveFrom counts from the front: 0 is the oldest
element.

A new element is constructed as the array constructs one (it gets its virtual function table) but isn't zeroed: the
caller fills it in.  Nothing is destroyed: a caller whose elements own something kills an element before taking
it.  A pointer to an element lasts until the next Push, Pop or remove, any of which may move the elements.

Not done: the queue has no Write or Read, and nothing pushes at the front.

### [`CQueueTemplate::maElements`]

The array the elements are in: the dead ones before muiFront, then the queue from muiFront to its end.

### [`CQueueTemplate::muiFront`]

The index in maElements of the oldest element of the queue; the elements before it have been taken.  Pop adds one
to it, and Taken sets it back to 0 when it removes the dead elements.  It equals the array's element count when the
queue is empty, which Taken then makes 0.

### [`CQueueTemplate::Init`]

Initialises the queue empty.  Without pcMalloc its array allocates from [`gcSystemAllocator`].  It allocates nothing
until the first Push.

### [`CQueueTemplate::Kill`]

Frees the array's block.  It destroys no element.

### [`CQueueTemplate::ReInit`]

Empties the queue and frees its block, keeping its allocator ([`CArrayBlockBase::ReInit`]).

### [`CQueueTemplate::Push`]

Adds an element at the back.  Push() constructs it as the class says and leaves the rest of its bytes as the memory
was; Push(pElement) copies *pElement's bytes into it.

- Returns: the new element, or NULL if there is no memory for it, when the queue is as it was.

### [`CQueueTemplate::Pop`]

Takes the oldest element off the queue.  Pop(pDest) first copies its bytes to *pDest, and leaves *pDest alone if the
queue is empty; Pop() only takes it.  Either moves the front index on and calls Taken.

- Returns: false if the queue was empty.

### [`CQueueTemplate::Front`]

Returns the oldest element, the next one Pop takes, or NULL if the queue is empty.

### [`CQueueTemplate::Back`]

Returns the newest element, the last one pushed, or NULL if the queue is empty.

### [`CQueueTemplate::Get`]

Returns the element uiIndex places from the front: 0 is the oldest.  It doesn't check uiIndex.

### [`CQueueTemplate::NumElements`]

How many elements are in the queue: the array's count less the dead ones before the front.

### [`CQueueTemplate::IsEmpty`]

Whether the queue holds no elements.

### [`CQueueTemplate::RemoveBack`]

Takes the newest element off the queue, the last one pushed, and calls Taken.

- Returns: false if the queue was empty.

### [`CQueueTemplate::RemoveFrom`]

Takes every element from the one uiIndex places from the front to the newest off the queue, and calls Taken.
RemoveFrom(0) empties the queue.  An index at or past the element count does nothing.  [`CUndoStack::RemoveFrom`]
kills its snapshots from an index on and then cuts them off with it.

### [`CQueueTemplate::Taken`]

Tidies the array after elements have been taken.  If no live element is left, it removes every element from the
array, which frees the array's block, and sets the front index to 0.  Otherwise, if at least
[`QUEUE_TEMPLATE_MIN_COMPACT`] elements before the front are dead and they outnumber the live ones, it removes them
from the array, which moves the live ones down to its start, and sets the front index to 0.  Pop, RemoveBack and
RemoveFrom call it.
