## [`SFloat64Vec3`]

Three float64s, x, y and z: a point or a direction in 3D at double precision.  It is an [`SVec3`] of [`float64`] whose
squares are added in [`float128`].  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude,
Magnitude, Save and Load are the template's and are described there; what the struct adds is rounding, printing,
making it one long and comparing within a tolerance, and copying from a vector of another size.  Outside BaseLib only
two of SupportLib's mesh files use it ([`SupportLib/MeshEdgeCollapse.cpp`], [`SupportLib/MeshPolygonCut.cpp`]).

It is 24 bytes, and a primitive type: [`gcTypeNames`] knows it as "Double3" and [`gcDataTypesIO`] saves and loads it
by that name.  [`NAMED_CLASS`] gives it StaticClassName and ClassName, which return "SFloat64Vec3", and ClassSize,
which returns its size; those three have no sections.

[`float128`] is a `long double`.  With g++ on a PC that is wider than a [`float64`]; with MSVC it is the same size,
and the squares have no more room than the elements.

Two spellings live side by side: the member is Normalize and the function [`Float64Vec3Normalise`].  The functions
beside the struct have no sections, so what matters about each is here.  Each takes where to put its answer first and
returns that, unless its line says otherwise:

- [`Float64Vec3Dot`] returns the dot product of two vectors.  [`Float64Vec3Cross`] writes their cross product, worked
  out in a vector of its own first, so the answer may go where one of the two is.  The cross product of the x axis and
  the y axis is the z axis.
- [`Float64Vec3Add`], [`Float64Vec3Subtract`], [`Float64Vec3Minimize`] and [`Float64Vec3Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  [`Float64Vec3Scale`] writes
  a vector times a number.  The answer of any of them may go where one of the vectors it reads is.
- [`Float64Vec3Lerp`] writes the point s of the way from psV1 to psV2, psV1 plus s times the difference: psV1 at 0,
  psV2 at 1 and past them outside that.  [`Float64Vec3InterpolatePosition`] writes the same point, as psVec1 times 1
  less fWeight plus psVec2 times fWeight, and returns nothing.
- [`Float64Vec3Normalise`] writes psV made one long to psOut and returns nothing.  Unlike Normalize it divides by the
  length without looking at it, so a vector of no length comes out as not-a-numbers.  [`Float64Vec3InterpolateNormal`]
  is [`Float64Vec3InterpolatePosition`] followed by it, for a direction between two directions; two opposite
  directions at a half come out as not-a-numbers (its comment says it should possibly check).
- [`Float64Vec3TransformCoord`] moves a point by an [`SFloat4x4`]: x times the matrix's x row plus y times its y row
  plus z times its z row plus its pos row, of which the x, y and z are kept.  It doesn't divide by w, so a point put
  through a projection goes as a vector of four.  [`Float64Vec3TransformNormal`] leaves the pos row out, for a
  direction; it uses the matrix as it is, so a matrix that scales changes the direction's length.  This is a bug: the
  answer can't go where the point is.  Each writes psOut's x and then reads psV's x again for the next element.  The
  matrix is the [`float32`] one: nothing moves an SFloat64Vec3 by an [`SDouble4x4`].
- [`Float64Vec3TransformCoords`] and [`Float64Vec3TransformNormals`] do the same to iNumPoints points and return
  nothing.  Each point is read iInStride bytes after the one before and written iOutStride bytes after the one before,
  so the points may lie among a vertex's other numbers; a plain array's stride is the vector's size.
- [`Float64Vec3MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before.  With no points it leaves both as they were.  [`Float64Vec3Swap`]
  exchanges two vectors.  Neither returns anything.
- [`Float64Vec3RotateAboutNormalisedAxis`] turns the point p by fTheta radians about the axis r, which goes through
  the origin and must be one long, and returns nothing.  The turn is anticlockwise seen from the axis's positive end:
  the x axis turned a quarter turn about z is the y axis.
- [`CArrayFloat64Vec3`] is an array of them ([`CArrayTemplate`]).

### [`SFloat64Vec3::Fix`]

Rounds each element to the nearest 1/65,536 ([`RoundFloat`] to [`BINARY_PRECISION`]), a half going away from zero, so
that numbers that differ only in their last bits become the same number: 1.00001 becomes 1.0000152587890625, which is
1 and 1/65,536.  Nothing calls it.

### [`SFloat64Vec3::WholeNumbers`]

Returns how many digits the longest whole part among the elements has: the digits before the decimal point of the
element furthest from zero, its sign not counted.  It is 0 when every element is between -1 and 1, and never more than
8, where [`FloatWholeNumbers`] stops counting.  Print sizes its columns with it.

### [`SFloat64Vec3::Print`]

Appends the vector to psx as `[ 345.68,  -1.50,   0.25]`: a `[`, the elements with commas between them and a `]`.
Each element is rounded to iDecimals decimal places and padded with spaces on its left to one width, which is
iWholeNumbers plus one for the decimal point plus iDecimals.  A number longer than the width isn't cut, so the columns
line up only if iWholeNumbers is enough.

The numbers are made by [`CChars::Append`], which needs [`NumberInit`] to have been called.  This is a trap: without
it nothing fails, and every number comes out as spaces.

- `psx`: the string appended to.
- `iWholeNumbers`: the digits to leave room for before the decimal point.  The default, -1, works it out: WholeNumbers
  plus one for a minus sign, and at least 2.
- `iDecimals`: the decimal places, 2 unless given.

### [`SFloat64Vec3::Copy`]

Sets the elements from another vector.  From a vector of four it takes x, y and z and leaves w out; from a vector of
three it copies it; from a vector of two it takes x and y and sets z to 0.  The vector of four it takes is an
[`SFloat32Vec4`], of [`float32`]s, where the other two are float64 vectors: an [`SFloat64Vec4`] can't be copied with
it.  That looks like a slip; the code doesn't say.

### [`SFloat64Vec3::Normalize`]

Makes the vector one long: multiplies each element by 1 over [`SVec3::Magnitude`].  A vector of no length is set to
all zeros and not divided.  The function beside the struct, [`Float64Vec3Normalise`], doesn't make that check.

### [`SFloat64Vec3::CloselyEqual`]

Whether every element is within a tolerance of the same element of ps.  With one argument the tolerance is 0.00001
([`SMALL_NUMBER`]), and with two it is fTolerance.  A difference of exactly the tolerance counts as equal
([`FloatEqual`]).  The tolerance is a plain difference and not a share of the numbers: 0.00001 and 0.000019 are
closely equal though one is nearly twice the other, while 1,000,000 and 1,000,000.0001 aren't.  So a caller working
far from 1 gives its own.
