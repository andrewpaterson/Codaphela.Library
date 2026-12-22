## [`CMapIntString`]

A sorted map from int to text, each text copied into the map's own memory.  It is [`CMapIntTemplate`]`<char*>`,
its keys compared as numbers ([`CompareInt`]): the map's values are pointers, each to a copy of a text that Put
makes in [`CMapIntString::mcMemory`].  Get hands back that copy.

SupportLib keeps the image channels' long and short names in two ([`gmiszImageChannelLongNames`],
[`gmiszImageChannelShortNames`]), made by [`ImageChannelDescriptorInit`] and read by
[`CImage::SetChannelDebugNames`]; the HCP65 board tester keeps its pins' signal and bus names in them.  Choosing a
Collection lists it as a map for keys walked in order; anything else is a [`CHashMapIntTemplate`].  A walk is in the
keys' order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says, and hands back a
pointer to each value: a `char**`, not the text.

Only Put frees a text, and only the one it replaces.  [`CMapPrimitiveTemplate::Remove`] takes the key out but leaves
its text in mcMemory, and a Put refused because the key is there copies its text all the same; both stay until Kill.
Write and Read are the base's, which write and read the values' bytes: the pointers, not the texts.

### [`CMapIntString::mcMemory`]

The copies of the texts, each one allocation in it.  Init initialises it and Kill frees it, and every text with it.

### [`CMapIntString::Init`]

Initialises the map empty, its keys compared as numbers, and its text memory empty.  The form given pcMalloc makes
the map's nodes from it; the texts always come from mcMemory's own free lists.

- `bOverwrite`: whether Put replaces a key the map has; if not, Put logs an error and keeps the old text.

### [`CMapIntString::Kill`]

Frees the map's nodes and then every text in mcMemory.  A pointer Get returned is no good after it.

### [`CMapIntString::Get`]

Finds iKey's text.  It hides the base's Get, which returns the pointer to the value.

- Returns: the copy of the text the map holds, or NULL if the map hasn't the key.  It lasts until the key is put
  again or the map is killed.

### [`CMapIntString::Put`]

Copies szValue, its terminator too, into mcMemory and puts iKey in the map pointing at the copy.  A map Init'd to
overwrite first frees the text the key had, if it had one, and replaces the key.  One that doesn't logs an error and
keeps the old text, and the new copy stays in mcMemory unused until Kill.  szValue mustn't be NULL: its length is
taken unchecked.

- Returns: false if the key couldn't be put.

### [`CMapIntString::Dump`]

Prints a line for each key, `[key] -> [text]`, through [`CChars::Dump`]; but where the text should be it prints the
bytes of the value's pointer.  The walk hands back a pointer to each value, a `char**`, which Dump appends as if it
were the text.  Nothing calls it.
