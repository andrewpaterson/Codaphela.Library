## [`CMapStringString`]

A sorted map from text to text, both copied into the map.  It is a [`CMapStringBlock`] whose values are texts: Put
copies the value with its terminator into the key's node, and Get hands back that copy.  Init, Remove, HasKey, Kill
and Write are CMapStringBlock's; the keys are compared with case unless Init says otherwise.

[`CPropertiesFile`] keeps a file's properties in one, [`CMallocators`] its allocators' class names by short name, and
the HCP65 IDE a project configuration's properties ([`CVcxConfiguration`]), the folders paths are shown from
([`CIDEPaths`]) and the values shown at a stop ([`CIDEValuesPane`]).  The Collection Choice page lists it as not for
new code: a new map is a [`CHashMapString`].

A text Get returns lasts until its key is removed or put again, or the map is killed.  A walk
([`CMapBlock::StartIteration`]) hands back each key's text and value's text; it is in the keys' order only while every
key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

### [`CMapStringString::Get`]

Finds szKey's text.  The form taking a [`uint8`]`*` casts it to a text.  Both hide CMapStringBlock's Get that also
gives the size.

- Returns: the value's text where the map holds it, or NULL if the map hasn't the key or szKey is NULL.

### [`CMapStringString::Put`]

Puts szKey in the map with a copy of szValue, its terminator too.  A map Init'd to overwrite replaces a key it has;
one that doesn't logs an error and keeps the old text.  The form taking a [`uint8`]`*` casts it to a text.

- Returns: false if szValue is NULL, szKey is NULL or empty or too long, the key is there already and the map doesn't
  overwrite, or the node couldn't be allocated.

### [`CMapStringString::Read`]

Reads a map [`CMapStringBlock::Write`] wrote ([`CMapStringBlock::Read`]), and then checks that each value is a text
that ends in its zero.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read, or a key or a value doesn't end.  The map holds nothing then and
  needn't be killed.

### [`CMapStringString::Dump`]

Prints each key and its text, a line each as `[key] -> [text]`, in the walk's order, through [`CChars::Dump`].
