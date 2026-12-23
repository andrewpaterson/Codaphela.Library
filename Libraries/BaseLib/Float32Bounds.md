## [`SFloat32Bounds`]

A box along the axes: a minimum and a maximum corner.  Empty, it has its minimum above its maximum, and a point
exactly on its surface counts as outside it.  It is two [`SFloat32Vec3`]s, public, with no constructor, in whatever
units its caller's points are in.

It is the box other code asks first, before a costlier test: every SupportLib shape gives one ([`CShape::GetBounds`]),
[`CMeshFaceTree`] keeps one for each node of its tree of a mesh's faces, and ProceduralLib's grids and octrees are
laid out over one.

It is filled by adding to it.  Init() makes it empty: the minimum is set above the maximum, at 3.4e38 and -3.4e38
([`FLOAT32_BOUNDS_LARGEST`]), so that the first point added becomes both corners.  IsEmpty says whether it is still
so.  An empty bounds has no sensible centre or size, and the functions that would need them (Distance, Add of a
bounds, AddTransformed) ask IsEmpty first; GetCenter and GetSize don't.

Distance is how far a point is from the surface, exactly: negative inside and positive outside.  Contains is a
distance below zero, so a point exactly on the surface is outside, as it is for a [`CShape`].  A bounds made from one
point, or flat in any axis, contains nothing.

SupportLib uses a bounds with -3.4e38 and 3.4e38 as its corners for a shape that goes on for ever
([`CHalfSpace::GetBounds`]), and tests for those numbers before measuring one ([`CShape::Gradient`]).  This struct has
no function for that.

[`Float32CenteredBoxDistance`], declared beside it, is the distance both it and [`SFloat32Box`] use: from a box
centred on the origin with its sides along the axes, given as half its length each way, to a point.  Outside it is the
length of how far the point is beyond each side; inside it is how far the point is from the nearest side, negative.

### [`SFloat32Bounds::sMinimum`]

The corner with the smallest x, y and z.  In an empty bounds each is 3.4e38.

### [`SFloat32Bounds::sMaximum`]

The corner with the largest x, y and z.  In an empty bounds each is -3.4e38.

### [`SFloat32Bounds::Init`]

Sets the bounds.  Init() makes it empty.  Init(psMinimum, psMaximum) copies the two corners as they are given: it
doesn't put them in order, and a minimum above the maximum in any axis is an empty bounds.  Init(psPoints, uiStride,
uiNumPoints) makes it empty and adds each point, which gives the smallest bounds that holds them all, or an empty one
for no points.

- `psPoints`: the first point of an array.
- `uiStride`: how many bytes from one point to the next, the size of an [`SFloat32Vec3`] for a plain array
  ([`GetPosition`]).
- `uiNumPoints`: how many points.

### [`SFloat32Bounds::IsEmpty`]

Whether the bounds holds nothing: its minimum is above its maximum in x, y or z.  A bounds of one point isn't empty.

### [`SFloat32Bounds::Add`]

Grows the bounds to hold more.  Add(psPosition) lowers each number of the minimum and raises each of the maximum to
take in a point.  Add(psBounds) adds another bounds' two corners, and does nothing if that bounds is empty.

### [`SFloat32Bounds::AddTransformed`]

Grows the bounds to hold another bounds moved by a matrix.  It moves each of psBounds' eight corners
([`Float32Vec3TransformCoord`]) and adds it.  The result holds every point of the moved box, and is larger than it
need be when the matrix turns it.  It does nothing if psBounds is empty.  [`CScenePickMesh::PickSkinned`] builds a
posed mesh's bounds from its bones' bounds this way.

### [`SFloat32Bounds::GetCenter`]

Sets psDest to the point halfway between the two corners.  It doesn't ask IsEmpty: an empty bounds' centre comes out
as (0, 0, 0).

### [`SFloat32Bounds::GetSize`]

Sets psDest to the bounds' length along x, y and z: the maximum less the minimum.  It doesn't ask IsEmpty: an empty
bounds' size overflows to minus infinity in each axis.

### [`SFloat32Bounds::Distance`]

Returns how far psPosition is from the bounds' surface, negative if it is inside ([`Float32CenteredBoxDistance`] about
the centre).  For an empty bounds it returns 3.4e38.

### [`SFloat32Bounds::Contains`]

Whether psPosition is inside the bounds: its Distance is below zero.  A point on a face, an edge or a corner isn't
inside, and nothing is inside an empty bounds.
