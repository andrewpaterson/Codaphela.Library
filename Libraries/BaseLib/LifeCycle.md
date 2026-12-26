## [`CLife`]

Ends an object given to its holder: kills it and frees it as it was told to.  When one object is given another to use
(an index tree its mallocator, a cache its eviction strategy, an indexed data its config) the giver says whether the
object is the receiver's to end, with a [`CLifeInit`].  The receiver keeps a CLife beside its own pointer to the
object: [`CLifeInit::ConfigureLife`] fills both in the receiver's Init, and the receiver's Kill calls Kill here.

The CLife doesn't hold the object.  It holds the address of the receiver's pointer, so that Kill can set that pointer
to NULL, and the two flags.  The object's class M must derive from [`CKillable`], which is what Kill kills it
through, and an object that is to be freed must have come from `#!text malloc` ([`NewMalloc`], [`LifeAlloc`]): Kill
frees it with `#!text free`, not with a mallocator.

muiFlags also marks what has happened to the life, in its upper 24 bits: [`LIFE_CYCLE_INITIALISED`] after Init and
[`LIFE_CYCLE_KILLED`] after Kill, whether or not the object was the receiver's to kill.  [`CIndexedData`] and
[`CNamedIndexes`] check their config's life with them.

### [`CLife::mppcLifeCycleObject`]

The address of the receiver's pointer to the object.  Init sets it; Kill and _Init set it to NULL.

### [`CLife::muiFlags`]

The two flags in the low byte, [`LIFE_CYCLE_FLAG_KILL`] and [`LIFE_CYCLE_FLAG_FREE`], and the life's state in the
rest: 0 after _Init, [`LIFE_CYCLE_INITIALISED`] after Init, [`LIFE_CYCLE_KILLED`] after Kill.

### [`CLife::_Init`]

Clears the life: no pointer, no flags, and not marked initialised.  A life cleared this way does nothing when it is
killed.  [`CIndexTree::_Init`] clears a tree's two lives with it.

### [`CLife::Init`]

Keeps the address of the receiver's pointer and the two flags, and marks the life initialised.  Only
[`CLifeInit::ConfigureLife`] calls it, and the receiver's pointer is set there, not here.

- `ppcLifeCycleObject`: the address of the receiver's own pointer to the object.
- `bMustFree`: whether Kill frees the object.
- `bMustKill`: whether Kill kills the object.

### [`CLife::Kill`]

Ends the object as the flags say.  If the receiver's pointer isn't NULL it kills the object when it must be killed
([`CKillable::Kill`]), frees it with `#!text free` when it must be freed, and sets the receiver's pointer to NULL.
Then it forgets the pointer's address, so a second Kill does nothing, and marks the life killed.  A life with no
address is left as it is, and isn't marked killed: one that _Init cleared, or that was initialised with a NULL address.

The life is marked killed for an object that wasn't to be killed too ([`LifeLocal`]), and for none ([`LifeNull`]): it
is the life that has ended.

### [`CLife::MustKill`]

Whether Kill kills the object.  [`CIndexTreeMemory`] reads it and MustFree to hand its mallocator and orderer on
with the same flags.

### [`CLife::MustFree`]

Whether Kill frees the object.

### [`CLife::IsInitialised`]

Whether Init has been called and Kill hasn't since: the state is [`LIFE_CYCLE_INITIALISED`].

### [`CLife::HasLifeCycleObject`]

Whether the life has the address of the receiver's pointer and that pointer isn't NULL.

### [`CLife::IsKilled`]

Whether Kill has been called since Init: the state is [`LIFE_CYCLE_KILLED`].  It says that the life has ended, not
that the object was killed: an object that wasn't to be killed still lives.

## [`CLifeInit`]

An object handed over with whether the one given it must kill and free it.  It is the argument a giver passes: a
mallocator or an orderer given to an index tree comes as one, and so do the configs and strategies of the Codabase's
layers.  It is a pointer and two flags, passed by value, and the receiver turns it into a [`CLife`] with
ConfigureLife.

The header's three functions make one:

- [`LifeAlloc`] makes the object here with [`NewMalloc`], calls its Init with the arguments given, and says the
  receiver must kill it and free it.
- [`LifeLocal`] takes the caller's own object, which must outlive the receiver, and says neither.
- [`LifeNull`] has no object.

[`CMallocators::Read`] makes one too, for the mallocator a file names: as LifeAlloc's for a local one, which it makes by
name, and as LifeLocal's for a global one.

Copying a CLifeInit copies the pointer and the flags, not the object: if two receivers configure a life from the
same one that says kill and free, both end the same object.

### [`CLifeInit::mpcLifeCycleObject`]

The object handed over, or NULL.

### [`CLifeInit::muiFlags`]

[`LIFE_CYCLE_FLAG_KILL`] and [`LIFE_CYCLE_FLAG_FREE`], as Init was told.

### [`CLifeInit::Init`]

Sets the object and the two flags.

- `bMustFree`: whether the receiver frees the object with `#!text free`; true unless said.
- `bMustKill`: whether the receiver kills the object; true unless said.

### [`CLifeInit::Null`]

Sets no object, and neither flag.

### [`CLifeInit::ConfigureLife`]

Hands the object to its receiver: initialises pcLife with the address of the receiver's pointer and the two flags
([`CLife::Init`]), and sets the receiver's pointer to the object.

- `pcLife`: the receiver's life for the object.
- `ppcLifeCycleObject`: the address of the receiver's pointer, which is set to the object; with NULL nothing is set
  and the life can end nothing.

### [`CLifeInit::Kill`]

Ends the object itself, for one that is given to no receiver: kills and frees it as the flags say, as a receiver's
[`CLife::Kill`] would, and leaves no object, so a second Kill does nothing.  A Read that fails ends the mallocator it
read with it ([`MallocLifeFailed`]).  A copy of the CLifeInit made before still has the object's address.

### [`CLifeInit::GetLife`]

Returns the object handed over, or NULL.

### [`CLifeInit::MustKill`]

Whether the receiver must kill the object.

### [`CLifeInit::MustFree`]

Whether the receiver must free the object.
