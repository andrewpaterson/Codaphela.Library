# Objects

StandardLib's objects are C++ objects whose memory the object system manages.  Every object knows what points at
it: its froms.  An object stays while something reachable from the root, or a pointer on the stack, reaches it, and
is freed as soon as nothing does.  There is no reference count and no collection pass: each time a pointer changes,
the object system works out what that change detached, and frees exactly that, at once, in an order that lets each
object's `Free` still use what it depends on.

Saving objects to the database and loading them, hollows, flushing and the open decisions about them are the
[Codabase](../baselib/codabase.md)'s; weak references are [Weak References](weak-references.md); using objects from
several threads is [Objects and Threads](threads.md).

## Objects and pointers

An object is a subclass of [`CObject`] (through [`CBaseObject`] and [`CEmbeddedObject`]).  It implements `Init`,
`Class`, `Free`, `Save` and `Load` (the list is at the top of [`Object.h`]).  `Class` declares its
fields, so that the object system knows where its pointers are:

| Declared with | Field | The object system |
|---|---|---|
| `M_Pointer(mpX)` | a [`Ptr`] | records a heap from on what it points at, walks it, saves it |
| `Nes(M_Pointer(mpX))` | a [`Ptr`] the object needs in its `Free` | frees what it points at after this ([Freeing](#freeing)) |
| `M_Embedded(mcX)` | an object or collection inside this one | embeds it ([Embedded objects](#embedded-objects)) |
| `W_Pointer(mwX)` | a [`Weak`] | records a weak from that keeps nothing ([Weak References](weak-references.md)) |
| `U_Pointer(mpcX)` | a raw pointer | ignores it; it loads as NULL |
| `M_TransientPointer(mpX)` | a [`Ptr`] that may point at a transient object | as [`M_Pointer`], and saves a transient object as NULL ([Pointing at a transient object](#pointing-at-a-transient-object)) |
| `M_TransientEmbedded(maX)` | an embedded collection whose members may be transient | as [`M_Embedded`], and saves a transient member as NULL |
| `Transient()` | none: it marks the class | never saves its objects ([Transient objects](#transient-objects)) |
| `M_Class()` | none: in a `Class` that declares no field, after its base's | names the class among the bases of the classes derived from it, in their schema descriptions ([Files hold their schema](#files-hold-their-schema)) |

[`OPMalloc`] allocates an object in the running thread's [`CObjects`] ([`gcObjects`] unless a worker has its own) and
calls its `Init` with the arguments given; [`OPNMalloc`] gives it a name too.  Both return a [`Ptr`].  Their objects
are persistent, and may be saved.  [`OTMalloc`] and [`OTNMalloc`] make transient ones, which exist only while the
program runs ([Transient objects](#transient-objects)), and [`OLMalloc`] and [`OLNMalloc`] take the lifetime as their
first argument: an object making its own passes [`CBaseObject::Lifetime`], so what it makes is as it is.

Each drops `Init`'s result, so a class whose setting up can fail has `Init(void)` and a separate `bool Setup(...)`, as
[`CIDEContent::Setup`] does.

A [`Ptr`] (a [`CPointer`]) is either a field of a [`CObject`] or, briefly, a local variable on the stack; nowhere else
(the rule written at the top of [`PointerObject.h`]).  So a class that holds a [`Ptr`], an object or a
collection is itself a [`CObject`], even when it is made on the stack.  Stack pointers are for using objects, not
keeping them.  A stack pointer is known to its object by its address, so one that has been moved (an element of an
array that grew) dangles; [`CEmbeddedObject::ValidateFroms`] reports a stack from that no longer points at its object.

Pointing a [`Ptr`] somewhere adds the new from before it takes the old one off.  The other way round, with `p` the only
holder of a list, `p = p->mpNext` freed the whole list and left `p` dangling (found in the review of 2026-11-03).
Collections do the same when an entry is replaced ([`CCollection::ReplaceObjectFrom`]): the new and the old may be the
same object, and when the argument [`Ptr`] lives inside the object being replaced, removing first is a use after free.

[`ValidatePtr`] checks that a [`Ptr`]'s object is of its template class, with `dynamic_cast` (which the 65C64 and
W65C816 compilers support for it).

### Embedded objects

An object embedded in another (by [`M_Embedded`]) has no life of its own: it is allocated, freed, saved and loaded with
its container.  Pointers may point at it, and its froms are its own, but its distance to the root and all its flags
but [`OBJECT_FLAGS_CALLED_CONSTRUCTOR`] and [`OBJECT_FLAGS_CALLED_CLASS`] are its container's ([`OBJECT_FLAGS_CONTAINER`]
in [`BaseObject.h`]); its own [`CBaseObject::miDistToRoot`] is [`EMBEDDED_DIST_TO_ROOT`], so reading a
container's distance stays one load.  A container keeps every object embedded in it, at any depth, in one flat array
([`CObject::mapEmbedded`]), so [`CEmbeddedObject::GetEmbeddedObject`]'s index, the one objects are saved by, reaches any
depth in one step.

## Transient objects

An object is persistent or transient.  A persistent object may be saved.  A transient one exists only while the
program runs: the UI, a cache, a tool made again each run.  It is held, walked and freed like any other, but never
saved: [`CBaseObject::NeedsSaving`] is false for it, so a flush passes it by.  The tests are `TestTransientObjects`
(TestStandardLib), `TestTransientClasses` (TestWindowLib) and `TestTransientTools` ([Checks](#checks)).

This was built from TransientObjectsPlan.txt, finished and deleted 2026-12-21; 93bf854d6 is the last commit that has
it.  The tools outside the UI were marked by TransientToolsPlan.txt, finished and deleted 2026-12-22; 912af91d0 is the
last commit that has it.

### Which objects are transient

An object is transient in either of two ways:

- Its class calls [`CBaseObject::Transient`] in its `Class`, so every object of the class is transient.  Every UI class
  is: WindowLib's through its top classes ([`CComponent::Class`] and the others), and each program's own.
- It is of a class that may be saved, and was made transient by its allocator: [`OTMalloc`] and its forms, or
  [`OLMalloc`] given [`LT_Transient`].  The UI's maps and images are made so, and stay out of the database.

Either way the object gets one flag, [`OBJECT_FLAGS_TRANSIENT`], before its `Init` runs.  [`CObjects::Malloc`] sets it
for a transient allocation, and [`CBaseObject::PreClass`] for an object of a transient class, on the heap or the stack.
[`CBaseObject::IsTransient`] is one test of that flag on the object's embedding container, with no look at the class:
it is on the path of every pointer assignment.  An embedded object reads its container's flag, so an object embedded in
a transient one is transient too.  Flags aren't stored, so the file formats are as they were.

An object's lifetime never changes: there is no promotion of a transient object to a persistent one.  The lifetime
follows what the object is, not who makes it.  What may end up in the database is made persistent from the start, by
UI code too (an image painted in a tool), and is held by a database object before the next flush.

### Tools that are transient

Besides the UI's, the classes of tools a program makes again each run are transient.  Each top class below calls
[`CBaseObject::Transient`], and the classes under it get it through their `Class`:

| Library | Transient classes |
|---|---|
| InputLib | [`CInput`], [`CInputDevices`], [`CInputDataFormat`], [`CInputDataFormats`] |
| SupportLib, fonts | [`CFont`], [`CFontDescription`], [`CGlyph`], [`CFontFamily`], [`CFontColours`], [`CFontFactory`], [`CFontList`], [`CTrueTypeFace`], [`CGlyphRasteriser`], [`CBaseFontDraw`], [`CTextLayout`], [`CTileTextWriter`] ([Fonts](../supportlib/fonts.md)) |
| SupportLib, images | [`CImageCelsSource`], [`CImageSource`], [`CImageSourceWithCelSources`], [`CImageCombiner`], [`CImageDivider`], [`CTileMapGenerator`], [`CTileCelGenerator`], [`CTileCelBrush`], [`CTileGridSource`] ([Images and Drawing](../supportlib/images.md)) |
| SupportLib, scenes | the scene file's loader and saver, which [`CScene::ReadFile`] and [`CScene::WriteFile`] make; [`CScenePick`], [`CScenePickMesh`] ([Scenes](../supportlib/scenes.md)) |
| RenderLib, RasterRenderLib, VulkanLib | [`CRenderer`], [`CRenderMesh`], [`CRenderScene`], [`CRenderSceneMesh`], [`CRenderLines`], [`CCookedMesh`], [`CRasterMesh`], [`CRasterTexture`], [`CRasterFrame`], [`CVulkanDevice`], [`CVulkanFrame`], [`CVulkanTexture`], [`CVulkanVirtual`] |
| MicroprocessorLib | [`CCircuitSimulation`], [`CCircuit`], [`CCircuitComponent`], [`CPins`], and the 52 classes under them |
| SculptLib | [`CSculptQueue`], [`CSculptBuilder`], [`CSculptBuilt`], [`CSculptPlaced`], [`CSculptSelection`], [`CSculptTool`] |

A circuit's simulation state is saved all the same, as XML in its circuit file (LogiCim's SimulationStateXML.h),
which doesn't go through the object system.  What a tile text writer wrote is in its tile layer, which is saved with
its map.

Data a program doesn't save yet, such as [`CText`], isn't marked: an object of it is made transient by its allocator
where it should stay out of the database.

### Allocators

Every allocation says its lifetime.  [`CObjects::Malloc`] takes an [`ELifetime`] with no default, and the allocators
come in three families:

| Family | Makes | Examples |
|---|---|---|
| OP | persistent objects | [`OPMalloc`], [`OPNMalloc`], [`OPMallocHeld`], [`OPMallocHeldIn`], [`OPMallocHeldByRoot`], [`OPMallocNoI`] |
| OT | transient objects | [`OTMalloc`], [`OTNMalloc`], [`OTMallocHeld`] and the rest |
| OL | what its first argument says | [`OLMalloc`]`<CImage>(Lifetime(), ...)`, [`OLNMalloc`] and the rest |

Only the OL allocators have bodies; each OP and OT one is an inline function passing its lifetime to the OL one, so a
class allocated has one set of template code.  On the 65 targets the wrappers cost 0.060% of TestStandardLib65's
bytes on the 65C64 and 0.008% on the W65C816 (CppCompilerLib's `ForwarderInlinePlan.txt`).

An object of a transient class made with an OP allocator is still made, and is transient, but
[`CObjects::ValidateLifetime`] logs the allocator as the mistake.

An object that makes objects of its own makes them as it is itself: its member functions allocate with
[`OLMalloc`]`<X>(Lifetime(), ...)`.  [`CBaseObject::Lifetime`] is transient when the object is, else persistent, and
the flag is set before `Init`, so it is right inside the object's own `Init`.  So what a transient object makes is
transient, however deep, and the same code makes persistent children for a persistent object.  This is how the UI's
font colours and families, maps and sounds keep their images, fonts and faces out of the database.

A function that makes an object for its caller takes the lifetime as a parameter, because its caller knows where the
object is going: [`CImageColourConverter::ConvertColour`], [`ConvertHeightMapTo`], the image and mesh modifiers.  So
does a function that copies an object by hand ([`CMeshModifier::CopyWithNormals`], [`CopyListedMeshModifier`]): the
copy needn't go where the source is (a database object copied for a preview), and a like-for-like copy passes the
source's `Lifetime()`.

A transient tool handing out what it makes does the same, as its own `Lifetime()` would make everything it hands out
transient.  [`CImageCelsSource::Load`] and [`CImageSource::LoadImage`] take the lifetime of the images and cels they
read, [`CImageDivider::Init`] that of the cels it cuts, and [`CTileMapGenerator::Init`] that of the map it generates.
[`CScene::ReadFile`] gives the scene file's loader the scene's own.  A function whose result is always transient takes
no lifetime: the font makers ([`ReadTrueTypeFont`], [`CFontFactory::Generate`]) and the render factories'
[`CRenderFactory::CreateRenderer`] and [`CRenderFactory::CreateMesh`].

An object's name has no backslash and is at most 4,095 characters, or 259 on the W65C816, where the indexes that find
it take shorter keys ([`MAX_KEY_SIZE`]).  One that has, or is longer, is a logged error and
the allocation returns NULL ([`CObjects::ValidateName`]): the object could only have been kept under another name, which
[`CObjects::Get`] wouldn't find it by.  Paths in names have `/` on every platform.

A transient object may be named, in memory only: the image readers name cels from their files, and the UI loads icons
through them.  A transient name the database already holds is a logged error, and the allocation returns NULL
([`CObjects::ValidateTransientName`]): the object would hide the stored one from [`CObjects::Get`].

### Pointing at a transient object

A field that may hold a transient object declares it: [`M_TransientPointer`] for a [`Ptr`], [`M_TransientEmbedded`]
for an embedded collection whose members may be transient.  A transient object is written through such a field as
NULL, quietly, and a class's own `Save` writes such a pointer with [`CObjectWriter::WriteTransientPointer`].

Any other way to write a pointer to a transient object is a logged error, and the save fails: an undeclared field, a
member of an undeclared collection, a map's key or value, a class's own `Save` through
[`CObjectWriter::WriteDependent`].  Holders lists are the exception, and stay quiet: an object a transient one points at
is saved without it among its holders.  So pointing a transient object at an object, or away from one, doesn't mark
that object dirty ([`CPointer::IsHolderSaved`]): a stored image a blitter is made for isn't written again for it.

After a load a transient pointer is NULL, and there is no hook to set it.  Its object makes it again the first time it
is asked for ([`CImage::GetBlitterCache`]), or the owner that shows it gives it back ([`CMaps::SetCacheAndViewport`]);
each declared field's comment says which.  A saved object sharing a transient resource it can't make again from what it
has (a level's text drawn with the UI's font family) saves what identifies it, as ordinary data (the font's name and
size), and asks for it by that when it is next needed.  So the UI and saved data share one transient copy, and none of
it is in the database.

A saved class can't embed a transient one, because an embedded object is saved with its container:
[`CObject::EmbedEmbeddedObjectFields`] logs it, and the class points to it instead.

### Saving, loading and flushing

Save and Load are never called on a transient object.  [`CBaseObject::SaveManaged`] and [`CBaseObject::LoadManaged`]
test it first: a transient object is a logged error, with nothing written or read and its `Save` or `Load` not called.
So a transient class needs no `Save` or `Load` of its own.  A class that isn't transient keeps any `Save` returning
false: without it its objects would save with their declared fields only.

Saving or flushing a transient object directly ([`CObjects::ForceSave`], [`CBaseObject::Flush`], or a serialiser given
it) is an error, logged.  The object system's own flushes never ask it to: [`CObjects::Flush`] and
[`CObjects::SaveDirtyInMemory`] pass it by, and so does a write-through database, which flushes each object as a change
to it is done ([`CObjects::LogicalDirty`]: as it is made, and whenever a pointer is pointed at it).

A saved object whose own pointer changes between NULL and a transient object is still marked dirty and written again,
though what it writes is the same: telling the two apart would cost every pointer assignment a look at its target.

The first write of an object checks its holders ([`CBaseObject::FlushInside`]).  An object not yet stored, with heap
holders that are every one transient ([`CBaseObject::IsHeldOnlyByTransient`]), is a logged error naming it and its
class, and isn't written: its holders will never point at it in the database.  This catches an OP allocation left in
code a transient object runs.  An object with no heap holder yet (a write-through flush as it is made), or with any
persistent holder, is written as before.  So a program adds its database objects to the root: held by its transient app
alone, one would be reported at every flush and never written.

### Root

The root keeps two sets.  [`CRoot::Add`] puts a transient object in the second, itself transient and made when one is
first added, and a persistent one in the saved set.  So no caller changes, and the saved set never has a transient
member.

- [`CRoot::GetAll`] is the saved set, and [`CRoot::GetAllTransient`] the other.
- [`CRoot::UnsafeGet`] counts through the saved set and then the transient one.
- [`CRoot::CreateSet`], [`CRoot::NullifySet`] and [`CRoot::IsSetHollow`] are about the saved set only.

After a load the transient set is empty: the UI is built again by code.

### Unloading

[`CObjects::UnloadAll`] empties memory as a restart would without closing the database.  It saves what needs saving and
frees every object, transient ones too, unsaved: a restart loses the UI as well.  Memory is empty after it, which its
callers (TestStandardLib's) rely on: what comes next is loaded from the database.  It isn't eviction to make room while
the program carries on, which isn't built ([Not done](#not-done)).

### Checks

- The Analyse command's TransientMark check reports a class of a UI project (WindowLib, the other window libraries, each
  program's application) whose `Class` chain has no `Transient()`.  It also reports a transient class's `Save` or
  `Load` that only returns false.
- `TestTransientClasses` lists WindowLib's top classes and checks each one's objects are transient, and that an OP
  allocation of one is reported.
- `TestTransientTools` does the same for [Tools that are transient](#tools-that-are-transient), in TestInputLib,
  TestSupportLib, TestRasterLib, TestVulkanLib, TestMicroprocessorLib and TestSculptLib.  The scene file's loader and
  saver are checked by `TestSceneReadLifetime` (TestSupportLib) instead, as only `Scene.cpp` declares them.
  `TestTransientClasses` and `TestTransientTools` both check through TestLib's [`CheckTransientClass`]
  ([`TestLib/AssertTransient.h`]).
- The Analyse command's thread model knows the allocators by their names: O, then P, T or L, then N or nothing, then
  `Malloc...`, but not `...NoI`.

## Froms

Every [`CEmbeddedObject`] records what points at it:

| Member | Holds |
|---|---|
| [`CEmbeddedObject::mapHeapFromObjects`] | the objects (not collections) that point at it, once per pointer |
| [`CEmbeddedObject::mapHeapFromCollections`] | the collections that hold it, once per entry |
| [`CEmbeddedObject::mpcStackFroms`] | the [`Ptr`]s and collections on the stack that point at it |
| [`CEmbeddedObject::mpsHub`] | NULL until it has 64 heap froms; then where each from is ([Hubs](#hubs)) |

[`CEmbeddedObject::NumHeapFroms`] and [`CEmbeddedObject::GetHeapFrom`] show the two heap arrays as one list, objects
first.  The walks read an object's heap froms, and those of the objects embedded in it, where they are, through
[`CBaseObject::StartHeapFromIteration`] and [`CBaseObject::IterateHeapFrom`]; a hub has thousands, and copying them
cost speed.  A hollow's embedded hollows have froms too, and are read the same way.

## Root and distance to the root

[`ORoot`] is the root, a [`CRoot`] named `GraphRoot`.  It holds a set ([`CSetObject`]); [`CRoot::Add`] puts an
object in it.  Objects are held by objects reachable from the root, through pointer fields and collections
([`CArrayObject`], [`CSetObject`], [`CMapObject`], [`CIndexObject`], and their typed forms [`CArray`], [`CSet`],
[`CIndex`]).  An object with no more natural holder (a dialog, say) is added to the root as it is made,
and removed from it when it is time for it to go.

### Building attached

Memory is managed on the understanding that objects are attached to the root; one held only from the stack is
temporary, or an anomaly.  An object made with [`OPMalloc`] or [`OTMalloc`] is held only by the [`Ptr`] it is
returned in until something attached takes it, so everything its `Init` makes, and every pointer let go of while it
is built, is changed in an unattached graph.  Three forms hold it before its `Init` runs, so it is built attached:

| Form | Holds the new object in |
|---|---|
| [`OPMallocHeld`]`<T>(mpX, ...)` | `mpX`, a [`Ptr`] field of an attached object |
| [`OPMallocHeldIn`]`<T>(&maX, ...)` | `maX`, an attached collection (a [`CArray`]) |
| [`OPMallocHeldByRoot`]`<T>(...)` | the root, for an object with no other holder; [`CRoot::Remove`] lets it go |

Each has a transient form ([`OTMallocHeld`], [`OTMallocHeldIn`], [`OTMallocHeldByRoot`]) and one taking the lifetime
([`OLMallocHeld`] and the rest).

[`OPMallocHeldIn`] isn't an overload of [`OPMallocHeld`]: given both, the 65 compilers chose the `CPointer&` form for a
pointer and refused it as not an lvalue.

[`CObjects::SetCountUnrooted`] counts the heap pointers changed inside objects not attached to the root, the walks
they cost ([`CObjects::NumUnrootedRemovals`], [`CObjects::NumUnrootedWalked`]) and the classes they were in
([`CObjects::GetUnrootedClasses`]).  Pointers let go of while a batch is freed aren't counted, nor those while
[`CObjects::PauseCountUnrooted`] is set, for a test of objects held from the stack on purpose.  TestWindowLib counts
from its theme test on and asserts none, and `HCP65IDERef` prints the count at its end, where the IDE checks fail on
it, so a graph built unattached is found where it is made.

Every object has a distance to the root ([`CBaseObject::GetDistToRoot`]): the fewest heap pointers from the root to
it.  The root's is 0.  The other values are:

| Value | Name | Means |
|---|---|---|
| -1 | [`UNATTACHED_DIST_TO_ROOT`] | no path from the root |
| -2 | [`CLEARED_DIST_TO_ROOT`] | only during a calculation: cleared, to be given again |
| -3 | [`EMBEDDED_DIST_TO_ROOT`] | an embedded object's own: read its container's |
| -4 | [`HELD_FROM_STACK_DIST_TO_ROOT`] | unattached and known held from the stack ([Holding from the stack](#holding-from-the-stack)); read as -1 |

The distances are exact: each is what a breadth first search from the root would give, not any valid path.  They are
kept as pointers change, by [`CDistCalculator`], never worked out from scratch.

**A from is added** ([`CEmbeddedObject::AddHeapFrom`]).  If the from is attached, [`CDistCalculator::FromAdded`] gives
the object the from's distance plus one, if that is shorter.  An object that got closer in turn gives its distance
plus one to what it points to, breadth first from a queue, so each object gets its final distance the first time it
is reached.  A new from can only bring objects closer.

**A heap from is removed** ([`CDistCalculator::CalculateDistToRoot`]).  First the distances that relied on the from
are cleared, depth first from the object that lost it ([`CDistCalculator::ClearInvalidDistToRoot`]):

- An object keeps its distance if it has a from closer to the root that isn't cleared
  ([`CDistCalculator::HasCloserFrom`]).  That from is valid by the same rule: every attached object had a closer from
  before the change, and clearing an object rechecks everything it points to.  So nothing walks back to the root.
- An object pointed at by a cleared object that was no closer to the root than it, or not attached at all, never
  relied on it and isn't checked.  Without this a window that every component points at is checked once for every
  cleared component.
- A cleared object puts everything it (and the objects embedded in it) points at on the walk's own stack of
  candidates.  The walk isn't recursive: a recursive one overflowed the W65C816's stack on a chain about a hundred
  objects long.

Then each cleared object with an attached from is given the closest from's distance plus one as its expected
distance, and they are taken closest first from a [`CDistToRootExpectedDists`] (a binary heap on distance, ties in the
order added, with an index from object to entry once there are many).  Each one taken gets its final distance and
offers its distance plus one to what it points to ([`CDistCalculator::AddExpectedDistToRoot`]).  An object pointed at
whose distance is already valid, and no longer than the one offered, is left alone: it wasn't cleared, so it has a
valid path.  (Clearing it anyway was a bug, fixed 2026-10-22: a component's back pointer to its window cleared the
window, and the focus embedded in it, and objects found through the window were given longer distances.
`TestDistToRootBackPointerToRootedObject` in [`TestStandardLib/TestDistToRootCalculator.cpp`] is the repro.)  What
is still cleared at the end is unattached.

Distances aren't saved.  They describe the objects in memory, so an object loaded from the database starts unattached
until a from attaches it, or takes the in-memory distance of the hollow it replaces (2026-11-04).

## Holding from the stack

An object detached from the root is still kept while the stack reaches it: a [`Ptr`] on the stack points at it, or at
an object that points at it, and so on.  When a stack from goes, [`CDistCalculator::Calculate`] frees nothing when the
object still has stack froms, or is known held, or [`CDistCalculator::IsHeldFromStackOrRoot`] finds, breadth first
up its froms, something held from the stack or attached to the root.  Only otherwise does it walk.

A heap from of an unattached object goes the same way ([`CDistCalculator::IsStillHeld`]): it gave the object no
distance to the root, so none needs clearing, and while the object is still held nothing it reaches can go.  Before
(until 2026-12-12) it cleared and walked like a heap from of an attached object: a pointer let go inside a tree
built before it is rooted, as a dialog is, walked all of the tree three times and left it no longer known held.
Letting go of every parent pointer in a tree of 3,280 went from 1,042 ms to under 1 (TestDistToRootUpdate, "Let go of
the parents in an unrooted tree", Release x64 on the host), and making and first painting DRGView's file chooser on the
HCP65, built before it is rooted, from 1,016M cycles to 400M.  Objects are meant to be attached to the root: one held
only from the stack is temporary, or an anomaly, so this is for the time a graph is built, not a way to keep one.

**Known held.**  An unattached object is known held from the stack when it has a stack from, or a from that is known
held and older (a smaller index) than it ([`CBaseObject::IsKnownHeldFromStack`]); following older froms always ends at
something held from the stack.  It is kept in the distance, as [`HELD_FROM_STACK_DIST_TO_ROOT`].  Objects are built
from older ones (a child added to its parent, a chain grown at its tail), so letting go of the stack pointer that held
an object while it was built leaves it known held through the older one, with no walk.  A distance to the stack was
tried first, but distances renumber whole subtrees as short-lived stack pointers come and go: building an unrooted
tree went from 30 to 119 ms.  Age ordering took building an unrooted tree beside a hub from 302 to 5 ms (2026-11-05,
TestDistToRootUpdate speed tests on the host).

**The walk** ([`CDistCalculator::CalculateFromTouched`]).  From the objects whose distance was cleared, it collects,
walking up their froms, everything detached from the root, counting those with stack froms.  None: all of them go.
All: none go.  Otherwise those reached from the stack are found breadth first from the ones pointed at by something
reached, and the rest go.  This walk keeps its own stack too.

**Walk stamps.**  What a walk finds about each object is kept in the object's [`CBaseObject::muiWalkStamp`]: the base
of the walk that last reached it ([`CObjects::StartWalk`], which steps by 8) plus a state in the low bits
([`WALK_STATE_TOUCHED`], [`WALK_STATE_DETACHED_WALKED`], [`WALK_STATE_REACHED_FROM_STACK`]).  A stamp from an older walk reads
as not reached, so nothing is cleared after a walk; when the stamps come round to 0 every object's is cleared once.
These replaced seven flags that each needed a clearing pass.  A walk that calls code that walks (a validator) can't
rely on its stamps afterwards, so validation keeps flags ([`OBJECT_FLAGS_TESTED_FOR_SANITY`],
[`OBJECT_FLAGS_DUMPED`]).

## Freeing

[`CObjects::FromRemoved`] is the one place that decides what is freed: every way a from goes (a [`Ptr`] repointed or
going out of scope, an entry removed from a collection, an object killed) unlinks it and then calls it.  It returns
straight away for the root, for an object already in the batch being freed, and for a stack from that went from an
object still attached; otherwise it runs [`CDistCalculator::Calculate`] and frees what that found completely detached.

The calculators are kept ([`CDistCalculators`], [`CObjects::StartDistCalculator`]): one for each calculation under way,
as the `Free`s a removal runs can remove pointers and start another before the first's result has been used
([`CBaseObject::KillInternal`] starts one too).  A calculator's arrays (what it touched, the detached objects, each
walk's own stack, the expected distances) are emptied between calculations, not freed, and one that grew past 1,024
elements gives its memory back when its calculation ends ([`CDistCalculator::Stop`]).  Made new for every removal,
their growing and freeing was 30-40% of a walk: keeping them took [`CDistCalculator::Calculate`] in HCP65's DRGView
from 218.9M cycles to 125.1M (2026-12-12).

### Order

[`CObjects::RemoveInKillOrder`] splits what is to go into two batches with [`CKillOrderCalculator`]:

- First the objects that nothing holds a Nes pointer to.
- Then those that are Nes pointed to, each after the others in the batch that hold Nes pointers to it, chains
  included (a component needs its panel, which needs its window).  A cycle of Nes pointers can't be ordered: it is
  logged as an error and freed in the order found.

Both keep the order the walk found the objects in, not their addresses, so `Free`s are called in the same order on
every platform and every run.

A Nes pointer says its holder uses the object in its own `Free`.  It is how an object that owns something made by
another keeps its maker alive until it has given it back: windows, canvases and clipboards hold their
[`CNativeWindowFactory`] by Nes [`Ptr`], a [`CSoundMixer`] its [`CNativeSoundFactory`], a [`CCircuit`] its
[`CCircuitSimulation`] (whose timeline its components take events off).  Makers of native resources are objects for
this reason ([Weak References](weak-references.md#makers-as-objects)).

### A batch

[`CObjects::Remove`] registers both batches with the [`CObjectRemovalContext`] before anything is freed: a `Free` that
lets go of more objects starts a removal, which is queued on the context and done after, and an object in a queued
batch isn't freed twice.  On a thread that isn't the objects' home thread the batches wait to be freed by it
([Objects and Threads](threads.md)).  Each batch is then [`CObjects::RemoveBatch`]:

| Step | Does |
|---|---|
| [`CObjects::SaveStoredDirty`] | saves the dirty objects that are in the database ([Codabase](../baselib/codabase.md)) |
| [`CObjects::DoneKill`] | marks each [`OBJECT_FLAGS_FREED`] and calls the destruction callback |
| [`CObjects::ClearWeakFroms`] | NULLs every weak reference to them |
| [`CObjects::FreeInternal`] | calls each object's `Free`, embedded objects first |
| [`CObjects::RemoveAllPointerTos`] | clears their pointers, unlinking the froms they gave |
| [`CObjects::RemoveAllHeapFroms`] | drops their own froms |
| [`CObjects::KillObjects`] | gives their memory back |

The batch is marked freed before any `Free` runs.  A `Free` that changes a [`Ptr`] then doesn't start a distance walk
through objects that are going anyway: [`CObjects::FromRemoved`] and both walks pass over freed objects.  Freeing 4096
objects whose `Free`s changed pointers took 33 s before and 61 ms after (2026-11-04,
`TestDistToRootUpdateFreeBatchChangingPointers`); the HCP65 IDE had hung on it.  For the same reason clearing a
pointer whose object is in the same batch only unlinks it ([`CEmbeddedObject::IsBeingFreed`],
[`CCollection::UnlinkFromUnlessFreed`]): before, freeing a hub's children searched the hub's froms once per child.

An object's pointers are cleared one at a time ([`CBaseObject::ClearPointerTos`]), each followed, when it may free,
by freeing what it detached.  Clearing them all and then freeing isn't safe: freeing one object can free another that
the pointers not yet cleared still point at.

### Killing one object

[`CBaseObject::Kill`] frees an object now, as though its last pointer had been set to NULL.  A stored object that is
still held is replaced by a hollow instead ([Codabase](../baselib/codabase.md)).  Otherwise
[`CBaseObject::KillInternal`] takes its froms off, works out what that detached, and frees it in kill order.  The
pointer fields of objects freed with it that pointed at it are put back first, so their `Free`s see it as they would
in an ordinary batch; the objects freed with it are stamped, so this is one comparison per pointer.  Collections
aren't put back: no `Free` reads a collection yet.

An object not allocated in [`CObjects`] (one on the stack) is freed alone: its weak references cleared, its `Free`
called and its pointers cleared in Nes order, then its froms dropped.

[`CBaseObject::Evict`] saves an object, never stored or changed, and always puts a hollow in its place.

### Shutting down

[`ObjectsKill`] (through [`CObjects::Kill`]) and [`CObjects::UnloadAll`] free everything in memory as one batch,
with [`CObjects::FreeAllInKillOrder`]: the kill order is calculated before anything is freed (freeing clears the Nes
pointers it looks for), dependants are freed before Nes pointed to objects, nothing is deallocated until every object
has been freed, and removals started meanwhile are queued on the removal context.  Before 2026-11-03 these freed in
index order, ignoring Nes pointers: a window could be freed before its canvas, which then found its factory NULL.

## Where froms are kept

### Objects and collections apart

Loading a big collection was quadratic: remapping a hollow's froms onto the loaded object, and validating froms, asked
each holder whether it pointed at the object, and a collection answered by scanning all its elements.  The design was
to split an object's heap froms into froms from objects and froms from collections, and later to have the collections
know where each member is.  The split came first (`TestObjectHeapFromsObjectsAndCollections` in
[`TestStandardLib/TestObject.cpp`]).  Sorted lookup in sets and maps, the other way to it, is too complex.

### Member locations

A collection with 64 or more members keeps where each member is, in a [`CPointerLocations`]
([`CCollection::mpcMemberLocations`]): open addressing from the member to any number of locations, made the first
time it is wanted.  What a location is depends on the collection: a slot for arrays and sets, the key for maps, a
copy of the key for indexes.  Removing or remapping a member is then [`CCollection::RemoveLocatedMember`] and
[`CCollection::RemapLocatedMember`], not a scan.  An array's members move when one is inserted; rather than move
every location with each change, the array says its members have moved ([`CCollection::HaveMembersMoved`]) and the
locations are made again when next wanted.

Before it, killing the members of an index that was still alive took 289, 1096 and 4817 ms for 4K, 8K and 16K members
(2026-11-05, host): quadratic.  The tables are on the collection's side, not a hint on each object of where it is in
its collection.

An object that is in one collection several times has a from for each entry; removing the entries removes that many
froms, and only the last can free the object ([`CCollection::RemoveObjectCopiesTryFree`]).

### Hubs

A hub is an object with thousands of froms: a window that every component points back at.  Once an object has 64 heap
froms it gets an [`SHeapFromHub`] ([`CEmbeddedObject::mpsHub`]): where each from is in its arrays, so unlinking one
isn't a search; and a from that was closer to the root the last time one was asked for
([`CBaseObject::HasHeapFromCloserThan`] starts there and stops at the first).  It goes again below 32 froms.
Profiling showed the cost was mostly [`CDistCalculator::HasCloserFrom`] scanning every from (about 56%), more than the
unlinking (about 35%).  The hub costs one pointer on every object, rather than a table elsewhere, which made every
object 8 bytes bigger on 64-bit hosts.  At depth 9 of the speed tests, letting go of a hub went from 533 to 1 ms and
freeing a batch from 4966 to 1776 ms (2026-11-05, host).

## Unknown collections

The unknown collections ([`CArrayUnknown`], [`CSetUnknown`], [`CMapStringUnknown`], [`CMapUnknownUnknown`],
[`CIndexUnknown`]) hold [`CUnknown`]s, not objects: nothing points back and nothing is freed by reachability.  They
share these rules:

- An element is saved with [`CUnknowns::SaveUnknown`] and loaded with [`CUnknowns::LoadUnknown`], which write and read
  a flag first saying whether it is NULL.  The arrays save every slot, NULLs too, so the count in the header matches
  and indices are kept; loading counts the non-NULL elements again.  A [`CMapUnknownUnknown`]'s keys are never NULL
  and have no flag; its values do.
- Putting a key that is already there replaces the value in place (and kills the old one if the collection kills its
  elements, unless it is the same value), or fails if the collection was made not to overwrite
  ([`CMapStringUnknown::Init`], [`CIndexUnknown::Init`]).  The flags that say so, [`MAP_COMMON_NO_OVERWRITE`] and
  [`INDEX_TREE_NO_OVERWRITE`], are set for "don't overwrite", so files saved before they existed load as overwriting,
  which they always did.
- [`CArrayCommonUnknown::AddAll`] counts only the source's non-NULL elements, and clears [`ARRAY_COMMON_IS_PTR_SORTED`]
  because the appended elements aren't in address order.

## Files hold their schema

A file of objects holds its schema, as a store does ([`CObjectSchema`]; [Codabase](../baselib/codabase.md)): each
class of its objects described, its fields by name and kind and the version of what its Save writes
([`CObjectClassDescription`]), with the writing program's schema name, major and minor version, and the sizes an
`int`, a [`size`] and a pointer have on disk.
The schema is per file, not with every object, so an object's record is as it is in a store but for its class, which a
file's record holds by name.

A file reads only in a program that would open its store: of the same schema name and major version, and with every
class the file holds as it was written with.  Which build the program is doesn't matter
([Every build writes the same](#every-build-writes-the-same)).  A file that isn't is refused whole.  Nothing is
matched by name, zeroed or passed over, because what a field a class has gained should hold can be costly and
complicated to answer.  Bringing a store or a file to a new version is the job of the [evolver](evolver.md).

- Writing, [`CExternalObjectSerialiser`] gives the file's schema the program's name and versions
  ([`CObjects::IdentifyFileSchema`]).  Each object's class, and the classes of the objects embedded in it, are added as
  they're first met ([`CObjectSchema::AddObjectClasses`]).  The schema goes after every object, in a chunk of its own,
  [`OBJECT_SCHEMA_CHUNK`] ([`CExternalObjectWriter::WriteSchema`]).
- Files of one object each ([`CMultiFileObjectWriter`]) have no single place for it, so their schema goes in a file,
  [`OBJECT_SCHEMA_FILE`], in the directory written to and in each folder an object was written into
  ([`CMultiFileObjectWriter::WriteSchema`]).  A reader of one file reads the copy beside it
  ([`CFileObjectReader::ReadSchema`]), and a reader of the directory the copy in it.  A writer whose files hold no
  schema ([`CExternalObjectWriter::HoldsSchema`]) writes none, and its files are read without a check.
- Reading, [`CExternalObjectDeserialiser`] reads the schema first ([`CExternalObjectReader::ReadSchema`]) and checks it
  against the program ([`CObjects::CheckFileSchema`]), as a store's is checked before its first use.  Each class is
  looked at in an object of it made for that and let go of, never in memory.  Its fields must be the same, field for
  field and in order, and its Save's version the same ([`CObjectClassDescription::Differs`] says the first
  difference).  A class only ever embedded is checked through the objects holding it.
- A file refused, or one holding no schema (written before files held theirs), is read with nothing read; the
  failure is logged and [`ReadNamedObjectFile`]'s `pbRefused` says so.  Otherwise each object is read
  ([`CBaseObject::LoadManaged`]), its fields being as written.
- What a class's own `Save` writes is a block in a file and in a store's record: its length and the version the class
  gives, [`CBaseObject::SaveVersion`] (0 until the class changes what it writes).  A block of another version than the
  class saves now isn't read ([`CBaseObject::LoadSaveBlock`]), so `Load` reads only its own; what it leaves of the
  block is passed over.  A file without a schema has no block.  A store's record has them so that the evolver, reading
  it by the schema it was written with, can pass over what an embedded object's `Save` wrote
  ([`CObjectWriter::HasBlocks`]).
- [`NamedObjectFileKind`] says whether a file holds a schema before anything is read (only the schema's chunk is), for
  a program that refuses older files without loading their objects (HCP65-Sculpt and ProceduralLib's material
  files): [`NOF_Described`] for one that does, [`NOF_Plain`] for one that doesn't, or [`NOF_None`] for no file or not
  a chunk file of objects.

Tested in [`TestStandardLib/TestDescribedObject.cpp`]: a file's schema made and read back; each way a class can differ
from its description (a field gained, lost, moved, changed in kind, its Save's version); a file written by one version
of a class refused by another, and one whose root class matches but an object it points to is of a class that gained
a field or saves a later version, refused with nothing left in memory and read again with the classes as they were; a
file without a schema refused, and one refused for another schema name or major version but read at another minor
version; each kind of file told apart without its objects being read.  The chunk file tests compare a file with the
one kept in `Input` byte for byte: a 64-bit build wrote that one, and every build's is the same.  In
[`TestStandardLib/TestObjectGraphSerialiser.cpp`] files of one object are written with a schema file in each folder,
and in [`TestStandardLib/TestExternalObjectDeserialiser.cpp`] a directory whose schema file is gone is refused.

[`TestStandardLib/TestPortableStore.cpp`] keeps a file and a store that a 64-bit build wrote, in
`Input/PortableStore`, of classes with a field of every kind whose size depends on the build.  Every build writes both
again, the file the same byte for byte and each of the store's records the same, and reads the kept ones.  Each build
then changes the PC's store, every field of one object and a number of another, and adds an object.  What it leaves is
compared with what the W65C816 left, which it also opens.  [`TestStandardLib/TestEvolver.cpp`] evolves a store a 64-bit
build wrote on every build.

## Every build writes the same

A store or a file of objects is the same whichever build wrote it: the 64 bit PC's, the 32 bit PC's, the 65C64's or
the W65C816's, as a Codabase's own files are ([Codabase](../baselib/codabase.md)).  So each opens on every other.  What
every build writes is what a 64 bit build always wrote, so that build's files are as they were.

This was built from PortableStoresPlan.txt, finished and deleted 2026-12-25; bfcc05f52 is the last commit that has it,
with the answers to its questions.

A schema records the sizes an `int`, a [`size`] and a pointer have on disk: 4, 8 and 8 on every build
([`CObjectSchema::HasSizesOnDisk`]).  A store or a file that a 32 bit build or the HCP65 wrote before this records its
build's own sizes and holds its fields in them, so it is refused on every build, that one included.  Nothing converts
it.

A field whose size in memory depends on the build has one size on disk ([`EUnmanagedDisk`], kept by its
[`CUnmanagedField`]):

- An `int` ([`U_SInt`]) and a [`uint`] ([`U_SUInt`]) are 4 bytes.
- A [`size`] ([`U_Size`]) and an [`lsize`] ([`U_LSize`]) are 8 bytes.
- A plain enum ([`U_Enum`]) is 4 bytes, made so as a signed or an unsigned number by its underlying type
  ([`UnmanagedEnumIsSigned`]): where an `int` is 16 bits an enum is signed or not by its values.  An enum declared a
  byte wide is a byte.  One declared two bytes wide couldn't be told from a plain enum where an `int` is two bytes, so
  it has no one size and is a logged error ([`CClass::UnmanagedEnum`]).
- A [`size`] whose values have names, as SupportLib's [`EChannel`] is, is declared with [`U_EnumSize`]: an enum of 8
  bytes, as a 64 bit build always described it.  [`U_Enum`] of a field that isn't an enum doesn't compile.
- An array of them ([`U_SIntArray`], [`U_SizeArray`]) is each element so.

[`WriteUnmanagedElements`] and [`ReadUnmanagedElements`] do it, for [`CBaseObject::SaveUnmanagedField`] and
[`CBaseObject::LoadUnmanagedField`].  A build whose field is already the size it has on disk writes and reads its
bytes, so a 64 bit build converts nothing.

- All ones in a size means "none" ([`MAX_SIZE`], [`MAX_LSIZE`]).  It is all ones on disk and reads as the build's own,
  so the largest size a build reads is one less than its [`MAX_SIZE`]: 65,534 on the W65C816.
- A value the reading build's field can't hold fails the object's load, logged with the field's name.  It is never cut
  short.

A class's description gives each field as it is on disk ([`CUnmanagedField::GetDiskSizeOf`]): an `int` is a 32 bit
integer of 4 bytes and a size a 64 bit one of 8 on every build, so a class is described the same by all of them.  A
raw pointer field isn't saved; it is described with 8 bytes on every build ([`OBJECT_DESCRIPTION_POINTER_SIZE`]) and
its size isn't compared ([`SObjectFieldDescription::Equals`]).

A struct of plain data ([`U_Data`]) is saved only if its type says how it is written ([`SDataOnDisk`]), in one of two
macros after its declaration:

- [`DATA_OF_FIXED_WIDTH`]: every member has a fixed width and any padding is a named member.  The struct is written as
  it is in memory.  Its size is given and checked when it compiles, so a build where it differs doesn't compile.
- [`DATA_OF_SIZES`]: every member is a [`size`], as in an [`SSizeVec2`].  Each is written as a [`U_Size`] field is.

A struct with neither may be a field of a class that is never saved, as most are (the UI's).  Saving or loading an object
with one is a logged error that names the field ([`CBaseObject::FailUncheckedField`]).  So is one with a
[`U_Float96`], whose size and format are the build's.

What a class's own `Save` writes is up to that class, so it follows the same rule with BaseLib's writes:

- An `int` or an enum is four bytes ([`CFileWriter::WriteSInt`]), and a count is four too
  ([`CFileWriter::WriteSize`]).
- An array of `int`s, or of structs of nothing else, is written with [`CArrayBlockBase::WriteInts`] and read with
  [`CArrayTemplateBase::ReadInts`], as the mesh classes do: a mesh's indices stay an `int` in memory, which on the
  W65C816 is 2 bytes, not 4.  [`CArrayBlockBase::Write`] writes elements as they are in memory, so it is for elements
  of fixed width.
- An array of anything else whose size differs is written an element at a time, after a header with the element size
  a 64 bit build has ([`CArrayBlockBase::WriteAllocatorAndHeader`]).  [`CChannels`] does so: a [`CChannel`] is
  [`CHANNEL_FILE_SIZE`] bytes.
- A `Load` that returns false is logged with the object's class, and the object isn't loaded
  ([`CBaseObject::LoadSaveBlock`]).

Tested in [`TestStandardLib/TestPortableStore.cpp`]: each kind of field at every width a build has in memory, its
limits written and read, one past them refused, and all ones kept; and a file of an object with only such fields, kept
as a 64 bit build wrote it, which every build writes byte for byte, and reads.
[`TestSupportLib/TestPortableSaves.cpp`] does the same with a mesh and its details, a modifier stack, an unwrap, a
virtual texture and an image.

## Validation and tests

In Debug builds every change is followed by [`CObjects::ValidateObjectsConsistency`], which walks memory once.
[`CBaseObject::ValidateCanFindRoot`] checks each distance locally: an attached object's closest attached from is
exactly one closer, and an unattached object has no attached froms; checked for every object, that is the same as
every object finding the root by its shortest path, without walking to it.

[`TestStandardLib/TestDistToRootUpdate.cpp`] checks the distances against a breadth first search from the root
after every step of random graphs (through arrays, sets, indexes and maps, freeing as it goes), and has the hub,
back-pointer, alternate-path, long-chain and unattached cases and the speed tests; on the 65C64 and W65C816 it runs
with smaller sizes.  The speed tests turn validation off.  Code that builds many objects at once (a font's glyphs)
does the same, [`CObjects::DisableValidation`] then [`CObjects::EnableValidation`] and one
[`CObjects::ValidateObjectsConsistency`]: validating after every change made TestFont take about 490 seconds.
Objects are allocated from free lists (the unknowns' [`CMemoryAllocator`]), so AddressSanitizer doesn't see a use
of an object after it is freed.  The free order is tested in
[`TestStandardLib/TestObjectFreeOrdering.cpp`].

## What profiling and the review changed

The design above is mostly the result of three rounds of work in October and November 2026.

**The review of 2026-11-03** looked at objects, pointers and memory in StandardLib and what uses it.  It fixed
`PointTo`'s order and the shutdown order (above); made the classes that held [`Ptr`]s outside the stack-or-field rule
into objects ([`CCircuitSimulation`] and LogiCim's editor classes, dialogs, the mesh cacher, InputLib's
[`CInputDataFormat`] and its holders) or gave them raw pointers; made native canvases' images own their pixels, so a
kept image no longer outlives them; and found the native window factory killed before [`ObjectsKill`], fixed by making
the factories objects (2026-11-16).

**Speeding up the distances** (2026-11-03: as fast as possible, keeping them exact).  Each change was kept
only if a test failed without it or it was measured faster.  On a focus sweep over a three-way window tree
(RelWithDebInfo):

| Change | Without | With |
|---|---|---|
| All of them, depth 7 | 5647 ms | 22 ms |
| All of them, depth 8 | 47.9 s | about 195 ms |
| Breadth first queue when a from is added, depth 7 | 4660 ms | 23 ms |
| Skipping objects the cleared from was no closer than, depth 7 | 1201 ms | 23 ms |
| [`CDistCalculator::HasCloserFrom`] instead of a walk to the root, depth 8 | 356 ms | 186 ms |
| The expected distances as a heap, reattaching a tree | 14 ms | 2 ms |

Hovering in a 200-row WindowLib list went from 262 ms to 0.6 ms per move.  The random freeing test found a map that
added a second key from when a key was put again, so the key was never freed.

**The cleanup of 2026-11-04 and 2026-11-05** ("memory management code is becoming a bit tangled").  Each
container writes one walk of its pointers ([`CEmbeddedObject::BaseGetPointerTos`]) instead of about ten; the walks
moved from the objects into one [`CDistCalculator`], the objects keeping only access to their froms, pointers,
distances and flags; walk stamps replaced the walk flags; [`CObjects::FromRemoved`] replaced seven free entry points;
the kill order stopped sorting by address; embedded objects read their container's distance and flags instead of
copies; and the hubs, member locations and known-held distances above were added.  Dead paths went with it.

## Not done

- An object built bottom up (an older object held only by a newer one) isn't known held, so letting go of a stack
  pointer to it still walks.
- A `Free` that reads a collection freed in the same kill as the object being killed doesn't see that object: only
  pointer fields are put back ([Killing one object](#killing-one-object)).
- Test-only methods (`TestGetPointerTo`, `TestRemoveHeapFrom` and others) are still members of the classes.
- Test helper structures in TestLogicimLib and TestMicroprocessorLib hold [`Ptr`]s outside the stack-or-field rule;
  left as they are (2026-11-03).
- A mesh with polygons, or with a skin in use, can't be saved on any build: a polygon's faces and a vert's weights are
  arrays embedded in the element, whose write isn't done ([`CArrayTemplateEmbedded::Write`]).
- Nothing chooses objects to put out of memory to make room.  [`CBaseObject::Evict`] puts one out when the program says
  so ([Codabase](../baselib/codabase.md)), and refuses a transient one.
- Copying objects by serialising them (undo snapshots, an object clipboard) would drop their transient pointers, as
  saving does.  No such copy exists (copies are made by hand), and none is written until that has a solution.
- The database's garbage collector, not yet built, would run offline, so it may delete a stored object that only a
  running program's transient object holds.  That is accepted: OT allocations keep the UI's objects out of the
  database.
