# Evolver

A store's records are written by its program's classes as they were when each was saved.  A store holds its schema
([`CObjectSchema`]; [Codabase](../baselib/codabase.md)), and a program opens only a store of its own schema name and
major version, whose classes are as its own are ([Files hold their schema](objects.md#files-hold-their-schema)).  When
a release changes its classes in a way the store can't be read by, it raises its major version, and its stores are
evolved first: rewritten in place, by the rules of an evolver, from the major version before to the new one.

[`CEvolver`] is that evolver.  A schema's evolver program makes one over the store's object system before any object is
made, adds its rows to the table, in order, and calls [`CEvolver::Evolve`].

This was built from SchemaPlan.txt, with the stores' schema ([Codabase](../baselib/codabase.md)), finished and deleted
2026-12-22; d2aa27727 is the last commit that has it, with the answers to its questions.

## Table

Each row is a rule and the class it is of.  The rows run in the order they were added, and that order is the only
order there is: a rule declares neither the classes it reads nor those it changes.

- A rename, [`CEvolver::AddRename`]: a class the store calls by an old name.  It is applied to every name in the store's
  schema before anything is compared, inside template names too ([`CObjectSchema::RenameClass`]).  The class keeps its
  number, so no record is rewritten for a rename alone.
- A field rename, [`CEvolver::AddFieldRename`]: a field a class declares that the store calls by an old name.
- A FieldChange rule, [`CEvolver::AddFieldChange`]: run on each instance of a class whose fields changed, to fill the
  object as its class is now from the record's old fields.  A base class's rule serves each class derived from it
  whose own fields are the same, the nearest base's first, a base that declares no fields too.  The version of a
  block isn't one of a class's own fields: a derived class has its base's ([`CBaseObject::SaveVersion`]), so can't
  tell whose `Save` changed.
- An InstanceChange rule, [`CEvolver::AddInstanceChange`]: run on each instance of its class, and of each class derived
  from it, once every FieldChange rule has run, on a real object.  It may change, delete, make and repoint objects.
  Where a base and a class derived from it both have one, both run on the derived class's instances, the base's
  first, so the base's row comes first in the table, and [`CEvolver::Check`] refuses a table where it doesn't.
- A DatabaseChange rule, [`CEvolver::AddDatabaseChangeBefore`] and [`CEvolver::AddDatabaseChangeAfter`]: of no class,
  run once, before the FieldChange rules or after the InstanceChange rules.
- The drop of a class made transient, [`CEvolver::AddDropTransient`] (below).

## Checks

[`CEvolver::Check`] finds everything that can be known before anything is written, says all of it at once, and leaves
the store untouched.  [`CEvolver::Evolve`] calls it first, and logs what it found if the store can't be evolved.

- The store must hold a readable schema of the evolver's schema name, with the sizes on disk every build writes
  ([Objects](objects.md#every-build-writes-the-same)).  So the PC can evolve a store of the HCP65's.
- Its major version must be the one before the evolver's.  A store two versions behind is told which evolver runs first.
- A store marked as being evolved (a run that stopped) is refused.
- Every class the store holds must be one the program has, after the renames.
- Each class is described as it is now, from an object of it made as a load would make one, and compared with the
  store's description of it ([`CObjectClassDescription::Differs`]).  A class is changed if it differs, if it has a row
  of its own, or if a class it embeds is changed.
- A changed class with records of its own needs a row that serves it.  A class only ever embedded is evolved by the
  rules of the classes that embed it.
- A deprecated class with records needs a row, and so does a class made transient.  A drop row on a class that isn't
  transient fails.
- A changed class's embedded objects, at every depth, must be where they were, because a pointer into one holds its
  position.  A class whose FieldChange row says they may move (`bEmbeddedMoved`) leaves its rules to repoint them.

Every record is then listed by its class, in one pass over the store, and the instances of the changed classes and of
the classes a row names are kept for the run.

## Run

- The first batch writes the store's schema, renamed and marked as being evolved, before anything else is written.
- The DatabaseChange rules before run.
- Each FieldChange row takes its turn, in the table's order: every instance of every class it serves, in index order.
- The InstanceChange rules run, each on each instance of its class still in the store.  The objects a rule made are
  written before its instance is let go, so each must be held then by the instance, or by something the instance
  reaches.  One held only by another object the rule loaded and let go of is lost.
- The pointers to merged objects are repointed (Merges, below).
- The DatabaseChange rules after run.  If there are any, the pointers are repointed again.
- The last batch puts each changed class's description in the schema, takes out the deprecated and transient
  classes, gives the schema the new major version and takes off the mark.

Between, what the run has changed is committed in batches, by the bytes of records written
([`CEvolver::SetBatchSize`], 16 MB unless set).  A batch flushes the objects and then commits what the store has been
given ([`CObjects::CommitSoFar`], [`CDataConnection::CommitSoFar`]).  A Codabase commits its direct session durably
and goes on with it ([Codabase](../baselib/codabase.md#direct-session)); a stack commits its writable layer, which
holds its tombstones too.  So the first batch, holding the mark, is on the disk before any record is rewritten, and a crash
at any point after it leaves the store marked.

A run that stops, or a crash, leaves the store marked, which every program and evolver refuses: the store is restored
from the backup taken before the run, which the evolver doesn't take itself.  Nothing reads the
store back after a run to check it (Checking a store after a run, below).

## An instance's FieldChange

[`CEvolverFields`] reads the instance's old record by the store's schema into a map of its fields.  Nothing in the map
is alive: a pointer is the identifier the record holds, made into a pointer only when a rule asks
([`CEvolverFields::GetPointer`]).

- An object of the class as it is now is made at the record's index, in a hollow's place if one stands for it.
- Each field of the same name, declaring class and type as an old one is copied across, into embedded objects too, and
  taken out of the map.  A field rename gives a field its old name.
- The row's rule fills the rest from the map ([`CEvolverFields::GetInt32`], [`CEvolverFields::GetString`],
  [`CEvolverFields::GetData`], [`CEvolverFields::GetEmbedded`]).
- A field in a record is the same size whichever build wrote it
  ([Objects](objects.md#every-build-writes-the-same)), so a rule reads an old `int` or plain enum with
  [`CEvolverFields::GetSInt`] and an old [`size`] with [`CEvolverFields::GetSize`].  They give it as the build running
  the evolver has it, and a value too big for that build is a logged error that fails the rule.
  [`CEvolverFields::GetData`] gives the bytes as they are on disk, 4 for an `int` and 8 for a size.
- The object is written as the record, its holders those in memory and those the old record listed.
- Each object the rule made or changed that the object points to, at any depth, is written with it
  ([`CObjects::ForceSave`]), since they leave memory with it.  A split makes one.  An object a rule makes isn't
  evolved again: only the instances listed before the run are.

What a class's own `Save` wrote is a block in the record ([`CObjectWriter::HasBlocks`]).  A rule reads it
([`CEvolverFields::ReadBlock`]), loads it through the class's `Load` ([`CEvolverFields::LoadBlock`]), or drops it
([`CEvolverFields::DropBlock`]).  A rule that leaves a block unread stops the run, so a block is never lost by
accident.

## Wrong-order stop

A rule may read other objects of the store.  Every read of a record goes through [`CEvolver::AllowsRead`]
([`CInternalObjectDeserialiser`]), which refuses a record of a changed class whose rule's turn hasn't come, and an
instance not yet done of the class whose turn it is.  Such a read stops the run, naming the rule, the object and its
class: the rows are in the wrong order.  The table is fixed and the run made again from the backup.

## Stock rules

- [`CEvolver::EvolveEmpty`] does nothing: for a class whose every field the evolver copies, or a class derived from a
  changed base.
- [`CEvolver::EvolveLoadBlock`] gives the class's `Load` what its `Save` wrote, and each embedded object's, where the
  block's version is the one the class saves now ([`CBaseObject::SaveVersion`]).
- The drop of a class made transient deletes its records with no field read, sets the pointers to them to NULL through
  each record's holders, and takes the class out of the schema.  The class's embedded layout must be unchanged.

## Merges

A class may be merged into another.  The merging class's FieldChange rule copies what it needs from the merged object
and records the merge ([`CEvolver::Merged`]).  The merged class, deprecated, has an InstanceChange rule that finds the
object it was merged into ([`CEvolver::GetMergedInto`]) and retires it ([`CEvolver::Retire`]).  Retire points the
merged object's holders that are in memory at the object it was merged into, and destroys it.  It records the merge
too, if no rule has.

The holders that aren't in memory are repointed after the InstanceChange rules, and again after the DatabaseChange
rules after if there are any ([`CEvolver::RepointToRemoved`]).  Every object of the store, or of a stack's top layer, is
loaded, and each pointer to a merged object is pointed at the object it lives on in, through a chain of merges if there
is one.  So a run with merges, its own or those of a layer under it, reads the whole store once or twice more.  A run
with none doesn't.

A pointer to an object the run deleted without merging it needs no such pass in a store: it is loaded as NULL, during
the run and after it ([Codabase](../baselib/codabase.md#reading-an-object)).

## Files of objects

A chunk file of objects is evolved by the same run as a store.  [`CEvolverFile`] makes the file into a store: the
file's evolver program makes its object system over it, as its data connection and its sequence, and gives it to
[`CEvolver::Init(CObjects*, CEvolverFile*, const char*, uint32, uint32)`].

- [`CEvolverFile::Init`] reads the file's schema and every record once.  Each record is held as a store holds one: its
  class is the schema's number in place of its name, and a froms part follows it that lists no holder, since a file's
  records list none.
- The run reads records by index and makes each object only when something reaches it, so the wrong-order stop is a
  store's.  What it writes is held in memory, and nothing is written to the file during the run.
- The pointers are repointed as a store's are, whether or not there were merges: a pointer to an object the run deleted
  is set to NULL in the file, since a file's reader needs each object a record points to.
- [`CEvolverFile::Write`] then writes the evolved file beside the file, each record with its class's name again and the
  new schema after them, and renames it onto the file ([`CFileUtil::Rename`]).  A run that stops leaves the file as it
  was.

On Linux and Windows the rename replaces the file in one step, so a failure leaves the file as it was and the evolved
file beside it.  On the HCP65 a host whose rename won't replace a file has the file deleted first, so a failure
between the two leaves only the evolved file.

## Layered stacks

A stack of layers ([`CLayeredConnection`]), a save game over its level, is evolved a layer at a time, the bottom
first.  The level is evolved on its own, as a store.  Then the game's evolver program makes the stack over the evolved
level and runs the evolver on it.  Only the records of the stack's top layer are listed and evolved: the layers under
it are read only and evolved already.

[`CEvolver::Check`] refuses a stack whose top layer holds no schema of its own.  It also refuses one where a layer under
the top isn't of the evolver's schema name and major version, or is still being evolved.  So the top run before the
level under it is refused, with nothing written.

- A stack's top layer is given its own schema record before its first record ([`CObjects::ForceSave`]).  Its records
  are written with the numbers it starts from, the level's, and the evolver reads them by the top's schema once the
  level under it is evolved and numbers its classes anew.
- When the top points to an object of a layer under it, that object's list of holders changes, so the top holds a copy
  of it.  The top's run evolves that copy as the level's run evolved the level's.  A rule run for the top that changes
  an object of a layer under it writes it to the top, as a stack writes every change.
- The level's run may merge an object the top holds a copy of.  So each run keeps its merges, with those of the layers
  under it, in the store's merges record ([`MERGES_O_INDEX`], named `@Merges`).  A stack's run reads the merges records
  of the layers under its top first, so [`CEvolver::GetMergedInto`] answers for the copy.  Only an evolver reads the
  record; a store whose run merged nothing has none.

## Checking a store after a run

The evolver doesn't read back what it wrote.  A record a rule wrote that the classes can't read is for a validation
of the store to find, run after the evolution as a process of its own, which isn't built.  What exists covers part of
it.

- [`CObjects::CheckSchema`], at the next open, checks the schema: no mark of a run, its name, the sizes on disk, its
  major version, and each class it holds against the program.
- [`CCodabase::ValidateIdentifiers`] checks that the store's names and indices agree both ways: each name's index has
  that name, and each named index's name leads back to it.
- [`CObjects::ValidateObjectsConsistency`] checks the objects in memory, not the store.  Each holder an object lists
  must point to it, and each object pointed to must list its holder ([`CEmbeddedObject::ValidateFroms`],
  [`CEmbeddedObject::ValidatePointerTos`]); the distances to the root must be right, and no stack pointer may be inside
  an object.  Called after every object is loaded, it checks the whole graph as loaded.

None of them checks the records themselves:

- that each record reads by the program's classes, its block too.  Loading an object reads its record, and a record
  that can't be read is logged.
- that each pointer in a record names a record the store holds.  Loading the object pointed to logs one that doesn't
  ([`CObjects::Dehollow`]).
- that the holders a record lists point to it.  A stored list can miss holders that weren't in memory when it was
  written ([Codabase](../baselib/codabase.md#writing-an-object)), so only the holders listed can be checked, not that
  every holder is listed.

## Making an evolver program

A schema's evolver program is made when the schema first raises its major version, beside the program whose stores it
evolves: in that program's repository and solution, a program of its own.  A store is the same on every build, so an
evolver built for the PC evolves an HCP65 program's stores, and one built for the HCP65 can too.

- It makes the object system over the store, as the program does, with the schema's name and the new major version
  ([`CObjects::SetSchemaIdentity`]).
- It registers the classes as the program has them now, through the program's own function for that.  The classes as
  they were are not needed: the store's schema describes them.  A deprecated class stays registered until a version
  after the one that deals with its instances.
- It makes a [`CEvolver`], adds the rows in order and calls [`CEvolver::Evolve`], which checks first and logs all that
  can't be evolved.
- The evolver takes no backup: whatever runs the program backs the store up first, and restores it if the run stops.
- A level's save games are evolved after the level, each by the same program over the evolved level (Layered stacks,
  above).  A file of objects is given through [`CEvolverFile`] (Files of objects, above).

<!-- cpp
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Evolver.h"
void AddGameConstructors(void);
bool EvolveScore(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver);
-->

```cpp
bool EvolveGameStore(const char* szDirectory)
{
	CCodabase*	pcStore;
	CSequence*	pcSequence;
	CEvolver	cEvolver;
	bool		bEvolved;

	MemoryInit();
	TypesInit();
	DataIOInit();
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcStore = CCodabaseFactory::Create(szDirectory, DS_Yes);
	pcStore->Open();
	ObjectsInit(pcStore, pcSequence);
	gcObjects.SetSchemaIdentity("Game", 2, 0);
	AddGameConstructors();

	cEvolver.Init(&gcObjects, "Game", 2, 0);
	cEvolver.AddFieldChange("CScore", EvolveScore);
	bEvolved = cEvolver.Evolve();
	cEvolver.Kill();

	ObjectsKill(false);
	pcStore->Close();
	SafeKill(pcStore);
	SafeKill(pcSequence);
	DataIOKill();
	TypesKill();
	MemoryKill();
	return bEvolved;
}
```

## Not done

- The validation of a store after a run (Checking a store after a run, above).
- No schema has an evolver program yet.  The tests in [`TestStandardLib/TestEvolver.cpp`] are the only users.

Tested in [`TestStandardLib/TestEvolver.cpp`], with the classes of [`TestStandardLib/EvolverTestClasses.h`], each in
two versions under one name.  The tests cover a store of every kind of change evolved and opened by the new version's
program, and the checks all listed with the store left as it was.  They also cover a rule run before the rule of the
class it reads, which stops the run and leaves the store refused, and a rule that leaves a block unread.  A chunk file
is evolved and read by the new version's program, a merged object repointed in an array's block among it, and a run on
the file that stops leaves it byte for byte as it was.  A save game over a level is evolved after the level, its
copies of the level's objects with it, a merged one retired into the object the level's run merged it into; the save
game run first is refused.  It also covers a rule reading an instance of its own class the walk hasn't reached, which
stops the run; a class whose every field is copied, refused with no rule and evolved by the empty one; a split; a
pointer declared to point to another class not copied; a derived class whose own fields changed, refused with only its
base's rule; a field of one name in a base and a derived class, each copied to its own; a base that declares no fields
and saves a block serving the class derived from it; a class whose embedded objects moved, refused unless its row says
so; a renamed class keeping its number, its holder's record not written again; and the process dying during the run,
which leaves the store marked and refused by a second run, and during the commit that ends it, which leaves it marked
or evolved.
