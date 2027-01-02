# Codabase

The Codabase ([`CCodabase`]) is BaseLib's object database: records of any size kept by a 64 bit index ([`OIndex`]),
some of them also by a unique name, in files that survive a crash part way through a write.  It has write and
read-only transactions with locks and snapshots, and several Codabases can be stacked into one connection
([`CLayeredConnection`]) so a game can change a level it only reads.  StandardLib's object system ([`CObjects`]) keeps
objects in it: it writes each object as one record and reads it back when a pointer to it is used.

The Codabase knows nothing about objects; it stores bytes.  How objects live in memory (pointers, the root, distances
to the root, hollows, freeing) is on [Objects](../standardlib/objects.md); this page is about how they get to the
database and back.

SiberCity keeps its saved city in a Codabase, as objects that the root holds (SiberCityLib's CSavedCity).  The other
applications call [`ObjectsInit(void)`], which gives [`CObjects`] no data connection, and save in formats of their own.
HCP65-Sculpt's program that evolves old files gives it one, but that is a file of objects and not a Codabase.

## What it is for

The Codabase is one database for three uses, often at the same time:

| Use | Example | Needs |
|---|---|---|
| Virtual memory for objects | A game in limited RAM pages its changed map out to disk and back in | No transactions, no durability |
| A document store | The level an artist saved; the game never changes it | Opened read-only |
| A transactional (ACID) database | A store changed only at transaction boundaries | Locks, snapshots, durable commits |

## Layers

From the disk up:

| Layer | Classes | Does |
|---|---|---|
| Durable files | [`CDurableFile`], [`CLogFile`] | A file with a primary and a backup copy.  Writes between Begin and End are logged in memory ([`CLogFile`]) and reach the files only at End. |
| Durable bracket | [`CDurableFileController`], [`CDurableSet`] | Begin, End, Abort and Recover for every durable file in one directory pair. |
| Index trees | [`CIndexTreeFile`], [`CIndexTreeEvicting`] | Keyed trees on disk with a cache in memory that evicts what wasn't used lately. |
| Indexed data | [`CIndexedData`], [`CIndexedDescriptorsFile`], [`CIndexedFilesEvicting`], [`CIndexedFiles`] | [`OIndex`] to record: a tree from index to descriptor (record size and where it is), the records in files of fixed-size slots (generally one file per record size), a data cache. |
| Names | [`CNamedIndexes`] | A tree from name to [`OIndex`]. |
| Named indexed data | [`CNamedIndexedData`] | Both together.  A record starts with a [`CNamedIndexedHeader`]: the name's length (4 bytes on every CPU) and the name, then the data. |
| The Codabase | [`CCodabase`] | One store mutex, the durable bracket, the direct session, transactions, old versions and locks. |
| Connections | [`CDataReader`], [`CDataConnection`] | What callers see: Get, Contains, GetName, GetIndex and iteration; [`CDataConnection`] adds Add, Set, Put, Remove and Flush.  [`CCodabase`], [`CWriteTransaction`] and [`CLayeredConnection`] are connections; [`CReadTransaction`] is a reader. |
| Sequences | [`CSequence`], [`CSequenceConnection`] | Hand out new [`OIndex`]es.  Kept apart from the Codabase: [`CObjects`] takes a sequence and a data connection. |

A Codabase directory holds `Primary` and `Backup`, each with `Index` (the records and the index tree) and `Names`, and
`Codabase.lock`, an empty file (Threads and processes).
[`CCodabaseFactory::Create`] makes one with caches by access order ([`ITESST_Access`]):

| Cache | PC and 65C64 | W65C816 | [`CCodabaseFactory::CreateSmall`] |
|---|---|---|---|
| Data | 16 MB | 2 MB | 256 KB |
| Index | 8 MB | 1 MB | 256 KB |
| Names | 1 MB | 256 KB | 64 KB |

The small one is for a Codabase that holds little, or one of several open at once: two full-sized ones don't fit in the
65C64's test heap.

### An index

An [`OIndex`] ([`IndexedGeneral.h`]) is a signed 64 bit number.  Two values are not records: [`INVALID_O_INDEX`], -1,
is no index at all, and [`NULL_O_INDEX`], 0, is the null object.  Records are numbered from [`FIRST_O_INDEX`], 1, and
[`MAX_O_INDEX`] is the largest an index can be.

[`IsValidIndex`] is true for anything but those two, so it is true for -2 as well.  [`IndexToString`] writes an index
for a message, the two as `-1 (INVALID)` and `0 (NULL)`.

A list of [`OIndex`]es is a [`CArrayOIndex`], not a [`CArrayInt64`]: it can pass 64 KB where a [`size`] is 16 bits.

### Files on disk

A record or a tree node is always written to a file of slots of exactly its size ([`CIndexedFile`]).  Slot n starts
at byte n times the size, so a record is found from its file and its slot alone ([`CFileDataIndex`]).  A set of such
files is a [`CIndexedFiles`], which makes a file the first time a size is needed.

This is what `Primary/Index` held after 300 records of 20 bytes and two named ones of 50 were added.  `Names` has
the same files but the `.DAT` ones and their list.

| File | Holds |
|---|---|
| `24_0.DAT` | The 300 records.  Each is 24 bytes: its name's length, which is 0, and the 20. |
| `59_0.DAT`, `60_0.DAT` | The named records, `Tile` and `Tiles`: the length, the name with a zero after it, and the 50. |
| `Files.IDX` | The list of the `.DAT` files. |
| `22_0.IDAT`, `38_0.IDAT`, `2062_0.IDAT` and others | The nodes of the index tree, by their size. |
| `Index.IDX` | The list of the `.IDAT` files. |
| `Root.IDX` | Which file and slot the tree's root node is in: 8 bytes. |

- **A file's name** is its slot size and a number.  The number goes up when a file is full, at 16,777,215 slots.  The
  copy in `Backup` has the same name with a `_` in front.
- **The index tree** has a node for each byte of a key.  A node on disk has its data and, for each byte from its
  first child's to its last's, the file and slot of that child ([`CIndexTreeNodeFile`]).  The data of a record's key
  is its descriptor: its size and where it is ([`SIndexedFileDataDescriptor`]).  The data of a name is its
  [`OIndex`].
- **A record's index is its key taken from the last byte to the first** ([`IKR_Yes`]), so the highest byte comes
  first on these machines and a walk goes up in number.  A name is taken as it is written, so names that start alike
  share nodes.

**Emptied slots are used again.**  A record that changes size goes in a slot of another file, and its old slot is
emptied, as a removed record's is.  The next record written to that file takes the slot emptied last
([`CIndexedFile`]).

- **The list of emptied slots is in the files**: each has the number of the one emptied before it in its first 4 bytes,
  and `0x55` ([`INDEX_FILE_EMPTY_CHAR`]) in the rest.  `Files.IDX` and `Index.IDX` have the first one's number and how
  many there are.  So opening a store walks nothing.
- **A file with nothing in it is deleted**, and its place in the list goes to the next size that needs a file.  An
  array that grows by an element a commit has a record of a new size each time, and leaves no file behind.
- **Nothing compacts a file.**  `24_0.DAT` was still 7,200 bytes after one of its records was made longer and another
  removed, with two slots for the next records of 24 bytes.
- **The files of a store that is always changing level off.**  With 20,000 strings in 200 arrays, and 400 of them
  destroyed, made or given another length at each of 400 commits, the records' files went from 2.0 MB to 5.5 by about
  the 200th commit and stayed there.  The index trees' went from 0.94 MB to 1.5, and still rose by about 1.3 KB a
  commit.
- **It is safe in the same commit that emptied the slot.**  Nothing is written to the files before the commit, and a
  crash leaves one whole copy of them, before it or after it (Durability).
- **A store from before this** opens and changes as it did.  The slots it had emptied by then stay
  unused, and may still hold the bytes of the records removed from them.

**In memory** the records have two caches, one of the records themselves ([`CIndexedCache`]) and one of their index
tree's nodes.  (The names' tree has a third, of its own nodes.)  The two evict on their own, and each eviction keeps the
other right:

- A descriptor that leaves memory takes its record out of the cache with it, written first if it had changed, as only
  the descriptor in memory says where in the cache the record is.
- A record that leaves the cache is written if it had changed, and its descriptor is told it is no longer there.

**Every build writes the same files**: the 32 and 64 bit PC's and the W65C816's.  So a store one of them wrote opens
on the others, the HCP65 included.  What the files hold is of fixed width, in little-endian order:

- An entry of a list file is 24 bytes ([`CIndexedFiles`]), and so is a record's descriptor in the index
  ([`SIndexedFileDataDescriptor`]).  Both are laid out as a 64 bit build lays out the struct, its padding written as
  zeros, and not looked at when read.
- A node of the index keeps its data's size in memory as well as in the file.  A descriptor's differs from build to
  build, so 40 is written, a 64 bit build's, and each build takes its own when it reads
  ([`CIndexTreeFileDataCallback::IndexTreeSourceSizeFromFile`]).
- What a record's own bytes mean is its writer's business.  StandardLib's objects are the same on every build too
  ([Objects](../standardlib/objects.md#every-build-writes-the-same)).

**A list that makes no sense is refused.**  Each entry must be in its place, its record size must be one a record can
have, and its number must follow from the entries before it.  If one isn't so, [`CCodabase::Start`] fails with an
error and leaves the files as they were.  The stores that 32 bit builds and the HCP65 wrote before the format was one
are refused this way, as their lists' entries were 12 bytes; nothing converts them.

### What a store is made with

Each layer is made with a config, an object that answers what the layer asks: [`CIndexedDataConfig`] for the
records, [`CNamedIndexesConfig`] for the names and [`CSequenceConfig`] for a sequence.  The classes whose names
start with Value ([`CValueIndexedDataConfig`], [`CValueNamedIndexesConfig`], [`CValueSequenceConfig`]) hold the
answers they are given.  A factory makes them, and a program that wants other settings makes its own.

| Setting | Says |
|---|---|
| Subdirectory | Where the layer's files go under the store's directory. |
| Cache sizes | The bytes of records kept in memory, and the bytes of index tree. |
| Sync | [`DS_Yes`]: the files are synced to disk when a commit ends.  [`DS_No`] is for where losing data in a power failure doesn't matter, as in tests. |
| Eviction strategy | Which part of an index tree leaves memory when its cache is full. |
| Eviction callbacks | Functions of the caller's that are told what is evicted. |

An eviction strategy is one of four ([`CIndexTreeEvictionStrategyFactory::Create`]):

- [`ITESST_Access`] evicts what was used longest ago, [`ITESST_Modification`] what was written longest ago, and
  [`ITESST_Creation`] what was added longest ago.  Each is a [`CIndexTreeEvictionStrategyDataOrderer`] over a data
  orderer, a list of the tree's data that the tree moves an entry in as it is put, read or removed
  ([`CAccessDataOrderer`], [`CModificationDataOrderer`], [`CCreationDataOrderer`]).  Asking whether a key is there,
  asking its data's size and each step of an iteration count as a read, so a walk of the store reorders the list
  of an access orderer.  When a node moves in memory, the tree points the list at its new place
  ([`CIndexTreeFile::RemapNodePointers`]).
- [`ITESST_Random`] evicts a node found by a random walk ([`CIndexTreeEvictionStrategyRandom`]), and keeps no list.

The configs, strategies and orderers are handed over as lives ([`CLifeInit`]), so the layer that takes one ends it
([Types and Objects](types.md#who-ends-an-object)).

A sequence writes to its file only once in every block of indices: it reserves a block, hands indices out from memory,
and reserves the next.  The block's size is the config's, 256 if nothing is said ([`SEQUENCE_BLOCK_SIZE`]).  Indices
left in a block when the process dies are never handed out; a sequence that is killed writes its place back, so a
clean close leaves no gap.  With [`DS_Yes`] each reservation waits for the disk, 5 to 9 ms when measured, on the thread
that asked for the index: a program that makes many objects gives [`CSequenceFactory::Create`] a bigger block, such as
65,536.  [`gcTransientSequence`] is a sequence with no file, counting from 1, for objects that are
never saved: StandardLib's objects use it when they have no database.

A [`CLogFile`]'s log is a list of commands, each a small object: open, write (a position and a size, with the
bytes after it), close, delete, and truncate (with the file's new length).  They are [`CLogFileCommand`] and the five
classes under it.  Ending the bracket runs them in order against the real file, and then again against its backup.
The writes are kept in a tree by position as well ([`CLogFile::mcWrites`]), so finding the ones a read or a write
touches takes little longer in a bracket of 100,000 changes than in one of 100.

### Starting, opening and closing

```{.cpp .no-check}
pcSequence = CSequenceFactory::Create("Output/Store", DS_No);
pcDatabase = CCodabaseFactory::Create("Output/Store", DS_No);
pcDatabase->Open();
ObjectsInit(pcDatabase, pcSequence);
...
ObjectsFlush();
ObjectsKill();
pcDatabase->Close();
SafeKill(pcDatabase);
SafeKill(pcSequence);
```

[`CCodabase::Init`] does no disk work.  [`CCodabase::Start`] recovers a commit a crash interrupted and then loads the
store, and fails if its files make no sense; [`CCodabaseFactory::Create`] calls both and returns NULL if Start fails.
Before Start there is no store: a read fails, with an error, and the counts are 0.  [`CSequence::Init`] recovers too,
so an interrupted sequence write never hands out an index twice.

A durable bracket is always open while a Codabase is started, because even reading the store needs one: Start begins
it, and every commit is flush, End, Begin.  [`CCodabase::Kill`] aborts the open bracket
([`CDurableFileController::Abort`]), so nothing uncommitted reaches the disk, as in a crash.

[`CCodabase::Open`] starts the direct session and [`CCodabase::Close`] commits it (see
[the direct session](#direct-session)).  Without a session, direct reads see the committed store and direct writes
fail.  Writes made in a session are kept in its write set, in memory, until Close: [`CCodabase::Flush`] flushes the
store's caches, not the session.  [`CCodabase::CommitSoFar`] commits the session so far and goes on with it, as Close
then Open would but with no other thread's session between; a long run of writes, an evolution's, commits so in
batches.

[`EDurableSync`] is given to each Codabase and sequence, not set globally: [`DS_Yes`] fsyncs every commit, [`DS_No`]
skips the fsyncs but not the marks or recovery.  [`DS_No`] is for tests that don't need durability (TestStandardLib
took 374 s with fsyncs and 108 s without).

## Writing an object

[`CObjects::ForceSave`] writes an object (the object it is embedded in, if it is embedded) with a
[`CInternalObjectSerialiser`]: a [`CObjectWriter`] writes it into memory and the result is Put into the data
connection by index, or by index and name if the object is named.  A successful save marks the object stored
([`CBaseObject::SetStored`]).

A record ([`CSerialisedObject`] maps onto its start) is:

| Part | Holds |
|---|---|
| Length | 4 bytes, the length of the object's part |
| [`OBJECT_DATA`] | Magic |
| Header | The identifier (type, [`OIndex`], and the name if it is named) and the class's number, 2 bytes, which the store's schema names |
| Fields | The fields the class declares, then what its own Save writes as a block, the block's length and the class's version ([`CBaseObject::SaveVersion`]) first ([`CBaseObject::SaveManaged`]).  A pointer is the identifier of the object it points into, the number of objects embedded in that object and which of them it points to; NULL is a NULL identifier. |

A collection is one record, about 16 bytes for each unnamed member.  Adding or removing one member writes the whole
record again: 1.6 MB, in both copies of the store, for an array of 100,000.  Changing a member's own fields doesn't.  A
world that is saved often is better held in several smaller collections, one for each region of it say, than in one.

A pointer to a transient object ([Transient objects](../standardlib/objects.md#transient-objects)) is saved as NULL
where one is allowed: in a field declared [`M_TransientPointer`] and in a collection declared [`M_TransientEmbedded`].
In any other field it is an error, and the save fails ([`CObjectWriter::WriteDependent`]).

A record holds what its object points to, and nothing about what points at it.  Distances to the root and holders
describe objects in memory, and are worked out there.  So pointing at an object, or away from it, changes only the
holder's record.  Records once had a list of their holders after the fields.  It could name only those in memory when
the object was written, so nothing could rely on it.  A reader stops at the end of the fields, so a record that still
has one reads as it did.

### Schema

The store's schema ([`CObjectSchema`]) holds every class the store has stored, each with its number and its
description.  It is a record of its own, laid out as an object's, at [`SCHEMA_O_INDEX`] and named `@Schema`.

[`CObjects`] reads the schema as it is made, before any class is registered, so a class has the store's number in
memory too.  A class new to the store joins the schema as its first object is saved, and the schema's record is put
before that object's ([`CObjects::ForceSave`]).  So the schema is written in the commit that writes the records it
describes, and a crash leaves the two agreeing ([`TestStandardLib/TestObjectSchema.cpp`]).

A store an evolver merged objects in also holds the merges.  They are a record of their own below the schema's
([`MERGES_O_INDEX`], named `@Merges`), which only the evolver of a layer made over the store reads
([Evolver](../standardlib/evolver.md#layered-stacks)).  [`CObjects::NumDatabaseIndexes`] and
[`CObjects::NumDatabaseNames`] count none of the store's own records.

A program names the schema its stores are of, and its classes' major and minor version, before a store is first used
([`CObjects::SetSchemaIdentity`]).  Before the store's first read or write, [`CObjects::CheckSchema`] checks the
store's schema against the program.  These are checked in order:

1. No evolution of the store was started and not finished.
2. The schema's name is the program's.
3. The sizes on disk are the ones every build writes.
4. The major version is the program's.
5. Every class the store holds is one the program has, described as an object of it is now.

The first that fails is logged once, and the store is refused from then.  A store that holds objects but no schema was
written before stores held one, and is refused too.  A new store takes the program's name and versions, and a store
written to takes its minor version.  Object files hold a schema too, checked the same way before they're read
([Objects](../standardlib/objects.md#files-hold-their-schema)).

The schema and the evolver were built from SchemaPlan.txt, finished and deleted 2026-12-22; d2aa27727 is the last commit
that has it.

In a stack of layers ([`CLayeredConnection`]) every layer's schema record is at the same index, so the stack's schema
is the highest layer's that holds one.  The writable layer writes its own there before its first record, so each layer
holds the schema its records were written with, which an evolver reads them by once the layers under it are evolved
([Evolver](../standardlib/evolver.md#layered-stacks)).  [`CObjects::ReadSchema`] also
reads each layer below the top on its own ([`CDataReader::GetLayer`]), and [`CObjects::CheckSchema`] checks each of
them as it checks the store's.

A layer made apart, such as an asset store written by another process, may have numbered its classes otherwise.  So a
record is read by the numbers of the layer it comes from ([`CDataReader::LayerOf`], [`CObjects::GetSchemaOfRecord`]),
and written with the stack's.  A game made over its level starts from the level's numbers, so their records agree.

## Reading an object

[`CObjects::GetPossiblyHollow(const char*)`] looks for a name in memory, then in the database, then in the external
object sources ([`CObjects::GetFromSources`]).  [`CObjects::GetPossiblyHollow(OIndex)`] looks for an [`OIndex`] in
memory and then in the database; sources are found by name only.  A hollow being used stands for an object that isn't
in memory, so it is read from the database at once ([`CObjects::Dehollow(OIndex)`]), or by its name from the database
or a source ([`CObjects::Dehollow(const char*)`]).

[`CInternalObjectDeserialiser`] reads the record into a [`CRecordMemory`] (most fit in 2 KB on the stack) and a
[`CObjectReader`] makes the object.  Each pointer becomes the object in memory, or a hollow for it, loaded when it is
used.  What holds a loaded object in memory is only what is loaded.  An object that reads is marked stored; one that
fails to read leaves a hollow in its place.

A pointer to an object that isn't in memory, that the database doesn't have and that no source has by its name is
loaded as NULL.  Its object was destroyed while the holder was out of memory, and a destroy leaves the pointers in
memory NULL too.  An index is never given out twice, so the pointer can't find another object.

- An array or a set loses the element, and an index object the key.
- A map loses the entry whose key it was.  A map's value becomes NULL.
- The holder isn't marked as changed.  Its record keeps the pointer until it is next saved.

[`CInternalObjectDeserialiser::IsMissing`] asks the database of each pointer it reads whose object isn't in memory,
with [`CDataReader::HasRecord`], which takes no lock.  Loading an array of 100,000 objects takes about twice the
instructions it did without the question, and one small read of the index an object: 170 ms rather than 23 with nothing
in the database's caches (Release x64).  A program for which that is too long at once holds the objects in several
smaller arrays, each loaded when it is wanted.  While an evolver runs nothing is asked, as it gives merged objects'
pointers their new object itself.

Every object converted from an external source is named, by its relative path with its extension.  It must be named
what it was asked for, since that name is how objects in the Codabase refer to it: [`CObjects::GetFromSources`] logs,
frees and returns NULL for one that isn't.

## Flushing and freeing

An object is stored once it has been read from or written to the database ([`CBaseObject::IsStored`]).  An object
loaded by name alone, with its holders only in the database, can't find the root, but it is stored, so it is still
saved.  [`CBaseObject::NeedsSaving`] is the one rule:

> dirty, not transient, and stored, held by a record, or able to find the root.

Held by a record ([`CBaseObject::IsHeldByRecord`]) means that a stored object's record points at it.  As a record is
written, [`CObjects::HeldByRecord`] marks each object it points at that was never stored, and puts it on a list.  The
flush under way works through that list, so a new object is saved with the stored one that points at it, however long
the chain of new objects is and whether or not any of them can find the root.

A new object that nothing stored points at and that can't find the root isn't part of the world.  A flush leaves it as
it is and succeeds.

Saving stored objects without a path to the root has two alternatives, neither used: loading the holders all the way
to the root so the distance is real, or hollows with phantom pointers.  Phantom pointers can't be: every from must
hold a pointer to the object, which [`CEmbeddedObject::ValidateFrom`] checks.  Many short-lived objects are made and
collected without ever reaching the database, and they are freed as before.

| When | What happens to a dirty object |
|---|---|
| [`ObjectsFlush`] ([`CObjects::Flush`]) | Each that needs saving is saved and marked clean, and then the new objects those point at, until there are none.  Then the connection is flushed.  With no data connection, dirty objects that can find the root are just marked clean. |
| Freed ([`CObjects::RemoveBatch`]: garbage collection, Kill) | A stored one is saved first ([`CObjects::SaveStoredDirty`]), and so is one held by a record.  Any other that never reached the database is freed unsaved. |
| Evicted ([`CBaseObject::Evict`]) | It is saved, then freed as above. |
| [`CObjects::UnloadAll`] | Everything that needs saving is saved ([`CObjects::SaveDirtyInMemory`]), then everything is freed. |
| [`ObjectsKill`] | Nothing is saved.  [`CObjects::ValidateNoDirty`] logs the first object that still needs saving: [`ObjectsFlush`] or [`ObjectsDiscard`] (every object marked clean, changes thrown away) comes first. |

Only garbage, objects that nothing in the store can reach, may be dropped unsaved.  Having no path to the root in memory
doesn't make a stored object garbage, so it is saved before it is freed.

Pointer fields and collections mark their object dirty when they change ([`CCollection::MembersChanged`]).
Unmanaged fields need [`CBaseObject::SetDirty`] by hand.

### Only a whole world is committed

An object that is freed is saved into the session then, while other changes made with it are still in memory.  The
same goes for a destroyed object, whose record is removed at once and whose holders are saved by the next flush.  A
commit at such a moment would store half a change: something moved from one object to another in neither of them.

So [`CObjects`] tells its connection what it has been given ([`CDataConnection::SetWorldState`]):

- [`WS_Partial`] whenever an object is saved or a record removed.
- [`WS_Whole`] once a flush has saved everything ([`CObjects::Flush`], [`CObjects::UnloadAll`]).
- [`WS_Discarded`] when the changes in memory are thrown away ([`ObjectsDiscard`]).

[`CCodabase::CommitSoFar`] refuses, with an error, to commit a session that isn't whole.  [`CCodabase::Close`] drops
one and commits none of it: the store stays at its last commit.  After [`ObjectsDiscard`] that is what was asked for
and nothing is logged.  Otherwise it is an error, as the objects were neither flushed nor discarded.

What was flushed is in the session, not in the store, until a commit.  If objects are saved after a flush and the rest
is then discarded, the flushed changes are dropped with them, and Close logs it and returns false.
[`CObjects::CommitSoFar`] flushes and commits, and keeps what is to be kept.

A Codabase used without [`CObjects`] is never told anything, so it commits whatever it was given.

### Checkpoints

A world saves itself as it runs through [`CObjects::Checkpoint`], called between two ticks.  It flushes and commits
the whole world if a checkpoint is due, and otherwise returns true having done nothing.  A crash takes the world back
to the last checkpoint, never to half a change.

One is due when either is so:

- It is 5 seconds since the last commit, whoever asked for it ([`CHECKPOINT_MILLISECONDS`]), and that one is done.
- 32 MB wait in the session to be committed ([`CHECKPOINT_BYTES`], [`CDataConnection::UncommittedBytes`]).

[`CObjects::SetCheckpointLimits`] changes both.  The bytes are those of objects saved as they were freed, evicted or
destroyed; an object changed and still in memory isn't counted.  A session keeps the total as it goes, so a call that
isn't due costs a read of the clock and of that total.

- **The calling thread copies, another writes.**  The changed objects are saved into the session on the calling thread,
  and the commit is made on a thread of the Codabase's own (Commit thread), so the caller waits for no fsync.  On the
  HCP65 the caller makes the commit too.
- **One is written at a time.**  Changes made while one is being written wait for the next.  If 32 MB wait again before
  it is done, the checkpoint waits for the disk, as memory would otherwise have no bound.
- **No other thread may be part way through a change** when it is called.  The object system's lock covers one call,
  not a tick, so the caller sees to that.
- **New objects that nothing in the world holds are left out**, and the checkpoint succeeds.
- **A failed commit makes the next checkpoint return false**, at once and not when it would have been due, and leaves
  the Codabase read only.  Each checkpoint after it returns false too.
- **With no changes nothing is written**: [`CWriteTransaction::StartCommit`] has nothing to hand on.

[`CObjects::CommitSoFar`] doesn't return before everything is on the disk, a checkpoint still being written too.

What a checkpoint of 1,000 changed objects takes, in a world of 100,000 (TestObjectsSpeed, Release x64, the least of
20):

| Part | On | Time |
|---|---|---|
| Finding the changed objects, a walk of every object in memory | The calling thread | 2.1 to 2.4 ms |
| Copying them into the session | The calling thread | 4 to 5 ms |
| The commit, with its fsyncs | The commit thread | 34 to 36 ms |

- **The caller's part grows faster than the number of changes.**  With 10,000 changed it was 78 ms.
- **There is no list of the changed objects**, which would save only the walk.
- **A load rarely waits for a commit** (Reads while a commit is written).  The longest read of a record during a commit
  of 200 changes among 20,000 objects was 0.3 to 1.6 ms; one that waited for the files would take 22 to 25.

### Kill, Evict and Destroy

| | Kill ([`CBaseObject::Kill`]) | Evict ([`CBaseObject::Evict`]) | Destroy ([`CBaseObject::Destroy`], [`CObjects::Destroy(CArrayOIndex*)`]) |
|---|---|---|---|
| Memory | Freed | Freed | Freed |
| Database | Its changes are saved if it is stored | It is saved | The record and its name are removed |
| A stored object's holders in memory | Point to a hollow that loads it again ([`CObjects::ReplaceWithHollow`]); the holders are not changed or made dirty | As Kill | The pointers cleared; the next flush saves the holders |
| A stored object's holders not in memory | Unchanged | Unchanged | Not loaded or changed: their records keep the pointer, which is loaded as NULL |
| Pointers on the stack | Point to the hollow if something in memory holds it, else NULL | Point to the hollow | NULL |
| What it held | Unchanged | Unchanged | Not loaded or changed.  Its record stays (no cascade) for the [garbage collection](#garbage-collection) |
| An object never stored | Freed, the pointers to it cleared | Saved, if it can find the root or a record points at it; refused if not | Killed |
| While another thread holds a pointer to it on its stack | Refused if it is stored and held | Refused | Refused if it is stored |

Destroy loads only the objects destroyed.  It clears the pointers to them from the objects in memory and marks those
dirty, clears the destroyed objects' pointers, kills them, lets anything in memory that only they held be freed (saving
it as it goes), and removes the records.  The objects it changed that stay in memory are left dirty for the next flush.
Nothing looks for the holders that aren't in memory: finding them would mean reading the whole database, and a pointer
to a missing object is loaded as NULL anyway.  Destroying a set destroys pointers between its members without saving
them.  The root can't be destroyed.  [`CObjects::LoadForward`] loads everything an object reaches, breadth first, up to
a limit, to make such a set.

Evict is for an object the program is done with for now.  Every pointer to it, on the heap and on the stack, points at
a hollow that loads it again when it is used.  What only it holds goes with it, saved too, and what something else
holds stays.

- It refuses the root, a transient object, an embedded one, one another thread holds on its stack, and one that was
  never stored and has nowhere in the database to live.  It logs why, returns false and changes nothing.
- A field that isn't saved is lost, as over any save and load: a weak pointer, a pointer to a transient object
  ([`M_TransientPointer`]), and whatever the class makes in memory for itself.  Its `Free` is called.
- Weak pointers to it follow it to the hollow.
- A holder may let go of the hollow while the object is out.  The hollow is freed and the record stays.
- The bytes saved wait in the session until the next commit, so evicting frees no memory that the object's record
  takes up before then.

## Garbage collection

A program that lets go of a stored object without destroying it leaves its record in the store: the object can't be
told from one that is only out of memory.  [`CGarbageCollector`] finds such records and deletes them.

It runs on demand, over a whole store that nothing else uses.  It has to load the objects to see what they point at, so
a program that has the store's classes runs it, before it has loaded or made any object:

<!-- cpp
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/GarbageCollector.h"
#include "StandardLib/Objects.h"
void AddGameConstructors(void);
-->

```cpp
bool CollectGarbage(const char* szDirectory)
{
	CSequence*			pcSequence;
	CCodabase*			pcDatabase;
	CGarbageCollector	cCollector;
	bool				bResult;

	pcSequence = CSequenceFactory::Create(szDirectory, DS_Yes);
	pcDatabase = CCodabaseFactory::Create(szDirectory, DS_Yes);
	bResult = pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.SetSchemaIdentity("Game", 7, 0);
	AddGameConstructors();

	cCollector.Init(&gcObjects);
	bResult = bResult && cCollector.Collect(szDirectory);
	cCollector.Kill();

	ObjectsKill(false);
	bResult &= pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	return bResult;
}
```

[`CGarbageCollector::Mark`] alone finds the garbage and deletes nothing: [`CGarbageCollector::NumGarbage`] and
[`CGarbageCollector::IsGarbage`] tell what a run would delete.

**What is alive.**  Only the root is always alive, with whatever it reaches: through pointers, collections and embedded
objects, and a pointer into an embedded object keeps the whole of the object it is in.  A named object isn't a root.
If nothing reaches it, it is garbage, and so is what only it holds.  The store's own records (the schema, the merges)
aren't objects and are never deleted.

**Marking.**  The store's indices are listed first ([`CCodabase::NextStoredIndex`]) and each is marked unreached.  Then
each reached object is loaded as any load does it, its pointers' objects are marked reached, and it is freed.  What is
still unreached at the end is garbage.  A mark is 2 bits, in pages of 4 KB ([`CGarbageMarks`]), so 10 billion objects
take about 2.5 GB.  All of it is taken while the indices are listed: a store too big for the memory is refused before
an object is read.  Marking writes nothing.

**Deleting.**  The garbage with names is deleted first, as a program could load it by its name and hold it again.  The
marks of the rest are written to a file in the store's directory ([`GARBAGE_MARKS_FILE`]), their memory is freed, and
the garbage is deleted from the file, [`GARBAGE_BATCH_SIZE`] objects to a commit ([`CGarbageCollector::SetBatchSize`]).

**A run that is stopped.**  Stopped while it marks, or before the marks file is whole, it has to mark again.  From then
on the next run goes on from where the last commit got to.  The store has a record of its own for that
([`GARBAGE_RUN_O_INDEX`], named `@Garbage`), put in each commit of the deleting, so it always agrees with what is
deleted.  Programs can use the store between the two runs.  What they make has new indices, and nothing they do can
reach the garbage that is left, which has no names: so the marks stay right.  Garbage made in between waits for the run
after.  The marks file is known by its MD5.  One that is damaged, or isn't the store's, is ignored and the store marked
again, and so is one from before the store was evolved, as an evolver's rules see garbage too.

**What is refused**, with nothing deleted: a store another program's classes wrote, one with no root, one in which a
live object or part of the index can't be read, and one with objects in memory or changes not committed.  So is a stack
of layers, and a layer opened without the layers below it if it has removed an object of theirs: what the others hold
would look like garbage.

!!! warning
    A store that others are layered over must not be collected.  What only the layers above hold looks like garbage in
    it, and it can't tell that they are there.  The same goes for a layer opened alone that has removed nothing:
    [`CGarbageCollector::NumMissing`] is then the number of its pointers to objects of the layers below.

**What it takes.**  Marking took about 6 microseconds a live object, and deleting 33 a garbage object with each commit
synced to the disk, 11 without ([`TestStandardLib/TestObjectsSpeed.cpp`], Release x64, stores of 100,000 and 300,000
small objects that were half garbage and in the machine's file cache), at 10,000 to a commit.  Bigger commits sync less
often: on a machine busy with other work, 50,000 to a commit took 37 microseconds each where 10,000 took 68, and
100,000 were no faster.  So a commit deletes 50,000 ([`GARBAGE_BATCH_SIZE`], or [`CGarbageCollector::SetBatchSize`]).

The tests stop a run at every step of every commit, use the store, and run it again; and compare what is found in
graphs made at random with what their pointers reach ([`TestStandardLib/TestGarbageCollector.cpp`]).

## Layered connections

[`CLayeredConnection`] stacks Codabases into the one [`CDataConnection`] that [`CObjects`] sees.  The top layer is a
writable Codabase; the layers below are read-only Codabases that are never opened.

The layering is one connection rather than a list of connections in [`CObjects`], and its writable layer is a second
[`CCodabase`] rather than a write set that spills.  It lives below [`CObjects`] so that saving before a free stays
"write to the connection".  The external object sources couldn't hold the databases: they are found by name only and
nothing is written to them.

- An object is read from the highest layer holding it; the same [`OIndex`] in two layers means the top one.
- Writes, including saving before a free, go to the writable layer.  A changed lower-layer object is copied up with
  its name and keeps its [`OIndex`], since references to it in a read-only layer can't be changed.
- Removing an object a lower layer holds puts a tombstone in the writable layer, so it doesn't reappear.  It is a
  record of one byte at `#!text ~oi` ([`TOMBSTONE_O_INDEX`]), an index below 0, which no object has.  The writes and
  the removals of a commit are in one Codabase, so after a crash the store has both or neither.
- Every layer's tombstones count: a world once written over a level, and now read under another, still hides what was
  removed from the level.  A search goes down and stops at the first layer that holds the object or its tombstone.
- A layer with no tombstones isn't searched for them.  A layer that has any also holds a marker
  ([`TOMBSTONES_MARKER_O_INDEX`]), put in with its first, and the connection asks for it once, as the layer is added.
- The tombstones aren't seen through the connection: no iteration gives one, and it refuses an index below 0.
- Names need no tombstones: a name found in a lower layer counts only if no higher layer holds (or has removed) its
  [`OIndex`].
- The layered connection uses the writable layer's sequence.  Its caller owns the sequence, as it owns the layers.
  [`CLayeredConnection::AddReadOnly`] moves the sequence above each read-only layer's own ([`CSequence::AdvanceTo`] the
  layer's [`CSequence::PeekNext`]), so a new object never hides one below.
- A sequence can reserve a range ([`CSequence::ReserveRange`]), written to its file if it passes what the file already
  reserves, and never handed out by GetNext; a range-limited sequence ([`CSequenceFactory::CreateRange`]) hands out
  only from one range.  The plan: a released level reserves a range for the game, and the game's sequence (virtual
  memory and save games) numbers inside it, so a later update to the level can't collide with a save.

| Use | Layers, top first | Top layer at the end |
|---|---|---|
| Game | the world (writable, durable), level | Kept, and carried on from next time |
| Artist editing a level | level (writable) | Kept |

A write transaction works in the same way, with its write set over the store, but it isn't a [`CLayeredConnection`]:
Commit merges the write set into the store and Abort drops it.

An [`OIndex`] stays a plain sequence counter, with no database ID: its top 8 bits would only have said where an
object was made, and the lookup order finds it without them.

The game case is to have three stores: the level (unchanging, read-only), the world (only the objects changed since the
level was loaded, saved in checkpoints and kept at shutdown) and save games.

Save games aren't built.  One is to be a serialisation into its own database of what is reachable from a list of named
roots: unchanged level objects are written as references, changed and new ones are copied, and garbage never reaches a
save.  Saves will depend on a level's [`OIndex`]es staying put, so editing a level must never renumber its objects.

The design and what is still open are in [`CodabaseLayers.txt`].

## Transactions

The transactions are in BaseLib.  [`CObjects`] doesn't use them: it writes through the direct session, which is an
implicit write transaction.

They are fully ACID.  Each write transaction has a private write set, and the Codabase keeps one set of old versions for
all the read transactions.  A database per transaction would be worse: a writer would have to copy old values into every
concurrent reader's, and phantoms couldn't be prevented.  There are no nested transactions.

### Guarantee

Strict serialisability for everything read or written by [`OIndex`]: the transactions run as if one at a time, in an
order that agrees with real time.  Read-only transactions are covered fully, names and iteration too, because they
read a snapshot.  Two things are not covered in this first version: a write transaction that looks up a name, finds
nothing and acts on it; and objects another write transaction inserts while a write transaction iterates (phantoms).

### Read and write transactions

| | Read ([`CCodabase::BeginReadTransaction`], [`CReadTransaction`]) | Write ([`CCodabase::BeginWriteTransaction`], [`CWriteTransaction`]) |
|---|---|---|
| Reads | The snapshot: the last commit published when it began | The latest committed version, after locking it, never a snapshot (that would allow write skew) |
| Locks | None; never waits, never aborts | Every object it reads or writes, held until the commit is durable (rigorous two-phase locking) |
| Changes | None | Private in a write set until Commit; Abort, or Kill before Commit, discards them |
| Interface | [`CDataReader`] | [`CDataConnection`] plus Commit and Abort, so code written for a connection runs on one unchanged |

The Codabase allocates a transaction, and the caller kills it and frees it.  Kill ends the transaction, aborting
one that hasn't committed.  Transactions use the Codabase only through its methods
(Stored..., Snapshot..., LockObject, ReserveName, [`CCodabase::CommitWriteSet`]), never its members.

Write transactions run at the same time.  A transaction that conflicts with an older one dies: its changes are thrown
away, its locks and names released, and the call that found the conflict returns false.
[`CWriteTransaction::HasDied`] tells that from other failures and [`CWriteTransaction::Restart`] begins it again with
its original start number, so it gets older and eventually succeeds.

### Direct session

[`CCodabase::Open`] starts an implicit write transaction with start number 0, so it is always the oldest: it waits but
never dies.  Only one session is open at a time; a second Open waits.  Direct calls between Open and Close go through
the session from any thread, and Close commits it.  NumIndices, NumNames and the cache counts include what the session
has added.  A thread with a session can't begin a write transaction, and a thread with a write transaction can't Open:
one would wait for the other for ever.  A call that would wait for a lock its own thread has is refused, with an
error.

The direct calls run one at a time.  A mark that a call is under way does it ([`CCodabase::BeginDirectCall`],
[`CCodabase::EndDirectCall`]), not a mutex held through the call: a call that waits for a record's lock holds no
mutex, so what goes on meanwhile can be looked at.  A thread that calls while another thread's call is under way waits
for that call to end.

A thread that has a write transaction and also calls the Codabase directly can make a wait that would never end, and
the direct call that would is refused: it logs an error and returns what it returns when it fails.  There are two
cases:

- Thread A's direct call waits for a record's lock that thread B's write transaction has.  B then makes a direct call,
  which would wait for A's call, and A's call waits for B's transaction, which B can't end while it waits.  B's call
  is refused.
- Thread B's own direct call would wait for a lock that B's write transaction has, not at once
  ([`CCodabase::WouldWaitForThisThread`] refuses that) but through another thread's transaction: the session waits for
  C's transaction, and C's waits for B's.  The session's request for the lock is refused ([`LR_Refused`]), and the
  session stays as it was.

A thread with two write transactions can do the same without a direct call: its older one waits for another thread's
transaction, and that one for the thread's younger one.  The older one's call is refused then, with an error, and
returns false.  Its transaction stays open with its changes and locks, unlike one that dies.

In all three, "waits for" is followed through any number of transactions, and through threads
([`CLockManager::WaitsForThread`]).  A thread that waits holds up its other transactions too, so with 1 and 4 of
thread B's and 2 and 3 of thread C's, 1 waiting for 2 and 3 for 4 is a circle, though no transaction waits for
itself.  A call is refused whether the circle is there when it begins or closes while it waits.  A circle closes only
when a lock request that has to wait joins a record's queue, so the lock manager tells the Codabase each time one
does ([`CCodabase::LockWaiting`]), having let go of its own mutex first, and the Codabase looks at all three cases
again and wakes the waiting calls to look.  The mutexes are taken in one order: the session mutex, the store mutex,
the lock manager's.  The commit thread's is taken before the store mutex, and never with the session's.

Where a circle goes through a direct call, that is what is refused, not a write transaction's call.  The thread told
is always the one that has both ends of the circle, and it can call again once its other transaction has committed or
aborted.  A call that closes no circle only waits.  What this doesn't do:

- A refused read can't be told from a record that isn't there, except in the log.  Only the index iteration says
  ([`CDataReader::HasIterationFailed`]).
- A transaction counts as the thread's that began it.  If another thread uses it, a wait through it that would never
  end isn't seen, and a call can be refused though the other thread would have ended the transaction.
- Only a wait of one step is sure never to end.  Through a transaction in between, that one may yet die (an older
  transaction's upgrade put ahead of it), so a longer circle is refused though something else could still have ended
  it.
- The refusal depends on timing, so a program can pass its tests and still meet it later.  Refusing every direct call
  of a thread with a write transaction would be simpler and always the same, but would refuse safe ones too.

Marking a call costs it one more lock and unlock of the session mutex.  A million direct Gets in a Release x64 build
took 3,310 million instructions with no session open, against 3,199 million when the mutex was held through the call,
and 2,116 million against 2,003 million with one open; by the clock 175 ms against 168 ms, and 111 ms either way.

This was built from CodabaseDeadlockPlan.txt, finished and deleted 2026-12-24; afbdcf01a is the last commit that has
it.

### Commit

[`CWriteTransaction::Commit`] hands its write set to [`CCodabase::CommitWriteSet`].  Commits run one at a time,
each waiting until the one before it is on the disk:

1. Nothing can fail on a name: names were checked and reserved when they were added.  This matters because a durable
   bracket can't be rolled back; whatever is written inside it is committed by End.
2. Removals are applied before additions and changes, so a name taken from one object can be given to another.
   Before each change, if a read transaction is open, the store's current version (or "did not exist") is kept in the
   version store, valid until the new commit number.
3. Flush, End, Begin the next bracket.  The cache never holds unwritten changes between commits, so eviction only
   drops clean data.
4. The commit number is published, only now: any transaction begun after Commit returns sees the commit.
5. The transaction releases its name reservations and locks.

[`CWriteTransaction::CommitSoFar`] commits in the same way, then empties the write set and goes on with the same start
number, so what the transaction does after is the next commit's.

### Commit thread

[`CCodabase::StartCommit`] commits what the direct session has written so far without the session waiting for the disk.
The session's write set ([`CWriteSet`]) is sealed and handed to the Codabase's commit thread ([`CCommitThread`]), which
makes the commit above, and the session goes on with an empty one.

- **Reads look in three places**: the new set, the sealed one, and the store.  A removal in either set hides what is
  below it.  Names, counts and iterations do the same, so the session can't tell that a commit is under way except by
  asking ([`CCodabase::CommitProgress`]).
- **The sealed set keeps its locks and reserved names** until its commit is durable.  Then the commit thread lets go of
  those that the session hasn't taken again for its new set.  From that moment the session no longer reads the sealed
  set: another transaction can change the same objects in the store.
- **There is one sealed set at a time.**  Another StartCommit, CommitSoFar and Close wait for it.
- **Killing the Codabase makes the commit first**, if one was started, and throws away only what came after it.
- **A failed commit finishes the session**: what it wrote since was made over changes the store never got.  Its next
  call fails, and the Codabase is read only.

Only the session has this.  Any other write transaction's StartCommit is CommitSoFar.  The thread is started by the
first commit it is given, so a Codabase that isn't used in this way has none.

### Reads while a commit is written

The store mutex is held but for the writing of the files, which is where the fsyncs are
([`CCodabase::EndBracketLocked`]).  Meanwhile the store can be read and not changed:

- **Transactions read through it**, the direct session and the read transactions that are open.  An object loaded or
  evicted then waits for no disk but its own read.  The caches have nothing to write, and a file reads as its log has it
  (Durability).  A record that is being committed is still locked by its transaction.
- **Another commit waits**, and so do [`CCodabase::Flush`] and the counts.
- **What would see the commit too soon waits**: a new read transaction, whose snapshot is the last commit on the disk,
  and direct reads made without a session.

On the HCP65 the mutex is held throughout, as a file there can't be read through one handle while it is written through
another.

Every commit costs fsyncs; a write-ahead log could make it cheaper if needed.

If a commit fails part way (a full disk, a failed write) the Codabase refuses writes from then on.  [`CCodabase::Close`]
doesn't end that, as it only ends the session.  The Codabase must be killed ([`CCodabase::Kill`]) and made again, with
Init and Start or by the factory, and Start recovers from the marks.

### Names

Two transactions adding the same name: the second fails when it adds it, not at commit.  The Codabase keeps a table
of names being added by uncommitted transactions.  Adding a name fails at once if it is committed or reserved by
another transaction; it never waits, so it can't deadlock and isn't part of the lock manager.  Commit moves the name
into the store; abort frees it.  If the first transaction then aborts, the second has failed for a name that turned
out free; it can retry.

A transaction can remove a name and add it again, for the same object or another.  Until it commits, the name is still
in the store, so another transaction that adds it fails and can retry.

### Locks

Writers lock pessimistically, per object, not by optimistic validation.  [`CLockManager`] locks by [`OIndex`] only;
names aren't locked.  Adding an object locks its index exclusively, as changing one does
([`CWriteTransaction::Add(OIndex, const char*, void*, lsize)`]).  The caller gives the index, so the transaction can't
know that no other uses it, and an Add can wait or die as a change can.

| Requested \ Held | Shared | Update | Exclusive |
|---|---|---|---|
| Shared ([`LM_Shared`]: "I read it") | yes | yes | no |
| Update ([`LM_Update`]: "I read it and will probably write it") | yes | no | no |
| Exclusive ([`LM_Exclusive`]: "I am writing it") | no | no | no |

Update lets readers carry on but lets only one transaction hold it, so two readers can't both upgrade and deadlock.
The caller chooses the mode; by default shared to read and exclusive to write.

Deadlocks are prevented by wait-die on start numbers (lower is older).  A requester older than every conflicting
holder waits; otherwise it dies ([`LR_Died`]).  An upgrade checks only the other holders.  Incompatible waiters
already queued count as conflicts, so a waiting exclusive lock isn't overtaken for ever by new shared ones; a waiting
upgrade goes to the front.  Each waiter waits on a condition variable of its own, woken only when its entry changes.
Locks belong to transactions, not threads, so a thread pool could serve one client's requests on any thread.

Wait-die keeps transactions from waiting for each other in a ring, but not a ring that goes through a thread that has
two transactions, or through a direct call that waits for another (Direct session).  For those the lock manager keeps
the record each waiting transaction waits for, follows who a transaction waits for through any number of steps
([`CLockManager::WaitsForThread`]), calls a function of its owner's each time a request that has to wait joins a
queue, and can refuse a waiting request ([`CLockManager::RefuseOwnCircles`]): its Lock returns [`LR_Refused`] and the
transaction lives on without the lock.

### Old versions

[`CCodabaseVersions`] keeps old versions in two maps in memory beside the store, [`OIndex`] to a chain of [`CVersion`]
(the record, or "did not exist") and name to a chain of [`SNameVersion`], each marked with the commit that replaced
it.  A reader at snapshot S takes the first version replaced after S, or the store's if there is none (the usual
case).  Versions are kept only while a read transaction is open, and dropped when no open snapshot needs them. They
are not durable: no transaction survives a restart.  A second durable indexed store wasn't used for them, since those
have brackets, backups and recovery that temporary versions don't need.

Iterating a transaction ([`CTransactionIteration`]) lists the indices or names visible to it when the iteration
starts, sorted and once each, and returns their data as of its snapshot (or with its changes).  One index iteration
and one name iteration at a time per transaction.  Iterating the Codabase directly is locked per call, so it may miss
or see changes other threads make between calls.

### Durability

[`CDurableSet::WriteFiles`] is a double-write commit: write the start mark, write and fsync the primary files, write the
rewrite mark, write the backup files, delete the marks (the rewrite mark first).  The start mark lists the primary and
backup name of every file the commit changes, ending `#End`, and is fsynced before any data is written; Recover copies
those files primary to backup or backup to primary, so it needs no other file list.  A start mark without `#End` was
cut short before any primary file was written.  The files, the marks and their directories are fsynced and every
result is checked.  The crash tests in [`TestDurableFileController.cpp`] stop it at every step and check Recover
gives either the old files or the new ones.  [`CCodabase::StopCommitAfter`] makes a Codabase's next commit stop after
any one of those steps, for a test of what a crash there leaves in a store.

A file can be read while it is written.  The writes go through a handle of their own, straight from the file's log, and
the log is kept until both copies are done.  A read takes what the bracket wrote from the log and the rest from the
primary, and the rest is what the commit doesn't touch ([`CLogFile::WriteTo`]).

### Threads and processes

[`CCodabase`] holds one store mutex for each call; nothing below it is thread safe but the writing of a commit's files
beside reads, and even Get changes the caches.
One process owns a Codabase; others are meant to reach it by IPC into that process, so the lock and name tables live
in ordinary memory.  A second is refused: [`CCodabase::Start`] locks the file `Codabase.lock` in the directory
([`CDiskFile::Lock`]) until [`CCodabase::Kill`], and fails with an error if something else has it, a second Codabase
in the same process too.  A process that only wants to read is refused as well, as it couldn't see what the other
changes.  The operating system holds the lock, so a program that crashes leaves none behind; the empty file stays,
and means nothing by itself.

Checkpoints, the commit thread and the reads beside it were built from CheckpointPlan.txt, finished and deleted
2026-12-25.  The last commit that has it is "The store can be read while a commit's files are written".

The transactions' design, step by step, is in [`CodabaseTransactions.txt`].  Every step in it is built; it is kept
because [`CodabaseLayers.txt`], [`StandardLib/ThreadSafetyPlan.txt`] and TestBaseLib's [`TestFileUtil.cpp`] cite it.

## Tests

| Suite | Covers |
|---|---|
| [`TestLogFile.cpp`] | The log of a file's writes against a plain copy in memory, at random; the memory for a write running out |
| [`TestDurableFileController.cpp`], [`TestDurableSet.cpp`] | The bracket, recovery, crashes at every step of End, files read by one thread as another writes them |
| [`TestIndexedFiles.cpp`] | Emptied slots used again, files deleted and replaced, a damaged list of emptied slots, a bracket that does all of it stopped at every step |
| [`TestCodabase.cpp`], [`TestSequence.cpp`] | The store and sequences; records that change size over 300 commits, whose files level off; such a commit stopped at every step |
| [`TestCodabaseFormat.cpp`] | The files' fixed format: every build writes the same bytes and reads them, and lists that make no sense are refused |
| [`TestWriteTransaction.cpp`], [`TestReadTransaction.cpp`], [`TestTransactionConcurrency.cpp`] | Transactions, snapshots, locks, wait-die, names, a bank transfer stress test; the calls that are refused and those that only wait, who waits for whom, a stress test of direct calls with write transactions |
| [`TestSealedCommit.cpp`] | The session over a commit under way: what it reads, changes, removes, counts and iterates, its locks and names, a kill, a commit stopped at every step; reads while a commit's files are written, also of one that fails part way; changes and commits at random against a model; a bank with other threads' transactions |
| [`TestLayeredConnection.cpp`], [`TestLayeredObjects.cpp`] | Layers, tombstones, sequences; a stack of three; a commit with removals stopped at every step; objects over layers, Destroy through them |
| [`TestStoredObjects.cpp`] | The stored flag: flushing and freeing without a path to the root, unloading everything, Kill's checks, Kill leaving a hollow, Destroy, Evict; members missing from the database; new objects a record points at; sessions that aren't whole; a commit of a destroy and new objects stopped at every step |
| [`TestCheckpoint.cpp`] | When a checkpoint is due, by time and by bytes; what it leaves out; one that fails; an object moved between two collections, with the commit stopped at every step; the objects used while one is being written |
| [`TestGarbageMarks.cpp`], [`TestGarbageCollector.cpp`] | The marks, and memory that runs out; every kind of pointer kept, and what nothing reaches deleted; each thing a run refuses, with the files unchanged; a run stopped at every step of every commit, the store used, and the run made again; a store put back from a backup beside the marks file; a damaged file; graphs made at random |

## Not done

Open questions:

- **How a read-only transaction gets an object view in [`CObjects`]**: the snapshot gives the right bytes, but they
  must be read into a read-only view of the transaction's own, not the shared object graph (wanted for threads with a
  view of their own: level 3 of [`StandardLib/ThreadSafetyPlan.txt`]).
- **Protecting write transactions' name lookups and iteration** (a second version).
- **Save games**, proposed with them: loading a save as a read-only layer between the world and the
  level, so loading needs no replay.  The other half, a pointer field the save walk doesn't follow, is built: a field
  declared [`M_TransientPointer`] may point at a transient object and is saved as NULL.

Not built:

- A read-only mode.  When it is built, changing a stored object fails as the object is marked dirty, which points at
  the code making the change: with layering nothing writes to a read-only layer, so a refused write is a bug.  A new
  object is allowed, and it is an error only when it would have to be written.
- [`CObjects`] doesn't use transactions.
- A write set doesn't spill: a session keeps everything [`CObjects`] saves in memory until Close, so flushing before a
  free doesn't yet free memory for the virtual memory use.  A writable layer with no durability (no brackets, no
  fsync) isn't built either.
- A check for a missed SetDirty, in Debug builds only: each object's unmanaged fields hashed when it is loaded or saved,
  and an object not marked dirty whose fields have changed reported at flush and free.
- Save games, and a level reserving and recording its range for the game.
- Going back to the last commit in a program that goes on, with its objects loaded again.  Now it closes the Codabase
  and starts again.
- Two processes using one Codabase directory at the same time.  Each has caches and locks of its own and doesn't see
  the other's, so for now the second is refused (Threads and processes).  Later both are to work.
- IPC: no front end; when there is one, each transaction belongs to its client's session, closing or losing the
  session aborts them, and remote lock requests should time out.
- [`CFileUtil::SyncDirectory`] flushes a directory on Windows with `FlushFileBuffers` on the directory itself, which
  NTFS does though it is documented only for files and volumes; a file system that won't is left to its own journal.
  A newly made directory isn't synced into its parent.
- A garbage collection of a stack of layers, or of a store while programs use it.
- Compacting the files after a garbage collection.  Emptied slots are used again and a file with nothing in it is
  deleted, but a file with any record left keeps its size.
- Destroying a large collection: [`CObjects::Destroy(CArrayOIndex*)`] searches the list of the changed objects for each
  member in memory, a hollow included, so one with millions of members would be very slow.  Letting go of it does
  instead, and the garbage collector deletes it later.
- Old versions grow with a long read transaction beside heavy writing; they could move to a [`CIndexTreeEvicting`] in
  a temporary directory if that matters.
