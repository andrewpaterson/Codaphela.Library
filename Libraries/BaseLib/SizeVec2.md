## [`SSizeVec2`]

Two sizes, x and y: a width and a height that count things.  It is an [`SVec2`] of [`size`] whose squares are added in
ulongint, the unsigned type twice as wide as an `#!text int`, which on a 64 bit build is a [`uint64`] and no wider
than a size.  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude, Magnitude, Maximise,
Contains, Save and Load are the template's and are described there; the struct adds printing.  SupportLib's images and
tile maps hold their sizes in it.

Its elements are as wide as the build's [`size`]: 8 bytes each on a 64 bit build, 4 on a 32 bit one and 2 where a size
is 16 bits.  So its size and what Save writes change with the build, and it has no type number.  [`NAMED_CLASS`] gives
it StaticClassName and ClassName, which return "SSizeVec2", and ClassSize, which returns its size; those three have no
sections.

What to know of the template's members for this type: `/` and `/=` give all zeros for any divisor but 1 and -1 (the
bug is the template's); [`SVec2::Magnitude`] doesn't compile for it; on a 64 bit build [`SVec2::SquareMagnitude`] adds
the squares in a type no wider than the elements; unary `-` wraps round; [`SVec2::Contains`]'s test against 0 is
always true.

The functions beside the struct have no sections, so what matters about each is here.  Each takes where to put its
answer first and returns that, unless its line says otherwise:

- There is no dot or cross product.
- [`SizeVec2Add`], [`SizeVec2Subtract`], [`SizeVec2Minimize`] and [`SizeVec2Maximize`] write the sum, the difference,
  the smaller of each element and the larger of each element of two vectors.  The answer may go where one of the two
  is.  A difference below 0 wraps round.
- [`SizeVec2Scale`] writes a vector times a [`float32`], each product's fraction cut off, towards zero.  The product
  is made as a float32, which holds 24 bits, so an element past 16,777,216 loses its low bits even when scaled by 1.
  A negative number gives a product that doesn't fit an unsigned type, which C++ leaves undefined.
- [`SizeVec2Lerp`] writes the point s of the way from psV1 to psV2: psV1 plus s times the difference, the step's
  fraction cut off towards zero.  This is a bug: it is wrong whenever an element goes down.  The difference is worked
  out in the unsigned type, where a smaller number less a larger wraps round to a huge one.  Half way from (10, 0) to
  (0, 10) should be (5, 5) and came out with an x of 9223372036854775818, on a 64 bit build.
- [`SizeVec2InterpolatePosition`] is another way to that point: the first vector scaled by 1 less fWeight plus the
  second scaled by fWeight, through [`SizeVec2Scale`].  It returns nothing.  Each part's fraction is cut off before
  they are added, so the answer can be one short: half way between 3 and 3 is 2.  Unlike [`SizeVec2Lerp`] it is right
  when an element goes down.
- [`SizeVec2MinMax`] sets psMin and psMax to the smallest and the largest of each element over iNumPoints vectors,
  each iInStride bytes after the one before (a plain array's stride is the vector's size).  With no points it leaves
  both as they were.  [`SizeVec2Swap`] exchanges two vectors.  Neither returns anything.
- SizeVec2.cpp also defines SizeVec2LengthSq, which returns x times x plus y times y as a [`size`].  The header
  doesn't declare it, and nothing calls it.
- [`CArraySizeVec2`] is an array of them ([`CArrayTemplate`]).

### [`SSizeVec2::Print`]

Appends the vector to psx as `[  640,  480]`: a `[`, the elements with commas between them and a `]`.  Each element is
padded with spaces on its left to one width, which is iWholeNumbers plus one.  A number longer than the width isn't
cut, so the columns line up only if iWholeNumbers is enough.

- `psx`: the string appended to.
- `iWholeNumbers`: the digits to leave room for.  The default, the largest [`size`], which is what the header's -1
  becomes, works it out: WholeNumbers plus one, and at least 2.  So by default a column is two wider than the longest
  number's digits.

### [`SSizeVec2::WholeNumbers`]

Returns how many digits the longer of the two elements has ([`CountDigits`], which is given each element as an
[`int64`]), and 0 when both are 0.  Print sizes its columns with it.
