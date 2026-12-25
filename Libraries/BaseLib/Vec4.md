## [`SVec4`]

Four numbers, x, y, z and w, of one type: what a vector of four is made from.  It is a template over M, the type of an
element, and N, a wider type that SquareMagnitude adds the squares in.  It holds nothing but its four elements and has
no virtual function, so a vector is its four numbers in memory, x first, and an array of vectors is an array of
numbers.

Each vector of four is a struct derived from it for one number type: [`SFloat32Vec4`], [`SFloat64Vec4`], [`SInt16Vec4`],
[`SInt32Vec4`], [`SInt64Vec4`] and [`SIntVec4`].  The struct takes the template's constructors and its assignment with
`using` and adds printing.  The functions that take two vectors and write a third (a sum, a dot product, the smaller of
each element) are beside each struct and aren't members.  What they work out is the same for every type and is written
once, in templates beside this one ([`Vec4Add`], [`Vec4Lerp`]), which each function calls.  The one exception is the
whole number vectors' Lerp, which calls [`LerpInteger`] for each element.

The operators have no sections of their own, so they are described here:

- `=` copies the other vector's elements and returns this vector.
- `+=` and `-=` add another vector's elements to this one's, or take them away, and return this vector.  `+` and `-`
  between two vectors return the sum or the difference as a new vector.
- `*=` multiplies all four elements by a number, and `*` returns that as a new vector.  A function beside the template
  takes the number first, so `2.0f * sVector` works as well.
- `/=` divides all four elements by a number, and `/` returns that as a new vector.  A whole number vector's elements
  are each divided, the fraction cut off towards zero, and a divisor of 0 is a division by zero.  For a float vector
  they work out 1.0f over the number once and multiply the elements by it, so an answer can be a bit off a division's:
  49.0 over 49.0 came out as 0.99999999999999989.  A divisor of 0 then gives infinities, and not-a-number for an
  element that is 0.
- Unary `+` returns a copy and unary `-` a vector of the elements negated.  For an unsigned type that would wrap round,
  but no vector of four here is unsigned.
- `==` is true when all four elements are exactly equal, and `!=` when any differs.

Every operator that makes a vector returns the template, not the struct.  The struct's `using` of the assignment lets
that be assigned to a struct.  But a struct can't be constructed from it (`SFloat32Vec4 sSum(sA + sB)` doesn't
compile), and a member the struct adds can't be called on it.

Nothing here checks for overflow: a whole number element wraps as its type does.

### [`SVec4::x`]

The first element.  It is declared through [`MSVC_ALIGN`], which aligns a 64 bit element to 8 bytes in a 32 bit g++
build as MSVC does, so a vector has the same layout in every build.

### [`SVec4::y`]

The second element, after x in memory.

### [`SVec4::z`]

The third element, after y in memory.

### [`SVec4::w`]

The fourth element, after z in memory.  The template gives it no meaning of its own.  [`Float32Vec4TransformCoord`]
multiplies the matrix's position row by it, so a vector whose w is 1 is moved by the matrix's position and one whose w
is 0 isn't.

### [`SVec4::SVec4`]

Makes a vector.  The constructor with no arguments sets nothing: the elements hold whatever was in memory until Init
or Zero sets them.  The one taking a pointer copies the four numbers it points at, x first.  The one taking a vector
copies it.  The one taking an [`SVec3`] and a number copies the three elements and sets w to the number.  The one
taking four numbers sets the elements to them.

### [`SVec4::Init`]

Sets all four elements: from four numbers, or from another vector given by reference or by pointer.  It does what the
matching constructor does, for a vector that already exists.

### [`SVec4::Zero`]

Sets all four elements to 0.

### [`SVec4::Save`]

Writes x, y, z and then w to pcFileWriter, each as the bytes of an M in the machine's byte order
([`CFileWriter::WritePrimitive`]): 4 bytes each for a [`float32`], and for an `#!text int` as many as the build's is
wide, so a file with one of those is read back only by the same kind of build.  It goes on to the next element when
one fails.  [`DataIOInit`] gives the Save and Load of the [`float32`], [`float64`] and [`int32`] vectors to
[`gcDataTypesIO`], which is how a vector that is a field of a StandardLib object is saved.

- Returns: false if any element couldn't be written.

### [`SVec4::Load`]

Reads x, y, z and then w from pcFileReader, as Save wrote them ([`CFileReader::ReadPrimitive`]).  It goes on to the
next element when one fails.

- Returns: false if any element couldn't be read.

### [`SVec4::Add`]

Adds another vector's elements to this one's, as `+=` does but returning nothing.  The vector is given by reference or
by pointer.

### [`SVec4::Subtract`]

Takes another vector's elements away from this one's, as `-=` does but returning nothing.  The vector is given by
reference or by pointer.

### [`SVec4::SquareMagnitude`]

Returns the vector's length squared: the four elements each times itself, added, each element converted to N before it
is multiplied, and the sum made in N.  N is the wider type so that one square can't overflow: a [`float32`] vector's
squares are [`float64`]s, so (3e30, 4e30, 0, 0) has a length though its squares are past what a float32 holds.  The sum
can still pass N: for the [`int64`] vector N is [`int64`] itself, and four [`int16`]s of 32,767 squared and added don't
fit the [`int32`] they are added in.

### [`SVec4::Magnitude`]

Returns the vector's length: the square root of its elements' squares added up ([`SquareRoot`]).  The type of the answer
isn't M but [`SVecLength`]'s for M: a [`float64`] for a [`float64`] vector and a [`float32`] for every other, whole
number vectors among them, so (1, 1, 0, 0) is 1.414 long and an [`SInt16Vec4`]'s length always fits.  The squares are
added up in a type of its own as well, a [`float64`], or a [`float128`] for a [`float64`] vector, so they don't overflow
where SquareMagnitude's would.
