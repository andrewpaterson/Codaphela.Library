## [`CMapIntString`]

A sorted map from int to text, each text copied into the map.  It is [`CMapIntTemplate`]`<char>`, its keys compared as
numbers ([`CompareInt`]), whose value is the text itself: Put copies it with its terminator into the key's node, and
Get hands back that copy.  Init, Get, HasKey, Remove, Kill and Write are the base's.

SupportLib keeps the image channels' long and short names in two ([`gmiszImageChannelLongNames`],
[`gmiszImageChannelShortNames`]), made by [`ImageChannelDescriptorInit`] and read by [`CImage::SetChannelDebugNames`];
the HCP65 board tester keeps its pins' signal and bus names in them.  The Collection Choice page lists it as a map for
keys walked in order; anything else is a [`CHashMapIntTemplate`].

A text Get returns lasts until its key is removed or put again, or the map is killed.  A walk
([`CMapBlock::StartIteration`]) hands back each key and its text; it is in the keys' order only while every key is in
one of the map's arrays, as [`CMapTemplateTemplate`] says.

To the base the value is one char, so its Puts that take a char or make room for one mustn't be used: they put a text
with no terminator.  This class's Put hides them.

### [`CMapIntString::Put`]

Puts iKey in the map with a copy of szValue, its terminator too.  A map Init'd to overwrite replaces a key it has; one
that doesn't logs an error and keeps the old text.  szValue may be the text the map holds, or part of it.

- Returns: false if szValue is NULL, the key is there already and the map doesn't overwrite, or the node couldn't be
  allocated.

### [`CMapIntString::Read`]

Reads a map [`CMapBlock::Write`] wrote, in place of an Init, and then checks that each value is a text that ends in its
zero.  A Put into it overwrites.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read, a key isn't the size of an int or a value doesn't end.  The map holds
  nothing then and needn't be killed.

### [`CMapIntString::Dump`]

Prints each key and its text, a line each as `[key] -> [text]`, in the walk's order, through [`CChars::Dump`].  Nothing
calls it.
