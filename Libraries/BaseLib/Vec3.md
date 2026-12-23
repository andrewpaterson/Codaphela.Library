## [`SVec3`]

Three numbers, x, y and z, of one type: what every vector of three is made from.  It is a template over M, the type of
an element, and N, a wider type that SquareMagnitude adds the squares in.  It holds nothing but its three elements and
has no virtual function, so a vector is its three numbers in memory, x first, and an array of vectors is an array of
numbers.

Each vector of three is a struct derived from it for one number type: [`SFloat32Vec3`], [`SFloat64Vec3`],
[`SInt16Vec3`], [`SInt32Vec3`], [`SInt64Vec3`] and [`SIntVec3`].  The struct takes the template's constructors and its
assignment with `using` and adds printing.  The functions that take two vectors and write a third (a sum, a dot
product, the smaller of each element) are beside each struct and aren't members.  RasterLib also makes two straight
from the template, of number types of its own, with typedefs ([`SRasterAxisVec3`], [`SRasterUnitVec3`]).

The operators have no sections of their own, so they are described here:

- `=` copies the other vector's elements and returns this vector.
- `+=` and `-=` add another vector's elements to this one's, or take them away, and return this vector.  `+` and `-`
  between two vectors return the sum or the difference as a new vector.
- `*=` multiplies all three elements by a number, and `*` returns that as a new vector.  A function beside the
  template takes the number first, for `2.0f * sVector`.  This is a bug: it names SVec3 without its template
  arguments, so with g++ a call of it doesn't compile (the arguments can't be worked out), though [`SVec2`]'s does.
  The vector times the number works.
- `/=` and `/` don't divide.  They work out 1.0f over the number once, as an M, and multiply all three elements by it.
  For a float vector a divisor of 0 gives infinities, and not-a-number for an element that is 0, and an answer can be
  a bit off a division's: 49.0 over 49.0 came out as 0.99999999999999989.  For a whole number vector this is a bug: 1
  over the number is 0 as a whole number, so every element comes out as 0, whatever it is divided by but 1 and -1.  An
  [`SInt32Vec2`] of (10, 20) over 2 is (0, 0).  A whole number vector over 0 converts an infinity to a whole number,
  which C++ leaves undefined.
- Unary `+` returns a copy and unary `-` a vector of the elements negated.  For an unsigned type that wraps round: an
  [`SUInt32Vec2`] of (1, 2) negated is (4294967295, 4294967294).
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
squares are [`float64`]s, so (3e30, 4e30) has a length though its squares are past what a float32 holds.  The sum can
still pass N: for the [`int64`] vector N is [`int64`] itself, and three [`int16`]s of 32,767 squared and added don't
fit the [`int32`] they are added in.

### [`SVec3::Magnitude`]

Returns the vector's length: the square root of SquareMagnitude, taken in N ([`SquareRoot`]) and converted to M.  For
a whole number vector the root is rounded down, so (1, 1) is 1 long and (2, 2) is 2, and a SquareMagnitude that
overflowed to a negative number gives -1.  The length can be longer than M holds, and then wraps: an [`int16`] vector
whose elements are all 30,000 is longer than 32,767.
