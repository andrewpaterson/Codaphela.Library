## [`SInt16Vec3`]

Three int16s, x, y and z: a point in whole units that fit 16 bits.  It is an [`SVec3`] of [`int16`] whose squares are
added in [`int32`].  The elements, the operators and Init, Zero, Add, Subtract, SquareMagnitude, Magnitude, Save and
Load are the template's and are described there; the struct adds printing.  Only tests use it.

It is 6 bytes and has no type number, so [`gcDataTypesIO`] doesn't know it.  [`NAMED_CLASS`] gives it StaticClassName
and ClassName, which return "SInt16Vec3", and ClassSize, which returns its size; those three have no sections.

What to know of the template's members for this type: `/` and `/=` divide each element, the fraction cut off towards
zero.

The functions beside the struct have no sections, so what matters about each is here.  Each takes where to put its
answer first and returns that, unless its line says otherwise:

- [`Int16Vec3Dot`] returns the dot product of two vectors, and [`Int16Vec3Cross`] writes their cross product, worked
  out in a vector of its own first, so the answer may go where one of the two is.  The dot product is worked out and
  returned in [`int32`], as [`SVec3::SquareMagnitude`] is, so three products of nearly the largest [`int16`] can still
  pass it.  The cross product is a vector of the same type, so an element of it that doesn't fit [`int16`] wraps.
- [`Int16Vec3Add`], [`Int16Vec3Subtract`], [`Int16Vec3Minimize`] and [`Int16Vec3Maximize`] write the sum, the
  difference, the smaller of each element and the larger of each element of two vectors.  The answer may go where one
  of the two is.
- [`Int16Vec3Scale`] writes a vector times a [`float32`], each product's fraction cut off, towards zero.
- [`Int16Vec3Lerp`] writes the point s of the way from psV1 to psV2: psV1 plus s times the difference, the step's
  fraction cut off towards zero ([`LerpInteger`]).  Half way from (-3, 3, 0) to (0, 0, 0) is (-2, 2, 0).  At an s of 0
  the answer is psV1 exactly, whatever its size.
- [`Int16Vec3InterpolatePosition`] is [`Int16Vec3Lerp`] with the answer first, the two vectors and fWeight for s.  It
  returns nothing.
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
