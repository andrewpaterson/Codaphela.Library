## [`CMapStringPrimitive`]

A sorted map from text to a value compared with ==, Get returning a copy.  It is [`CMapStringTemplate`]`<D>` with a
Put that takes the value itself, a Get that returns a copy of it, or a value given for a key not there, and a search
for the key that has a value.  D is meant to be a number or something like it: a value small enough to copy, and
compared with ==.

[`CMapStringInt`] is its only form, which many classes keep (most of them in the HCP65 IDE's InspectionLib).  The
Collection Choice page lists it as not for new code: a new map is a [`CHashMapString`]`<D>`.  The using declarations
make StartIteration and Iterate, which the body calls, visible in the template.

A walk ([`CMapBlock::StartIteration`]) hands back each key's text and a pointer to its value; it is in the keys'
order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

### [`CMapStringPrimitive::Get`]

Finds szKey's value and returns a copy of it.

- `sNullValue`: what to return if the map hasn't the key, -1 by default.  A key whose value is sNullValue looks the
  same: [`CMapStringBlock::HasKey`] tells them apart.
- Returns: the value, or sNullValue.

### [`CMapStringPrimitive::Put`]

Puts szKey in the map with sData as its value.  A map Init'd to overwrite replaces a key it has; one that doesn't
logs an error and keeps the old value.

- Returns: false if szKey is NULL or empty or too long, the key is there already and the map doesn't overwrite, or
  the node couldn't be allocated.

### [`CMapStringPrimitive::GetWithValue`]

Finds a key whose value is sData, walking the keys and comparing each value with == until one matches: it reads every
value, so it takes as long as the map is big.  [`CChunkFile::GetTailChunkNameForIndex`] calls it to turn a chunk's
name number back into its name.

- Returns: the first such key in the walk's order, as its text where the map holds it, or NULL if no value is sData.
