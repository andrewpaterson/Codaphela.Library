## [`SInt64Vec2`]

Two int64s, x and y: a point or a size in whole units, in 64 bits.  It is an [`SVec2`] of [`int64`] whose squares are
added in [`int64`].  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude, Magnitude, Maximise,
Contains, Save and Load are the template's and are described there; the struct adds printing.  Only tests use it.

It is 16 bytes and has no type number, so [`gcDataTypesIO`] doesn't know it.  [`NAMED_CLASS`] gives it StaticClassName
and ClassName, which return "SInt64Vec2", and ClassSize, which returns its size; those three have no sections.

What to know of the template's members for this type: `/` and `/=` give all zeros for any divisor but 1 and -1 (the
bug is the template's); [`SVec2::SquareMagnitude`] has no wider type to add in, and overflows once the squares add up
to more than an [`int64`] holds.

The functions beside the struct have no sections, so what matters about each is here.  Each takes where to put its
answer first and returns that, unless its line says otherwise:

- [`Int64Vec2Dot`] returns the dot product of two vectors, and [`Int64Vec2Cross`] the one number that is the z of
  their cross product, x1 times y2 less y1 times x2: positive when the second vector is anticlockwise of the first
  with y up.  Both are worked out in [`int64`] and wrap; only [`SVec2::SquareMagnitude`] uses the wider type.
- [`Int64Vec2Add`], [`Int64Vec2Subtract`], [`Int64Vec2Minimize`] and [`Int64Vec2Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  The answer may go where one
  of the two is.
- [`Int64Vec2Scale`] writes a vector times a [`float32`], each product's fraction cut off, towards zero.  The product
  is made as a float32, which holds 24 bits, so an element past 16,777,216 loses its low bits even when scaled by 1.
- [`Int64Vec2Lerp`] writes the point s of the way from psV1 to psV2: psV1 plus s times the difference, the step's
  fraction cut off towards zero.  Half way from (-3, 3) to (0, 0) is (-2, 2).  At an s of 0 the answer is psV1
  exactly, whatever its size.
- [`Int64Vec2InterpolatePosition`] is another way to that point: the first vector scaled by 1 less fWeight plus the
  second scaled by fWeight, through [`Int64Vec2Scale`].  It returns nothing.  Each part's fraction is cut off before
  they are added, so the answer can be one short: half way between 3 and 3 is 2.
- [`Int64Vec2MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before (a plain array's stride is the vector's size).  With no points it leaves
  both as they were.  [`Int64Vec2Swap`] exchanges two vectors.  Neither returns anything.
- Int64Vec2.cpp also defines Int64Vec2LengthSq, which returns x times x plus y times y as an [`int64`].  The header
  doesn't declare it, and nothing calls it.
- [`CArrayInt64Vec2`] is an array of them ([`CArrayTemplate`]).

### [`SInt64Vec2::Print`]

Appends the vector to psx as `[  345,    1]`: a `[`, the elements with commas between them and a `]`.  Each element is
padded with spaces on its left to one width, which is iWholeNumbers plus one.  A number longer than the width isn't
cut, so the columns line up only if iWholeNumbers is enough.

- `psx`: the string appended to.
- `iWholeNumbers`: the digits to leave room for.  The default, -1, works it out: WholeNumbers plus one for a minus
  sign, and at least 2.  So by default a column is two wider than the longest number's digits.

### [`SInt64Vec2::WholeNumbers`]

Returns how many digits the longest element has, its sign not counted ([`CountDigits`]), and 0 when every element is
0.  Print sizes its columns with it.
