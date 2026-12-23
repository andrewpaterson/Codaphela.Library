## [`SFloat32RayHit`]

Where a ray met a triangle: how far along the ray, and where on the triangle.  [`SFloat32Ray::MeetTriangle`] fills one
when it returns true and leaves it alone when it returns false.  SupportLib's face tree keeps the nearest one of a
pick, with the face it was on ([`SMeshFaceTreeHit`]).

### [`SFloat32RayHit::fDistance`]

How far along the ray the meeting point is, in lengths of the ray's direction: 2 is the origin plus twice the
direction, whatever the direction's length.  [`SFloat32Ray::GetPoint`] turns it into the point.

### [`SFloat32RayHit::fU`]

The second corner's share of the meeting point, a barycentric coordinate: 1 at the triangle's second corner and 0
along the edge opposite it.

### [`SFloat32RayHit::fV`]

The third corner's share of the meeting point: 1 at the triangle's third corner and 0 along the edge opposite it.  The
first corner's share is 1 less fU less fV, so the point is the three corners each times its share, added.

## [`SFloat32Ray`]

A ray from an origin along a direction, tested against triangles and bounds.  The direction needn't be a unit vector:
every distance along the ray is in lengths of it.  The ray starts at its origin, so nothing behind the origin is met,
and both tests take the furthest distance to look, fFar.  A meeting at exactly the origin or exactly fFar counts.

It is driven in two steps.  Init copies the origin and the direction and works out six numbers the triangle test uses
again for every triangle, and returns false for a direction of no length.  Then MeetBounds and MeetTriangle are called
any number of times.  SupportLib's [`CMeshFaceTree::Pick`] does that: it walks a tree of bounds with MeetBounds to
find the few faces the ray could meet, tests those with MeetTriangle, and lowers fFar to the nearest hit as it goes.
[`CScenePick`] picks through a scene's meshes with one ray, and SceneViewLib makes the ray from a pixel of the view
([`STurntable::ScreenRay`]).

**A triangle** is met by the watertight test of Woop, Benthin and Wald (2013).  The triangle is moved so that the ray
starts at the origin, and sheared so that the ray runs along one axis; in the two axes left, three 2D edge functions
say whether the ray's line passes inside the triangle and where.  The test is chosen for the edges.  Two triangles
that share an edge each work out the same number for it with opposite signs, so a ray down the edge meets one of them
or both and never slips between.  The edge functions are worked out in [`float64`], where a product of two
[`float32`]s is exact, so that holds even where an optimiser fuses a multiply and a subtract.

A triangle's front is the side its corners go anticlockwise seen from, the side its plane's normal is on
([`SFloat32Plane::Init`]).  Its back is met only when bBackFaces says so.

**A bounds** is met by the slab test: along each axis the ray is between the box's two sides over one stretch of
itself, and it meets the box if the three stretches and the stretch from 0 to fFar share a part.  An axis the ray
doesn't move along is a case of its own, in or out for the whole ray, and isn't done by dividing by zero.  The far end
of the shared part is pushed out by [`FLOAT32_RAY_ROUNDING`], 1.0000004, three [`float32`] roundings either way (Ize
2013), so that rounding never rejects a box whose triangle the ray meets.

After an Init that returned false, MeetTriangle returns false, but MeetBounds still answers: it is true for a bounds
that holds the origin.

### [`SFloat32Ray::sOrigin`]

The point the ray starts from.

### [`SFloat32Ray::sDirection`]

The way the ray goes, and its unit of distance.  It needn't be a unit vector.

### [`SFloat32Ray::iAxisX`]

The first of the two axes the triangle test works in once the ray is sheared to run along iAxisZ: 0 for x, 1 for y, 2
for z.  It is the axis after iAxisZ, in the order x, y, z, x, when the ray runs up iAxisZ, and the one after that when
it runs down, so that a triangle's winding in the sheared plane is the same whichever way the ray points.  Init sets
it.

### [`SFloat32Ray::iAxisY`]

The second of the two axes the triangle test works in: the one of the three that is neither iAxisZ nor iAxisX.  Init
sets it.

### [`SFloat32Ray::iAxisZ`]

The axis the ray moves most along, the one its direction's largest number, sign aside, is on: x if it is as large as
the other two, else y if it is as large as z, else z.  The triangle test shears the ray to run along it.  Init sets
it.

### [`SFloat32Ray::fShearX`]

The direction's number on iAxisX divided by its number on iAxisZ: how far the ray moves along iAxisX for each unit
along iAxisZ.  MeetTriangle takes that much, times the corner's depth along iAxisZ, off each corner to straighten the
ray.  0 after a failed Init.

### [`SFloat32Ray::fShearY`]

The direction's number on iAxisY divided by its number on iAxisZ.  0 after a failed Init.

### [`SFloat32Ray::fShearZ`]

One over the direction's number on iAxisZ, which turns a depth along that axis into a distance along the ray.  It is 0
after a failed Init, which is how MeetTriangle knows not to test.

### [`SFloat32Ray::Init`]

Copies the origin and the direction, picks the three axes and works out the three shears.  Changing sOrigin by hand
afterwards is harmless, as both tests read it each time; changing sDirection leaves the axes and shears stale.

- Returns: false for a direction of all zeros.  The origin and direction are still copied, and the shears set to 0.

### [`SFloat32Ray::MeetTriangle`]

Whether the ray meets the triangle psA, psB, psC between its origin and fFar, and where.

It moves the three corners by the origin, shears them, and works out the three edge functions.  With all three
positive or zero the ray's line passes through the front of the triangle, an edge or a corner included; with all three
negative or zero, through its back, which counts only with bBackFaces.  It then returns false if the three add up to
zero, which is a triangle seen edge on or one with no area, and if the meeting point is behind the origin or beyond
fFar.

- `psA`: the triangle's first corner.
- `psB`: its second corner, whose share of the hit is psHit's fU.
- `psC`: its third corner, whose share is psHit's fV.
- `fFar`: the furthest distance to look, in lengths of the direction.  A negative one meets nothing.
- `bBackFaces`: whether the triangle's back is met too.
- `psHit`: where the meeting goes.  It is written only when the function returns true.
- Returns: false if the ray misses, or was made by an Init that failed.

### [`SFloat32Ray::MeetBounds`]

Whether the ray passes through a bounds between its origin and fFar.  The box's sides count as in, so a ray that runs
along a face or an edge meets it.  An empty bounds is never met, nor one wholly behind the origin.

- `psBounds`: the box to test.
- `fFar`: the furthest distance to look, in lengths of the direction.
- `pfNear`: where the distance at which the ray goes into the box is put, 0 if the origin is inside it.  It is written
  only when the function returns true.
- Returns: true if the ray is in the box somewhere from its origin to fFar.

### [`SFloat32Ray::GetPoint`]

Sets psDest to the point at a distance along the ray: the origin plus the direction times fDistance.
[`CScenePick::Pick`] makes a hit's point from its distance with it.
