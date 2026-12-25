## [`CMapIterator`]

A walk over a map's values, whichever kind of map made it.  It is the interface of the walk
[`CMapAccess::CreateIterator`] hands out: one call, Iterate, gives each value in turn, and the caller needn't know
whether the keys are in a sorted map or in a trie.  Two classes implement it: [`CMapMapIterator`] walks a
[`CMapBlock`] and [`CIndexMapIterator`] a [`CIndexBlock`].

It is driven in three steps.  [`CMapMapAccess::CreateIterator`] or [`CIndexMapAccess::CreateIterator`] allocates the
iterator and initialises it over its map, not yet started.  The caller calls Iterate until it returns NULL.  Then
[`CMapAccess::FreeIterator`] kills and frees it.

It declares no fields and no Init: each derived class has its own, over its own kind of map.  Kill is
[`CKillable`]'s, which is all it derives from.  There is nothing to start a walk again; a second walk needs a new
iterator.  Only TestBaseLib uses it.

### [`CMapIterator::Iterate`]

Moves the walk on to the next key, the first at the first call, and hands back that key's value.  It is pure virtual:
the derived class says how its map is walked and in what order, and what it does with the key
([`CMapMapIterator::Iterate`], [`CIndexMapIterator::Iterate`]).  The value isn't copied: the pointer is into the map.

- `piDataSize`: gets the value's size; may be NULL.
- `pvDestKey`: gets a copy of the key's bytes; NULL to copy none.
- `puiKeySize`: gets the key's size; may be NULL.
- `uiMaxKeySize`: the room at pvDestKey; the two derived classes differ in what 0 means and in whether a terminator is
  added.
- Returns: the value where the map holds it, or NULL when there are no more keys.
