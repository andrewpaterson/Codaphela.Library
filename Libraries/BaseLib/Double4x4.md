## [`SDouble4x4`]

A 4x4 transform of float64s: its rows are the three axes and the position.  It is [`SFloat4x4`] over again in
[`float64`]: four [`SFloat64Vec4`]s, 16 numbers in 128 bytes, with no constructor, so a matrix is whatever was in its
memory until Init, Identity or a maker sets it.  Its array is [`CArrayDouble4x4`].

The conventions are [`SFloat4x4`]'s.  A point is a row with the matrix on its right, so row x is where the x axis
goes, rows y and z likewise, and row pos is where the origin goes; the fourth number of each row is 0 for the axes and
1 for pos in a transform.  Angles are in radians, and a positive angle turns x towards y, y towards z and z towards x.

The functions beside it in [`Double4x4.h`] are the same makers under its own name, each taking where to put its answer
first: [`Double4x4Identity`], [`Double4x4Translation`], [`Double4x4RotationX`], [`Double4x4RotationY`],
[`Double4x4RotationZ`], [`Double4x4RotationVector`] (about a unit axis), [`Double4x4Multiply`] (psLeft first, psRight
second; psOut may be either), [`Double4x4Inverse`], [`Double4x4LookAtRH`], [`Double4x4PerspectiveFovRH`] and
[`Double4x4Equals`] (the two matrices' bytes).  It has no quaternion functions and can't be taken apart into a scale,
a rotation and a position.

Nothing uses it, tests included.  It is what [`SFloat64Vec4`]'s transforms take ([`Float64Vec4TransformCoord`]); the
transforms of the [`float64`] vectors of two and three take an [`SFloat4x4`].  It is also a primitive type,
[`PT_M4x4float64`], named "Double4x4": [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under that name.

[`NAMED_CLASS`] writes three members, which have no sections of their own: StaticClassName and ClassName return
"SDouble4x4", and ClassSize returns 128.

### [`SDouble4x4::x`]

The first row: where the x axis goes, and a fourth number, 0 in a transform.

### [`SDouble4x4::y`]

The second row: where the y axis goes, and a fourth number, 0 in a transform.

### [`SDouble4x4::z`]

The third row: where the z axis goes, and a fourth number, 0 in a transform.

### [`SDouble4x4::pos`]

The fourth row: where the origin goes, which is the translation, and a fourth number, 1 in a transform.

### [`SDouble4x4::Init`]

Sets the matrix.  Init() sets the identity: 1 down the diagonal and 0 elsewhere.

Init(psX, psY, psZ, psPos) is meant to set the four rows from three axes and a position, and doesn't.  This is a bug,
the same as [`SFloat4x4::Init`]'s: each row's third number is set from the vector's y, not its z, so an x axis of (1,
2, 3) is stored as (1, 2, 2), and the position row's fourth number is set to 0 where a transform's is 1.  Nothing
calls it.

### [`SDouble4x4::Zero`]

Sets all 16 numbers to 0.

### [`SDouble4x4::Save`]

Writes the four rows to pcFileWriter, x first, each as its four [`float64`]s in the machine's byte order
([`SVec4::Save`]): 128 bytes.

- Returns: true if any of the four rows was written.  This is a bug: the rows' results are joined with or, so a write
  that fails after the first row still returns true.

### [`SDouble4x4::Load`]

Reads the four rows from pcFileReader in the order Save wrote them.

- Returns: true if any of the four rows was read.  This is a bug, the same as Save's: a file that ends part of the way
  through still returns true, with the rows it didn't reach not read.

### [`SDouble4x4::Fix`]

Rounds each of the 16 numbers to the nearest 1/65,536 ([`SFloat64Vec4::Fix`], [`BINARY_PRECISION`]).  Nothing calls
it.

### [`SDouble4x4::Identity`]

Sets the identity, by calling Init().

### [`SDouble4x4::Inverse`]

Works out the matrix that undoes this one: the adjoint (Adjoint) with every number divided by the determinant
(Determinant).  It builds the answer in a matrix of its own and copies it to psOut at the end, so psOut may be this
matrix.

It refuses when the determinant is within 0.00001 of zero: it returns false and writes neither psOut nor
pfDeterminant.  The limit is [`SMALL_NUMBER`], the one [`SFloat4x4::Inverse`] uses, though a [`float64`] could divide
by far less: a sound matrix that only scales by 0.01 has a determinant of 0.000001 and isn't inverted.

- `psOut`: where the inverse goes; untouched on false.
- `pfDeterminant`: where the determinant goes, or [`NULL`] if it isn't wanted; untouched on false.
- Returns: false if the determinant is too near zero.

### [`SDouble4x4::Adjoint`]

Sets psOut to the adjoint: the transpose of the matrix of cofactors, each a 3x3 determinant ([`det3x3`]).  psOut must
not be this matrix: it is written a number at a time.  Inverse is its only caller.

### [`SDouble4x4::Determinant`]

Returns the determinant of all 16 numbers, expanded along the first row.

### [`SDouble4x4::At`]

Returns the z row as a vector of three: a pointer to z's first three numbers, not a copy.  Nothing calls it.

### [`SDouble4x4::Up`]

Returns the y row as a vector of three: a pointer to y's first three numbers, not a copy.  Nothing calls it.

### [`SDouble4x4::Across`]

Returns the x row as a vector of three: a pointer to x's first three numbers, not a copy.  Nothing calls it.

### [`SDouble4x4::Pos`]

Returns the position row as a vector of three: a pointer to pos's first three numbers, not a copy.  Nothing calls it.

### [`SDouble4x4::Print`]

Appends the four rows to psz, each in square brackets with commas between its numbers ([`SFloat64Vec4::Print`]).  With
bOneLine the rows follow each other with nothing between and the numbers aren't padded.  Without it each row ends in a
new line and every number is right aligned in a column wide enough for the longest whole part in the matrix.

- `bOneLine`: one line with no padding, or four aligned lines.
- `iWholeNumbers`: not used.  It is overwritten before it is read, with 0 for one line and the widest whole part
  otherwise.
- `iDecimals`: how many digits follow the decimal point, 2 if it isn't given.

### [`SDouble4x4::Dump`]

Prints the matrix as four aligned lines: it makes a [`CChars`], fills it with Print and writes it with
[`CChars::Dump`].  It is for a debugger.
