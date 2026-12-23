## [`SFloat64Vec2`]

Two float64s, x and y: a point or a direction in 2D at double precision.  It is an [`SVec2`] of [`float64`] whose
squares are added in [`float128`].  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude,
Magnitude, Maximise, Contains, Save and Load are the template's and are described there; what the struct adds is
rounding, printing, making it one long and comparing within a tolerance, and for this one placing a point of a
drawing.  LogiCim, KicadLib, GerberLib and SupportLib's vector paths hold the points of their drawings in it.

It is 16 bytes, and a primitive type: [`gcTypeNames`] knows it as "Double2" and [`gcDataTypesIO`] saves and loads it
by that name.  [`NAMED_CLASS`] gives it StaticClassName and ClassName, which return "SFloat64Vec2", and ClassSize,
which returns its size; those three have no sections.

[`float128`] is a `long double`.  With g++ on a PC that is wider than a [`float64`]; with MSVC it is the same size,
and the squares have no more room than the elements.

Two spellings live side by side: the member is Normalize and the function [`Float64Vec2Normalise`], as the template's
member is [`SVec2::Maximise`] and the function [`Float64Vec2Maximize`].  The functions beside the struct have no
sections, so what matters about each is here.  Each takes where to put its answer first and returns that, unless its
line says otherwise:

- [`Float64Vec2Dot`] returns the dot product of two vectors, and [`Float64Vec2Cross`] the one number that is the z of
  their cross product, x1 times y2 less y1 times x2: positive when the second vector is anticlockwise of the first
  with y up.
- [`Float64Vec2Add`], [`Float64Vec2Subtract`], [`Float64Vec2Minimize`] and [`Float64Vec2Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  [`Float64Vec2Scale`] writes
  a vector times a number.  The answer of any of them may go where one of the vectors it reads is.
- [`Float64Vec2Lerp`] writes the point s of the way from psV1 to psV2, psV1 plus s times the difference: psV1 at 0,
  psV2 at 1 and past them outside that.  [`Float64Vec2InterpolatePosition`] writes the same point, as psVec1 times 1
  less fWeight plus psVec2 times fWeight, and returns nothing.
- [`Float64Vec2Normalise`] writes psV made one long to psOut and returns nothing.  Unlike Normalize it divides by the
  length without looking at it, so a vector of no length comes out as not-a-numbers.  [`Float64Vec2InterpolateNormal`]
  is [`Float64Vec2InterpolatePosition`] followed by it, for a direction between two directions; two opposite
  directions at a half come out as not-a-numbers (its comment says it should possibly check).
- [`Float64Vec2TransformCoord`] moves a point by an [`SFloat4x4`]: x times the matrix's x row plus y times its y row
  plus its pos row, of which the x and the y are kept.  The matrix's z row isn't used.  [`Float64Vec2TransformNormal`]
  leaves the pos row out, for a direction.  This is a bug: the answer can't go where the point is.  Each writes
  psOut's x and then reads psV's x again for the next element.  The matrix is the [`float32`] one: nothing moves an
  SFloat64Vec2 by an [`SDouble4x4`].
- [`Float64Vec2TransformCoords`] and [`Float64Vec2TransformNormals`] do the same to iNumPoints points and return
  nothing.  Each point is read iInStride bytes after the one before and written iOutStride bytes after the one before,
  so the points may lie among a vertex's other numbers; a plain array's stride is the vector's size.
- [`Float64Vec2MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before.  With no points it leaves both as they were.  [`Float64Vec2Swap`]
  exchanges two vectors.  Neither returns anything.
- [`Float64Vec2RotateAboutNormalisedAxis`] turns a point of three, p, by fTheta radians about an axis lying in the
  plane of x and y, given as the vector of two r, which must be one long.  It writes an [`SFloat64Vec3`] and returns
  nothing.  The z axis turned a quarter turn about (1, 0) is (0, -1, 0).  Nothing calls it.
- [`Float64Vec2ArcSweep`] returns the angle of an arc from psStart to psEnd about psCenter, clockwise or
  anticlockwise, in radians: more than 0 and at most a full turn.  An arc that ends where it starts is a full turn.
  SupportLib's vector paths and GerberLib's outlines measure their arcs with it.
- [`CArrayFloat64Vec2`] is an array of them ([`CArrayTemplate`]).

### [`SFloat64Vec2::Fix`]

Rounds each element to the nearest 1/65,536 ([`RoundFloat`] to [`BINARY_PRECISION`]), a half going away from zero, so
that numbers that differ only in their last bits become the same number: 1.00001 becomes 1.0000152587890625, which is
1 and 1/65,536.  Nothing calls it.

### [`SFloat64Vec2::WholeNumbers`]

Returns how many digits the longest whole part among the elements has: the digits before the decimal point of the
element furthest from zero, its sign not counted.  It is 0 when every element is between -1 and 1, and never more than
8, where [`FloatWholeNumbers`] stops counting.  Print sizes its columns with it.

### [`SFloat64Vec2::Print`]

Appends the vector to psx as `[ 345.68,  -1.50]`: a `[`, the elements with commas between them and a `]`.  Each
element is rounded to iDecimals decimal places and padded with spaces on its left to one width, which is iWholeNumbers
plus one for the decimal point plus iDecimals.  A number longer than the width isn't cut, so the columns line up only
if iWholeNumbers is enough.

The numbers are made by [`CChars::Append`], which needs [`NumberInit`] to have been called.  This is a trap: without
it nothing fails, and every number comes out as spaces.

- `psx`: the string appended to.
- `iWholeNumbers`: the digits to leave room for before the decimal point.  The default, -1, works it out: WholeNumbers
  plus one for a minus sign, and at least 2.
- `iDecimals`: the decimal places, 2 unless given.

### [`SFloat64Vec2::Normalize`]

Makes the vector one long: multiplies each element by 1 over [`SVec2::Magnitude`].  A vector of no length is set to
all zeros and not divided.  The function beside the struct, [`Float64Vec2Normalise`], doesn't make that check.

### [`SFloat64Vec2::CloselyEqual`]

Whether every element is within a tolerance of the same element of ps.  With one argument the tolerance is 0.00001
([`SMALL_NUMBER`]), and with two it is fTolerance.  A difference of exactly the tolerance counts as equal
([`FloatEqual`]).  The tolerance is a plain difference and not a share of the numbers: 0.00001 and 0.000019 are
closely equal though one is nearly twice the other, while 1,000,000 and 1,000,000.0001 aren't.  So a caller working
far from 1 gives its own.  KicadLib compares the points of a schematic with it, giving its own tolerance.

### [`SFloat64Vec2::Transform`]

Places the point as a shape's point is placed in a drawing: mirrors it, then turns it about the origin, then scales
it, then moves it, in that order.  (1, 2) mirrored in x, turned 90 degrees, scaled by 2 and moved by (10, 20) is (6,
18).  SupportLib's vector paths and shapes and GerberLib's vectoriser place their points with it.

- `bMirrorX`: negates x before anything else.
- `bMirrorY`: negates y before anything else.
- `fRotation`: the turn in degrees, anticlockwise with y up.  A whole number of quarter turns is exact
  ([`CosSinDegrees`]).
- `fScale`: multiplies both elements after the turn.
- `psTranslation`: added last.
