# Geometry

BaseLib's geometry is a set of small value types: vectors of two, three and four numbers in each number type, 4x4
matrices, a quaternion, a few solid shapes with a ray to test them against, and lines on a whole number grid.  None
has a virtual function or a constructor that does more than set its numbers, so an array of vectors is an array of
their numbers.  Only the classes that merge and split lines allocate.

This page says which way round everything is first, as that is what a caller gets wrong, and then goes through the
vectors, the matrices and rotations, the shapes and the lines.  The images, meshes and scenes built from these are
SupportLib's.

## The parts

| Part | What it is |
|---|---|
| [`SVec2`], [`SVec3`], [`SVec4`] | The templates every vector is made from: the elements, the operators, saving. |
| [`SFloat32Vec3`], [`SInt32Vec2`] and the rest | A vector of one number type and size, with printing and its own functions. |
| [`SFloat4x4`], [`SDouble4x4`] | A 4x4 transform in [`float32`] and in [`float64`]. |
| [`SQuaternion`] | A rotation as four [`float32`]s. |
| [`SFloat32Symmetric3x3`] | A symmetric 3x3 matrix with its eigenvalues, for fitting. |
| [`SFloat32Bounds`], [`SFloat32Box`], [`SFloat32Plane`], [`SFloat32Sphere`], [`SFloat32Triangle`] | Shapes in three dimensions, each with its distance from a point. |
| [`SFloat32Ray`] | A ray, and where it meets a triangle or a bounds. |
| [`CLine`] | A line between two points of a whole number grid. |
| [`MinimiseLines`], [`SplitLines`], [`CLinePositionCache`], [`CPositions`] | Merging lines that run along each other and splitting them where they join. |

## Conventions

**Axes.**  A vector doesn't say which way its axes point, and BaseLib gives its numbers no unit.  Where the code has
to choose, it takes right-handed axes:

- The cross product of the x axis and the y axis is the z axis ([`Float32Vec3Cross`]).
- [`Float4x4LookAtRH`] and [`Float4x4PerspectiveFovRH`] make a view whose camera looks down its negative z axis,
  with x to its right and y up.
- A triangle's front, and the side a plane made from three points faces, is the side its corners go anticlockwise
  seen from ([`SFloat32Plane::Init(SFloat32Vec3*, SFloat32Vec3*, SFloat32Vec3*)`]).

**Angles** are in radians, and a positive angle turns the x axis towards the y axis, the y axis towards z and the
z axis towards x: anticlockwise seen from the positive end of the axis turned about.  The matrix makers, the
quaternion and [`Float32Vec3RotateAboutNormalisedAxis`] all turn the same way.  One function takes degrees:
[`SFloat64Vec2::Transform`], whose callers (the vector paths of SupportLib and GerberLib) hold their rotations in
degrees.  In two dimensions anticlockwise means with y up.  On a screen, where y goes down, the same numbers turn
clockwise.

**Row vectors.**  A point is a row and the matrix is on its right: the point times the matrix is the point moved.
So a matrix's rows are where the axes go.  Row `x` is where the x axis goes, `y` and `z` likewise, and row `pos` is
where the origin goes.  [`SFloat4x4`] is those four rows, each an [`SFloat32Vec4`]: 16 [`float32`]s in 64 bytes, the
translation in the thirteenth, fourteenth and fifteenth.

**Products.**  [`Float4x4Multiply`] takes a left and a right matrix, and the result moves a point by the left one
first and the right one second.  A turn about z multiplied by a move along x turns the point and then moves it:

```text
Float4x4RotationZ(&sTurn, N_PI / 2);
Float4x4Translation(&sMove, 10, 0, 0);
Float4x4Multiply(&sBoth, &sTurn, &sMove);              //(1, 0, 0) goes to (10, 1, 0).
Float4x4Multiply(&sBoth, &sMove, &sTurn);              //(1, 0, 0) goes to (0, 11, 0).
```

**Names.**  The functions that aren't members are named for their type, and take where to put the answer first:
`Float32Vec3Add(&sOut, &sA, &sB)`.  Two spellings live side by side.  A member is [`SFloat32Vec3::Normalize`] and
[`SVec2::Maximise`]; a function is [`Float32Vec3Normalise`] and [`Float32Vec3Maximize`].

**Lines** are different from all of the above: whole numbers, two dimensions, and directions named as a compass
with names of its own (see [Lines on a grid](#lines-on-a-grid)).  A line has a start and an end but no left or
right side.

## Vectors

### Which there are

Every vector here is a struct derived from one of the three templates, which take the element's type and a wider
type to square it in.  RasterLib makes three more straight from the templates, with number types of its own.

| Elements | 2 | 3 | 4 | Squares in |
|---|---|---|---|---|
| [`float32`] | [`SFloat32Vec2`] | [`SFloat32Vec3`] | [`SFloat32Vec4`] | [`float64`] |
| [`float64`] | [`SFloat64Vec2`] | [`SFloat64Vec3`] | [`SFloat64Vec4`] | [`float128`] (a `long double`) |
| [`int16`] | [`SInt16Vec2`] | [`SInt16Vec3`] | [`SInt16Vec4`] | [`int32`] |
| [`int32`] | [`SInt32Vec2`] | [`SInt32Vec3`] | [`SInt32Vec4`] | [`int64`] |
| [`int64`] | [`SInt64Vec2`] | [`SInt64Vec3`] | [`SInt64Vec4`] | [`int64`]: there is nothing wider |
| `#!text int` | [`SIntVec2`] | [`SIntVec3`] | [`SIntVec4`] | the type twice as wide |
| [`size`] | [`SSizeVec2`] | | | the unsigned type twice as wide |
| [`uint32`] | [`SUInt32Vec2`] | | | [`uint64`] |

They exist for what the other libraries measure in:

- **[`SInt32Vec2`]** is a position or a size in whole units.  WindowLib's components are placed and sized in pixels
  with it, SupportLib's diagrams too, and LogiCim's circuits are on a grid of them.  The lines of this page are
  made of it.
- **[`SFloat64Vec2`]** is a point of a drawing, in fractions of a unit: GerberLib's and KicadLib's coordinates,
  LogiCim's view, and the paths WindowLib and the IDE draw their shapes and icons from.
- **[`SFloat32Vec3`]** is a position, a normal or a colour in three dimensions: the meshes and shapes of SupportLib,
  ProceduralLib and Sculpt.  [`SFloat32Vec2`] is a texture coordinate, and [`SFloat32Vec4`] a row of a matrix.
- **[`SSizeVec2`]** is a size that counts things: an image's width and height, a tile map's columns and rows.
  [`SUInt32Vec2`] is the size SupportLib's image keeps as a saved field, the same width on every target.
- **[`SInt32Vec3`] and [`SInt64Vec3`]** are RasterLib's: positions in whole numbers, and normals and light
  directions in 64 bits.

The `#!text int` vectors are as wide as the target's `#!text int`, which is 16 bits on the W65C816.  Nothing but
tests uses them, the [`int16`] vectors, [`SInt64Vec2`] or [`SInt64Vec4`].  [`SFloat64Vec4`] is the rows of an
[`SDouble4x4`] and nothing else uses it.

### What the templates give

A vector's elements are public fields, `x`, `y`, then `z`, then `w`.  The templates give every vector:

- constructors from its elements and from a pointer to an array of them, and for [`SVec4`] from an [`SVec3`] and a
  `w`;
- `+`, `-`, `+=`, `-=` between vectors, `*`, `/`, `*=`, `/=` by one number, and `==` and `!=`;
- [`SVec2::Init`], [`SVec2::Zero`], [`SVec2::Add`] and [`SVec2::Subtract`] for code that doesn't use operators;
- [`SVec2::SquareMagnitude`], which squares and adds in the wider type and returns it, and [`SVec2::Magnitude`],
  its square root as an element;
- [`SVec2::Save`] and [`SVec2::Load`].

[`SVec2`] alone has two more, for a vector used as a size.  [`SVec2::Contains`] is whether a point is inside it,
from 0 up to but not including each element.  [`SVec2::Maximise`] grows each element to at least another's.

The operators return the template, not the struct.  That is assigned to a struct without a cast, but a member of the
struct can't be called on it: `(sA + sB).Normalize()` doesn't compile.

Each struct adds [`SFloat32Vec3::Print`], which writes it as `[  345,    1]` with its elements lined up, and an
array type ([`CArrayFloat32Vec3`], [`CArrayInt32Vec2`]).  The [`float32`] vectors of two and three have a large
array as well ([`CArrayLargeFloat32Vec3`]), as a mesh's positions pass 64KB on the W65C816
([Collection Types](collections.md)).

### The functions beside each

| Functions | What they do |
|---|---|
| `Dot`, `Cross` | The dot product.  The cross product of two vectors of three, and for vectors of two the one number that is its z ([`Float32Vec2Cross`]), positive when the second is anticlockwise of the first.  Vectors of four have none. |
| `Add`, `Subtract`, `Scale`, `Swap` | As named. |
| `Minimize`, `Maximize` | The smaller, or the larger, of each element. |
| `MinMax` | The smallest and largest of each element over an array.  No points leaves both as they were. |
| `Lerp`, `InterpolatePosition` | A point between two: at 0 the first, at 1 the second. |

The float vectors have more:

- [`SFloat32Vec3::Normalize`] makes the vector one unit long.  A vector of no length stays all zeros.
  [`Float32Vec3Normalise`] does the same into another vector but divides by the length without looking, so a vector
  of no length comes out as not-a-numbers.  [`Float32Vec3InterpolateNormal`] ends with it.
- [`Float32Vec3TransformCoord`] moves a point by a matrix: the point times the three axis rows, plus the position
  row.  [`Float32Vec3TransformNormal`] leaves the position row out, for a direction.  Neither divides by `w`, so a
  point put through a projection goes as an [`SFloat32Vec4`] ([`Float32Vec4TransformCoord`]) and the caller
  divides.
- [`Float32Vec3TransformNormal`] uses the matrix as it is.  A normal put through a matrix that scales comes out
  the wrong length, and through one that scales its axes differently, the wrong direction.
- [`Float32Vec3RotateAboutNormalisedAxis`] turns a point about a unit axis through the origin.
- [`SFloat32Vec3::Copy`] takes a vector of another size, dropping elements or filling them with 0.

Two belong to [`SFloat64Vec2`] alone, for drawings:

- [`SFloat64Vec2::Transform`] places a point of a shape: mirrored, then turned (in degrees), then scaled, then
  moved.  Mirroring in x negates x.  A turn of a whole number of quarter turns is exact ([`CosSinDegrees`]).
- [`Float64Vec2ArcSweep`] is the angle of an arc from one point to another about a centre, clockwise or
  anticlockwise, in radians, more than 0 and at most a full turn.  An arc that ends where it starts is a full turn.

### Arrays with a stride

A mesh keeps a vertex's position beside its normal and its texture coordinates, so its positions aren't one after
another.  Functions that take many points take a stride for this: the number of bytes from one point to the next.
[`GetPosition`] is the point at an index, and [`Float32Vec3MinMax`], [`Float32Vec3TransformCoords`] and the shapes'
`Init` from points step the same way.  A plain array's stride is the vector's own size.

### Whole number vectors

The integer vectors do their arithmetic in their own type, with what that brings:

- [`SVec2::Magnitude`] is rounded down: (1, 1) is 1 long and (2, 2) is 2.
- [`Int32Vec2Dot`] and the other `Dot`s return the element's type and wrap.  Only
  [`SVec2::SquareMagnitude`] uses the wider type, and for [`int64`] there is none: two elements of 3,037,000,500
  overflow it.
- `Scale`, `Lerp` and `InterpolatePosition` take a [`float32`] and round towards zero.  The product is made in
  [`float32`], which holds 24 bits, so an [`int64`] of 16,777,217 scaled by 1 comes back as 16,777,216.
- Dividing doesn't work: see Not done.

### Saving and type names

[`SVec2::Save`] writes the elements one after another as their own bytes, `x` first, and [`SVec2::Load`] reads them
back.  An [`SFloat32Vec3`] is 12 bytes in a file and an [`SFloat4x4`] 64, its rows in order.

The [`float32`], [`float64`] and [`int32`] vectors and the two matrices are primitive types: each has a type number
([`PT_M3float32`], [`PT_M2int32`], [`PT_M4x4float32`]) and a short name (`Float3`, `Int2`, `Float4x4`) in
[`gcTypeNames`], and [`gcDataTypesIO`] saves and loads each by that name.  That is how StandardLib saves a vector
that is a field of an object.  [Types and Objects](types.md#types-by-number) has the type numbers and
[how a value is saved by its type](types.md#saving-a-value-by-its-type).

The other vectors have no type number.  Every vector and matrix, and the quaternion, has [`NAMED_CLASS`], so it can
say its own class's name.

## Equal and nearly equal

`==` on a vector compares every element exactly, as it does for the numbers themselves.  Two float vectors that
were worked out in different ways are seldom equal by it.

[`SFloat32Vec3::CloselyEqual`] is for those.  It is true when every element is within a tolerance of the other's,
the tolerance being 0.00001 ([`SMALL_NUMBER`]) unless one is given.  The tolerance is a plain difference, not a
share of the number:

- Around 1,000,000 a [`float32`]'s neighbours are 0.0625 apart, so only the very same number is within 0.00001.
- 0.00001 and 0.000019 are nearly a factor of two apart and are closely equal.

So a caller working far from 1 gives its own tolerance.

[`SFloat32Vec3::Fix`] rounds each element to the nearest 1/65,536 ([`BINARY_PRECISION`]), so numbers that differ
only in their last bits become the same number.  SupportLib's OBJ writer rounds every position, normal and texture
coordinate with it before writing them.  [`SFloat4x4::Fix`] does it to a matrix.

[`Float4x4Equals`] compares the two matrices' bytes.  It is exact, and stricter than `==`: 0 and -0 are different
bytes.

## Matrices

An [`SFloat4x4`] is made by one of these, each of which sets all 16 numbers:

| Function | Makes |
|---|---|
| [`SFloat4x4::Identity`], [`Float4x4Identity`] | No change. |
| [`Float4x4Translation`] | A move. |
| [`Float4x4RotationX`], [`Float4x4RotationY`], [`Float4x4RotationZ`] | A turn about an axis. |
| [`Float4x4RotationVector`] | A turn about any axis through the origin, given as a unit vector. |
| [`Float4x4RotationQuaternion`] | The turn a quaternion holds. |
| [`Float4x4Compose`] | A scale along each axis, then a turn, then a move. |
| [`Float4x4LookAtRH`] | A view: what moves the world in front of a camera at one point looking at another. |
| [`Float4x4PerspectiveFovRH`] | A perspective projection. |

There is no maker for a scale alone.  A caller multiplies the rows: `sMatrix.x *= 2.0f`.

[`Float4x4Multiply`] works out its answer in a matrix of its own before copying it, so the result may be one of the
two it multiplies.

**The inverse.**  [`SFloat4x4::Inverse`] divides the adjoint by the determinant, both worked out in [`float64`].  It
returns false, and writes nothing, when the determinant is within 0.00001 of zero ([`SMALL_NUMBER`]).  That limit
doesn't follow the matrix's size.  A matrix that only scales by 0.01 has a determinant of 0.000001 and isn't
inverted, though nothing is wrong with it.  SupportLib's scene picking scales such a matrix up before inverting it.

**A view and a projection.**  [`Float4x4LookAtRH`] takes where the eye is, what it looks at and which way is up.
Through its matrix the point looked at is straight ahead, on the negative z axis.  [`Float4x4PerspectiveFovRH`]
takes the angle of view from top to bottom, the width over the height and the near and far distances.  Its matrix
puts the negative of the depth in `w`.  After the caller divides by `w`, a point at the near distance has a z of 0
and one at the far distance a z of 1.

**Taking a matrix apart.**  [`Float4x4Decompose`] splits a matrix into a scale along each axis, a rotation and a
position, and [`Float4x4Compose`] puts them back.  SupportLib's animation blends two transforms this way, part by
part and the rotations by [`QuaternionSlerp`], and Sculpt sets a placed shape's scale, rotation and position from
its matrix with it.

- Each row is made at right angles to those before it, so a shear is lost.
- A mirrored matrix comes out with a negative z scale, so that its rotation is still a rotation.
- A row of no length is taken as lying along its own axis, with a scale of 0.

[`SDouble4x4`] is the same matrix in [`float64`], with the same makers and the same inverse.  It has no quaternion
functions and can't be taken apart.

### A symmetric 3x3

An [`SFloat32Symmetric3x3`] is six numbers, the three on the diagonal and the three above it.  It is for sums of
squares: [`SFloat32Symmetric3x3::AddOuter`] adds a vector times itself, which is how a least squares problem's
matrix grows by a row.

[`SFloat32Symmetric3x3::Eigen`] gives its three eigenvalues, largest first, and their unit vectors.  It turns the
matrix a pair of axes at a time until what is off the diagonal is nothing beside what is on it, for at most 16
sweeps ([`FLOAT32_SYMMETRIC_3X3_SWEEPS`]).

[`SFloat32Symmetric3x3::PseudoInverseMultiply`] solves the matrix for a vector as far as it can be solved.  An
eigenvalue smaller than a given share of the largest is taken as zero, and nothing is added along its vector.
ProceduralLib fits a vertex of a surface to the planes that cross its cell with it, where the planes often leave a
direction undecided ([`ProceduralLib/IsosurfaceFit.h`]).

## Quaternions

An [`SQuaternion`] is `x`, `y`, `z` and `w`.  A rotation is one of length 1: the axis times the sine of half the
angle, and in `w` the cosine of half the angle.  It turns the same way as the matrices.

| Function | What it does |
|---|---|
| [`QuaternionNormalize`] | Makes it one unit long.  One of no length becomes no rotation. |
| [`QuaternionSlerp`] | A rotation part of the way from one to another, the shorter way round and at a steady rate. |
| [`Float4x4RotationQuaternion`] | The matrix of a rotation. |
| [`QuaternionRotationMatrix`] | The rotation of a matrix whose rows are units at right angles. |

Two quaternions that are nearly the same are blended in a straight line, as the steady formula divides by almost
nothing there.

That is all there is.  The struct's operators add, subtract and scale its four numbers, which isn't rotating.
There is no product of two quaternions and no turning of a vector by one: a caller makes the matrix.

## Shapes

The shapes are in [`float32`] and three dimensions.  Each is a struct of public fields with a few ways to make it.

| Shape | Is | Made from |
|---|---|---|
| [`SFloat32Bounds`] | A box along the axes: a minimum and a maximum corner. | Its corners; points; other bounds added. |
| [`SFloat32Box`] | A box turned any way: a centre, three axes and how far it reaches along each. | Its parts; a bounds; points. |
| [`SFloat32Plane`] | A plane: a unit normal and its distance from the origin along it. | Its parts; a normal and a point; three points. |
| [`SFloat32Sphere`] | A ball: a centre and a radius. | Its parts; points. |
| [`SFloat32Triangle`] | Three corners. | Its corners. |

### What can be tested against what

| | A point | A ray | Another shape |
|---|---|---|---|
| Bounds | [`SFloat32Bounds::Distance`], [`SFloat32Bounds::Contains`] | [`SFloat32Ray::MeetBounds`] | |
| Box | [`SFloat32Box::Distance`], [`SFloat32Box::Contains`] | | |
| Plane | [`SFloat32Plane::Distance`], [`SFloat32Plane::Contains`], [`SFloat32Plane::ClosestPoint`] | | |
| Sphere | [`SFloat32Sphere::Distance`], [`SFloat32Sphere::Contains(SFloat32Vec3*)`] | | A triangle inside it ([`SFloat32Sphere::Contains(SFloat32Triangle*)`]); the volume shared with a sphere ([`SFloat32Sphere::IntersectionVolume`]) |
| Triangle | [`SFloat32Triangle::Distance`], [`SFloat32Triangle::ClosestPoint`] | [`SFloat32Ray::MeetTriangle`] | |

The empty squares are tests that don't exist.  No shape is tested for overlapping another, and a ray meets only a
triangle and a bounds.

### Distance

Every `Distance` is how far a point is from the shape's surface, and is exact.  For the shapes with an inside it is
negative inside and positive outside.  `Contains` is a distance below zero, so a point exactly on the surface is
outside.  SupportLib's box, sphere and half space shapes each hold one of these and follow the same rule.

- A plane's inside is behind it, the side its normal points away from.  [`SFloat32Plane::Flip`] turns it round.
- A triangle has no inside.  Its distance is never negative.
- A bounds with nothing in it has its minimum above its maximum, so that the first point added becomes all of it.
  [`SFloat32Bounds::IsEmpty`] says so, and its distance from anywhere is 3.4e38 ([`FLOAT32_BOUNDS_LARGEST`]).

### Making a shape from points

- [`SFloat32Bounds::Init(SFloat32Vec3*, size, size)`] is the smallest bounds holding the points.
  [`SFloat32Bounds::AddTransformed`] adds another bounds moved by a matrix: the bounds round its eight moved
  corners, which holds all of it but may be bigger than it needs to be.
- [`SFloat32Box::Init(SFloat32Vec3*, size, size)`] is that same bounds as a box.  It isn't turned to fit the
  points.  Its axes are the three axes, ordered longest first.
- [`SFloat32Sphere::Init(SFloat32Vec3*, size, size)`] is centred on the points' average and reaches the furthest
  one.  It holds them all and isn't the smallest ball that does.
- [`SFloat32Plane::Init(SFloat32Vec3*, SFloat32Vec3*, SFloat32Vec3*)`] returns false for three points in a line.

A box's distance takes its axes to be units at right angles, and a plane's its normal to be a unit.  The `Init` of
each that takes its parts keeps what it is given, so the caller gives units.

### Rays

An [`SFloat32Ray`] is an origin and a direction.  The direction needn't be a unit: distances along the ray are in
lengths of it, so a hit at 2 is two directions from the origin.  [`SFloat32Ray::Init`] works out what every test
uses again, and returns false for a direction of no length.  [`SFloat32Ray::GetPoint`] is the point at a distance.

Both tests take the furthest distance to look, and count a meeting at exactly the origin and at exactly that
distance.

**A triangle.**  [`SFloat32Ray::MeetTriangle`] gives how far along the ray the triangle is and where on the
triangle, as an [`SFloat32RayHit`]: the share of the second corner and of the third.

- It meets the triangle's front.  It meets the back only if asked to.
- A ray through an edge or a corner meets the triangle.
- A ray lying in the triangle's plane, edge on, misses it.
- A triangle behind the origin is missed.

The test is the watertight one of Woop, Benthin and Wald that [`Float32Ray.h`] cites.  It is chosen for the edges:
two triangles that share an edge each work out the same number for it, with opposite signs, so a ray down the edge
meets one of them or both and never slips between.  The numbers are made in [`float64`], where a product of two
[`float32`]s is exact.

**A bounds.**  [`SFloat32Ray::MeetBounds`] is whether the ray passes through the bounds, and how far along it
goes in, which is 0 when it starts inside.  The sides count as in, so a ray that runs along a face or an edge
meets it.  The far side is pushed out by a few roundings ([`FLOAT32_RAY_ROUNDING`]), so that rounding never
misses a triangle the bounds holds.  A bounds with nothing in it is never met.

SupportLib's mesh face tree calls both: a tree of bounds finds the few triangles a ray could meet, and then the
triangles are tested.  Its scene picking tests a posed mesh's bounds before anything else.

## Lines on a grid

The line classes are for the wires of a circuit drawing: lines on a whole number grid, merged where they run along
each other and split where they join.  They were ported from Logicim, the Java program LogiCim is the C++ version
of, where they are its `net.common.geometry` package.

Nothing uses them yet.  LogiCim's own wires are merged and split by code of its own in LogicimLib, written for the
same job ([`LogicimLib/TraceLines.h`]).

### A line and its direction

A [`CLine`] is a start, an end and the direction from one to the other, an [`ELineDirection`].  The direction is
worked out when the line is made.

| Direction | From start to end |
|---|---|
| [`LD_North`] | y goes up, x the same. |
| [`LD_South`] | y goes down, x the same. |
| [`LD_West`] | x goes up, y the same. |
| [`LD_East`] | x goes down, y the same. |
| [`LD_Cannot`] | Neither: the line is at a slant, or its ends are one point. |

The names are Logicim's and not a map's, where east is the way x goes up.

A wire is a north, south, east or west line.  A line that is [`LD_Cannot`] can be held, but almost nothing works
on it: no point is on it ([`CLine::IsPositionOn`]), it overlaps nothing, and the merging and the cache below pass
it by or drop it.  [`CLine::InitOrthogonal`] makes a line only if it isn't one, and returns false otherwise.

[`CLine::GetX`] is a north or south line's x and [`CLine::GetY`] an east or west line's y.  Asked of the wrong
kind, each logs an error and returns the start's.

The coordinates are [`int32`]s and are added and subtracted as [`int32`]s.  [`CLine::GetCenter`] wraps when the two
ends add up to more than 2,147,483,647, and [`CLine::GetLength`] when they are further apart than that.  The centre
is rounded towards zero.

### Overlapping and touching

[`CLine::GetOverlap`] compares a line with another on the same row or the same column, and answers with an
[`ELineOverlap`] that says how much of this line the other covers:

| Answer | The other line |
|---|---|
| [`LO_Fully`] | covers all of this one. |
| [`LO_Center`] | is inside this one and reaches neither of its ends. |
| [`LO_Start`] | covers this one's start and not all of it. |
| [`LO_End`] | covers this one's end and not all of it. |
| [`LO_None`] | isn't on the same row or column, or doesn't reach it. |

Two lines that only meet end to end overlap if the caller says ends count, and don't if not.

[`CLine::Touches`] adds lines at right angles.  It answers as [`CLine::GetOverlap`] does with ends counting, and
otherwise [`LO_Orthogonal`] when an end of either line is on the other: a T or a corner.  Two lines that cross
through each other's middles don't touch.

[`CLine::Extend`] grows a line to cover another on the same row or column.  It doesn't ask whether they overlap, so
it covers a gap between them too.  The grown line runs from its lowest end to its highest, whichever way it ran
before.

[`CLine::Equals`] is the same start and the same end.  A line and the same line the other way round aren't equal.

### Merging

[`MinimiseLines`] adds to an array the fewest lines that cover the lines it is given.  Lines on the same row or
column that overlap, or meet end to end, become one.  Lines that cross or meet at right angles are left as they
are.

It works with a [`CLineBucket`] for each line: a line, and the lines that went into it.

1. Every line starts in a bucket of its own.
2. A bucket is compared with each one after it.  If their lines overlap, ends counting, the second is merged into
   the first ([`CLineBucket::Merge`]): its lines are taken, and the first's line grows over it.
3. A bucket that grew is compared with those after it again, as it may now reach lines it didn't.
4. Each bucket's line is added to the output.

So the lines come out in the order of the first line of each group.  A line that merged with nothing comes out as
it went in, direction and all, and so does a slanted line or one of no length.

### Finding lines by a point

A [`CPositions`] is a set of grid points.  Adding one that is there does nothing.  [`CPositions::Init(CArrayLine*)`]
starts it with both ends of every line.  The points are kept in columns, a [`CPositionColumn`] for each x in the
order the x's were first added, and [`CPositions::CalculatePositions`] gives them sorted by x and then y.

A [`CLinePositionCache`] answers which line passes through a point.  It copies the lines it is made from into
rows: the east and west lines by their y, the north and south lines by their x.  Slanted lines aren't copied.

- [`CLinePositionCache::GetHorizontalLine`] and [`CLinePositionCache::GetVerticalLine`] return the first line of
  the point's row that the point is on, ends counting, or [`NULL`].
- [`CLinePositionCache::Split(int32, int32)`] cuts the line through a point in two there, the row's line and the
  column's, unless the point is the line's end.  Each half runs from its lower end to its higher, and the two go
  after the other lines of their row.
- [`CLinePositionCache::GetLines`] adds every line to an array: the rows in the order their y's were first met,
  then the columns.

A pointer the cache returns is good until the cache is next changed.  A split cuts only the first line it finds
through the point, so the cache is for lines that have been merged, where no two on a row share a point but at
their ends.

Both find a column or a row through a [`CHashMapIntTemplate`] from the coordinate to an index into an array, so
the order things were added in is kept.

### Splitting

A wire ends at a junction.  [`CalculateLineJunctions`] finds them: of the points it is given, those where a row's
line and a column's line both are and at least one of them carries on through.

- A T is a junction: one line ends on the other's middle.
- A corner isn't: both lines end there, and neither needs cutting.
- A crossing is a junction only if its point was given.  The ends of the lines never include it, so two lines
  that cross and nothing else stay whole, as wires that cross without joining should.

A point that neither kind of line passes through, or only one kind does, is never a junction, whoever gave it.

[`SplitLines(CArrayLine*, CPositions*, CArrayLine*)`] makes a cache of the lines, finds the junctions among the
points, splits the cache at each and adds the cache's lines to the output.  The other [`SplitLines`] takes the
cache from the caller and leaves it split.  It also takes more junctions, which are split at without being looked
at: that is how a line is cut at a point no other line reaches.

### In order

A caller with the lines of a drawing does this:

1. [`MinimiseLines`], so that no two lines lie along each other.
2. A [`CPositions`] of the merged lines' ends, with the points of any crossings that are joins added.
3. [`SplitLines`], which gives the pieces: each runs from one junction or end to the next.  Slanted lines aren't
   among them.

Merging the pieces again gives back the lines of step 1, less the slanted ones.

### What the port changed

This list is from the port's comments and its first write-up.  Logicim's Java isn't in these repositories, so what
the list says of Logicim wasn't checked against it.

- Logicim's `Line.createLine` is [`CLine::InitOrthogonal`].  Its `Line.lines`, which makes several at once, isn't
  ported.
- [`CLine::GetX`] and [`CLine::GetY`] log an error where Logicim threw.
- [`CLine::GetLength`] of a slanted line is its length rounded to the nearest whole number.  Logicim used the x
  length for both axes.
- [`CLine::GetBoundingBox`] is in whole numbers.  Logicim's was in floats.
- [`MinimiseLines`] and [`SplitLines`] are functions, not classes.
- Where Logicim went through a set or a map that keeps the order things were put in, the port keeps the same
  order, so the lines come out the same way round.
- Only the four line values of Logicim's `Rotation` are ported.  The rest of it belongs to its user interface.

## Tests

All of these are TestBaseLib's, and HCP65's TestBaseLib65 runs TestBaseLib's tests on its two processors.

| Test | Checks |
|---|---|
| TestFloat32Vec2 to TestIntVec4, one for each of 18 vectors | `+=`, [`SFloat32Vec3::Print`] and [`SVec2::Magnitude`].  TestFloat32Vec4 also makes one from a vector of three. |
| TestQuaternion | The quaternion's matrix against [`Float4x4RotationX`], Y and Z, and back; [`QuaternionSlerp`]; [`Float4x4Decompose`] and [`Float4x4Compose`], with a mirror. |
| TestFloat32Symmetric3x3 | Eigenvalues of a diagonal and of a full matrix; the pseudo inverse. |
| TestFloat32Bounds, TestFloat32Box, TestFloat32Plane, TestFloat32Sphere, TestFloat32Triangle | Making each, its distance, and what the table above lists for it. |
| TestFloat32Ray | A triangle's front and back; random triangles and rays; rays down edges and through a corner that triangles share; a bounds. |
| TestLine | Directions, points on a line, overlaps, touching, extending, merging, positions, the cache and splitting. |

What has no test in TestBaseLib:

- The vectors' other operators and every function beside them: `Dot`, `Cross`, `Lerp`, `MinMax`, the transforms,
  [`SFloat32Vec3::CloselyEqual`], [`SFloat32Vec3::Fix`], saving and loading.
- [`SSizeVec2`] and [`SUInt32Vec2`], which have no test file.
- [`Float4x4Multiply`], [`Float4x4Translation`], [`SFloat4x4::Inverse`] and [`SFloat4x4::Determinant`].  The other
  libraries' tests use them all the time, which isn't the same as checking them.
- [`Float4x4LookAtRH`], [`Float4x4PerspectiveFovRH`], [`Float4x4RotationVector`] and all of [`SDouble4x4`].
- [`SFloat64Vec2::Transform`] and [`Float64Vec2ArcSweep`], which no test calls by name.
- A shear put through [`Float4x4Decompose`].

The directions, orders and limits this page gives for those were found by running them.

## Not done

Bugs.  Each was seen in a test program unless it says it was read.

- Dividing an integer vector gives all zeros: `SInt32Vec2(10, 20) / 2` is (0, 0), and `/=` the same.  The
  templates multiply by 1 over the number, which as an integer is 0.  Only dividing by 1 or -1 works.  No caller
  that divides one was found.
- [`Float32Vec3TransformCoord`] and [`Float32Vec3TransformNormal`], and those of the other sizes, are wrong when the
  answer is put where the point came from: they write x and then read it again for y.  (1, 2, 3) turned a quarter
  turn about z in place came out as (-2, -2, 3), not (-2, 1, 3).  SupportLib's scene picking calls both in place
  ([`SupportLib/ScenePick.cpp`]): that call is read from the code.
- [`SFloat4x4::Init(SFloat32Vec3*, SFloat32Vec3*, SFloat32Vec3*, SFloat32Vec3*)`] copies each vector's y into its
  z as well, and sets the position row's `w` to 0 where a transform's is 1.  [`SDouble4x4`]'s does the same (read).
  No caller was found.
- [`SFloat4x4::Save`] and [`SFloat4x4::Load`], and [`SDouble4x4`]'s, return true if any one of the four rows was
  written or read, not only if all were.  This is read from the code.
- [`GetIndex`] is wrong for every stride: it divides a count of vectors by a count of bytes.  The fourteenth point
  of an array came back as index 1.  Nothing calls it.
- [`LineOverlapLength`] is too long when the second line reaches past both ends of the first: a line from 2 to 4
  and one from 0 to 10 share 2 and it says 4.  Only its test calls it.
- A number times a vector, `2.0f * sVector`, compiles for vectors of two and not for three or four with g++.
  The vector times the number compiles for all.
- [`SVec2::Magnitude`] of an [`SSizeVec2`] or an [`SUInt32Vec2`] doesn't compile: there is no square root for an
  unsigned type.
- [`Float32Vec3Normalise`], and [`SFloat32Plane::Init(SFloat32Vec3*, SFloat32Vec3*)`] which calls it, give
  not-a-numbers for a vector of no length.
- A slanted line, or one of no length, touches a line its end is on: [`CLine::Touches`] answers
  [`LO_Orthogonal`].
- [`UInt32Vec2Lerp`] and [`SizeVec2Lerp`] are wrong whenever an element goes down: the difference of two
  unsigned numbers wraps.  Half way from (10, 0) to (0, 10) gave an x of 2,147,483,658.
- [`SVec2::Magnitude`], and those of three and four, cast the root back to the element's type, which wraps for a
  whole number vector whose length doesn't fit: an [`SInt16Vec2`] of (30,000, 30,000) gave -23,110.
  [`Int16Vec2Dot`] returns an [`int16`], so (300, 300) with itself gave -16,608.
- The whole number vectors' Lerps of three and four make the whole sum as a [`float32`], so 16,777,217 at the
  start came back as 16,777,216.  Every InterpolatePosition of a whole number vector can come out one short: half
  way between (3, -3) and itself gave (2, -2).
- A float vector's Print, and a matrix's, come out as spaces before [`NumberInit`] is called, and nothing fails
  ([Numbers and Maths](numbers.md#printing-a-float)).  [`SFloat4x4::Print`]'s count of whole numbers is written
  over before it is used, so the argument does nothing.
- [`SFloat32Symmetric3x3::PseudoInverseMultiply`] with a cut-off of 0 and an eigenvalue of 0 divides by zero.
- [`SFloat32Ray::MeetBounds`] after an Init that returned false still returns true for a bounds holding the
  ray's origin.
- [`SFloat32Box::Init`] from an empty bounds, or from no points, gives half lengths of minus infinity.
- [`CLinePositionCache::Split`] cuts only the first line of the row through the point.  With two lines that
  overlap, a point that is the first's end and the second's middle cuts neither.
- [`CLine::Extend`] sets the line again from its lowest end to its highest, so a line that ran south or east
  turns round even when its ends don't change.

Traps and limits.

- [`SFloat4x4::Inverse`] refuses a sound matrix whose determinant is small (see [Matrices](#matrices)), and leaves
  its output unwritten.  A caller that doesn't look at what it returns goes on with a matrix of whatever was there.
- An [`SSizeVec2`] and the `#!text int` vectors save their elements at the target's width: 8 bytes a [`size`] on a
  64 bit build, 4 on a 32 bit one and 2 on the W65C816.  A file with one in it is read back only by the same kind
  of build.  This is read from the code.
- The transforms of [`SFloat64Vec2`] and [`SFloat64Vec3`] take an [`SFloat4x4`], so a [`float64`] point is moved
  with [`float32`] numbers.  Only [`SFloat64Vec4`]'s take an [`SDouble4x4`].  [`SFloat64Vec3::Copy`] from a vector of
  four takes an [`SFloat32Vec4`].
- The two matrices have no C++ name in [`gcTypeNames`], so [`CTypeNames::GetTypeFromCPPName`] doesn't find them.
  This is read from the code.

Gaps.

- Nothing but tests uses the line classes, and LogiCim has its own for the same job.
- No test of one shape against another but the two a sphere has, and no ray against a sphere, a plane or a turned
  box.
- No product of quaternions, and no quaternion made straight from an axis and an angle.
- No matrix smaller than 4x4 but the symmetric one, no scale maker and no transpose.
- [`SDouble4x4`] is used by nothing, tests included.  It is a type [`gcDataTypesIO`] knows and what
  [`SFloat64Vec4`]'s transforms take, and no more.
- The shapes, the ray and the symmetric matrix can't be saved and have no class name.
- Vectors of [`int16`], [`int64`], `#!text int` and the unsigned types have no type number.  An object that holds
  one declares it as plain bytes, as SupportLib's image does its size.

Things nothing uses: [`Float4x4LookAtRH`] and [`Float4x4PerspectiveFovRH`]; [`SFloat4x4::At`], [`SFloat4x4::Up`],
[`SFloat4x4::Across`] and [`SFloat4x4::Pos`]; [`GetNormal`]; [`Float32Vec2RotateAboutNormalisedAxis`], which takes a
point of three and an axis of two; and outside the tests [`SFloat32Triangle`] and
[`SFloat32Sphere::IntersectionVolume`].
