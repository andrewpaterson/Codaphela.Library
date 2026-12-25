## [`CCharsHelper`]

Functions that compare two lists of strings.  The lists are each a [`CArrayChars`].  Both functions are static: the
class is never initialised and has no fields.  Only TestBaseLib calls them.

### [`CCharsHelper::Intersect`]

Adds to paszDest each string of the shorter of the two lists that the longer one also has.  It sorts a copy of the
longer list and looks each string of the shorter one up in it, so neither list is changed.  The strings are put into
paszDest in order ([`CArrayChars::InsertIntoSorted`]), each once however often the lists have it: paszDest must be
initialised, and either empty or already sorted.

### [`CCharsHelper::InverseIntersect`]

Adds to paszDest each string that only one of the two lists has: first those of paszLeft that paszRight doesn't
have, in paszLeft's order, then those of paszRight that paszLeft doesn't have.  It works out the strings both have
with Intersect and leaves those out.  The strings are added at paszDest's end ([`CArrayChars::Add`]), not in
sorted order, and a string a list has twice is added twice.
