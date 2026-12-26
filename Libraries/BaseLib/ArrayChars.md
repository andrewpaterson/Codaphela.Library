## [`CArrayChars`]

A list of strings: an array of CChars, each its own allocation; not a set.  The array (mcArray) holds the
[`CChars`] objects side by side, and each of them holds its own text, so adding a string copies it and a pointer to
a CChars in the list lasts only until the array next changes.  It is what a function hands back for "these names":
the files of a folder, the parts of a split line, the lines of a file.

It is a list and has no index of its strings.  GetIndex, Contains, AddIfUnique and Remove by text compare with each
string in turn, so gathering n distinct texts with AddIfUnique costs about n squared over 2 compares: gather them in
a [`CHashSetString`] instead.  FindInSorted and InsertIntoSorted search by halves, but only on a list that is kept
in order (QuickSort, or InsertIntoSorted for every add).

How the strings are allocated is set when the list is initialised:

- Init(void) makes an ordinary list: the array and every string allocate from [`gcSystemAllocator`].
- Init(pcMalloc) makes one whose array and strings all allocate from pcMalloc: an arena or a grow-only mallocator, for
  a list of short-lived strings freed together (the compiler's back end keeps its runtime names this way).
- Fake makes a list that copies nothing.  Each string added is a faked [`CChars`] pointing into the text it was given,
  with a length but no terminating zero of its own, so that text must outlast the list and must not move.
  [`CCharsBase::Split`] fills one with the parts of the string it splits without allocating a part, which is how
  SupportLib's OBJ and MTL readers walk a file's lines.  A faked list is for that use only.

On a faked list:

- AddIfUnique and InsertIntoSorted add nothing to it.
- GetIndex, Contains, Remove by text and Equals compare a string together with the text that follows it, so they find
  only one that ends the text.  GetIndex(szStart, iLen) goes by the length and finds any.
- ReInit turns it into an ordinary list, and Read leaves it pointing into strings that have been killed.

The strings are counted with a [`size`], but the array is the large form ([`CArrayLargeTemplate`]), so that on the
W65C816, where a [`CChars`] is 20 bytes, the array itself can pass 64KB.

The functions that look a string up return its index, or [`ARRAY_ELEMENT_NOT_FOUND`].  The adds return NULL, and add
nothing, if the array can't grow.

### [`CArrayChars::mcArray`]

The strings: an array of [`CChars`], each initialised by the Add that made it.  It is public, and code that wants
what the list doesn't offer (a sort with its own compare, a swap) reaches the array through it.  Kill kills each
string and then the array.

### [`CArrayChars::mbFaked`]

Whether the list's strings are faked: they point into text the list doesn't own.  Fake sets it; _Init and the Init
functions clear it.  The adds read it to choose between copying and faking, and Kill to know not to kill the strings.

### [`CArrayChars::_Init`]

Sets the list's fields to nothing (no array memory, no element size, not faked) without initialising it, so that
Kill is safe on a list that was never initialised.  It doesn't make the list usable: Init does.
[`CChunkFileFileSystem`] calls it in its own _Init.

### [`CArrayChars::Init`]

Initialises the list.

- Init(void) makes it empty, the array and the strings allocating from [`gcSystemAllocator`].
- Init(pcMalloc) makes it empty, the array and every string added allocating from pcMalloc.  NULL or
  [`gcSystemAllocator`] gives the same list as Init(void).
- Init(szFirst, ...) makes an ordinary list and adds a copy of each string given.  The arguments must end with a
  NULL; a NULL szFirst gives an empty list and reads no more of them.
- Init(pasz) makes an ordinary list and adds a copy of each of pasz's strings, in order.  It allocates from
  [`gcSystemAllocator`] whatever pasz allocates from.

### [`CArrayChars::Fake`]

Initialises the list empty and faked: each string added afterwards points into the text it was given and copies
nothing.  The array of [`CChars`] itself is still allocated, from [`gcSystemAllocator`].  The class's text says what a
faked list can't do.

### [`CArrayChars::ReInit`]

Kills the list and initialises it again empty, with the mallocator it had (Init(pcMalloc)), or as Init(void) does
if that was the system allocator.  A faked list comes back as an ordinary one, not a faked one.

### [`CArrayChars::Kill`]

Kills every string, unless the list is faked, and then frees the array.

### [`CArrayChars::NumElements`]

How many strings the list holds.

### [`CArrayChars::Add`]

Adds a string at the end.  In an ordinary list the text is copied; in a faked list the new string points into the
text given.

- Add(void) adds an empty string, for the caller to append to.
- Add(szString) adds szString, up to its terminating zero.  A NULL adds an empty string.
- Add(cChars) and Add(pcChars) add the text of a [`CChars`]; the first takes it by value, which copies the object
  but not its text.
- Add(szString, iStartInclusive, iEndExclusive) adds the characters of szString from iStartInclusive up to, not
  including, iEndExclusive; an end at or before the start adds an empty string.
- Add(szText, szLastCharInclusive) adds the characters from szText up to and including the one szLastCharInclusive
  points at.

- Returns: the new string, in the array, so until the array next changes; NULL, with the list as it was, if there is no
  memory for the string or its text (KeepAdded).

### [`CArrayChars::KeepAdded`]

Returns the string Add has just put at the end.  If it is empty because there was no memory for its text, it takes the
string out of the list again, so that a list never has an empty string for a text it was given.

- `bEmpty`: whether the text given was empty.
- Returns: the string, or NULL if it was taken out.

### [`CArrayChars::AddLength`]

Adds a string of uiLength characters whose text isn't set: the memory is allocated and the terminating zero written,
and the caller fills the characters in (GerberLib reads an attribute's value into one).  A length of 0 adds an empty
string, as a faked list does whatever the length.

- Returns: the new string; NULL, with nothing added, if there is no memory for it.

### [`CArrayChars::AddIfUnique`]

Adds a copy of the string unless the list already holds one that is equal, case counted, comparing it with every
string in turn.  AddIfUnique(szString) takes text and AddIfUnique(cChars) a [`CChars`] by value.  On a faked list it
adds nothing.

- Returns: the string already in the list, or the new one; NULL on a faked list.

### [`CArrayChars::AddList`]

Adds a copy of each string given, in order.  The arguments must end with a NULL; a NULL sz adds nothing and reads
no more of them.

### [`CArrayChars::InsertIntoSorted`]

Adds a copy of the text where it belongs in a list kept in [`CompareChars`]'s order (case counted), unless an equal
string is there already.  The place is found by halves ([`CArrayBlockBase::FindInSorted`]), and the strings after
it move up.  InsertIntoSorted(psz) takes the text of a [`CChars`].  InsertIntoSorted(szText, szLastCharInclusive)
takes the characters from szText up to and including the one szLastCharInclusive points at; to compare them it
writes a zero over the character after that one and puts the character back, so the text must be writable and that
next byte must be the caller's.

On a faked list both add nothing: its strings have no terminating zero to compare to.

- Returns: the string in the list, the one already there or the new one; NULL on a faked list, or if there is no memory
  for a new one, when the list is as it was.

### [`CArrayChars::KeepInserted`]

Returns the string InsertIntoSorted has just put at iIndex.  If it hasn't the uiLength characters it should, because
there was no memory for them, it takes the string out of the list again: an empty one there would be out of order.

- Returns: the string, or NULL if it was taken out.

### [`CArrayChars::Remove`]

Removes a string, killing it and moving the strings after it down.

- Remove(iIndex) removes the string at the index, or nothing if the index is past the end.
- Remove(szString) removes the first string equal to szString, case counted, and does nothing if there is none.
- Remove(pcChars) removes the first string equal to pcChars' text, as Remove(szString) does.  It goes by the text,
  not by which object pcChars is: given a string of the list that has an equal one before it, it removes the earlier
  one.

### [`CArrayChars::RemoveTail`]

Removes the last string.

- Returns: false if the list was empty.

### [`CArrayChars::Get`]

Returns the string at iIndex, in the array, so until the array next changes.

- Returns: the string; NULL if iIndex is past the end.

### [`CArrayChars::Tail`]

Returns the last string, or NULL if the list is empty.

### [`CArrayChars::GetText`]

Returns the text of the string at iIndex, or NULL if iIndex is past the end.  In a faked list the text has no
terminating zero of its own: it runs on into the text it points into.

### [`CArrayChars::GetIndex`]

Finds the first string equal to the text, case counted, comparing each in turn.

- GetIndex(szStart) compares with szStart up to its terminating zero.  A NULL finds nothing.
- GetIndex(szStart, iLen) compares with szStart's first iLen characters: a string matches if it is iLen long and
  has those characters.
- GetIndex(psz) compares with the text of a [`CChars`].

- Returns: the string's index; [`ARRAY_ELEMENT_NOT_FOUND`] if none is equal.

### [`CArrayChars::GetIndexIgnoreCase`]

Finds the first string, from index uiStart on, that is szText whatever its letters' case
([`CCharsBase::EqualsIgnoreCase`]): a file's name on Windows.  Calling it again with the index after the one
returned finds the next.

- Returns: the string's index; [`ARRAY_ELEMENT_NOT_FOUND`] if none from uiStart on matches.

### [`CArrayChars::GetSubStringIndex`]

Finds the first string that has szStart somewhere in it ([`CCharsBase::Contains`]).

- Returns: the string's index; [`ARRAY_ELEMENT_NOT_FOUND`] if none contains it.

### [`CArrayChars::FindInSorted`]

Finds a string equal to the text by halves ([`CArrayBlockBase::FindInSorted`]), comparing with [`CompareChars`], or
with [`CompareCharsIgnoreCase`] if bCaseSensitive is false.  The list must already be in that same order: on a list
in another order it misses strings that are there.  FindInSorted(szString, bCaseSensitive) takes text, which it
wraps in a faked [`CChars`]; FindInSorted(pszString, bCaseSensitive) takes a CChars.

- Returns: the string's index; [`ARRAY_ELEMENT_NOT_FOUND`] if none is equal.

### [`CArrayChars::Copy`]

Adds a copy of each of pcSource's strings at the end, in order.  It doesn't empty the list first: callers that want
only the source's strings call ReInit before it.

### [`CArrayChars::Equals`]

Whether pcOther holds the same strings in the same order, case counted.

### [`CArrayChars::Write`]

Writes the list: how many strings it holds ([`CFileWriter::WriteSize`]), then each with
[`CCharsBase::WriteString`].

- Returns: false if a write failed.

### [`CArrayChars::Read`]

Reads what Write wrote and adds each string at the end.  The list must be initialised first, and isn't emptied: the
strings are added after those it holds.  Each string is read into a [`CChars`] of its own, added as a copy, and
killed, and the life of a local mallocator read with it is ended then: the copy uses the array's own.

- Returns: false if the count or a string couldn't be read; the strings read before it stay in the list.

### [`CArrayChars::Contains`]

Whether the list holds a string equal to the text, case counted: GetIndex finds one.  Contains(szText) takes text
and Contains(psz) a [`CChars`].

### [`CArrayChars::ContainsIgnoreCase`]

Whether the list holds a string that is szText whatever its letters' case: GetIndexIgnoreCase finds one.

### [`CArrayChars::ContainsSubString`]

Whether any string has szText somewhere in it: GetSubStringIndex finds one.

### [`CArrayChars::QuickSort`]

Sorts the strings with [`CArrayBlockBase::QuickSort`], by [`CompareChars`], or by [`CompareCharsIgnoreCase`] if
bCaseSensitive is false.  The [`CChars`] objects themselves are moved, not their texts.

### [`CArrayChars::BubbleSort`]

Sorts the strings with [`CArrayBlockBase::BubbleSort`], by [`CompareChars`], or by [`CompareCharsIgnoreCase`] if
bCaseSensitive is false.  TestLib sorts the two lists of file names it compares with it.

### [`CArrayChars::Shuffle`]

Puts the strings in a random order ([`CArrayBlockBase::Shuffle`]), drawing from pcRandom.  With NULL the array
makes a [`CRandom`] of its own for the call.

### [`CArrayChars::Split`]

Adds the parts of szString that cSplitter separates, each as a string, in order ([`CCharsBase::Split`]).  Two
splitters side by side, or one at either end, give an empty part.  A NULL or empty szString adds nothing.  In a list
made with Fake the parts point into szString itself, which must outlast the list.

- Returns: false if szString was NULL or empty.

### [`CArrayChars::GetLongestChars`]

Returns the length of the longest string, 0 for an empty list.  SupportLib's [`CTileGridStringSource`], whose
strings are the rows of a grid of characters, takes the grid's width from it.

### [`CArrayChars::GetCharAt`]

Returns character x of string y, reading the list as rows of characters.

- Returns: the character; a zero if there is no string y or it has no character x.

### [`CArrayChars::Finalise`]

Trims the array's memory to the strings it holds, once no more will be added ([`CArrayBlockBase::Finalise`]).  The
strings' own memory isn't touched.

### [`CArrayChars::Print`]

Appends every string to psz, each followed by a new line.

### [`CArrayChars::Join`]

Appends every string to pszDest with szSeparator between one and the next.  If szLastSeparator is given it goes
before the last string in place of szSeparator: Join(&sz, ", ", " and ") appends "a, b and c".

- `pszDest`: the string appended to.
- `szSeparator`: what goes between two strings.
- `szLastSeparator`: what goes before the last string; NULL for szSeparator there too.

### [`CArrayChars::Dump`]

Prints the strings a line each, as Print writes them.  It is for debugging.

### [`CArrayChars::AddArguments`]

Adds a copy of sz and of each string left in vaMarker, in order, up to the first NULL.  When sz is NULL it adds
nothing and reads none of the arguments.  Init(szFirst, ...) and AddList call it.

### [`CArrayChars::StringMallocator`]

Returns the mallocator the strings must be given: the array's, if the list was initialised with one that isn't the
system allocator.  The adds ask it which way to initialise a string.

- Returns: the mallocator; NULL for an ordinary list or a faked one, whose strings are initialised without one.

### [`CArrayChars::InitChars`]

Initialises pszChars, a string just added to the array, with the array's mallocator and appends the first uiLength
characters of szText to it.  The adds call it in a list that has a mallocator of its own.

- `pszChars`: the string to initialise.
- `szText`: the text to copy from; not read if uiLength is 0.
- `uiLength`: how many characters to copy.
