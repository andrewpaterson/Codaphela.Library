# Unwrapping and Virtual Textures

A mesh with no UVs (an isosurface, a procedural mesh) is given a UV layer so it can have a texture of its own, and
that texture is baked from materials that give a colour at any point in space.  The aim is a single megatexture, as
Rage's (id Tech 5's MegaTexture): every surface its own texels, nothing tiled, kept as pages of which only those in
view are in memory.  This page is the unwrap as built (charts, flattening, packing, baking), the virtual texture as
planned, and the user's decisions.

Both plans are being built from.  [`SupportLib/UnwrapPlan.txt`] has steps 1 to 8 built and 9 (the virtual texture)
and 10 (loaded textures) not started.  [`SupportLib/VirtualTexturePlan.txt`] is an outline: nothing in it is built,
and only what the unwrap plan records as decided is decided.  The texture generators a bake reads came first, in
[`ProceduralLib/TexturePlan.txt`].

## UV layers and layouts

A [`CMesh`]'s UVs are a [`CMeshUVCoords`]: layers ([`CMeshUVLayer`]), each its UVs and, for each face, its corners'
UVs ([`SMeshUVFace`], none for a face without).  Faces of different charts can share a corner position and still have
different UVs, so a seam needs no extra corners.

A mesh's layout is its charts packed into a rectangle measured in texels at the scene's texel density.  The UV layer
is each corner's place in that rectangle, 0 to 1 across it, and the layer keeps the layout's size
(miLayoutWidth and miLayoutHeight, saved with it; 0 when the UVs aren't a layout), so a bake needs only its texture.
A face anticlockwise seen from outside is anticlockwise in UV, u to the right and v up.

Instances share a mesh, so where a copy of the layout sits in the virtual texture is to belong to the instance: its
address, in pages.  Repeated props are to point at one copy; an instance that bakes lighting has its own.  Until the
virtual texture is built the layout is an ordinary image the size of the rectangle, the mesh's material's diffuse
image.

## The unwrap

[`CMeshUnwrap`] is a mesh modifier that gives a mesh UV layer 0 in three stages, as every unwrapper does them
(Hormann, Levy and Sheffer's course notes; xatlas), and keeps everything else the mesh has.  It goes on an editor's
stack after any modifier that rebuilds faces, as those refuse a mesh with UVs ([`CMeshModifier::CanRebuild`]).

| Setting | Default | Meaning |
|---|---|---|
| mfTexelsPerUnit | (given) | The scene's texel density: texels to a unit of the mesh. |
| meCharts | [`MUC_Grown`] | [`MUC_Box`] or [`MUC_Grown`]. |
| meFlatten | [`MUF_Rigid`] | [`MUF_Projected`], [`MUF_Conformal`] or [`MUF_Rigid`]. |
| mfChartAngle | 60 degrees | How far a grown chart's faces may be from its average normal. |
| miPageSize | 120 | A virtual texture page's texels less its border (128 less 4 each side): a layout's sides are whole pages. |
| mbOnPages | true | Charts placed on pages where that wastes little. |
| miGutter | 4 | Texels between charts at the finest level, and the packing cell's size. |

### Charts

[`CMeshCharts`] cuts the faces into charts, pieces that flatten without much stretch; their edges are the seams.

- [`CMeshCharts::MakeBox`] (box projection): each face goes to whichever of the six axis directions its normal is
  nearest, and faces of one direction joined by an edge are a chart.  It can't fold, but stretches on slopes (up to
  1 / cos 54.7 degrees) and makes many seams on a curve.
- [`CMeshCharts::Grow`]: from each face not yet in a chart, a chart grows across edges, taking whichever face beside
  it is nearest its area weighted average normal while that is within the angle.  A face that ends up more than 85
  degrees from the final average leaves, so a chart laid flat across its normal can't fold.
- [`CMeshCharts::Regrow`]: a chart that folds or overlaps itself once flattened (found by the overlap measure) has its
  faces grown again at half the angle, until none does.

There is no check that a chart is a disc: one only has to lie flat without overlapping itself.

### Flattening

- Projected: across the chart's normal.  Faces are stretched where they slope from it.
- Conformal: Least Squares Conformal Maps (Levy, Petitjean, Ray and Maillot 2002), [`FlattenConformal`].  Each
  triangle's Cauchy-Riemann equations in its own plane, weighted by the root of its area, with the two UVs furthest
  apart pinned; angles are kept, so a texture isn't sheared.  The chart is then scaled so its area in texels is its
  area at the density.  It is solved directly ([`Float64SparseLeastSquaresDirect`]: A'A in a
  [`CFloat64SkylineMatrix`], its unknowns in reverse Cuthill-McKee order, Cholesky factored).
- Rigid: As-Rigid-As-Possible (Liu, Zhang, Xu, Gotsman and Gortler 2008) from LSCM's UVs, [`FlattenRigid`], ten
  local/global rounds.  The global step's matrix never changes, so it is factored once
  ([`CFloat64SparseLeastSquares`]) and solved for u and v each round; a triangle's nearest turn comes from its map
  directly, with no SVD.  Areas are kept as well as angles, so texel density is even across a chart.

Each chart is then turned to its smallest bounding rectangle, which has a side along a side of the chart's convex
hull.  BaseLib also has conjugate gradients ([`Float64SparseSolve`]) and CGLS ([`Float64SparseLeastSquares`]) over a
[`CFloat64SparseMatrix`], which LSCM used first.

| Flattening | Angles kept to (sphere; isosurface of five spheres) | Texels per area against the density (sphere; isosurface) |
|---|---|---|
| Box projection | 1.7 times | |
| LSCM | 1.11; 1.10 | 0.77 to 1.48; 0.63 to 1.44 |
| ARAP | 1.11 to 1.21; 1.10 to 1.32 | 0.88 to 1.14; 0.76 to 1.20 |

These, from TestMeshUnwrap's meshes (2026-11-15 and 11-16), are why grown charts by LSCM became the default and ARAP
then replaced LSCM as it.

### Packing

[`CBitmapPacker`] packs shapes made of rows of bits ([`CBitRows`]), each where it first fits, lowest then leftmost.
A chart is the cells (miGutter texels square) its triangles cover, grown a cell all round for its gutter; of its four
quarter turns the one that reaches least high is kept.  Charts go biggest first across a layout as wide as the root
of their cells' area, and the layout's sides are rounded up to whole pages.  Charts fit into each other's hollows,
which bounding rectangles can't: packed as rectangles along a skyline, charts filled 0.31 to 0.53 of their layouts;
packed as cells, 0.44 to 0.63 (2026-11-15).

With mbOnPages a chart no bigger than a page is placed within one page, and a bigger one from a page's corner, if that
takes the layout no more than a quarter of a page higher than the best place would ([`CBitmapPacker::Find`]'s step and
within).  A chart on one page is baked again with that page alone, where across a corner it would take four.  A box, a
sphere and a torus at 64 texels a unit: 16 of their 24 charts on pages, against 4 by chance, the layout no larger
(2026-12-01).  Each chart's rectangle (its cells', gutter and all, in texels at level 0) is kept and saved with the
unwrap ([`CMeshUnwrap`]'s maiChartRects), so a change can find the pages it touches.

### Measures

[`SupportLib/MeshUVMeasures.h`] is what an unwrap is judged by: faces missing UVs ([`CountMeshUVFacesMissing`]),
turned over ([`CountMeshUVFacesTurned`]), outside the layout ([`CountMeshUVsOutside`]), overlapping
([`CountMeshUVOverlaps`]: insides sharing area, found through a grid of cells), how much of the layout is covered
([`MeasureMeshUVArea`]), and how much each face is stretched ([`MeasureMeshUVStretch`]: the singular values of its
map from 3D to texels; their ratio is angle distortion, their product against the density squared area distortion).
The same measures work on one chart's triangles as it is laid flat.

## Baking

Baking is why seams are cheap: every chart is baked from its own 3D points, so neighbouring charts match at a seam
without their UVs lining up, as a painted texture's must.  Little stretch matters more than short seams.

A material is a [`CSolidTexture`]: a [`CObject`] that gives a sample ([`SSolidSample`]: colour, height, shine, gloss
and glow) at a point and normal in the world, through a placement ([`CSolidTexture::Place`]: origin, axes, scale) in
world units, so texel density changes how sharp a surface is, never how it looks.  It is told the texel's width, so a
texture finer than a texel gives its average, not its noise.  [`CSolidChecker`] is a box filtered 3D checker, which
is also the test of stretch: squares that stay square and the same size everywhere mean a good unwrap.  The
generators and materials built on it are ProceduralLib's ([`ProceduralLib/TexturePlan.txt`]).

[`BakeMeshTexture`] bakes one image through any UV layer at any size: each texel whose centre a face's UV triangle
covers takes the texture at the 3D point and normal its barycentric position gives; then every texel no face covers
takes its nearest covered one's colour, breadth first (dilation), so filtering at a seam or gutter finds the chart's
colour.

[`CMeshBake`] is the modifier that bakes a mesh: through UV layer 0 at the layer's layout size, every mip level (each
level baked from the texture at half the size, never shrunk from the level above), into one white material whose
diffuse image and its levels ([`CMaterialImage`]'s mapLevels) the bake is.  Each face's old diffuse colour tints its
texels.  Since the texture generators it also takes more samples a texel at coarser levels, shades the colour by the
texture's height, can bake the tilted normals as a bump image (and then gives the colour no relief, as the renderers
light the bumps), shares its rows among threads
([`CMeshBake::SetJobs`]) and can be stopped early ([`CMeshBake::SetStop`]).  Both renderers draw the baked levels
([`CTextureLevels`], [Scenes](scenes.md)), and both light each pixel by the bump image's normals.

## The virtual texture

One texture over every mesh of a scene, after Rage's (van Waveren's and Barrett's notes): each mesh's texels its own,
cut into pages of which only those wanted are baked, stored or in memory.  It suits this project because the object
database already pages (a page is a small object, named by its level and place, read when wanted and freed when not),
and because the textures are procedural: a page needn't exist until it is wanted, and is baked then, and again after
a change.  Built 2026-12-01 and 02 as Part D of SupportLibPlan.txt (finished, and deleted 2026-12-02: 5d647f626 is
the last commit that has it); [`SupportLib/VirtualTexturePlan.txt`] was its outline.

- **Pages.**  128 texels square, the middle 120 the texture's and a 4 texel border round them the texels beside, so
  filtering at a page's edge finds its neighbours.  A layout's sides are whole pages (miPageSize 120), and a chart no
  bigger than a page sits within one ([Packing](#packing)).
- **The texture** ([`CVirtualTexture`]): unwrapped meshes, or mesh editors, each with the solid texture it is baked
  from.  Layout packs their layouts, in whole pages, into a square of pages a power of two a side; each level after
  is half as many, to one.  A mesh's UVs over its layout become UVs over the whole texture by its place
  ([`CVirtualTexture::GetUV`]).  Every instance of a mesh shares its texels.
- **Baking a page** ([`CVirtualTexture::BakePage`]): every layout over the page is baked at the page's own level (never
  shrunk from the level above) into a region a margin of 8 texels bigger than the page, filled out from the texels
  faces cover, and the page cut from its middle; so a page baked alone is the whole layout's bake where faces cover it,
  and its border is its neighbours' texels.  Colours and normals (the bump image, [Baking](#baking)), the normals
  tilted by the texture's height and the colour with no relief, more samples a texel at coarser levels.  Bakes of
  whole layouts and of pages draw into the same [`CMeshBakeRegion`].
- **A page as an object** ([`CVirtualPage`]): its colours and its normals as BC7 blocks ([`SupportLib/BC7.h`], Richard
  Geldreich's encoder and decoder), 16 KB each.  [`CVirtualTexture::GetPage`] reads a named texture's page from the
  database by its name, level and place, or bakes, encodes and stores it (mbStore); [`CVirtualTexture::Changed`]
  destroys a mesh's stored pages at every level, so they're baked again.
- **A scene** has one ([`CScene`]'s mpVirtualTexture; not in scene files).  Its render scene gives it each editor's
  output as it is cooked, and the cooked mesh's UVs become UVs over the whole texture, its submeshes white, as the
  texels are already tinted ([`CCookedMesh`]'s mbVirtual).
- **The rasteriser** ([`CRasterVirtual`]): a page table for every level and a cache of pages, colours and normals
  (32 pages a side, 4,096 texels, unless [`CRasterFrame::SetVirtualCache`] says).  A texel is from the page its level of
  detail wants if the cache has it, else from the nearest coarser level's, so nothing is missing, only blurred until its
  page comes; the last level's page is always there.  As it samples it notes the page it wanted in a bitmap of its
  thread's own; after the frame [`CRasterFrame`] joins them and loads what is missing, coarsest first and at most 16 a
  frame, letting go of the page used least lately when the cache is full, but never one the frame used (wanted, or
  coarser than one wanted): a cache too small for the view keeps what it has and draws the rest from coarser levels,
  rather than loading pages over pages it's drawing, and loads nothing more until the view moves.  A virtual mesh is
  bumped by the cache's normals.
- **Vulkan** ([`CVulkanVirtual`], [Scenes](scenes.md)): the same cache and page table as images and storage buffers, the
  pages' BC7 blocks copied in as they are where the device can sample BC7; the fragment shader finds and samples pages
  as the rasteriser does and marks the pages it wanted as it draws.  After every frame both renderers' caches hold the
  same pages.
- **Baking in the background** ([`CVirtualTexture::SetJobs`], [`CVirtualTexture::Request`],
  [`CVirtualTexture::Collect`]): with jobs, a page never baked is asked for and baked and encoded on a job, and put in
  the cache after the frame it is done by; no frame waits for a bake but the last level's.  A job reads the meshes and
  textures through plain pointers gathered on the scene's thread, and only that thread makes page objects and stores
  them, as the object system isn't yet safe to use from several threads ([`StandardLib/ThreadSafetyPlan.txt`]).  A
  mesh changed while its pages bake stops them and waits for them first.

TestVirtualTexture, TestRasterVirtual and TestRasterFrameVirtual prove it: a page against the whole layout's bake;
the cache, its fallbacks and letting go, and a page refused while every slot is in use; a plane drawn from its pages as
it is from ordinary images (the same pixels); a camera moving across it close in with nine pages of cache, 33 loaded and
17 baked, the rest read back; a cache of four, too small for a still view, loading nothing once it's full; baked by
jobs held back or on threads of their own, the same bytes as baked at once.

## Decisions

The user said texturing is outside their expertise, so choices here are explained and a recommendation made each
time (2026-11-15).

1. Unwrapping lives in SupportLib: it is for any mesh, not only isosurfaces (the user, 2026-11-15).
2. Textures will be both baked and loaded; baked first (the user, 2026-11-15).
3. The texturing is a megatexture, as Rage's, on the object database (the user, 2026-11-15).
4. The user took every recommendation for it (2026-11-15):
    - texel density is one setting for the whole scene, texels per world unit, chosen by eye; every chart is laid out
      at its true size in texels, not scaled to fill an image;
    - every mip level is baked from the materials, not shrunk from the level above, and each level's gutters dilated;
    - charts are packed onto the page grid where they can be, with gutters of about 4 texels at the finest level;
    - one UV layer of unique texels, with lighting and decals baked into it, so no lightmap layer; tiling loaded
      textures are a second layer, for those materials only, later;
    - where a mesh's charts are is kept, so a change of material or light re-bakes the pages it touches without
      unwrapping again;
    - materials give a colour at a 3D point and are scaled in world units;
    - an instance that bakes lighting has texels of its own; small repeated props share their mesh's;
    - UVs are made ready for the virtual texture now, but the first textures are ordinary images, one a mesh.
5. After steps 1 to 8, asked one at a time (the user, 2026-11-16): the layout's size is kept on the UV layer; solid
   textures have a placement; every mip level is baked; a bake keeps a face's old colour as a tint; grown charts by
   LSCM stay the default; the solver is made faster and TestMeshUnwrap runs on the W65C816 again with coarser meshes
   there; ARAP is built (it became the default); the textured scene's three hundredths allowance stays and FMA stays
   on; texture generators come before steps 9 and 10.
6. LSCM is solved directly rather than by conjugate gradients (2026-11-16): conjugate gradients took about as many
   iterations as a chart has UVs, and TestMeshUnwrap fell from 12.5G to 3.66G cycles on the 65C64 and from 60.7G to
   13.5G on the W65C816 (with spheres of 16 by 8 and tori of 24 by 8 there), inside its 4G instructions.
7. Texel density, first look (2026-11-16): spheres of radius 1 with a quarter unit checker in WindowInputTester's
   isosurface tab looked "much better" to the user at 128 texels to the unit than at 64.  Settled as decision 9.

The rest were asked one at a time on 2026-12-01 and 02, when what was left of the four plans was planned again
(SupportLibPlan.txt), each with a recommendation the user took unless it says otherwise.

8. A chart wider or taller than 1,024 texels (eight pages) is split; the reason is a layout's image before the virtual
   texture and tighter packing, not the cache, which fetches only the pages on screen (the user, 2026-12-01: "1024
   texels").
9. The texel density is the scene's, 128 texels to a unit when it doesn't say, and every unwrap and bake of its meshes
   reads it (the user, 2026-12-01: "Per scene, default 128").
10. Pages of 128 texels with a 4 texel border, 120 used; a cache 4,096 texels square (1,024 pages), a setting a small
    machine or the rasteriser can make 2,048 (the user, 2026-12-01: "128 page, 4096 cache").
11. A page has two layers, colour (ARGB) and normals (x, y and z in the mesh's space), each a cache of its own sharing
    one page table; shine, gloss and glow become a third layer when a renderer reads them (the user, 2026-12-01:
    "Colour + normal").
12. A page is encoded once, when it is baked, and stored so: both layers BC7 (the user, 2026-12-01: "BC7 stored").
    The normals can't be BC5, which keeps two channels and rebuilds z as positive: these are in the mesh's space and
    point any way.  Vulkan copies the blocks in as they are; the rasteriser decodes a page as it enters its cache.
    Storage is lossy, and a page is made exact again only by baking it again.
13. The codec is Richard Geldreich's bc7enc.cpp and bc7decomp.cpp from github.com/richgel999/bc7enc_rdo (b943862,
    2026-07-30), ported into the house style (the user: "see if you can use Rich Geldreich['s] version, refactored for
    compatibility and style with these projects"), taken under its public domain choice (its licence is MIT or the
    Unlicense), and proved block for block against the original before tidying.  Not bc7e.ispc (it needs Intel's ISPC)
    nor Basis Universal's scalar port (Apache 2.0, machine-derived).  It is left out of the 65 suites (the user: "Leave
    it out of their test suites (unless it proves good exercise / testing for the compilers)"): tried once through
    the HCP65 compiler, it passed on both processors and found no compiler fault (2026-12-02).
14. An opaque block decodes with alpha 255 exactly ([`SBC7Settings`]'s bOpaqueAlpha, the default): bc7enc chose mode
    6's p bits for colour alone, so about 8% of opaque texels came out 254, and neither it nor bc7e.ispc guards
    against that.  With it off the port is bc7enc's block for block (the user, 2026-12-02: implement it and test it).
15. A chart no bigger than a page sits within one page, and a bigger one starts at a page's corner where that takes the
    layout no more than a quarter of a page higher: within one page keeps a small chart's pages to one (2026-12-01).
16. Each of the rasteriser's workers notes the pages it samples in a bitmap of its own, joined after the frame (the
    user, 2026-12-01: "Note as it draws").  Vulkan's fragment shader marks them with an atomicOr as it draws, rather than
    in a feedback draw of its own, so a device needs fragmentStoresAndAtomics, which every desktop one has; one without
    isn't chosen (the user, 2026-12-02: "Yes, accept the new GPU requirement").
17. Jobs never touch the object system, which isn't yet safe to use from several threads: a job bakes through plain
    pointers gathered on the scene's thread, and that thread makes, stores and reads the page objects (2026-12-02).
18. A cache never lets go a page its frame used (the user, 2026-12-02: "Build it").  Letting go the one used least
    lately, as it did, meant that once the view wanted more than the cache held every slot tied and each frame's 16
    loads went into one slot, each over the last (in Vulkan each waiting for the GPU); preferring a slot not filled
    that frame stopped that but let go pages in use, so 16 areas of the picture swapped between fine and blurred every
    frame.  Keeping the frame's pages is, as far as we know, what virtual texturing usually does: a cache too small for
    the view shows as blur, not churn.
19. The rasteriser's log2 ([`RasterLib/Rasteriser.cpp`]'s RasterLog2) is exact to within 1/350, so the rasteriser picks
    the level Vulkan's shader does: taking the bits after the highest as the fraction, it was up to 0.086 low, and near
    where a view changes level the two renderers' caches held different pages (2026-12-02).
20. Baked lighting not yet (the user, 2026-12-01: "Not yet"): every light stays live in the renderers, lit per pixel
    from the baked normals, and every instance shares its mesh's texels.  Direct light baked without shadows or bounced
    light would only repeat what the renderers work out, at the cost of a private copy of texels for each lit
    instance.  When shadows, ambient occlusion or bounced light are wanted it takes the shape decision 4 gave: light in
    the same texels, and an instance that bakes lighting with its own copy of its layout.

## Large and small charts

A chart wider or taller than `MESH_UNWRAP_LARGEST` texels (1,024, eight pages) is cut in two across the longest side
of its faces' bounds, at the median ([`CMeshCharts::Cut`]), and flattened again, until no piece is: growing again at a
smaller angle can't split one that's flat.  It keeps a layout's image small before the virtual texture and packs
better; the virtual texture itself fetches only the pages on screen (decision 8).  Once, after the first flattening, a
grown chart whose bounds cover fewer than `MESH_UNWRAP_SMALLEST` gutter cells joins the neighbour across an edge
whose normal is nearest its own ([`CMeshCharts::Merge`]), as it's smaller than the gutters round it; one that then
folds is grown again as any is.

## Loaded textures

A mesh can keep UVs of its own, for a texture loaded from a file that tiles, on a layer beside the unwrap's: a
material's image says which layer it reads ([`CMaterialImage`]'s meUVSource, saved in the scene file's UVSources
chunk), and the cook gives each face's vertices the UVs of the layer its material's diffuse image reads, the first
unless it says or if the mesh hasn't that layer, so both renderers draw it with no change.  OBJ has one set of UVs, so
only the first layer goes through it.

## The scene's texel density

A scene says how many texels to a unit of it its meshes are unwrapped at ([`CScene::mfTexelsPerUnit`], the scene
file's TexelDensity chunk, 128 when it doesn't say), and [`CScene::ApplyTexelDensity`] sets every [`CMeshUnwrap`] of
the meshes its instances use to it.  A scene in millimetres sets its own: 0.128 to a millimetre is 128 to a metre
(decision 9).

## Not done

- Baked lighting (shadows, ambient occlusion, bounced light): not yet (decision 20).  Shine, gloss and glow would be a
  third layer of every page once a renderer reads them.
- A scene file doesn't keep its virtual texture: whatever builds the scene makes it, adds the editors and lays it out.
- The page cache is a fixed size, set by the program, not from the scene's surface area.
- A cache too small for the view draws the rest blurred, unevenly; asking for coarser pages everywhere when the cache
  is short (a level of detail bias) would make the blur even.
- An instance scaled up has fewer texels to the unit than the density.  Proposed: allowed for now; an instance with
  its own copy could have a layout at its scale later.
- How the bump image lights (no bumps, the lights far away at each pixel, or every light) is the renderer's setting
  ([Scenes](scenes.md)).
