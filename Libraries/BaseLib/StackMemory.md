## [`CStackMemory`]

A buffer on the stack that is allocated instead when it must be larger.  It is for bytes that nearly always fit
in a few hundred and now and then don't: a key, a name, a record read from a file.  The object holds an array of I
bytes, 512 unless the template says otherwise, and is declared as a local variable.  Init(iSize) returns that array
when iSize fits and allocates with `#!text malloc` when it doesn't, and Kill frees only what was allocated.  So the
usual case costs no allocation, and the code using the buffer is the same either way.

It is driven as Init, use, Kill, and every Init needs its Kill, since the caller can't tell which kind it got.
[`CNamedIndexedData`], [`CIndexTreeFile`], [`CIndexedFile`] and [`CCodabaseVersions`] read keys and records through
one, and [`StackConstruct`] builds an object in one.

The array and the allocated pointer share their memory (a union, u, whose members are the array mauiOnStack and
the pointer mpuiOffStack), and muiSize says which is in use.  I must be less than 65,535, since muiSize is 16 bits
and I plus one is its mark for allocated; the largest in use is 8KB.

### [`CStackMemory::u`]

The buffer itself: I bytes on the stack (mauiOnStack), or, laid over their first bytes, the pointer to the
allocated buffer (mpuiOffStack).

### [`CStackMemory::mauiOnStack`]

The I bytes on the stack, which are the buffer when the size asked for fits.  Init sets mpuiOffStack to NULL in
that case, which zeroes this array's first bytes; the rest are whatever was on the stack.

### [`CStackMemory::mpuiOffStack`]

The allocated buffer, when the size asked for was more than I; it lies over the first bytes of mauiOnStack, which
isn't used then.  Kill frees it.

### [`CStackMemory::muiSize`]

The size asked for when the stack's bytes are in use, or I plus one when the buffer was allocated.  Kill sets it
to 0.

### [`CStackMemory::Init`]

Chooses the buffer and returns it.  Init() takes the whole array on the stack.  Init(iSize) takes the array if
iSize is no more than I, and otherwise allocates iSize bytes.  The buffer's bytes aren't cleared.

- Returns: the buffer; NULL if it had to be allocated and couldn't be.

### [`CStackMemory::Kill`]

Frees the buffer if it was allocated, and does nothing to the stack's bytes.

### [`CStackMemory::GetStackSize`]

Returns I, the size of the array on the stack: not the size Init was asked for.  Callers read into the buffer up
to this many bytes before they know whether they need more.

### [`CStackMemory::GetStackData`]

Returns the buffer in use, on the stack or allocated, as Init returned it.
