## [`CMapLongLong`]

A sorted map from int64 to int64, Put given the value itself.  It is [`CMapLongTemplate`]`<`[`int64`]`>`, its keys
compared as numbers ([`CompareLong`]), with a Put that takes the value rather than a pointer to it.  Get still
returns a pointer to the value where the map holds it, and Init, HasKey, Remove and the walk are the bases'.

Only tests use it: TestBaseLib's, and TestStandardLib's external object deserialiser test, which maps the objects' new
indexes to their old ones.  The Collection Choice page lists it as a map for keys walked in order; anything else is a
[`CHashMapLongTemplate`]`<`[`int64`]`>`.  A walk is in the keys' order only while every key is in one of the map's
arrays, as [`CMapTemplateTemplate`] says.

Its Put hides the bases' two: a caller wanting room for a value to fill names
[`CMapPrimitiveTemplate::Put(M)`] itself.  Init takes bOverwrite with no default ([`CMapLongTemplate::Init`]).

### [`CMapLongLong::Put`]

Puts iKey in the map with iData as its value ([`CMapPrimitiveTemplate::Put(M, D*)`]).  A map Init'd to overwrite
replaces a key it has; one that doesn't logs an error and keeps the old value.  It doesn't say whether the Put
worked: it returns nothing, where the base returns false when the key couldn't be put.
