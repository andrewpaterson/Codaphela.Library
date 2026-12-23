## [`SFloat64Vec4`]

Four float64s, x, y, z and w: a row of a double precision 4x4 matrix.  It is an [`SVec4`] of [`float64`] whose squares
are added in [`float128`].  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude, Magnitude,
Save and Load are the template's and are described there; what the struct adds is rounding, printing, making it one
long and comparing within a tolerance, and copying from a vector of another size.  The four rows of an [`SDouble4x4`]
are these; nothing else but a test uses it.

It is 32 bytes, and a primitive type: [`gcTypeNames`] knows it as "Double4" and [`gcDataTypesIO`] saves and loads it
by that name.  [`NAMED_CLASS`] gives it StaticClassName and ClassName, which return "SFloat64Vec4", and ClassSize,
which returns its size; those three have no sections.

[`float128`] is a `long double`.  With g++ on a PC that is wider than a [`float64`]; with MSVC it is the same size,
and the squares have no more room than the elements.

Two spellings live side by side: the member is Normalize and the function [`Float64Vec4Normalise`].  The functions
beside the struct have no sections, so what matters about each is here.  Each takes where to put its answer first and
returns that, unless its line says otherwise:

- [`Float64Vec4Dot`] returns the dot product of two vectors, all four elements.  There is no cross product: the header
  has its declaration as a comment.
- [`Float64Vec4Add`], [`Float64Vec4Subtract`], [`Float64Vec4Minimize`] and [`Float64Vec4Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  [`Float64Vec4Scale`] writes
  a vector times a number.  The answer of any of them may go where one of the vectors it reads is.
- [`Float64Vec4Lerp`] writes the point s of the way from psV1 to psV2, psV1 plus s times the difference: psV1 at 0,
  psV2 at 1 and past them outside that.  [`Float64Vec4InterpolatePosition`] writes the same point, as psVec1 times 1
  less fWeight plus psVec2 times fWeight, and returns nothing.
- [`Float64Vec4Normalise`] writes psV made one long to psOut and returns nothing.  Unlike Normalize it divides by the
  length without looking at it, so a vector of no length comes out as not-a-numbers.  [`Float64Vec4InterpolateNormal`]
  is [`Float64Vec4InterpolatePosition`] followed by it, for a direction between two directions; two opposite
  directions at a half come out as not-a-numbers (its comment says it should possibly check).
- [`Float64Vec4TransformCoord`] multiplies the vector, as a row, by an [`SDouble4x4`]: x times the matrix's x row plus
  y times its y row plus z times its z row plus w times its pos row, all four elements kept.  A point with a w of 1 is
  moved, and its w comes out as the matrix makes it; nothing divides by it.  [`Float64Vec4TransformNormal`] uses only
  the x, y and z of the three axis rows and sets w to 0.  This is a bug: the answer can't go where the point is.  Each
  writes psOut's x and then reads psV's x again for the next element.
- [`Float64Vec4TransformCoords`] and [`Float64Vec4TransformNormals`] do the same to iNumPoints points and return
  nothing.  Each point is read iInStride bytes after the one before and written iOutStride bytes after the one before,
  so the points may lie among a vertex's other numbers; a plain array's stride is the vector's size.
- [`Float64Vec4MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before.  With no points it leaves both as they were.  [`Float64Vec4Swap`]
  exchanges two vectors.  Neither returns anything.
- There is no rotation about an axis: the header has its declaration as a comment.
- [`CArrayFloat64Vec4`] is an array of them ([`CArrayTemplate`]).

### [`SFloat64Vec4::SFloat64Vec4`]

Makes a vector.  The constructor with no arguments sets nothing, and the one with four numbers sets the elements to
them.  Both repeat what the struct has without them: it takes [`SVec4`]'s constructors with `using`, which include the
one from four numbers, and [`SFloat64Vec3`], which declares neither, is made the same ways.

### [`SFloat64Vec4::Fix`]

Rounds each element to the nearest 1/65,536 ([`RoundFloat`] to [`BINARY_PRECISION`]), a half going away from zero, so
that numbers that differ only in their last bits become the same number: 1.00001 becomes 1.0000152587890625, which is
1 and 1/65,536.  [`SDouble4x4::Fix`] calls it on each row.

### [`SFloat64Vec4::WholeNumbers`]

Returns how many digits the longest whole part among the elements has: the digits before the decimal point of the
element furthest from zero, its sign not counted.  It is 0 when every element is between -1 and 1, and never more than
8, where [`FloatWholeNumbers`] stops counting.  Print sizes its columns with it.  The matrix that has these as its
rows sizes its own columns with it too.

### [`SFloat64Vec4::Print`]

Appends the vector to psz as `[ 1.00, 2.00, 3.00, 4.00]`: a `[`, the elements with commas between them and a `]`.
Each element is rounded to iDecimals decimal places and padded with spaces on its left to one width, which is
iWholeNumbers plus one for the decimal point plus iDecimals.  A number longer than the width isn't cut, so the columns
line up only if iWholeNumbers is enough.

The numbers are made by [`CChars::Append`], which needs [`NumberInit`] to have been called.  This is a trap: without
it nothing fails, and every number comes out as spaces.

- `psz`: the string appended to.
- `iWholeNumbers`: the digits to leave room for before the decimal point.  The default, -1, works it out: WholeNumbers
  plus one for a minus sign, and at least 2.
- `iDecimals`: the decimal places, 2 unless given.

### [`SFloat64Vec4::Copy`]

Sets the elements from another vector.  From a vector of four it copies it; from a vector of three it takes x, y and z
and sets w to 0; from a vector of two it takes x and y and sets z and w to 0.

### [`SFloat64Vec4::Normalize`]

Makes the vector one long: multiplies each element by 1 over [`SVec4::Magnitude`].  A vector of no length is set to
all zeros and not divided.  The function beside the struct, [`Float64Vec4Normalise`], doesn't make that check.

### [`SFloat64Vec4::CloselyEqual`]

Whether every element is within a tolerance of the same element of ps.  With one argument the tolerance is 0.00001
([`SMALL_NUMBER`]), and with two it is fTolerance.  A difference of exactly the tolerance counts as equal
([`FloatEqual`]).  The tolerance is a plain difference and not a share of the numbers: 0.00001 and 0.000019 are
closely equal though one is nearly twice the other, while 1,000,000 and 1,000,000.0001 aren't.  So a caller working
far from 1 gives its own.
