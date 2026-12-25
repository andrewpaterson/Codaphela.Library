## [`CListTemplate`]

CListBlock typed: Ms that stay where they are, found by index.  M is the class template's parameter.  It is a
[`CListBlock`] of sizeof(M) elements: each M is in a [`CFreeList`] and never moves, and an array of pointers to them
gives their order.  Inserting and removing move the pointers, so a pointer to an M stays good until that M is
removed.

[`CIndexedFiles`] keeps its [`CIndexedFile`]s in one ([`CListIndexedFile`]), adding a file for each data size and
reading them by index.  Nothing else outside the tests uses it.

Some members construct the new M and some don't.  Add and InsertAt without an element to copy, and AddGetIndex,
construct it with M's default constructor ([`CPostMalloc::PostMalloc`], which does nothing for a type that needs no
constructor).  Push (either), and Add and InsertAt given an element, copy bytes or leave them as they are, without
constructing.  Nothing destructs an M: RemoveAt, Pop and Kill only free them.

### [`CListTemplate::Init`]

Initialises the list empty, for elements of sizeof(M).

- `uiAlignment`: what each element's address is a multiple of, once iOffset is taken off; 4 if not given.  It is 1 to
  255, which isn't checked ([`CListBlock::Init`]).
- `iOffset`: 0 if not given.

### [`CListTemplate::Kill`]

Frees the elements, without destructing them, and the array of pointers to them.

### [`CListTemplate::Add`]

Allocates an M at the end of the list.  Without pvData it constructs the M; given pvData it copies sizeof(M) bytes
from it instead, without constructing.

- Returns: the new M; NULL if it couldn't be added.

### [`CListTemplate::AddGetIndex`]

Allocates and constructs an M at the end of the list, and says its index.

- `piIndex`: set to the new M's index.
- Returns: the new M; NULL if it couldn't be added.

### [`CListTemplate::Get`]

Returns the M at iIndex, 0 being the first, or NULL if iIndex is past the end.

### [`CListTemplate::SafeGet`]

Returns the M at iIndex, or NULL past the end: Get, which checks the index too.

### [`CListTemplate::GetIndex`]

Finds pvElement among the list's Ms by its address, looking at each in turn.

- Returns: its index; ARRAY_ELEMENT_NOT_FOUND (MAX_SIZE) if it isn't one of them.

### [`CListTemplate::Tail`]

Returns the last M, or NULL if the list is empty.

### [`CListTemplate::InsertAt`]

Allocates an M and puts it at iIndex, the Ms from there on moving up one index.  Without pvData it constructs the M;
given pvData it copies sizeof(M) bytes from it instead, without constructing.

- Returns: the new M; NULL, and nothing inserted, if iIndex is more than the number of elements or the M couldn't be
  allocated.

### [`CListTemplate::Pop`]

Copies the last M into pvData, then takes it off the list and frees it, without destructing it.  If the list is
empty it does nothing; it returns nothing to say so.

### [`CListTemplate::Push`]

Allocates an M at the end of the list without constructing it.  Given pvElement it copies sizeof(M) bytes from it;
without, the M's bytes are as the free list gives them.

- Returns: the new M; NULL if it couldn't be added.

### [`CListTemplate::Contains`]

Whether pvData is the address of one of the list's Ms, comparing addresses, not contents.

### [`CListTemplate::Set`]

Copies sizeof(M) bytes from pvData into the M at iIndex, without calling an assignment operator.

- Returns: false if iIndex is past the end.

### [`CListTemplate::SafeSet`]

Copies sizeof(M) bytes from pvData into the M at iIndex: Set, which checks the index too.

- Returns: false if iIndex is past the end.
