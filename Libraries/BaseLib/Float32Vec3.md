## [`SFloat32Vec3`]

Three float32s, x, y and z: a point, a direction or a colour in 3D.  It is an [`SVec3`] of [`float32`] whose squares
are added in [`float64`].  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude, Magnitude, Save
and Load are the template's and are described there; what the struct adds is rounding, printing, making it one long
and comparing within a tolerance, and copying from a vector of another size.  SupportLib, ProceduralLib and Sculpt
hold positions and normals in it, and BaseLib's shapes and ray are made of it ([`SFloat32Bounds`], [`SFloat32Ray`]).

It is 12 bytes, and a primitive type: [`gcTypeNames`] knows it as "Float3" and [`gcDataTypesIO`] saves and loads it by
that name.  [`NAMED_CLASS`] gives it StaticClassName and ClassName, which return "SFloat32Vec3", and ClassSize, which
returns its size; those three have no sections.

Two spellings live side by side: the member is Normalize and the function [`Float32Vec3Normalise`].  The functions
beside the struct have no sections, so what matters about each is here.  Each takes where to put its answer first and
returns that, unless its line says otherwise:

- [`Float32Vec3Dot`] returns the dot product of two vectors.  [`Float32Vec3Cross`] writes their cross product, worked
  out in a vector of its own first, so the answer may go where one of the two is.  The cross product of the x axis and
  the y axis is the z axis.
- [`Float32Vec3Add`], [`Float32Vec3Subtract`], [`Float32Vec3Minimize`] and [`Float32Vec3Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  [`Float32Vec3Scale`] writes
  a vector times a number.  The answer of any of them may go where one of the vectors it reads is.
- [`Float32Vec3Lerp`] writes the point s of the way from psV1 to psV2, psV1 plus s times the difference: psV1 at 0,
  psV2 at 1 and past them outside that.  [`Float32Vec3InterpolatePosition`] writes the same point, as psVec1 times 1
  less fWeight plus psVec2 times fWeight, and returns nothing.
- [`Float32Vec3Normalise`] writes psV made one long to psOut and returns nothing.  Unlike Normalize it divides by the
  length without looking at it, so a vector of no length comes out as not-a-numbers.  [`Float32Vec3InterpolateNormal`]
  is [`Float32Vec3InterpolatePosition`] followed by it, for a direction between two directions; two opposite
  directions at a half come out as not-a-numbers (its comment says it should possibly check).
- [`Float32Vec3TransformCoord`] moves a point by an [`SFloat4x4`]: x times the matrix's x row plus y times its y row
  plus z times its z row plus its pos row, of which the x, y and z are kept.  It doesn't divide by w, so a point put
  through a projection goes as a vector of four.  [`Float32Vec3TransformNormal`] leaves the pos row out, for a
  direction; it uses the matrix as it is, so a matrix that scales changes the direction's length.  This is a bug: the
  answer can't go where the point is.  Each writes psOut's x and then reads psV's x again for the next element, so (1,
  2, 3) turned a quarter turn about z, which is (-2, 1, 3), came out in place as (-2, -2, 3).
- [`Float32Vec3TransformCoords`] and [`Float32Vec3TransformNormals`] do the same to iNumPoints points and return
  nothing.  Each point is read iInStride bytes after the one before and written iOutStride bytes after the one before,
  so the points may lie among a vertex's other numbers; a plain array's stride is the vector's size.
- [`Float32Vec3MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before.  With no points it leaves both as they were.  [`Float32Vec3Swap`]
  exchanges two vectors.  Neither returns anything.
- [`Float32Vec3RotateAboutNormalisedAxis`] turns the point p by fTheta radians about the axis r, which goes through
  the origin and must be one long, and returns nothing.  The turn is anticlockwise seen from the axis's positive end:
  the x axis turned a quarter turn about z is the y axis.  SupportLib's mesh editors (discs, rings, spheres) turn
  points with it.
- [`Float32Vec3Axis`] returns the element for an axis number: x for 0, y for 1 and z for any other number.
  [`SFloat32Ray`]'s tests of a triangle and a bounds and SupportLib's mesh face tree pick an axis with it.
  [`SFloat64Vec3`] has no such function.
- [`CArrayFloat32Vec3`] is an array of them ([`CArrayTemplate`]) and [`CArrayLargeFloat32Vec3`] one that can pass 64KB
  where a [`size`] is 16 bits (a mesh's positions and normals).

### [`SFloat32Vec3::SFloat32Vec3`]

Makes a vector.  The constructor with no arguments sets nothing, and the one with three numbers sets the elements to
them.  Both repeat what the struct has without them: it takes [`SVec3`]'s constructors with `using`, which include the
one from three numbers, and [`SFloat64Vec3`], which declares neither, is made the same ways.

### [`SFloat32Vec3::Fix`]

Rounds each element to the nearest 1/65,536 ([`RoundFloat`] to [`BINARY_PRECISION`]), a half going away from zero, so
that numbers that differ only in their last bits become the same number: 1.00001 becomes 1.0000152587890625, which is
1 and 1/65,536.  SupportLib's OBJ writer rounds each position and normal with it before writing it.

### [`SFloat32Vec3::WholeNumbers`]

Returns how many digits the longest whole part among the elements has: the digits before the decimal point of the
element furthest from zero, its sign not counted.  It is 0 when every element is between -1 and 1, and never more than
8, where [`FloatWholeNumbers`] stops counting.  Print sizes its columns with it.

### [`SFloat32Vec3::Print`]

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

### [`SFloat32Vec3::Copy`]

Sets the elements from another vector.  From a vector of four it takes x, y and z and leaves w out; from a vector of
three it copies it; from a vector of two it takes x and y and sets z to 0.

### [`SFloat32Vec3::Normalize`]

Makes the vector one long: multiplies each element by 1 over [`SVec3::Magnitude`].  A vector of no length is set to
all zeros and not divided.  The function beside the struct, [`Float32Vec3Normalise`], doesn't make that check.

### [`SFloat32Vec3::CloselyEqual`]

Whether every element is within a tolerance of the same element of ps.  With one argument the tolerance is 0.00001
([`SMALL_NUMBER`]), and with two it is fTolerance.  A difference of exactly the tolerance counts as equal
([`FloatEqual`]).  The tolerance is a plain difference and not a share of the numbers: around 1,000,000 a float32's
neighbours are 0.0625 apart, so only the very same number is within 0.00001, while 0.00001 and 0.000019 are closely
equal.  So a caller working far from 1 gives its own.  TestLib's assertion of a vector of three compares with it.
