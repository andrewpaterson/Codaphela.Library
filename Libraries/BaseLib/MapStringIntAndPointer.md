## [`CMapStringIntAndPointer`]

A sorted map from text to a pointer and a number saying its type.  It is
[`CMapStringTemplate`]`<`[`SIntAndPointer`]`>`: each key's value is a pointer and a [`uint`], which the caller gives
what meaning it likes ([`SIntAndPointer`] says it needn't be a registered type).  Get and the walk hand the two back
apart, and give [`PT_Undefined`] as the type for a key not there.  The map copies the pointer only: what it points
to is the caller's.

Only TestBaseLib uses it.  The Collection Choice page lists it as unused: a new map is a
[`CHashMapString`]`<`[`SIntAndPointer`]`>`.

A walk is in the keys' order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

### [`CMapStringIntAndPointer::Get(const char*)`]

Finds szKey's pointer and type.

- Returns: the pair where the map holds it, or NULL if the map hasn't the key.

### [`CMapStringIntAndPointer::Get(const char*, uint*)`]

Finds szKey's pointer and gives its type.

- `puiType`: gets the type, or [`PT_Undefined`] if the map hasn't the key; may be NULL.
- Returns: the pointer, or NULL if the map hasn't the key.  A NULL pointer looks the same, but for its type.

### [`CMapStringIntAndPointer::Put`]

Puts szKey in the map with pvData and uiType as its value.  A map Init'd to overwrite replaces a key it has; one that
doesn't logs an error and keeps the old value.

- Returns: the pair where the map holds it; NULL if szKey is NULL or empty or too long, the key is there already and
  the map doesn't overwrite, or the node couldn't be allocated.

### [`CMapStringIntAndPointer::StartIteration`]

Starts a walk of the map and gives its first key, pointer and type.  It hides the base's, which gives the pair.

- `psIterator`: where the walk has got to, for Iterate.
- `ppvKey`: gets the key's text; may be NULL.
- `piKeySize`: gets the key's size, its terminator counted; may be NULL.
- `ppvData`: gets the pointer, or NULL if the map is empty; may be NULL.
- `puiType`: gets the type, or [`PT_Undefined`] if the map is empty; may be NULL.
- Returns: false if the map is empty.

### [`CMapStringIntAndPointer::Iterate`]

Moves the walk psIterator holds to the next key and gives it, its pointer and its type, as StartIteration does.

- Returns: false when there are no more keys, ppvData then getting NULL and puiType [`PT_Undefined`].

### [`CMapStringIntAndPointer::GetIterated`]

Gives the pointer and the type of the pair a walk has reached, for StartIteration and Iterate.

- `bValid`: whether the walk gave a pair, ps.
- Returns: bValid; when false ppvData gets NULL and puiType [`PT_Undefined`].
