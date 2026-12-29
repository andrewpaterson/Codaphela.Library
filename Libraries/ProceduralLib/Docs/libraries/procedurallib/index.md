# ProceduralLib

ProceduralLib makes meshes and textures from functions of a point in space. It sits on SupportLib, whose shapes
([`CShape`]), meshes ([`CMesh`], [`CMeshEditor`] and its modifiers), solid textures ([`CSolidTexture`]) and bake
([`CMeshBake`]) it extends, and on BaseLib's noise ([`BaseLib/Noise.h`]) and eigen solver
([`SFloat32Symmetric3x3`]). HCP65-Sculpt is built on it: a shape meshed as an isosurface, unwrapped, and a material's
graph baked onto it and edited as nodes. SupportLib's side is in its [Shapes](../supportlib/shapes.md) and
[Unwrapping and Virtual Textures](../supportlib/unwrapping.md) pages.

Its tests are TestProceduralLib (`Tests/TestProceduralLib`), which builds 32- and 64-bit, Debug and Release, ASan
and Size16.

Beside that, and using none of it, is what people and animals do and why: [Behaviour](behaviour.md).

## Pages

| Page | Covers |
|---|---|
| [Isosurfaces](isosurface.md) | any [`CShape`] to a mesh: dual contouring on a balanced octree, the plane fit, manifold cells, marching cubes as the baseline, [`CMeshShapeEditor`] and [`CMeshShapeNormals`]; a shape displaced by a texture |
| [Generators](generators.md) | something made from settings and a seed: what a generator is, how it's stopped and made coarsely, its slots for several materials and sheets; rocks |
| [Growth](growth.md) | a plant's stems grown a year at a time by the light they get, as a skeleton for wood and leaves to be made of |
| [Wood](wood.md) | a skeleton's stems as a mesh: the thick ones one smooth solid, the rest tubes; bark that runs along them; the tree generator |
| [Leaves](leaves.md) | a leaf's outline from settings, as triangles; thousands of copies of a few sharing one image; leaves on a growth's stems; flowers, whose petals are leaves |
| [Plants](plants.md) | a plant that isn't a tree, of a few curved stems with leaves and flowers on them: grass, reeds, ferns, palms, daisies |
| [Climbers](climbers.md) | a plant that holds on to what's about it, along the ground, up walls and over edges: ivy, a climbing rose |
| [Scatter](scatter.md) | copies of something over a surface: how many, how near, where it slopes, in clumps, or where a texture is bright |
| [Tiles](tiles.md) | a square slice of a material whose opposite edges are the same: which textures repeat, and the blend for those that don't |
| [Texture Generators](textures.md) | noise; the solid texture generators and operators; the graph and materials built from them; materials as files; filtering; and the bake |
| [Behaviour](behaviour.md) | what people and animals do and why, apart from the meshes and textures: needs, items, offers, choosing among them, tasks as tables, doing them a step at a time, timetables, everyone's turns; creatures: their needs, ties, natures and days; and people: households, rent, work, chores and dress |

## Its parts

| Part | Headers | Is |
|---|---|---|
| Sampling | [`IsosurfaceGrid.h`] | a grid's corner distances and edge crossings |
| Surface extraction | [`MarchingCubes.h`], [`IsosurfaceFit.h`], [`DualContouring.h`], [`IsosurfaceOctree.h`] | marching cubes, the vertex fit, dual contouring on a grid and on an octree |
| Mesh modifiers | [`MeshShapeEditor.h`], [`MeshShapeNormals.h`] | a shape as a mesh editor's source, and its normals from the shape |
| Displacement | [`ShapeDisplaced.h`] | a shape moved out along its normal by a texture's height |
| Things from a seed | [`MeshGenerator.h`], [`MeshSheet.h`], [`MeshRock.h`], [`ShapeRock.h`], [`MeshScatter.h`], [`MeshTile.h`], [`MeshGrown.h`], [`MeshTree.h`], [`TreeSpecies.h`], [`PlantPlaces.h`], [`MeshClimber.h`], [`ClimberKinds.h`], [`MeshPlant.h`], [`PlantKinds.h`] | what every generator is, a rock, where copies go on a surface, a tile, what's grown (a tree, its species and the places they're found, a climber and its kinds), and a plant and its kinds |
| Growth | [`Growth.h`], [`GrowthShade.h`] | a plant's skeleton, grown, and how shaded each place about it is |
| Wood | [`Stems.h`], [`ShapeStems.h`], [`MeshWood.h`], [`SolidStems.h`] | a skeleton's stems made into a mesh, and textures along them |
| Leaves | [`Leaf.h`], [`MeshFoliage.h`], [`MeshLeaves.h`], [`MeshFlowers.h`], [`MeshPart.h`] | a leaf, leaves and flowers on a mesh, and what they and wood are added to a mesh through |
| Generators | [`SolidFlat.h`], [`SolidValue.h`], [`SolidColour.h`], [`SolidGradient.h`], [`SolidNoise.h`], [`SolidCells.h`], [`SolidBricks.h`] | solid textures from nothing but a point |
| Surface | [`SolidSlope.h`], [`SolidCavity.h`] | solid textures from the surface: which way the normal faces, and the shape's hollows and edges |
| Operators | [`SolidOperator.h`] and the Solid* headers beside it | solid textures that read others: ramp, adjust, merge, mask, warp, channel, combine |
| Materials | [`SolidMaterials.h`], [`SolidMaterialFile.h`] | graphs built by functions; a graph in a file |
| Behaviour | the Behaviour* headers | decisions; nothing there includes anything of the rest |

What other libraries will want is kept below ProceduralLib: noise and the eigen solver in BaseLib, as plain arithmetic
with no objects; shapes, solid textures, their sampling and the bake in SupportLib.

Everything a scene or an editor holds is an object, the mesh modifiers and every texture, so a graph is saved, loaded
and edited as any objects are.  The surface extraction classes ([`CMarchingCubes`], [`CDualContouring`],
[`CIsosurfaceOctree`]) are plain classes with Init and Kill.
