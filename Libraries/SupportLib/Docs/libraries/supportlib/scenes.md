# Scenes

A scene is what is in a world, in floats: instances of meshes; the connections that place them; skeletons and
animations; lights; cameras; and particles.  SupportLib holds the scene and reads and writes scene files.  A renderer
draws what is converted from it, one way: from the description to what is drawn.  Two renderers do: the fixed point
raster renderer (RasterLib, through RasterRenderLib) and a Vulkan one (VulkanLib), both behind RenderLib.

The plan it was built from, [`ScenePlan.txt`], is kept as the record that code, tests and pages cite by step; what
was left of it (in-place updates, a 3ds Max exporter, the questions it left open) is planned in
[`SupportLibPlan.txt`], each item for when something needs it.  Vulkan in a window was built from
[`WindowLib/Vulkan.txt`].  [`ScenePlan.txt`] also holds what converting and rendering the old scene files found, file
by file.  Where it and this page differ, this page follows the code.

## Objects

| Class | What it is |
|---|---|
| [`CScene`] | Instances, lights, cameras, animations and particles.  Everything else is reached through what uses it. |
| [`CInstance`] | One thing in the game, one character say: its connections, its meshes and, shared, its skeleton. |
| [`CInstanceMesh`] | A mesh in an instance: a shared [`CMeshEditor`], the instance's connections the mesh's matrices use, and materials in place of the mesh's defaults. |
| [`CConnection`] | Something spatial that meshes, lights, cameras or game information hang from: a local and a world matrix, a parent, and the bone it plays, if any. |
| [`CSkeleton`], [`CBone`] | Bones shared by every instance of a character, parents first. |
| [`CSceneAnimation`], [`CConnectionAnimation`] | Tracks of keys ([`SConnectionKey`]: a time and a local matrix) that play together. |
| [`CAnimationPlayer`] | Plays an animation: its time, speed and whether it loops.  The app's, not the file's. |
| [`CLight`], [`CCamera`] | Not instanced: each has its own connection. |
| [`CSceneParticles`] | Points, as a field of stars is. |
| [`CSceneInstances`] | Instances of one mesh that come and go, a game's bullets say.  The app's, not the file's. |

Two characters are two [`CInstance`]s that share their meshes and their skeleton and are drawn in different places.
Shared data can't point at a connection, as each instance has its own, so what an instance uses of shared data is in
an object of the instance's: a [`CInstanceMesh`] holds the shared editor and the instance's connections that its
matrices use, one for a rigid mesh and one per matrix for a skinned one.  A skinned mesh's weights number its own
matrices, which is why the connections are per mesh.  Lights and cameras are too small to be worth sharing: two
lanterns are two [`CLight`]s, and a lantern carried by a character has a connection whose parent is the hand's.

Names are [`CChars`], not object names, as many things in a file share one.  A scene reaches meshes, materials,
images and connections only through what uses them, so one nothing uses isn't kept from a file.

### Instances that come and go

A game's bullets come and go many times a second.  [`CScene::AddInstance`] puts an instance of one mesh where a
matrix says: one connection of its own, no parent and no skeleton, named for the mesh.  [`CScene::RemoveInstance`]
hides such an instance ([`CInstance::Hide`]) and keeps it, still in the scene's instances, as a spare of its mesh
([`CSceneSpares`]); the next [`CScene::AddInstance`] of that mesh shows the spare again, where it's told, rather than
making another.  Once there have been as many at once as there will be, nothing is made or freed, and, as a hidden
instance is still in the scene, a renderer keeps its mesh's render mesh while none is shown.  Any other instance
leaves the scene.  The renderers draw only instances that are shown, and a scene file doesn't keep whether one is.
[`CSceneInstances`] does this for one mesh: between [`CSceneInstances::Begin`] and [`CSceneInstances::End`] each
[`CSceneInstances::Place`] moves the next instance shown to where it's told, or adds one, and the end removes those
that weren't placed.  Star Control Redux and Into Oblivion place their ships, shots and enemies this way each frame.

### Connections

Matrices are row major with vectors on their left.  [`CConnection::UpdateWorldMatrix`] makes the world matrix the
local one times the parent's world matrix, parents first, and sets the parity (whether it mirrors);
[`CScene::UpdateConnections`] does all of a scene's, each shared parent once.

### Skeletons

A [`CSkeleton`] is shared and holds its [`CBone`]s parents first; a bone is added only at the end, so none moves.  A
[`CBone`] doesn't change once built: its name, its parent bone, its rest local matrix and its index.  Bones are known
by what they are, not where they are: a [`CConnection`] has the [`CBone`] it plays (none for what isn't a bone), and a
skin holds the [`CBone`] each of its matrices is, so a bone added later breaks no clip or skin.

[`CInstance::MakeBones`] gives an instance a connection for each bone, in the skeleton's order, starting at the
bone's rest matrix, its root bones hanging from a connection of the instance's own.  [`CInstanceMesh::BindBones`]
finds the connections a skinned mesh's bones are played by; a bone the instance hasn't got is logged once and the
mesh isn't drawn.  The bound connections are a cache: a file doesn't hold them.

### Animation

A key is a connection's local matrix, relative to its parent's, so a parent carries what is animated: Goober walks
on the spot and its instance's connection moves it.  Between two keys each is split into scale, rotation and position
([`Float4x4Decompose`]), blended (the rotation by slerp) and put back; what the split loses, a slight shear, is
blended straight, so each key is itself at its time and nothing jumps.

A [`CSceneAnimation`] is one of two kinds, never mixed:

- a skeleton's, each track moving a [`CBone`]: it moves nothing until a [`CAnimationPlayer`] is bound to an
  instance with that skeleton, so any number of instances share one walk;
- the scene's own, each track moving its [`CConnection`]: ships flying about, planets, a camera's dolly.

A track holds what it moves, the bone or the connection, as a [`Ptr`].

A fixed connection in a shared clip would move the first instance's connection whichever instance played it; that is
why they aren't mixed.  [`CAnimationPlayer::Apply`] sets local matrices, and [`CScene::UpdateConnections`] then the
world ones.  A player's speed ([`CAnimationPlayer::SetSpeed`]) plays an animation faster or slower; to change the
animation itself, [`CSceneAnimation::ScaleTime`] multiplies every key's time, so 2.5 makes it last 2.5 times as long.

### Mesh editors

A [`CMeshEditor`] holds a mesh and its modifier stack ([`CMeshModifierStack`]).  [`CMeshEditor::GetOutput`] is the
mesh with its modifiers applied (the mesh itself with none), and three counters
([`CMeshEditor::NumStructureChanges`], [`CMeshEditor::NumShapeChanges`], [`CMeshEditor::NumModifierChanges`]) say
what changed.  [`CMeshEditor::ClearOutput`] lets the output go once it is cooked, and [`CMeshEditor::Collapse`] makes
the output the editor's mesh (the same mesh object) and removes the modifiers.  A shape is a modifier, collapsed to
edit its faces.

Modifiers are [`CObject`]s, made by [`CMeshModifierStack::AddModifier`] and freed with their stack, so one can hold a
[`Ptr`] (an isosurface holds its shape: [Shapes](shapes.md)).  Polygons and smoothing groups are opt-in details of
[`CMesh`], so big meshes don't build connectivity for every face; an edge is hidden when the faces on both sides are
in one polygon ([`CMeshPolygons::GetFaceEdges`]).  Edge visibility and selections stay on the editor: they are what
the user sees and does.

A mesh is edited in place.  [`CMesh::SetPosition`] and [`CMesh::SetPositions`] put positions at a place (the second
moves the others as far as the first, so they keep their shape); [`CMesh::MovePosition`] and [`CMesh::MovePositions`]
move them by an offset, and [`CMesh::SetAllPositions`] puts every one where it is given.  The flat normals of the
faces they touch are made again, and with smoothing groups in use the corner normals too.  [`CMesh::RemoveFaces`]
keeps every detail in step (normals, UV layers, colours, materials, smoothing groups, polygons) and makes the
connectivity again from the faces kept ([`CMeshConnectivity::Rebuild`]); a polygon left in pieces becomes polygons of
the same name ([`CMeshPolygons::SplitPieces`]).  [`CMesh::RemoveCorner`] removes the faces that use the corner,
leaving the hole, then the corner: the corners after it move down one, with their skin.  The editor's forms of these
keep its selections and edge visibility, an edge by its two corners.

An editor is saved through the object system with everything its [`CMeshEditor::Class`] and its stack's declare: the
mesh, the modifiers with their settings and the output if it was made, so a loaded editor draws without running its
stack ([`CMeshModifierStack::Save`]).  The mesh's details are embedded objects, each saved once by the object system.

[`CMeshEditor::Scale`] scales the editor's own mesh, the start of the stack, as an edit like
[`CMeshEditor::SetPosition`].  A source modifier ([`CMeshBoxEditor`] and the others) adds its shape to the mesh it is
given, so it comes out at its own size after a scale.  How large a thing is in the world is its instance's
connection's.

#### What modifiers keep

Modifiers keep everything a mesh has, rather than refusing a mesh with UVs, skin or materials, as every mesh in a DRG
has them.  One that builds a mesh from other faces gives [`CMeshModifier::BuildFromFaces`] what it changes, in an
[`SMeshRebuild`]: the new corners, the corners of each old face, and any new normals or skin weights it makes.  A
face's UVs, colours and material belong to the face, and are read in the order of its corners.  Modifiers that only
change normals, and shapes, keep everything without it.

- Weld ([`CMeshWeldCorners`]) keeps corners in the same place apart when their skin weights differ, as a joint's must.
  A welded corner has the weights of the corners it was made from, which are all the same.
- Corner merge ([`CMeshCornerMerge`]) gives a cell's corner the weights of its corners mixed equally
  ([`CMeshSkinVert::Mix`]), as its position is their average.  Each face keeps its UVs, so a texture slides by less
  than a cell, which is about a pixel.
- Fix reversed ([`CMeshFixReversed`]) turns a face's UVs, corner normals and colours with its corners.
- Merge normals ([`CMeshMergeNormals`]) changes only normals, as ProceduralLib's shape normals do.

This was built from RebuildKeepsDetailsPlan.txt, which ended with the commit that deleted it.

#### Tessellate and Displace

Tessellate ([`CMeshTessellate`]) divides each face into four, cutting its edges in the middle, as many times as it's
told (3ds Max's Tessellate, by edges with no tension).  The surface stays as it was: it gives a modifier above it
corners to move.  It keeps every detail but polygons, and a middle is half way between its edge's ends in each.  Past
[`MESH_TESSELLATE_MAX_FACES`] faces it divides no further.

Displace ([`CMeshDisplace`]) moves each corner along its normal by a texture's height there, times its amount.  It moves
the surface, never the object.

- The height is a [`CSolidTexture`]'s, given by the program that holds the modifier ([`CMeshDisplace::SetTexture`]), or
  one for each of the mesh's material slots ([`CMeshDisplace::AddSlotTexture`]).
  HCP65-Sculpt gives an object's own material's.
- It adds no corners.  A mesh coarser than the texture's detail is divided first.
- The texture is sampled over the shortest edge at the corner, so what's finer than the mesh is averaged away.
- A corner on a sharp edge moves out between its faces, so the mesh stays closed.
- Its normals are made again from the moved faces.  Faces that shared a normal at a corner still do, so what was
  sharp stays sharp and what was smooth stays smooth.

A surface meshed from a shape is better displaced as a shape (ProceduralLib's [`CShapeDisplaced`]), as its mesher puts
corners where the moved surface needs them.

#### XForm

XForm ([`CMeshXForm`]) scales a mesh along its axes, turns it about them (x, then y, then z), then moves it, as 3ds
Max's does.  HCP65-Sculpt's Reset XForm puts an object's scale and turn into one, so that its own are plain.

- The normals are moved as the surface is, which isn't as its points are where the scales differ.
- A scale below nothing along one axis, or three, mirrors the mesh.  Its faces are then wound the other way round, so
  they still face outward.  Its polygons aren't kept.
- A skin's matrices aren't changed.

#### Edge collapse

Edge collapse ([`CMeshEdgeCollapse`]) leaves seams where they are.  A seam is an edge between faces of different
colours or materials, or one whose UVs or corner normals differ at either end.  A corner on a seam joins only along
it, moving to the corner it joins.

A corner joined to another at a new place gets the UVs, normal and skin weights of the face it lands on, mixed as that
face mixes them.  Edge collapse doesn't make a join that would:

- turn a UV triangle over;
- change the skin weights where either corner was by more than the modifier's limit, so a joint keeps the corners
  that make it bend;
- leave a corner's normal facing away from its face when it didn't before, as the face would then be lit from
  behind.  A corner that stays keeps its normal while the faces round it turn.

The last check matters where a mesh folds tightly, as Goober's sleeve ends do.  Simplified to a tenth of his size, 45
of their front corners' normals faced away from their faces without the check; 20 did before simplifying, and 14 do
with it.  The check keeps 940 of his 1,534 faces in the modifier panel, rather than 840.

Each part keeps some of its faces: a closed part at least four, an open part at least one.  So the 30 flaps of two
triangles on Goober's sleeves, each side a part of its own, aren't simplified away: 988 faces are kept at 10%, rather
than 940.

With its UV and normal weights above 0, edge collapse joins two corners with no seam where their shape, UVs and
normals together cost least, and gives the corner the UVs and normal that cost least there (Hoppe's attribute
quadric).  Its maximum error still limits only the shape.  Its plan, [`EdgeCollapseAttributesPlan.txt`],
records how this was built, step by step, with its measurements.

Edge collapse compares UVs and normals exactly, so values that differ only by rounding make a seam; [`CMeshQuantise`]
goes before it to prevent that.  It puts UVs, positions and corner normals on grids: each value goes to the nearest
multiple of two to the power of its kind's exponent setting (BaseLib's [`RoundFloat`], as the OBJ writer rounds), or
a kind is left as it is ([`MESH_QUANTISE_NONE`]).  It keeps every detail.  With [`CMeshWeldCorners`] after it, corners
that were only near each other join.  A value near the middle of a step can still land on either side of it, so the
step is to be much larger than the noise.

A stack is changed as 3ds Max's is:

- [`CMeshModifierStack::InsertModifier`], [`CMeshModifierStack::RemoveModifier`] and
  [`CMeshModifierStack::MoveModifier`] put a modifier where it goes.
- [`CMeshModifierStack::SetEnabled`] turns one off, so the output passes it over.
- [`CMeshModifierStack::SetShown`] makes the output of only the first so many, as "Show end result" off does
  ([`MESH_MODIFIER_STACK_ALL`], every one, by default).
- [`CMeshModifierStack::SetAlwaysShown`] says a modifier is always shown: if it's on, it runs though it's past the
  count.  These are a program's own modifiers that finish the mesh for whoever draws it, as HCP65-Sculpt's unwrap and
  bake.

The flags are the stack's, one set for each modifier, not the modifier's.  One modifier can be in many stacks (an
instanced modifier), on in one and off in another.  The flags and the count shown are saved with the stack, the flags
as each modifier's bits ([`MESH_MODIFIER_ENABLED`], [`MESH_MODIFIER_ALWAYS_SHOWN`]).  So a stack saved before always
shown existed reads as it was.  Each of these is a change, as a modifier's own settings are after
[`CMeshModifierStack::Touch`].

A modifier describes its settings for a panel to show ([`CMeshModifier::NumParameters`], [`CMeshModifier::GetParameter`]):
an [`SMeshModifierParameter`] each, its name, its kind (a float, a whole number, a bool or a choice of names), what it
measures (a distance, an angle, texels per unit) and the range it is shown over, written by hand for each modifier.
[`CMeshModifier::GetParameterValue`] and [`CMeshModifier::SetParameterValue`] read and write one as a number, an angle in
degrees whatever the modifier keeps.  A distance's range and default are shares of a size, as a distance that suits one
mesh is far too small for another: [`CMeshModifier::SetParameterDefaults`] is given the size (a scene's radius).  A
primitive's dimension is a length instead ([`MMPU_Length`]), in the mesh's own units.  A seed ([`MMPU_Seed`]) measures
nothing: any number is as good, so a panel shows a button beside it that takes the next.  Edge collapse, corner merge,
displace, merge normals, quantise, smooth groups, tessellate and unwrap describe theirs.  So do the source modifiers,
by 3ds Max's names for them: the box, sphere, geosphere, cylinder, cone, tube, torus, capsule ([`CMeshCapsuleEditor`]), plane, disc and
ring.  [`MeshModifierList.h`] lists the modifiers a panel can add, by name: those that change the mesh they're
given, not the source modifiers or [`CMeshBake`].

Pose (skinning) is per instance and never changes the shared [`CMesh`].  [`CInstanceMesh::Pose`] poses the editor's
output in floats, positions only, for what needs a posed mesh in main memory (physics), with or without a renderer;
[`CInstanceMesh::GetPalette`] gives the matrices a renderer poses with.

## Scene file

The goal behind the plan is a file that meshes and whole scenes can be saved to, simpler than the object graph, so
that an exporter can write it with no object system.  The old exporter filled engine objects and called their Save,
so its format was whatever those classes were at the time.

[`CSceneFileWriter`] and [`CSceneFileReader`] are calls, not a model in memory (begin a mesh, write its positions,
its faces, end it), over [`CChunkFile`], and use only BaseLib.  A reader that isn't open reads nothing: it has failed
([`CSceneFileReader::Failed`]).  [`SceneFileGeneral.h`] describes the
format; [`CScene::ReadFile`] and [`CScene::WriteFile`] fill and write a scene, and [`SceneFileMesh.h`] a
mesh in an editor.  A read can be followed from another thread: given a [`CWorkProgress`], [`CScene::ReadFile`] tells
it how far it has got, each list in the file its share of what a skinned, walking figure's read takes on the HCP65
(a scene without one of them goes past its share at once).  The extension is .DRG; the chunk file's user ID says it
is a scene file and a required chunk holds its version (2 since skeletons, which are a Skeleton chunk; a reader
refuses a version it doesn't know, including 1).

The lists a read or a write keeps while it runs are [transient objects](../standardlib/objects.md#transient-objects),
never saved.  What a read makes (skeletons, connections, images, meshes, instances, particles) is made as the scene
is, persistent or transient (`TestSceneReadLifetime`).

The loader and saver [`CScene::ReadFile`] and [`CScene::WriteFile`] make are
[transient](../standardlib/objects.md#tools-that-are-transient) tools, made for one read or write.  The loader
makes everything it reads with the scene's lifetime, which [`CScene::ReadFile`] gives it, so a saved scene reads
saved meshes and instances and a transient one transient ones (`TestSceneReadLifetime`).

The rules that keep it from going the way of the old files:

- Each attribute is a chunk of its own (Positions, Normals, UVs).  A new attribute is a new chunk; readers ask for
  chunks by name, so an old file gets a default and an old reader ignores a new chunk.  The version changes only
  when that isn't enough.
- No struct is written whole: only fixed size types, no sizes, no pointers.
- References are indices into lists in the same file, checked by the writer when the file closes.  The writer also
  checks that every bone referred to is in its skeleton.
- Every result is checked.  A failure sticks, and Close then fails and leaves no file.  (Melee.DRG's faces were lost
  because a Save's result was ignored.)
- [`CChunkFile`]'s own layout must stay put: TestSupportLib's Input/Scene/Sample.DRG uses every chunk and fails its
  test if the bytes change.

Faces are polygons, a triangle being a polygon of 3.  Modifier stacks are not in the format: it holds final meshes,
as a Max scene arrives with its modifiers applied.  The conventions, settled by rendering the old files: a scene is
right handed with y up, a polygon goes anticlockwise, a v of 0 is an image's top row, cameras look along their
connection's -z with y up, lights shine along -z, and a field of view is horizontal.  Every mesh is right handed with
y up and -z forward, as a scene file is: readers of other conventions turn what they read (the VRML reader turns
KiCad's z up), and [`CRasterCamera::SetOrbit`] yaws about y.  Going through a [`CScene`] and back, a file stays the
same byte for byte.

A scene file is made smaller by the `DRGShrink` tool (`Tools/DRGShrink`): `DRGShrink [--size <pixels>] [--triangles
<count>] [--weights <change>] [--time <scale>] <in.DRG> <out.DRG>`.  It shrinks each image of the meshes' materials
to `--size` on its longer side with the box filter ([`ResampleBox`]), making its mip levels again if it had them,
and reduces each mesh by edge collapse to its share of `--triangles`.  The collapse takes an error, not a count, so
the tool searches for the smallest error that gets there: doubled from a hundred-thousandth of the mesh's size until
the count is reached, then the bracket halved twenty times.  `--weights` is the collapse's skin weight limit, 1
unless given: Goober at a quarter of its faces can't get there at 0.25 and bends its face out of shape at 0.5.
`--time` scales every animation's keys' times ([`CSceneAnimation::ScaleTime`]): 2.5 plays them 2.5 times slower.  The
same input gives the same file byte for byte.  Goober (34.4 MB, 6,134 faces, two 2048 and one 1024 square images)
at 256 pixels and 1,534 faces is 1.34 MB, in about a second.

OBJ is kept for plain meshes ([`SaveOBJ`] and the OBJ reader: positions, normals and one UV layer).  It carries no
smoothing groups, reads no holes, materials or object names, and rounds positions to 1/65536 (about 0.015 mm in
metres), so it isn't lossless for KiCad's metre exports.  A whole scene can be written as one too, for programs that
read nothing else: each instance's meshes where they are in the world, named, with an MTL file of the materials'
colours and a PNG of each diffuse image beside it.  There a V goes up an image, as other programs have it, and not
down as a mesh's does.  None of the open formats fits as the main one: OBJ has no
skin, animation or hierarchy; glTF no polygons, smoothing groups or Blinn materials; FBX is closed; and COLLADA and
USD are large.

The old files (Into Oblivion's, Star Control's Melee.DRG and Test.DRG, and Goober.DRG) were converted once by
[`OldDragonLib/OldDragonConverter.h`], run by [`ConvertOldDragon/ConvertAll.py`]; OldDragonLib stays in the
repository, out of the regular builds, in case a conversion mistake turns up.  Quirks are fixed in the converter and
never reach a new file.  [`RenderSceneFile/RenderSceneFile.cpp`] draws scene files with the raster renderer.

## From a scene to what is drawn

Nothing in the scene knows a renderer exists, and a renderer only sees what it is given.  What the renderers make
(render scenes, render meshes, cooked meshes, textures, frames) is
[transient](../standardlib/objects.md#transient-objects): made again from the scene, never saved.

| Library | Holds |
|---|---|
| SupportLib | The scene.  Knows nothing of renderers. |
| RenderLib | Cooking ([`CCookedMesh`]), the abstract [`CRenderFactory`], [`CRenderer`] and [`CRenderMesh`], [`CRenderScene`], and [`CRenderLines`]. |
| RasterRenderLib | The raster renderer's factory: converts floats and scene types into what RasterLib wants. |
| VulkanLib | The Vulkan renderer's factory. |
| RasterLib | A standalone fixed point renderer: takes integers and draws, with no scene at all.  It includes only BaseLib and StandardLib. |

Transforms with parents, lights as objects, keyframes and time, and a list of what is in the world stay out of
RasterLib.  Drawing features in fixed point go in RasterLib; whatever touches floats or scene types goes in
RasterRenderLib, which is a library of its own so that RasterLib depends on neither RenderLib nor the scene.  A
[`CScene`] never creates a [`CRasterMesh`].

The rasteriser allocates everything a frame needs before it draws any of it ([`CRasteriser::GrowInstances`]).  Without
the memory, its Draw returns false and leaves the target as it was.

A mesh goes through four stages:

| Stage | When | What |
|---|---|---|
| Run the stack | When it changed | [`CMeshEditor::GetOutput`]. |
| Cook | When it changed | [`CCookedMesh::Cook`]: unique vertices, submeshes by material slot and how they're blended, skin weights as floats (normalised, most first), bounds.  Plain, for any renderer. |
| Create | Per device | The factory's [`CRenderFactory::CreateMesh`]: a raster or Vulkan render mesh from the cooked mesh. |
| Extract and draw | Every frame | A frame turns connections, camera and lights into what its renderer draws. |

A cooked mesh keeps positions and normals as streams of their own, so a change of shape or pose need only touch them,
and a table from its vertices to the mesh's corners for updating it in place.

Each frame [`CRenderScene::Update`] walks the scene and looks at the editors' counters; nothing has to notify it.  It
makes a render mesh for each editor the instances use, hidden ones too (one for an editor many share), a new one
when the editor's structure, shape or modifier counter moves, and lets go of one no longer used.  A render mesh is
never changed in place.  Cooking and making a render mesh are done on the thread that draws, unless whoever made the
output on another thread gives it cooked ([`CRenderScene::SetCooked`]) or as a render mesh
([`CRenderScene::SetMesh`]); with [`CMeshEditor::SetOutput`] a stack takes an output made elsewhere.  Sculpt's
baker and the emulator's board model loaders do this.  Until the new mesh comes, [`CRenderScene::KeepMesh`] has the
one drawn stand for an editor changed since, so that the change isn't made on the thread that draws as well:
Sculpt's page keeps its mesh so when its modifier stack panel changes the stack.

An instance may have materials of its own in place of its mesh's ([`CInstanceMesh`]'s mapMaterials, slot for slot).
Both renderers draw them: the instances of one editor with the same list share a render mesh made for that list, and
[`CRenderScene::GetInstanceMesh`] is the one a frame draws an instance with.  A list that names only the mesh's own
materials, as a file writes for every instance, needs no other render mesh.

One cooked mesh serves several lists where it can.  [`CCookedMesh::Dress`] puts another material on its submeshes if
its vertices would be the same, as they are for another colour; one that blends otherwise, reads another UV layer or
brings a tangent space bump is cooked again from the output.  A material is told from another by its object, so
changing one in place isn't seen.  In a scene with a virtual texture such an instance is drawn with its materials'
own images.

Lifetimes: a render mesh holds a Nes pointer to its [`CRenderer`], so every mesh is freed before the renderer and the
pointer is still valid in the mesh's Free (only a cycle made entirely of Nes pointers can't be ordered; see
[`TestStandardLib/TestStandardLib/TestObjectFreeOrdering.cpp`]).  The factory ([`CRenderFactory`]) isn't an object in
the graph: what draws holds it as a plain field ([`CViewedScene`] holds one of each), and it outlives
everything it makes: [`CViewedScene::Free`] lets go of its render scenes and renderer, and with them the meshes, before
it kills the factories.  A mesh's Free shouldn't read a collection on the renderer: after an explicit Kill only pointer
fields are put back for it.  Textures are held by the meshes drawn with them and found by their renderer weakly, so a
texture is freed with the last mesh that uses it ([Weak references](../standardlib/weak-references.md)).

Renderers, render meshes, render scenes and cooked meshes are
[transient](../standardlib/objects.md#tools-that-are-transient), made again each run from the scene, so
[`CRenderFactory::CreateRenderer`] and [`CRenderFactory::CreateMesh`] take no lifetime.  Sculpt's bake holds its cooked
mesh through a transient pointer: after a load it is NULL, and the draw cooks the mesh again.

How a triangle is drawn over what's behind it is its material's opacity ([`EMaterialOpacity`], saved in the scene
file's Opacity chunk): opaque; blended by its alpha ([`MO_Translucent`], [`MO_Transparent`]); or added to it
([`MO_Additive`]).  [`MO_Unknown`], which a material has unless set, blends a triangle whose diffuse colour's alpha is
below one.  The cook groups submeshes by it ([`SCookedSubmesh`]).  Both renderers draw every opaque triangle, then the
transparent ones the farthest instance first (by the depth of the middle of its bounds), then the additive ones in any
order, none of the last two writing its depth.  Within one instance the order is as stored, so a transparent mesh that
overlaps itself can still be drawn wrong.

### Two sided materials

A material marked two sided ([`CMaterialProperties`]' mbTwoSided, the scene file's TwoSided chunk, written only when
it's set) has its triangles drawn from behind as well: a leaf, cloth, paper.  From behind, a triangle is lit by the
normals opposite its own, so it looks as a triangle of its own facing the other way would.  Any other material's backs
are passed over.

- The cook gives each submesh its material's ([`SCookedSubmesh`]).  An instance's own material may be two sided where
  the mesh's isn't.
- The rasteriser works a two sided mesh's vertices out twice, the second time by the opposite normals, and each triangle
  takes the shades of the side it shows.  A mesh with none costs nothing more, and draws the same bytes.
- Vulkan draws a two sided submesh with nothing culled.  Its vertices give the back's shade beside the front's, and each
  pixel takes its side's.
- A bump image's normal is turned round for a back, in both.

[`TestVulkanLib/TestVulkanFrame.cpp`]'s TestVulkanFrameTwoSided draws a square's back beside a one sided square facing
the other way, in both renderers, with and without bumps, lights of each kind and mirroring.

### Particles

Particles ([`CSceneParticles`]) are drawn by both renderers as squares facing the camera ([`MakeParticleQuads`]): each
a particle's radius each way, never less than a pixel and a half across, of its set's material's diffuse image tinted
by its colour times its intensity, unlit, and blended as the material says.  A set with no material is drawn with a
white disc; [`MakeParticleMaterial`] makes it, and the soft additive glow Goober's stars are given in the tests.  The
rasteriser makes the squares again each frame.  Vulkan makes them once for a set and keeps what it made, moving only
their corners each frame as the camera turns ([`MakeParticleCorners`], [`CVulkanRenderMesh::MoveCorners`]): making them
again, cooking them and making their buffers was 2.9 ms of a 5 ms frame for Goober's 1,105 stars.

Particles age: a program changes their positions, colours, intensities and cells as it runs, and both renderers draw
them as they are in each frame.  A particle's cell ([`CSceneParticles`]' mafCells, four floats each, not kept in a scene
file) is the rectangle of the image it shows, so a set can play a strip of frames, as Into Oblivion X's explosions'
eight do; with none it shows the whole image.  Vulkan writes its kept squares' colours and UVs each frame, as it moves
their corners ([`MakeParticleLooks`], [`CVulkanRenderMesh::RecolourCorners`]), copied in the frame's commands so the
frames still being drawn keep theirs.  Vulkan filters textures, so a cell's edge can pick up a little of its neighbour:
a strip whose cells touch wants a texel of space between them.  [`TestRasterLib/TestRasterFrame.cpp`]'s
TestRasterFrameParticlesAge and [`TestVulkanLib/TestVulkanFrame.cpp`]'s particle tests check them.

### Unlit materials

A material marked unlit ([`CMaterialProperties`]' mbUnlit) is drawn as particles are, its colour its own whatever the
lights and its bump image unused: Vulkan marks each of its submeshes' draws as it marks particles' (aafNormal[1][3]),
and the rasteriser shades its vertices the most.  mbLit isn't it: nothing reads it and it's false by default, so
honouring it would make every material unlit.  The rasteriser shades at vertices, so an unlit material's triangles get
their own copies of the vertices they'd share with lit ones, from [`CRasterMesh`]'s muiFirstUnlit on (every vertex,
with no copies, when every material is unlit; the raster mesh file is version 6).  A bake of normals as colours is
drawn unlit ([Unwrapping](unwrapping.md)).  TestVulkanFrameUnlit checks both renderers' pixels, and
TestRasterMeshBuildUnlit the copies.

### Lines over a scene

An editor draws lines and points over a scene: a grid, a gizmo, brackets round what is selected.  RenderLib's
[`CRenderLines`] is a set of them.  They belong to a view and not to its scene, so a scene file, the scene's bounds and
a pick know nothing of them.  A frame of either renderer draws the sets it is given ([`CRasterFrame::SetLines`],
[`CVulkanFrame::SetLines`]) after the scene.

- A line is a width in pixels, wherever it is, and a colour, drawn unlit and solid.  One that starts where it ends is a
  point, a square.
- A set is made on top or not.  What isn't on top is hidden by what is in front of it; the sets on top are drawn last,
  with the depths cleared ([`CRasterTarget::ClearDepths`], [`CVulkanRenderer::ClearDepth`]), so only each other hides
  them.
- Each line is drawn as a ribbon of two triangles facing the eye ([`SRenderLinesView::Corners`]), so neither renderer
  draws a new kind of thing.  Each end is moved to its sides across the picture, at its own depth, which makes the
  ribbon as wide in pixels at both ends and all the way between.  One narrower than [`RENDER_LINE_NARROWEST`] is drawn
  as wide as that, as a thinner one has gaps once the rasteriser rounds its corners.
- A line is first cut to the near and far planes and to just past the picture's sides ([`SRenderLinesView::Clip`]): what
  is behind the eye has no place on the screen, and the end of a very long line has none in the rasteriser's integers.
- Vulkan keeps a set's mesh, with room for more ribbons than it has, and moves its corners each frame as it does
  particles'.  The rasteriser writes the ribbons straight into a [`CRasterMesh`] each frame, uncooked.
- A line may have a handle, a number for what it is a line of.  [`CRenderLines::Hit`] finds the line with a handle nearest a
  pixel, so a gizmo's axis can be taken hold of within a few pixels of it.

Lines are drawn with a perspective camera, or an orthographic one that says how wide it sees ([`CCamera::IsFlat`]), where
a line has a place on the screen behind the eye too but is still cut at the near plane.

A frame of three boxes at 1280 by 800, Release x64 and one thread, takes these milliseconds (Vulkan's read back):

| Lines | Vulkan | Rasteriser |
| --- | --- | --- |
| none | 3 | 6 |
| 1,000 | 3 | 8 |
| 24,000 | 9 | 21 to 30 |

[`TestRasterLib/TestRenderLines.cpp`] and TestVulkanFrameLines check them.

Each renderer subclasses [`CRenderMesh`] directly.  A [`CCanvas`] has a native object beneath it because it has a lot
of logic that doesn't depend on the host; a render mesh has little, and a native object couldn't hold a [`Ptr`].

### Wireframes and edges

[`SRenderShading`] says how a frame draws its meshes, and is given to [`CVulkanFrame::SetShading`] or
[`CRasterFrame::SetShading`].  It belongs to the view: nothing in the scene says it.

- Shaded is the usual: the meshes' faces, lit.
- Unlit is the faces with each pixel its material's own colour, whatever the lights and with no bumps, as an unlit
  material's are.
- A wireframe is the meshes' edges and no faces, so every edge is seen.
- With bEdges the edges are drawn over the faces, lit or unlit, and what is in front of an edge hides it.

Particles and lines are drawn the same whatever it says.  An edge is one pixel wide.  Its colour is the mesh's own, from
the function it holds, or [`RENDER_EDGE_COLOUR`].

[`CCookedMesh::FindEdges`] finds which edges a mesh has:

- An edge between two triangles in one plane is left out, so a box has 12 edges and not 18.
- One with a triangle on one side only is kept, and so is one that three or more triangles share, once.
- Vertices in one place are one corner, whatever their normals and UVs, so a seam in a texture isn't an edge.
- Four corners bent out of a plane show the diagonal between them.  Nothing in a mesh says which of its edges its maker
  meant to hide.

A mesh's edges are found only for a scene that is drawn with them.  The frame calls [`CRenderScene::WantEdges`], and
from the next update that scene's render meshes are made with edges.  A program that cooks its meshes on another thread
can find their edges there, and then nothing is made again when the first wireframe is drawn.

Both renderers draw the edges after the opaque triangles and before the transparent ones, testing and writing depth.  An
edge is as deep as the faces it is the edge of, so two things keep those faces from hiding it:

- The edge is drawn as if it were nearer by the width of [`RENDER_EDGE_PIXELS`] pixels where it is.
- While edges are drawn, every triangle is drawn as if it were farther by as much as its depth changes across one pixel.
  A pixel of an edge is up to half a pixel off it, and on a face seen nearly from the side that is a long way in depth:
  a box's far edge was lost there with the first alone.  In Vulkan it is the depth bias's slope factor
  ([`CVulkanRenderer::PushFaces`]), and in the rasteriser [`CRasteriser::FacePush`].

Neither moves anything by as much as a pixel on the screen.

The rasteriser's edges are [`RasterLib/RasteriserEdges.cpp`]'s.  A line has one pixel in each column it crosses, or in
each row if it is steeper, and its place in each is worked out from its ends, so that bands drawn by different jobs meet
exactly.  An end behind the near plane is cut there.  In Vulkan they are a line list with its own pipeline, which uses
the meshes' vertex buffers and their vertex shader with its constant EDGES set, so skinned meshes' edges are posed too.
TestVulkanFrameEdges and TestVulkanFrameEdgesCutAndPosed compare the two renderers' edges pixel by pixel.

### Raster renderer

[`CRasterRenderer`] draws everything at one scale, integer units to each of the scene's, so meshes are drawn together
at their true sizes.  [`BuildRasterMesh`] makes a [`CRasterMesh`] from a cooked mesh and leaves out triangles its
rounding leaves with no area.  [`CRasterMesh`] is a [`CObject`], so anything can share one with or without a scene;
[`SRasterInstance`] stays a plain struct with a raw pointer, as per-frame data the worker threads use, and the frame
holds the [`Ptr`]s that keep the meshes alive during the draw.

[`CRasterFrame`] extracts a frame:

- each rigid mesh of each instance becomes an [`SRasterInstance`] whose axes are its connection's world matrix,
  scale and mirror included; its light axes are the rotation alone, so an uneven scale shades as if the normals were
  only turned, and a mirrored instance's triangles are wound the other way;
- the camera is the scene camera: when the viewer's controls move [`CRasterCamera`] the next extract writes the view
  back into the camera's connection, and when the scene camera moves the view follows it.  The field of view across
  the target's width makes the focal length.  Its near plane is the scene camera's (mfNear at the renderer's scale,
  [`CRasterCamera::SetNearDistance`]; no nearer than 0.513 units at a scale of 1,000, where depths still fit, and
  1.024 for a camera with none).  A triangle crossing it is cut there into one or two triangles, their UVs, shades and
  bump light cut with them ([`CRasteriser::DrawClipped`]); an instance's vertices are only kept in the eye's space for
  that when its bounds reach nearer than the plane, so a frame with nothing near costs nothing more, and triangles
  wholly in front draw as they did, byte for byte;
- the lights are the scene's ([`CRasterLights`]), each an amount of red, green and blue, its intensity times its
  colour ([`SRasterShade`]); each channel adds up on its own and is clamped on its own, at 256.  Ambient lights add up
  ([`LT_Ambient`]), directional lights add up, and omni and spot lights are point lights that reach as far as their
  brightest channel would add a shade, worked out only for instances and vertices within that reach.  A spot with a
  cone ([`CLight::HasCone`], the scene file's Cone chunk) lights all of it within its inner angle, none past its
  outer, and in between as far as the cosine is from one to the other ([`CRasterLights::AddSpot`]); one without is a
  point light.  The Cone chunk is written only for a spot with a cone.  A frame whose lights are all grey, and a grey
  triangle, work out one shade for every channel, as the rasteriser did before lights had colours, and draw the same
  bytes: lighting in colour cost 11% of a grey-lit frame's instructions, which this wins back;
- a skinned mesh is posed in a pass of its own ([`CRasterPosed`], integers only, from [`SRasterBone`]s each the
  skin's inverse matrix times the world matrix of the instance mesh's connection), into vertices the frame keeps from
  frame to frame.  A vertex has any number of weights, adding up to exactly [`RASTER_SKIN_ONE`] (15 bits), what
  rounding leaves over going to the largest.  A normal is turned by each bone's rotation, blended and made a unit by
  an integer square root.  A bone whose matrix mirrors is an error: the mesh isn't drawn, and it is logged the first
  frame only.

Textured triangles have a filler of their own, perspective correct at each pixel from the inverse depth it already
has ([`CRasterTexture`]).  Every mip level is kept ([`CTextureLevels`]: the image's own levels where it has them,
halved where it hasn't), a triangle picks a level from its texels over its pixels and each pixel moves a level for
each doubling of its distance, and [`CRasteriser::SetFilter`] chooses nearest ([`RF_Nearest`], the default),
bilinear or trilinear.

A material's bump image (normals in the mesh's space, as a bake makes them, [Unwrapping](unwrapping.md)) lights its
textured triangles at each pixel.  A run of triangles has a bump as well as a texture ([`SRasterTextureRun`]).  An
instance whose mesh has one ([`CRasterMesh::HasBumps`]) has the lights far away turned into its mesh's space once
([`SRasterInstanceLight`]).

Each pixel's normal, its bump texel at the texture's level and filter, is dotted with each of those lights.  The
ambient light and the point lights' part of the vertices' shades (interpolated, as they are on every triangle) are
added, and each channel is clamped.

How bumps light is the renderer's setting ([`CRenderer::SetBumps`], [`ERenderBumps`]; the rasteriser's
[`CRasteriser::SetBumps`]):

- REB_None draws a bumped mesh as if it had no bump image, byte for byte and as fast.
- REB_FarLights, the rasteriser's default, lights each pixel by the lights far away, and keeps point and spot lights
  at the vertices.
- REB_AllLights works the point lights out at each pixel too, from the pixel's place across the triangle (by depth,
  as its UV is) and its normal turned into the lights' space.  It does so only for the point lights whose reach meets
  the triangle's corners' box.

A bumped plane at 640 by 480 with two point lights, four frames (Release x64, callgrind), took 124M instructions with
no bump image or REB_None.  It took 154M with REB_FarLights, and 285M with REB_AllLights: the cost of a square root
and divides at each pixel for each light.

A bump image's normals are in the space its material says ([`EBumpSpace`], the scene file's BumpSpace chunk):
the mesh's, as a bake makes them, or tangent space (across the surface: x along U, y down the image, z out of it), as
normal maps made by other programs are and a scene file's are unless it says.  Goober's (goober_n) is tangent space:
read as the mesh's, from 2026-12-01 until this was found on 2026-12-06, its every pixel was lit as if it faced the
mesh's +z.  A scene file holds normals as red, green and blue, and that is what a baked bump image is read back as.

Green is down the image, the way V grows, as 3ds Max and DirectX make them.  Goober's goober_n, the one tangent space
map there is, is a surface read that way and isn't read the other: the mean squared curl of its slopes is 0.0014
green down against 0.0052 green up, and lit from above, its knee pads and belly plate are lit on top green down and
from below green up.  A map made green up (Blender, OpenGL) needs its green inverted, and a material's switch for it
waits until there's one ([Not done](#not-done)).

The cook works out a tangent for each vertex of a mesh with a tangent space bump image ([`CCookedMesh::masTangents`],
[`SCookedSubmesh`]'s bTangentBump).  The tangent is the way U grows across each triangle, added up by the triangles'
areas and made at right angles to the vertex's normal.  Its w says which way round the triangles' UVs are: down the
image is w times the normal crossed with the tangent.

A vertex is only on triangles whose UVs are the same way round.  So where UVs are mirrored, the vertices on the mirror
line are made twice, one each way.  A mesh with no tangent space bump image cooks as before.

[`BuildRasterMesh`] gives each vertex its tangent and its way down the image ([`SRasterTangent`],
[`CRasterMesh::masTangents`], in the raster mesh file from version 7).  A run says its bump's space
([`SRasterTextureRun`]'s iBumpSpace).

A tangent space pixel's normal is turned into the mesh's space by its tangent space (its corners', across the
triangle as its UV is), and made a unit.  From there it is lit as a mesh space one is, so a posed instance's and a
mirrored one's are turned as theirs are.  That costs more at each pixel than a mesh space bump does: two divides for
the pixel's place, and making the normal a unit.

Measured on 2026-12-06 (Release x64, the same build and image, only the material's bump space differing), at 640 by
480 with ambient and two point lights.  Instructions are by callgrind for four frames after the first, and the clock
is the mean of twenty:

| Frame | REB_None | Mesh, REB_FarLights | Tangent, REB_FarLights | Mesh, REB_AllLights | Tangent, REB_AllLights |
| --- | --- | --- | --- | --- | --- |
| A bumped plane filling it | 350M, 3.4 ms | 557M, 5.8 ms | 982M, 14.3 ms | 1,297M, 25.1 ms | 1,697M, 37.0 ms |
| Goober, walking | 118M, 1.9 ms | 166M, 2.5 ms | 238M, 5.4 ms | 261M, 5.6 ms | 358M, 10.4 ms |

With no lights far away, and no point lights at each pixel that reach it, nothing lights a bumped triangle by its
normals: it is drawn as an unbumped one, its bump never sampled, with the ambient light added to its corners' shades
(`RasterBumpUnlit`, once a triangle).  A bumped pixel's shade is clamped after the ambient is added and an unbumped
one's isn't, so a triangle that a corner would then make brighter than the most stays bumped, and the bytes are those
the bump drew.  The REB_FarLights frames above, measured as they were (the same pixels; the other cases' instructions
unchanged):

| Frame | Mesh, REB_FarLights | Tangent, REB_FarLights |
| --- | --- | --- |
| A bumped plane filling it | 557M, 6.2 ms → 427M, 4.5 ms | 982M, 14.8 ms → 427M, 4.5 ms |
| Goober, walking | 166M, 2.6 ms → 139M, 2.2 ms | 238M, 5.6 ms → 146M, 2.5 ms |

The REB_FarLights frames with no lights far away are still more than REB_None's 350M and 118M: a bumped vertex keeps
its point lights' shades apart from the ambient (`RasterBumpShades`), and its triangle's frames and turns are set up
before it is found unlit.

A turned normal is nearly a unit already (its texel's and frame's rounding, its corners' frames interpolated), so
where its length squared is from 0.8 to 1.25 it is made one by two Newton steps for one over its length, from one: a
few multiplies, within a few parts in ten thousand (`RasterBumpUnit`).  Elsewhere it is divided by its length, an
integer square root, a bit at a time, and three divides, as every one was in the table above.  Against that, the
tangent space frames (pixels at most 2 apart in a channel, in under 0.3% of them; mesh space unchanged):

| Frame | Tangent, REB_FarLights, with a light far away | Tangent, REB_AllLights |
| --- | --- | --- |
| A bumped plane filling it | 1,043M, 15.3 ms → 842M, 9.3 ms | 1,697M, 38.2 ms → 1,501M, 29.3 ms |
| Goober, walking | 249M, 5.8 ms → 221M, 3.7 ms | 358M, 10.5 ms → 331M, 8.8 ms |

A material with a bump image and no diffuse image is textured white, so its bump still lights it.  A posed (skinned)
instance's bumps are turned by its bones: [`CRasterPosed::Pose`] keeps each vertex's blended rotation when its mesh has
bumps ([`SRasterRotation`]), and each triangle is turned by its corners' rotations averaged, once a triangle, not at
each pixel.  A mesh without bumps draws the same bytes, in no more instructions, as before (RenderSceneFile, callgrind,
2026-12-01).

### Vulkan renderer

[`VulkanLib/VulkanRenderer.h`] draws offscreen and reads the frame back as pixels, so it works in any window or
dialog and in tests; in a window whose canvases are on the same device it records the frame into the painter's commands
instead, copying it into the view's canvas there with nothing read back and nothing waited for, so the window is
one submit a frame ([`VulkanLib/VulkanTarget.h`]).  [`VulkanLib/VulkanFunctions.h`]
finds every Vulkan function at run time in vulkan-1.dll or libvulkan.so.1 (through [`CSharedLibrary`], with
VK_NO_PROTOTYPES), so nothing links against Vulkan and a program without it goes on with the rasteriser.  It needs
Vulkan 1.3 for dynamic rendering and a dynamic front face.  It is built with the LunarG SDK's headers and glslc; a
Debug build uses the SDK's validation layer if installed and logs what it reports.

- A frame is B8G8R8A8 colour, so a pixel is 0xAARRGGBB as a [`CCanvas`] has it, and D32 depth.  Read back, it is
  submitted and waited for (through cached memory, as copying 1080 by 400 pixels from memory meant only for writing
  took 8.4 ms against 0.4 ms, 2026-11-17).  Drawn into a canvas it is recorded into the painter's command buffer
  ([`CVulkanRenderer::BeginRecording`]) and goes in the window's one submit a frame, so frames are in flight: what the
  CPU writes each frame (the frame's uniforms; the palettes; particles' corners, colours and UVs; the virtual texture's
  pages and table) is staged and copied on the device in the frame's commands, the frame's descriptor sets are kept per
  frame in flight ([`VULKAN_MAX_FRAME_SETS`]), and a buffer, image or descriptor set freed goes once no frame still
  drawing uses it ([`CVulkanDevice::DestroyBufferAfter`]).  An upload outside a frame is submitted and waited for.
- A front face is counter-clockwise unless mirrored: Vulkan's y points down the target, so the rasteriser's
  clockwise is wrong there.
- Skinning is in the vertex shader ([`VulkanLib/Shaders/Mesh.vert`]): each vertex's first weight and count, its
  weights and the palette are in storage buffers, so a vertex keeps any number of weights.  Each skinned mesh has a
  descriptor set of its skin, and the frame's palettes are one buffer seen at a dynamic offset.
- It lights as the rasteriser does (ambient, directional, point lights with a reach, each in its colour), so the two
  can be compared within a tolerance, and draws a material's diffuse texture with every mip level, sampled
  trilinearly.  A bump image lights a submesh at each pixel as the rasteriser does, by the renderer's setting, whose
  default here is REB_AllLights: the vertex shader gives the point lights' shade alone (none with REB_AllLights) and
  what turns a normal into the world (a skinned vertex's bones blended), and the fragment shader adds the ambient light,
  the lights far away and, with REB_AllLights, every point and spot light on the bump's normal turned by it
  ([`VulkanLib/Shaders/Mesh.frag`], descriptor set 3).  A tangent space bump's normal is along the vertices' world
  normal and tangent (a fifth vertex stream, the cooked tangents, 0 for a mesh with none) across the triangle, the
  tangent made at right angles to the normal at each pixel; the vertex shader turns w round where an instance's or a
  bone's matrix mirrors.  Its draw says so with a negative bump setting in the push constants (-1 or -2), as they
  are full.  Other textures wait.
- A scene's virtual texture is drawn from a page cache the frame keeps ([`CVulkanVirtual`]),
  the GPU's copy of the rasteriser's [`CRasterVirtual`] with the same bookkeeping, so after every frame the two hold
  the same pages: two cache images, colours and normals, 32 pages a side unless [`CVulkanFrame::SetVirtualCache`]
  says; a page table in a storage buffer (each page's slot or -1, the levels finest first); and a bitmap of the pages
  wanted.  A page's BC7 blocks are copied in as they are where the device samples BC7 (the GTX 1050 Ti does), else
  decoded ([`CVirtualPage::GetTexels`]) into B8G8R8A8; both draw the same pixels.  The fragment shader takes a virtual
  submesh's level of detail from its UVs' derivatives (the texels a pixel covers, as the rasteriser measures it), looks
  its page up there and in coarser levels until the cache has one, samples it bilinearly within its border, and its
  normals for the bumps.  It marks the page it wanted with an atomicOr as it draws, the same information a separate
  feedback draw would give without a second pass (so a device needs fragmentStoresAndAtomics); the frame's end copies
  the bitmap out and clears it, and once that frame has been drawn the copy is read and the pages missing loaded, the
  coarsest first, 16 a frame, as [`CRasterFrame`] does: after the frame read back, a frame or so later in a window.  A
  virtual submesh is marked by a 1 in its world matrix's x.w, which an affine matrix has 0 in, so the push constants stay
  128 bytes.

TestVulkanLib proves it against the rasteriser's frames: lit and unlit boxes within a mean of 1.2 to 2.3 of 255, a
texture's texels, skinned boxes, and Goober's walk covering the rasteriser's pixels to about 1 in 500 (2026-11-14).
TestVulkanFrameVirtual draws TestRasterFrameVirtual's plane by both, two pages a frame: the same pages after every
frame, the same pixels covered from the first frame, the last frames within a mean of 0.33 unlit and 1.23 bumped of 255
(the rasteriser blending texels too); with a cache of nine pages, while the camera moves close in, the same pages again
after every frame; and with a cache of four, too small for a still view, nothing loaded once it's full (2026-12-02).

### Viewing a scene

SceneViewLib shows a scene in a window. [`SceneViewLib/SceneCanvasDraw.h`] draws a scene file with Vulkan or the
rasteriser: R switches between them, or the command View.SwitchRenderer with 3D Studio Max's navigation, where it has no
key. With no Vulkan 1.3 device it is the rasteriser. It loops the scene's animations, and has a turntable view of its
own ([`SceneViewLib/Turntable.h`]) that starts at the scene's first camera. [`SceneViewLib/SceneView.h`] is the canvas
with the view's mouse and keys.

Several views may look at one scene ([`CViewedScene`], [`SceneViewLib/ViewedScene.h`]). The first view makes it, and it is
given to each of the others as they are made ([`CSceneCanvasDraw::GetViewed`], [`CSceneView::Init`]).

- It holds what is the same in every view: the scene, its renderers and their meshes, what is picked and the
  animations. So a mesh is made once however many views there are.
- A view holds its camera, frame, lines, and history of where it looked from.
- A change to the scene draws every view again ([`CViewedScene::SceneChanged`]), and R switches them all to the other
  renderer.
- Views drawn one after another show the animations in one pose ([`CViewedScene::Advance`]).
- The views are held weakly, so one that is closed is no longer told anything.
- Vulkan draws them all in one target, as large as the largest needs, which only grows
  ([`CVulkanRenderer::NumTargetsMade`]). They share one rasteriser too, as the room it keeps for a
  frame's vertices is large.

[`CSceneViews`] ([`SceneViewLib/SceneViews.h`]) shows four views of one scene, laid out as 3D Studio Max's viewports are:
Top, Front, Left and Perspective. They look as docked panes do
([Look](../windowlib/docking.md#look)): islands with rounded corners, and gaps between them that are dragged.

- One is active, with a frame round it. The view's commands and keys act on that one ([`CSceneViews::GetActive`]).
- A press of any button in a view, or on its name, makes it active before the view does anything with the press. A right
  click that did so is told to nobody else, so it can't also end a tool.
- Its name is drawn over the scene in its top left corner ([`CSceneViewCaption`]). A right click on the name opens a menu
  of the view's commands, and a double click has the view fill the room, or puts the others back.
- A press on the name is no press in the view, but a drag that passes over it, the wheel and the middle button there are
  the view's.
- Each has its own shading ([Wireframes and edges](#wireframes-and-edges)), and its caption says any that isn't the
  usual: "Top, Wireframe".
- Alt+W has the active view fill the room, and puts the others back ([`CSceneViews::SetOne`]). Alt+Z is Zoom
  Extents in all four.
- Whoever holds the views asks each one for its events, and gives each its lines.

When all four are to be drawn again the active one is drawn at once and the others take turns
([`CSceneViews::AskTurn`]), so that a scene that takes long to draw doesn't hold up the mouse:

- Those whose last frames took little are drawn together, up to [`SCENE_VIEWS_TURN`].
- One that takes longer is drawn alone, once the active view has been still for [`SCENE_VIEWS_QUIET`] or it has itself
  waited [`SCENE_VIEWS_LONGEST`] and [`SCENE_VIEWS_SHARE`] times what it takes. So while a scene that is slow to draw
  is changed, the three together add about a third to the active one's frames.

The view's own lines ([Lines over a scene](#lines-over-a-scene)) are given to it by [`CSceneCanvasDraw::AddLines`], and
stay when another scene is set.  Whoever added a set changes it and calls [`CSceneCanvasDraw::LinesChanged`].
[`CSceneCanvasDraw::HitLines`] is the line with a handle under the mouse, one on top before any that isn't.

Lines made from the view, or only while they're drawn, are made again in the drawing event
([`CSceneCanvasDraw::GetDrawingEvent`]), which is called before each frame. [`CSceneCanvasDraw::GetLinesView`] says where
a point of the world is on the canvas, and [`MakePictureRectangle`] makes a rectangle of the canvas's pixels, such as
one dragged round what is to be selected.

A mesh made elsewhere and given cooked ([`CViewedScene::SetCooked`]) is let go once it is drawn.  The other renderer,
switched to later, never had it, so the view asks for it again: whoever gives meshes gives them in the event before a
renderer's first frame ([`CViewedScene::GetMeshesWantedEvent`]).

Two sets are the view's own, hidden until they are asked for ([`SceneViewLib/SceneGuides.h`]):

- The home grid ([`MakeHomeGrid`], [`CSceneCanvasDraw::SetGridShown`]) is the ground, the plane of x and z through the
  origin: a line each unit for 20 units each way, every tenth heavier.  With SVB_Max, G shows it and hides it.
- The axis tripod ([`MakeAxisTripod`], [`CSceneCanvasDraw::SetTripodShown`]) is in the bottom left corner, on top.
  It is made again for each frame, its lines all at much the same depth so that it is seen with no perspective.

The far plane reaches the lines shown that aren't on top, so a grid round a small scene isn't cut off, up to 300 times
the scene's radius ([`CSceneCanvasDraw::PlaceCamera`]).

The view is in perspective or flat ([`ETurntableKind`], [`CSceneCanvasDraw::SetKind`]), as 3D Studio Max's are.  Its keys,
with SVB_Max, are Max's: P, U, T, B, F and L.

- A flat view sees as wide everywhere as one in perspective sees at what it looks at ([`STurntable::GetWidth`]), so
  what is looked at stays the size it was as the view changes between the two.
- Top, Bottom, Front, Back, Left and Right look along an axis.  One that is turned becomes Orthographic, a flat view
  that looks any way.
- Its camera ([`CCamera::mfWidth`]) stands far enough back that all of the scene, and the lines shown over it, are in
  front ([`CSceneCanvasDraw::PlaceFlatCamera`]).  A ray through a pixel ([`CSceneCanvasDraw::ScreenRay`]) starts there.
- A named one's grid is on its own plane, not the ground, and is made again for each frame ([`MakePlaneGrid`]).  It is
  behind everything and over the whole view.  Its lines are ten times further apart each time they'd be nearer than 8
  pixels, and [`CSceneCanvasDraw::GetGridShown`] says how far that is.
- It doesn't walk.

How the meshes are drawn is the view's too ([`CSceneCanvasDraw::SetShading`]), as 3D Studio Max's F3 and F4 have it:

- F3 is a wireframe, and F3 again is what the view was before, lit or unlit ([`CSceneCanvasDraw::SwitchWireframe`]).
- F4 draws the edges over the faces ([`CSceneCanvasDraw::SetEdgesShown`]). A wireframe has no use for that, but the view
  keeps it for when it has faces again.
- Unlit is a command with no key.
- The page says what colour each mesh's edges are ([`CSceneCanvasDraw::SetEdgeColour`]).
- Undoing a change of where the view looks from leaves them all as they are.

With 3D Studio Max's navigation (SVB_Max), the view's keys are commands, View.* and Walk.*
([`CSceneView::AddCommands`]), so a keymap can change them.  They are bound in the view's key contexts: "3D View",
and "Walking" inside it while walking ([`CSceneView::AddContexts`]).  Walking's commands are held commands.  They
are told when their keys go down and up, and how far they're pushed, so a controller's stick bound to one walks as
fast as it's pushed ([`CCommand::GetValue`]).

A page may say what is being worked on, such as its selection ([`CSceneCanvasDraw::SetFocus`]): its middle and radius,
asked for whenever they're needed. While there is any, Zoom Extents fits that rather than the scene, and orbiting turns
about its middle ([`STurntable::OrbitAbout`]), which stays where it is in the view. The near plane comes nearer when
something small in a large scene is close to ([`CSceneCanvasDraw::PlaceCamera`]).

With SVB_Max the left button is for the page that holds the view, to select and to move things with. Two events tell
of the buttons:

- The left event ([`CSceneView::GetLeftEvent`]) is called when the button is pressed, at each movement with it down, and
  when it's let go. [`CSceneView::GetLeft`] is where it went down, where the pointer is, whether that is a drag rather
  than a click, and which of Shift, Control and Alt were held.
- Pressing the right button meanwhile cancels it, as in Max, and so does starting to walk. The left event says so, and
  then nothing until the next press.
- The right event ([`CSceneView::GetRightEvent`]) is called when the right button is let go, unless it cancelled.
- The view's context menu doesn't open as the right button goes down, as other components' do, since the click may end a
  tool. Whoever is told of the right event opens it ([`CSceneView::OpenMenu`]).
- A page that asks for it ([`CSceneView::SetHoverTold`]) is told by the left event of the pointer moving with the
  button up too, as the height of a box is set after its base is dragged.

Neither tells of anything while walking, when the buttons look about and fall.

What is moved, turned or scaled in the view is dragged by a gizmo as 3D Studio Max's
([`SceneViewLib/TransformGizmo.h`]):

- [`STransformGizmo`] is a middle and three axes, and which of the three gizmos it is.  It adds its lines to a set of the
  page's that is on top ([`STransformGizmo::AddLines`]), before each frame, as large on the canvas however far off it is.
- Each part is an axis, two of them or all three, or one of Rotate's outer ring and the ball inside its rings.
  [`STransformGizmo::HandleAt`] is the part a pixel is on, and that part is drawn yellow.
- [`STransformDrag`] is a part being dragged.  It says how far along the axes the pointer has gone, about which axis it has
  turned and how far, or what each axis's size is multiplied by, always from where it was taken hold of.
- What is moved stays under the pointer: at the nearest point of the axis, or on the plane of the two axes.  Where that
  says nothing, past the plane's horizon or along an axis that points at the eye, the drag has no answer and what is
  dragged stays as it was.
- In a flat view it's as many pixels long as in perspective, and is seen wherever it is, behind the eye too.
- Neither knows what is dragged.  The page applies the distances, the turn or the factors to it.

A program with no keymap of its own puts the commands in its window's set ([`CSceneView::UseWindowCommands`]).  There
is one such view to a set.  The mouse's drags aren't commands.  But the right button is one of Walk.Fall's keys, in
the Walking context only, so it can be moved to another command or taken away.

The view's help says the keys the commands have now, not the defaults, and leaves out a command with no keys:

- [`CSceneView::AppendHelp`] is a line of it ("Z fits, Shift+Z undoes, ...").
- While walking, the status says the walking keys ([`CSceneView::AppendWalkingHelp`]).  The most wanted come first,
  the ways to walk and then Escape, as the end of the line may not show.
- After a keymap changes the keys, [`CSceneView::KeysChanged`] says the new ones in the status.

A file can keep the view: [`CSceneCanvasDraw::GetView`] says where it is, and [`CSceneCanvasDraw::SetView`] puts it
back, a change kept for undoing as any other.  Its shading and its grid are asked for and set in the same way.  HCP65-Sculpt uses it.

[`CModifierStackPanel`] (SceneViewLib) is a modifier stack on the right of a view, as 3ds Max's; a program only
places it.  From the top, it has:

- a "Modifier list" combo box, which adds the modifier chosen above the selected one;
- the stack, with the last modifier at the top and "Mesh" at the bottom.  Each modifier's row has its on/off box
  (3ds Max's light bulb: a click on it doesn't select the row, [`CListContainer::SetControlsInRows`]);
- Remove, Up, Down and "Show end result";
- a rollout of the selected modifier's settings: a number field, a check box or a combo box each.  A distance is shown
  as a percentage of the scene's radius: edge collapse's maximum error goes from 0% to 50% of it, as Goober goes from
  960 faces at 10% to 760 at 50% and hardly further.  A length is shown as it is.  The mesh's rollout is its faces, corners, UV layers and skins.

It acts on every editor it's given ([`CScene::GetMeshEditors`] gives a scene's).  As in 3ds Max with several objects
selected, the rows are the modifiers that all of their stacks have, in the same order:

- It's one object in all of the stacks, or one of the same class in each.  Of several of a class, the ones nearest the
  top are taken for the same.
- A row shows the first editor's.  A parameter changed is set to the same value in each, and turning off, moving and
  removing are done in each.
- One added goes above the selected row's in each stack, or on top of each stack while the top row's selected.  It's
  one object in all of them, unless the program says each is to have its own ([`CModifierStackPanel::SetInstanced`]:
  Sculpt, whose objects keep their stacks apart).
- The base row has parameters only if the editors' bases are of the same classes.

After a change it calls its change event, for [`CSceneCanvasDraw::SceneChanged`].  It posts the faces before
and after, and how long the stacks took.  On WindowInputTester's scene page, Goober's 6,134 faces are 3,768 after
edge collapse at its default, in 8 ms (Release x64).  So a change is made again on the window's thread.  How the panel
was built is [`SceneViewLib/ModifierStackPlan.txt`].

Its list is SupportLib's, 3ds Max's Modifier List ([`MakeListedMeshModifier`]).  Every listed modifier's settings
are its parameters.  So [`CopyListedMeshModifier`] can make another of a listed modifier's class with its parameters,
for a thread that runs the copy while the first is changed (HCP65-Sculpt's bakes).

A program whose stacks start and end with modifiers of its own says how many ([`CModifierStackPanel::SetFixed`]).
HCP65-Sculpt's stacks, for example, mesh a shape at the bottom, and unwrap and bake it at the top.

- The ones at the bottom are one row in the Mesh row's place, named as the program says
  ([`CModifierStackPanel::SetBaseName`]: Sculpt's is its shape's name).  This is how 3ds Max shows a base object.
  The row has no on/off box, is not removed or moved, and nothing is added under it.  Its rollout is their
  parameters, numbered on from one modifier's to the next.  The program can put a note over them
  ([`CModifierStackPanel::SetBaseNote`]): Sculpt says why a primitive that its material displaces has meshing settings.
- The list's right button menu is the program's ([`CModifierStackPanel::CreateListMenu`]): Sculpt's collapses the stack.
  [`CModifierStackPanel::GetSelectedIn`] says where the selected row is in each editor's stack.
- A modifier's advanced parameters ([`SMeshModifierParameter`]) are under its others, in a section that folds away and
  is closed to begin with.
- The ones at the top aren't listed, and the panel makes them always shown.  So "Show end result" off still unwraps
  and bakes what it shows.

Four more calls are for programs such as Sculpt:

- [`CModifierStackPanel::SetSize`] changes the size that distances are shares of, for a scene that grows and shrinks
  (Sculpt's shapes).
- A program that shows something modifiers do nothing to turns the Modifier list off
  ([`CModifierStackPanel::SetAddable`]).
- A program whose meshes another thread makes turns the counts off ([`CModifierStackPanel::SetCountsShown`]).  The
  counts ask the stacks for their outputs, which would make each again on the window's thread.
- A program that changes the stacks itself says so ([`CModifierStackPanel::StacksChanged`]), as Sculpt's undo does
  when it puts back the modifiers a step had.  The rows are made again from the stacks.  The same row is selected if
  there are as many (an undo of a parameter keeps its rollout), and the top one if not.  "Show end result" is applied
  as it is.  There is no changed event, as it isn't a change of the panel's.

The rollout's rows can be had without a stack ([`CModifierParameterRows`]): given a form and modifiers, it adds a row
for each parameter, sets a parameter when its field changes, and tells its holder.

### Picking

A click in the view picks the instance mesh drawn under it: [`CSceneCanvasDraw::PickAt`] takes the ray from the eye
through the pixel ([`STurntable::ScreenRay`]) to a [`CScenePick`] made for the scene, keeps what it picked and names
its editor in the status.  On WindowInputTester's scene page the modifier stack panel then acts on that editor alone,
and on every mesh of the scene again after a click on nothing.

What's picked is shown by the panel as well, and isn't highlighted in the renderers.  Only front faces are picked, and
the backs of a two sided material's ([`SMeshFaceTreeQuery`]'s paiTwoSided), as only they're drawn.  A [`CScenePick`] is
a transient tool, made for the scene it looks in.

The pick is two levels, on the CPU: a ray, not an ID buffer the renderers draw, so its tree also serves collision and
closest faces.  Each shown instance mesh has a box in the world; only one the ray reaches has its faces looked at,
through a [`CMeshFaceTree`]: a bounding volume hierarchy of boxes along the axes over the faces of the editor's
output, built from the top, each node split where its surface area cost is least among 12 places along each axis
(binned SAH), up to 4 faces in a leaf.  Area cost keeps a sliver's box thin across it and slivers out of compact
faces' boxes, which an older hierarchy of spheres, a triangle in each leaf, didn't; on Goober a ray visits 16 nodes
and tests 2.85 of 6,134 faces, about 7,500 instructions against 775,000 testing them all (callgrind, Release x64).  A
disc of 720 slivers meeting at its centre and 300 strips 0.05 wide cost 15.6 faces a ray, most where the slivers meet,
which no split of boxes in space parts, so boxes aren't split in space (SBVH).

A rigid mesh's tree is in its own space, and the ray is taken into it by the inverse of its connection's world
matrix.  The matrix is scaled to about one first, as [`SFloat4x4::Inverse`] refuses a determinant under 1e-5.  The
distance along the ray is the same.  The faces keep the winding they were made with, so a mirrored mesh's front is
its outside, as the renderers draw it.

A skinned mesh's tree is built in the bind pose and refitted to its pose from the leaves up
([`CMeshFaceTree::RefitOrRebuild`]), which is exact.  It's rebuilt once its boxes have grown past twice their built
area ([`MESH_FACE_TREE_REBUILD`]), which Goober's walk never comes near (1.27 times at most).

A skinned mesh is posed only when the ray meets its box in the world.  That box is the union of a box for each skin
matrix (the box of the corners weighted to the matrix, moved by its palette matrix,
[`SFloat32Bounds::AddTransformed`]) and the box of any corners with no weights.  A posed corner is a weighted average
of its matrices' moves of it, so the union holds the posed mesh.  A skinned mesh a matrix mirrors isn't drawn, so
isn't picked.

Trees are kept from pick to pick for each instance mesh.  They are rebuilt or refitted when the editor's counters say
its output changed.

An editor whose meshes are made elsewhere, on a worker's thread say, isn't asked for its output, which it might have
to make again.  Whoever makes the mesh makes a [`CScenePickMade`] of it there, the tree and the bounds, and gives it
to [`CScenePick::SetMade`] (or [`CViewedScene::SetMade`]) beside giving the renderer the mesh cooked.  Every rigid
instance of the editor is then picked with that one tree, whatever the editor's counters say, until another is given.
The same one may be given for several editors whose meshes are the same, as a copied object's is.
The scene's bounds, which Zoom Extents and the walking speed are found from, come from it as well.

[`CSceneCanvasDraw::PickAt`] gives the face and the point in the world too, when asked for them ([`SScenePickHit`]).
Given a function ([`ScenePickPassFunc`]), it picks through the meshes the function passes over, as a page does those
that are drawn but may not be selected.

A ray meets a triangle by the watertight test of Woop, Benthin and Wald (2013), its edge functions in float64, so a
ray down an edge two faces share meets one of them, never neither ([`SFloat32Ray`], [Value
geometry](shapes.md#value-geometry)).

The same tree finds the place on a mesh's surface nearest to a point ([`CMeshFaceTree::Nearest`]). It looks at the
nearer child first and passes over a box further away than the best place so far. On the mesh of slivers it looks at
about 9 of 1,320 faces a point. ProceduralLib's plants use it to keep off what's about them.

The face tree is SupportLib's, so it's tested on the 65C64 and the W65C816, though the HCP65's DRGView doesn't pick.
Picking was built from MeshPickingPlan.txt, which ended with the commit that deleted it.

## Test scenes

- The emulator's board scene ([`CBoardSceneDraw`]) proves the rigid path and the parent chain: a mainboard instance
  with a connection for each socket, and each board an instance whose connection is a child of its socket's, all in
  millimetres, one size for every mesh; each model is an editor that every socket holding that board shares.  Its
  pixels needn't stay byte for byte the same.
- Goober (TestSupportLib's Input/Scene/Goober.DRG), a skinned mesh walking a field of stars, proves the rest: 3241
  positions, 6134 faces, 67 bones in a skeleton 12 deep, three images and 1105 stars.  Played at its start every bone
  is where its file has it, through the walk no bone changes length, and a second Goober made from the first's
  skeleton, sharing its mesh and walk at another time, stays its own
  ([`TestSupportLib/TestSupportLib/TestSceneFileGoober.cpp`]).

## Not done

- In-place updates of a mesh with no modifiers, if dragging plain meshes is slow.  Any modifier makes
  it impossible, as there may be no old vertex to overwrite; an editor may run a heavy stack when a drag ends.
- A 3ds Max exporter writing through [`CSceneFileWriter`], or a glTF reader for what other tools make:
  not now, as new content is procedural or OBJ; asked again when hand-made content is needed.
- Shadows: not now; mbCastShadows stays in files and does nothing.  If asked again, a plan of its own: shadow maps in
  Vulkan, and software shadow maps, a cheaper scheme or none in the rasteriser.
- A bone-to-bone map, by name or given, so a walk plays on another skeleton, when a second skeleton shares clips.
- OBJ keeps plain meshes: smoothing groups and holes aren't written or read, materials (MTL) and object names are
  written for a whole scene and never read, and positions are rounded to 1/65536 as written; the scene file is the
  lossless format.  An MTL has no bump image: MTL's is of heights, or normals in tangent space.
- Faster memory: Vulkan's buffers, a mesh's included, are in memory the CPU can see ([`CVulkanDevice::CreateBuffer`]),
  not the device's own, as its images are.  It waited for Vulkan in a window, with a swapchain and frames in flight,
  which is built ([Backends](../windowlib/backends.md#vulkan)).
- Creating and removing an attached light: whatever creates a character must create its lantern too, and something
  must remove it with the character, or it stays lit where the hand was.
- Threads: cooking on [`CJobs`] with draws skipping what isn't ready.  Giving a cooked mesh or render mesh made
  elsewhere is built ([`CRenderScene::SetCooked`]); that reading a [`CMesh`] off the main thread is safe in general
  isn't established.
- The modifier stack panel: edge collapse to a number of faces, and saving what it made as a DRG (what it changes is
  viewed only).
- [Picking](#picking): no highlight of what's picked in the renderers, and none in DRGView, not now.  A pick asks each
  editor not given a mesh ready to pick ([`CScenePick::SetMade`]) for its output, so one whose output a renderer let go
  applies its modifiers again: a click is rare enough for that now.
- Both renderers draw the diffuse texture and the bump image.  Shine, gloss and glow images are read by neither.
- The rasteriser turns a skinned triangle's bumps by its corners' rotations averaged; Vulkan turns each pixel's by the
  rotations across it.  On a bending triangle the two differ a little.
- A tangent space bump made green up (Blender, OpenGL) is drawn with its bumps inside out: there's no material
  switch for it ([Raster renderer](#raster-renderer)).
- Melee's one channel images aren't the alpha of their PNGs, and what they should do is open.  Arilou Headlights is
  wound the wrong way and left so.
