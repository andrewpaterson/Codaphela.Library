## [`SVec3`]

Three numbers, x, y and z, of one type: what every vector of three is made from.  It is a template over M, the type of
an element, and N, a wider type that SquareMagnitude adds the squares in.  It holds nothing but its three elements and
has no virtual function, so a vector is its three numbers in memory, x first, and an array of vectors is an array of
numbers.

Each vector of three is a struct derived from it for one number type: [`SFloat32Vec3`], [`SFloat64Vec3`],
[`SInt16Vec3`], [`SInt32Vec3`], [`SInt64Vec3`] and [`SIntVec3`].  The struct takes the template's constructors and its
assignment with `using` and adds printing.  The functions that take two vectors and write a third (a sum, a dot product,
the smaller of each element) are beside each struct and aren't members.  What they work out is the same for every type
and is written once, in templates beside this one ([`Vec3Add`], [`Vec3Lerp`]), which each function calls.  The one
exception is the whole number vectors' Lerp, which calls [`LerpInteger`] for each element.  RasterLib also makes two
straight from the template, of number types of its own, with typedefs ([`SRasterAxisVec3`], [`SRasterUnitVec3`]).

The operators have no sections of their own, so they are described here:

- `=` copies the other vector's elements and returns this vector.
- `+=` and `-=` add another vector's elements to this one's, or take them away, and return this vector.  `+` and `-`
  between two vectors return the sum or the difference as a new vector.
- `*=` multiplies all three elements by a number, and `*` returns that as a new vector.  A function beside the
  template takes the number first, so `2.0f * sVector` works as well.
- `/=` divides all three elements by a number, and `/` returns that as a new vector.  A whole number vector's elements
  are each divided, the fraction cut off towards zero, and a divisor of 0 is a division by zero.  For a float vector
  they work out 1.0f over the number once and multiply the elements by it, so an answer can be a bit off a division's:
  49.0 over 49.0 came out as 0.99999999999999989.  A divisor of 0 then gives infinities, and not-a-number for an
  element that is 0.
- Unary `+` returns a copy and unary `-` a vector of the elements negated.  For an unsigned type that would wrap round,
  but no vector of three here is unsigned.
- `==` is true when all three elements are exactly equal, and `!=` when any differs.

Every operator that makes a vector returns the template, not the struct.  The struct's `using` of the assignment lets
that be assigned to a struct.  But a struct can't be constructed from it (`SFloat32Vec3 sSum(sA + sB)` doesn't
compile), and a member the struct adds can't be called on it.

Nothing here checks for overflow: a whole number element wraps as its type does.

### [`SVec3::x`]

The first element.  It is declared through [`MSVC_ALIGN`], which aligns a 64 bit element to 8 bytes in a 32 bit g++
build as MSVC does, so a vector has the same layout in every build.

### [`SVec3::y`]

The second element, after x in memory.

### [`SVec3::z`]

The third element, after y in memory.

### [`SVec3::SVec3`]

Makes a vector.  The constructor with no arguments sets nothing: the elements hold whatever was in memory until Init
or Zero sets them.  The one taking a pointer copies the three numbers it points at, x first.  The one taking a vector
copies it.  The one taking three numbers sets the elements to them.

### [`SVec3::Init`]

Sets all three elements: from three numbers, or from another vector given by reference or by pointer.  It does what
the matching constructor does, for a vector that already exists.

### [`SVec3::Zero`]

Sets all three elements to 0.

### [`SVec3::Save`]

Writes x, y and then z to pcFileWriter, each as the bytes of an M in the machine's byte order
([`CFileWriter::WritePrimitive`]): 4 bytes each for a [`float32`], and for an `#!text int` as many as the build's is
wide, so a file with one of those is read back only by the same kind of build.  It goes on to the next element when
one fails.  [`DataIOInit`] gives the Save and Load of the [`float32`], [`float64`] and [`int32`] vectors to
[`gcDataTypesIO`], which is how a vector that is a field of a StandardLib object is saved.

- Returns: false if any element couldn't be written.

### [`SVec3::Load`]

Reads x, y and then z from pcFileReader, as Save wrote them ([`CFileReader::ReadPrimitive`]).  It goes on to the next
element when one fails.

- Returns: false if any element couldn't be read.

### [`SVec3::Add`]

Adds another vector's elements to this one's, as `+=` does but returning nothing.  The vector is given by reference or
by pointer.

### [`SVec3::Subtract`]

Takes another vector's elements away from this one's, as `-=` does but returning nothing.  The vector is given by
reference or by pointer.

### [`SVec3::SquareMagnitude`]

Returns the vector's length squared: x times x plus y times y plus z times z, each element converted to N before it is
multiplied, and the sum made in N.  N is the wider type so that one square can't overflow: a [`float32`] vector's
squares are [`float64`]s, so (3e30, 4e30, 0) has a length though its squares are past what a float32 holds.  The sum can
still pass N: for the [`int64`] vector N is [`int64`] itself, and three [`int16`]s of 32,767 squared and added don't fit
the [`int32`] they are added in.

### [`SVec3::Magnitude`]

Returns the vector's length: the square root of its elements' squares added up ([`SquareRoot`]).  The type of the answer
isn't M but [`SVecLength`]'s for M: a [`float64`] for a [`float64`] vector and a [`float32`] for every other, whole
number vectors among them, so (1, 1, 0) is 1.414 long and an [`SInt16Vec3`]'s length always fits.  The squares are added
up in a type of its own as well, a [`float64`], or a [`float128`] for a [`float64`] vector, so they don't overflow where
SquareMagnitude's would.
