## [`SInt16Vec3`]

Three int16s, x, y and z: a point in whole units that fit 16 bits.  It is an [`SVec3`] of [`int16`] whose squares are
added in [`int32`].  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude, Magnitude, Save and
Load are the template's and are described there; the struct adds printing.  Only tests use it.

It is 6 bytes and has no type number, so [`gcDataTypesIO`] doesn't know it.  [`NAMED_CLASS`] gives it StaticClassName
and ClassName, which return "SInt16Vec3", and ClassSize, which returns its size; those three have no sections.

What to know of the template's members for this type: `/` and `/=` give all zeros for any divisor but 1 and -1 (the
bug is the template's); [`SVec3::Magnitude`] wraps when the length passes 32,767.

The functions beside the struct have no sections, so what matters about each is here.  Each takes where to put its
answer first and returns that, unless its line says otherwise:

- [`Int16Vec3Dot`] returns the dot product of two vectors, and [`Int16Vec3Cross`] writes their cross product, worked
  out in a vector of its own first, so the answer may go where one of the two is.  Both are worked out as `#!text
  int`s and cut to an [`int16`] and wrap; only [`SVec3::SquareMagnitude`] uses the wider type.
- [`Int16Vec3Add`], [`Int16Vec3Subtract`], [`Int16Vec3Minimize`] and [`Int16Vec3Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  The answer may go where one
  of the two is.
- [`Int16Vec3Scale`] writes a vector times a [`float32`], each product's fraction cut off, towards zero.
- [`Int16Vec3Lerp`] writes the point s of the way from psV1 to psV2.  The whole sum, psV1 plus s times the difference,
  is made as a [`float32`] and its fraction cut off towards zero, where the vectors of two cut the step off and add it
  to psV1.  So half way from -3 to 0 is -1 here and -2 in [`Int32Vec2Lerp`].
- [`Int16Vec3InterpolatePosition`] is another way to that point: the first vector scaled by 1 less fWeight plus the
  second scaled by fWeight, through [`Int16Vec3Scale`].  It returns nothing.  Each part's fraction is cut off before
  they are added, so the answer can be one short: half way between 3 and 3 is 2.
- [`Int16Vec3MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before (a plain array's stride is the vector's size).  With no points it leaves
  both as they were.  [`Int16Vec3Swap`] exchanges two vectors.  Neither returns anything.
- [`CArrayInt16Vec3`] is an array of them ([`CArrayTemplate`]).

### [`SInt16Vec3::Print`]

Appends the vector to psx as `[  345,    1,  -27]`: a `[`, the elements with commas between them and a `]`.  Each
element is padded with spaces on its left to one width, which is iWholeNumbers plus one.  A number longer than the
width isn't cut, so the columns line up only if iWholeNumbers is enough.

- `psx`: the string appended to.
- `iWholeNumbers`: the digits to leave room for.  The default, -1, works it out: WholeNumbers plus one for a minus
  sign, and at least 2.  So by default a column is two wider than the longest number's digits.

### [`SInt16Vec3::WholeNumbers`]

Returns how many digits the longest element has, its sign not counted ([`CountDigits`]), and 0 when every element is
0.  Print sizes its columns with it.
