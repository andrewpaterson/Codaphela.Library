## [`CKillable`]

The interface of an object that can be killed without knowing its class.  Code that is handed an object to end later
holds it as one: a [`CLife`] kills what it was given through it, whether that is a mallocator, an orderer, an
eviction strategy or a config.  The classes those are, and StandardLib's [`CUnknown`], derive from it.

It has Print as well as Kill.  The header's reason is that a separate interface for printing would change the size of
pointers to the objects that inherited both.

### [`CKillable::Kill`]

Frees what the object holds; each derived class says what that is.  It doesn't free the object's own memory.

### [`CKillable::Print`]

Does nothing here.  A derived class overrides it to append its text to psz.
