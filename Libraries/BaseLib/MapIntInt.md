## [`CMapIntInt`]

A sorted map from int to int, Put given the value itself.  It is [`CMapIntTemplate`]`<int>`, its keys compared as
numbers ([`CompareInt`]), with a Put that takes the value rather than a pointer to it.  Get still returns a pointer
to the value where the map holds it, and Init, HasKey, Remove and the walk are the bases'.

The HCP65 board tester keeps its pins' power and no-connect marks in them, and TestBaseLib tests it.  The Collection
Choice page lists it as a map for keys walked in order; anything else is a [`CHashMapIntTemplate`]`<int>`.  A walk is
in the keys' order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

Its Put hides the bases' two: a caller wanting room for a value to fill names
[`CMapPrimitiveTemplate::Put(M)`] itself.

### [`CMapIntInt::Put`]

Puts iKey in the map with iData as its value ([`CMapPrimitiveTemplate::Put(M, D*)`]).  A map Init'd to overwrite
replaces a key it has; one that doesn't logs an error and keeps the old value.  It doesn't say whether the Put
worked: it returns nothing, where the base returns false when the key couldn't be put.
