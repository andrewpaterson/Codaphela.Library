## [`SVec2`]

Two numbers, x and y, of one type: what every vector of two is made from.  It is a template over M, the type of an
element, and N, a wider type that SquareMagnitude adds the squares in.  It holds nothing but its two elements and has
no virtual function, so a vector is its two numbers in memory, x first, and an array of vectors is an array of
numbers.

Each vector of two is a struct derived from it for one number type: [`SFloat32Vec2`], [`SFloat64Vec2`], [`SInt16Vec2`],
[`SInt32Vec2`], [`SInt64Vec2`], [`SIntVec2`], [`SSizeVec2`] and [`SUInt32Vec2`].  The struct takes the template's
constructors and its assignment with `using` and adds printing.  The functions that take two vectors and write a third
(a sum, a dot product, the smaller of each element) are beside each struct and aren't members.  What they work out is
the same for every type and is written once, in templates beside this one ([`Vec2Add`], [`Vec2Lerp`]), which each
function calls.  The one exception is the whole number vectors' Lerp, which calls [`LerpInteger`] for each element.
RasterLib also makes one straight from the template, of a number type of its own, with a typedef
([`SRasterSubpixelVec2`]).

The operators have no sections of their own, so they are described here:

- `=` copies the other vector's elements and returns this vector.
- `+=` and `-=` add another vector's elements to this one's, or take them away, and return this vector.  `+` and `-`
  between two vectors return the sum or the difference as a new vector.
- `*=` multiplies both elements by a number, and `*` returns that as a new vector.  A function beside the template
  takes the number first, so `2.0f * sVector` works as well.
- `/=` divides both elements by a number, and `/` returns that as a new vector.  A whole number vector's elements are
  each divided, the fraction cut off towards zero, and a divisor of 0 is a division by zero.  For a float vector they
  work out 1.0f over the number once and multiply the elements by it, so an answer can be a bit off a division's: 49.0
  over 49.0 came out as 0.99999999999999989.  A divisor of 0 then gives infinities, and not-a-number for an element
  that is 0.
- Unary `+` returns a copy and unary `-` a vector of the elements negated.  For an unsigned type that wraps round: an
  [`SUInt32Vec2`] of (1, 2) negated is (4294967295, 4294967294).
- `==` is true when both elements are exactly equal, and `!=` when any differs.

Every operator that makes a vector returns the template, not the struct.  The struct's `using` of the assignment lets
that be assigned to a struct.  But a struct can't be constructed from it (`SFloat32Vec2 sSum(sA + sB)` doesn't
compile), and a member the struct adds can't be called on it.

Maximise and Contains are for a vector used as a size, a width in x and a height in y.  [`SVec3`] and [`SVec4`] don't
have them.

Nothing here checks for overflow: a whole number element wraps as its type does.

### [`SVec2::x`]

The first element.  Contains and Maximise take it as a width.  It is declared through [`MSVC_ALIGN`], which aligns a
64 bit element to 8 bytes in a 32 bit g++ build as MSVC does, so a vector has the same layout in every build.

### [`SVec2::y`]

The second element, after x in memory.  Contains and Maximise take it as a height.

### [`SVec2::SVec2`]

Makes a vector.  The constructor with no arguments sets nothing: the elements hold whatever was in memory until Init
or Zero sets them.  The one taking a pointer copies the two numbers it points at, x first.  The one taking a vector
copies it.  The one taking two numbers sets the elements to them.

### [`SVec2::Init`]

Sets both elements: from two numbers, or from another vector given by reference or by pointer.  It does what the
matching constructor does, for a vector that already exists.

### [`SVec2::Zero`]

Sets both elements to 0.

### [`SVec2::Save`]

Writes x and then y to pcFileWriter, each as the bytes of an M in the machine's byte order
([`CFileWriter::WritePrimitive`]): 4 bytes each for a [`float32`], and for a [`size`] or an `#!text int` as many as
the build's is wide, so a file with one of those is read back only by the same kind of build.  It goes on to the next
element when one fails.  [`DataIOInit`] gives the Save and Load of the [`float32`], [`float64`] and [`int32`] vectors
to [`gcDataTypesIO`], which is how a vector that is a field of a StandardLib object is saved.

- Returns: false if any element couldn't be written.

### [`SVec2::Load`]

Reads x and then y from pcFileReader, as Save wrote them ([`CFileReader::ReadPrimitive`]).  It goes on to the next
element when one fails.

- Returns: false if any element couldn't be read.

### [`SVec2::Add`]

Adds another vector's elements to this one's, as `+=` does but returning nothing.  The vector is given by reference or
by pointer.

### [`SVec2::Subtract`]

Takes another vector's elements away from this one's, as `-=` does but returning nothing.  The vector is given by
reference or by pointer.

### [`SVec2::SquareMagnitude`]

Returns the vector's length squared: x times x plus y times y, each element converted to N before it is multiplied,
and the sum made in N.  N is the wider type so that one square can't overflow: a [`float32`] vector's squares are
[`float64`]s, so (3e30, 4e30) has a length though its squares are past what a float32 holds.  The sum can still pass
N.  For an [`SInt64Vec2`] N is [`int64`] itself, and two elements of 3,037,000,500 came out as 290,948,384.

### [`SVec2::Magnitude`]

Returns the vector's length: the square root of its elements' squares added up ([`SquareRoot`]).  The type of the
answer isn't M but [`SVecLength`]'s for M: a [`float64`] for a [`float64`] vector and a [`float32`] for every other,
whole number vectors among them, so (1, 1) is 1.414 long and an [`SInt16Vec2`]'s length always fits.  The squares are
added up in a type of its own as well, a [`float64`], or a [`float128`] for a [`float64`] vector, so they don't
overflow where SquareMagnitude's would.

### [`SVec2::Maximise`]

Raises each element to the other vector's where the other's is larger, so that this vector ends as the larger of the
two in each element.  The other is given by reference, by pointer or as two numbers; the first two call the third.
SupportLib's tile map generator and WindowLib's fill container find the largest of several sizes with it.  The
functions beside the structs that do this for two vectors are spelled with a z ([`Int32Vec2Maximize`]).

### [`SVec2::Contains`]

Whether the point (x, y) is inside this vector taken as a size: x is at least 0 and less than this vector's x, and y is
at least 0 and less than this vector's y.  For an unsigned vector the test against 0 is always true.  SupportLib's tile
grid string source tests a cell against its size with it.
