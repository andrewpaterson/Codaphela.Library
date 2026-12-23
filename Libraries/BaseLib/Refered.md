## [`CRefered`]

A count of the references to an object, which says when it can be killed.  A class derives from it beside its other
bases, and each holder of an object calls ReferenceAdded when it takes it and ReferenceFreed when it lets it go.  The
count kills nothing itself: the holder letting go then uses the header's macro [`TryKill`], which kills and frees
the object and sets the holder's pointer to NULL, but only if CanKill says the count is zero.

MicroprocessorLib counts its bus cycle parameters and interrupt vectors this way, since many instructions share
one.  StandardLib's objects aren't counted like this: they have their own scheme.

CanKill, ReferenceAdded and ReferenceFreed are virtual, but no class overrides them.

### [`CRefered::miReferenceCount`]

How many references are held.  Init sets it to 0.

### [`CRefered::Init`]

Sets the count to 0.  The derived class's Init calls it.

### [`CRefered::CanKill`]

Whether no reference is held: the count is 0 or less.

### [`CRefered::ReferenceAdded`]

Adds one to the count.

### [`CRefered::ReferenceFreed`]

Takes one off the count, and logs an error if that takes it below zero.
