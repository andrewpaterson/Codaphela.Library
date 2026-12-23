## [`SFloat32Vec2`]

Two float32s, x and y: a point, a direction or a texture coordinate in 2D.  It is an [`SVec2`] of [`float32`] whose
squares are added in [`float64`].  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude,
Magnitude, Maximise, Contains, Save and Load are the template's and are described there; what the struct adds is
rounding, printing, making it one long and comparing within a tolerance.  Most of its users are in SupportLib, where
it is a mesh's texture coordinate.

It is 8 bytes, and a primitive type: [`gcTypeNames`] knows it as "Float2" and [`gcDataTypesIO`] saves and loads it by
that name.  [`NAMED_CLASS`] gives it StaticClassName and ClassName, which return "SFloat32Vec2", and ClassSize, which
returns its size; those three have no sections.

Two spellings live side by side: the member is Normalize and the function [`Float32Vec2Normalise`], as the template's
member is [`SVec2::Maximise`] and the function [`Float32Vec2Maximize`].  The functions beside the struct have no
sections, so what matters about each is here.  Each takes where to put its answer first and returns that, unless its
line says otherwise:

- [`Float32Vec2Dot`] returns the dot product of two vectors, and [`Float32Vec2Cross`] the one number that is the z of
  their cross product, x1 times y2 less y1 times x2: positive when the second vector is anticlockwise of the first
  with y up.
- [`Float32Vec2Add`], [`Float32Vec2Subtract`], [`Float32Vec2Minimize`] and [`Float32Vec2Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  [`Float32Vec2Scale`] writes
  a vector times a number.  The answer of any of them may go where one of the vectors it reads is.
- [`Float32Vec2Lerp`] writes the point s of the way from psV1 to psV2, psV1 plus s times the difference: psV1 at 0,
  psV2 at 1 and past them outside that.  [`Float32Vec2InterpolatePosition`] writes the same point, as psVec1 times 1
  less fWeight plus psVec2 times fWeight, and returns nothing.
- [`Float32Vec2Normalise`] writes psV made one long to psOut and returns nothing.  Unlike Normalize it divides by the
  length without looking at it, so a vector of no length comes out as not-a-numbers.  [`Float32Vec2InterpolateNormal`]
  is [`Float32Vec2InterpolatePosition`] followed by it, for a direction between two directions; two opposite
  directions at a half come out as not-a-numbers (its comment says it should possibly check).
- [`Float32Vec2TransformCoord`] moves a point by an [`SFloat4x4`]: x times the matrix's x row plus y times its y row
  plus its pos row, of which the x and the y are kept.  The matrix's z row isn't used.  [`Float32Vec2TransformNormal`]
  leaves the pos row out, for a direction.  This is a bug: the answer can't go where the point is.  Each writes
  psOut's x and then reads psV's x again for the next element, so (1, 2) turned a quarter turn and moved by (10, 20),
  which is (8, 21), came out in place as (8, 28).
- [`Float32Vec2TransformCoords`] and [`Float32Vec2TransformNormals`] do the same to iNumPoints points and return
  nothing.  Each point is read iInStride bytes after the one before and written iOutStride bytes after the one before,
  so the points may lie among a vertex's other numbers; a plain array's stride is the vector's size.
- [`Float32Vec2MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before.  With no points it leaves both as they were.  [`Float32Vec2Swap`]
  exchanges two vectors.  Neither returns anything.
- [`Float32Vec2RotateAboutNormalisedAxis`] turns a point of three, p, by fTheta radians about an axis lying in the
  plane of x and y, given as the vector of two r, which must be one long.  It writes an [`SFloat32Vec3`] and returns
  nothing.  The z axis turned a quarter turn about (1, 0) is (0, -1, 0).  Nothing calls it.
- [`CArrayFloat32Vec2`] is an array of them ([`CArrayTemplate`]) and [`CArrayLargeFloat32Vec2`] one that can pass 64KB
  where a [`size`] is 16 bits (a mesh's texture coordinates).

### [`SFloat32Vec2::Fix`]

Rounds each element to the nearest 1/65,536 ([`RoundFloat`] to [`BINARY_PRECISION`]), a half going away from zero, so
that numbers that differ only in their last bits become the same number: 1.00001 becomes 1.0000152587890625, which is
1 and 1/65,536.  SupportLib's OBJ writer rounds each texture coordinate with it before writing it.

### [`SFloat32Vec2::WholeNumbers`]

Returns how many digits the longest whole part among the elements has: the digits before the decimal point of the
element furthest from zero, its sign not counted.  It is 0 when every element is between -1 and 1, and never more than
8, where [`FloatWholeNumbers`] stops counting.  Print sizes its columns with it.

### [`SFloat32Vec2::Print`]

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

### [`SFloat32Vec2::Normalize`]

Makes the vector one long: multiplies each element by 1 over [`SVec2::Magnitude`].  A vector of no length is set to
all zeros and not divided.  The function beside the struct, [`Float32Vec2Normalise`], doesn't make that check.

### [`SFloat32Vec2::CloselyEqual`]

Whether every element is within a tolerance of the same element of ps.  With one argument the tolerance is 0.00001
([`SMALL_NUMBER`]), and with two it is fTolerance.  A difference of exactly the tolerance counts as equal
([`FloatEqual`]).  The tolerance is a plain difference and not a share of the numbers: around 1,000,000 a float32's
neighbours are 0.0625 apart, so only the very same number is within 0.00001, while 0.00001 and 0.000019 are closely
equal.  So a caller working far from 1 gives its own.
