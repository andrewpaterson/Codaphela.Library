## [`SInt32Vec4`]

Four int32s, x, y, z and w, in whole units.  It is an [`SVec4`] of [`int32`] whose squares are added in [`int64`].
The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude, Magnitude, Save and Load are the
template's and are described there; the struct adds printing.  Only tests make one; StandardLib names it as one of the
primitive types.

It is 16 bytes, and a primitive type: [`gcTypeNames`] knows it as "Int4" and [`gcDataTypesIO`] saves and loads it by
that name.  [`NAMED_CLASS`] gives it StaticClassName and ClassName, which return "SInt32Vec4", and ClassSize, which
returns its size; those three have no sections.

What to know of the template's members for this type: `/` and `/=` give all zeros for any divisor but 1 and -1 (the
bug is the template's).

The functions beside the struct have no sections, so what matters about each is here.  Each takes where to put its
answer first and returns that, unless its line says otherwise:

- [`Int32Vec4Dot`] returns the dot product of two vectors, all four elements, worked out in [`int32`]: it wraps, and
  only [`SVec4::SquareMagnitude`] uses the wider type.  There is no cross product.
- [`Int32Vec4Add`], [`Int32Vec4Subtract`], [`Int32Vec4Minimize`] and [`Int32Vec4Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  The answer may go where one
  of the two is.
- [`Int32Vec4Scale`] writes a vector times a [`float32`], each product's fraction cut off, towards zero.  The product
  is made as a float32, which holds 24 bits, so an element past 16,777,216 loses its low bits even when scaled by 1.
- [`Int32Vec4Lerp`] writes the point s of the way from psV1 to psV2.  The whole sum, psV1 plus s times the difference,
  is made as a [`float32`] and its fraction cut off towards zero, where the vectors of two cut the step off and add it
  to psV1.  So half way from -3 to 0 is -1 here and -2 in [`Int32Vec2Lerp`], and an element past 16,777,216 loses its
  low bits even at an s of 0.
- [`Int32Vec4InterpolatePosition`] is another way to that point: the first vector scaled by 1 less fWeight plus the
  second scaled by fWeight, through [`Int32Vec4Scale`].  It returns nothing.  Each part's fraction is cut off before
  they are added, so the answer can be one short: half way between 3 and 3 is 2.
- [`Int32Vec4MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before (a plain array's stride is the vector's size).  With no points it leaves
  both as they were.  [`Int32Vec4Swap`] exchanges two vectors.  Neither returns anything.
- [`CArrayInt32Vec4`] is an array of them ([`CArrayTemplate`]).

### [`SInt32Vec4::SInt32Vec4`]

Makes a vector.  The constructor with no arguments sets nothing, and the one with four numbers sets the elements to
them.  Both repeat what the struct has without them: it takes [`SVec4`]'s constructors with `using`, which include the
one from four numbers.

### [`SInt32Vec4::Print`]

Appends the vector to psz as `[  1,  2,  3,  4]`: a `[`, the elements with commas between them and a `]`.  Each
element is padded with spaces on its left to one width, which is iWholeNumbers plus one.  A number longer than the
width isn't cut, so the columns line up only if iWholeNumbers is enough.

- `psz`: the string appended to.
- `iWholeNumbers`: the digits to leave room for.  The default, -1, works it out: WholeNumbers plus one for a minus
  sign, and at least 2.  So by default a column is two wider than the longest number's digits.

### [`SInt32Vec4::WholeNumbers`]

Returns how many digits the longest element has, its sign not counted ([`CountDigits`]), and 0 when every element is
0.  Print sizes its columns with it.
