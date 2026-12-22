## [`CHashSetString`]

A hash set of texts, which keeps its own copy of each and numbers them.  It is a [`CHashStringBase`] over a
[`CHashSetTemplate`] keyed by [`SHashText`], and declares nothing of its own: every call is the base's.  It is how
texts are interned: [`CHashStringBase::FindOrAddIndex`] gives a text its number, the same number each time, and
[`CHashStringBase::GetKey`] gives the text back for a number.  The numbers count up from 0 in the order the texts
were first added, on every build, until one is removed.

Its parameters are `SIZE`, [`SArrayNaturalSize`] unless named, and `HASH`, which is [`SHashOfText`] unless named:
[`SHashOfTextIgnoreCase`] takes ASCII letters in either case as one text and [`SHashOfFileName`] either slash too,
and the set then keeps the first spelling.  With both defaults it is written `CHashSetString<>`.

A text's copy lasts until the set is killed or re-initialised, even after the text is removed, so a pointer GetKey
returned can be kept while the set lives.

Collection Choice names it for a set of texts and for a number for each distinct text, in place of
[`CArrayChars::AddIfUnique`], which compares a new text with every one held, and of [`CSetString`].  The compiler's
index numbers its files and its symbols' keys with them ([`CCPPIndex`]), and [`CDirectoryWatcher`] keeps each
changed path once in one, by [`SHashOfFileName`].

It has no Write and Read.
