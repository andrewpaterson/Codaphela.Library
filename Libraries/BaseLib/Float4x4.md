## [`SFloat4x4`]

A 4x4 transform of float32s: its rows are the three axes and the position.  It is four [`SFloat32Vec4`]s and nothing
else, 16 [`float32`]s in 64 bytes, with no constructor: a matrix is whatever was in its memory until Init, Identity or
one of the makers below sets it.  Its array is [`CArrayFloat4x4`].

A point is a row with the matrix on its right: the point times the matrix is the point moved
([`Float32Vec3TransformCoord`]).  So row x is where the x axis goes, rows y and z likewise, and row pos is where the
origin goes.  The fourth number of each row, w, is 0 for the axes and 1 for pos in every transform that moves, turns
and scales; only a projection has others.  Angles are in radians, and a positive angle turns x towards y, y towards z
and z towards x.

The struct's own functions set, invert, save and print a matrix.  The rest is functions beside it in [`Float4x4.h`],
each of which takes where to put its answer first:

- [`Float4x4Identity`], [`Float4x4Translation`], [`Float4x4RotationX`], [`Float4x4RotationY`], [`Float4x4RotationZ`]
  and [`Float4x4RotationVector`] set all 16 numbers to a transform that changes nothing, moves, or turns about an
  axis.  [`Float4x4RotationVector`] turns about any axis through the origin, which must be a unit vector: one of
  length 2 gives a matrix that scales as well.  There is no maker for a scale; a caller multiplies the rows
  (`sMatrix.x *= 2.0f`).
- [`Float4x4Multiply`] makes the matrix that moves a point by psLeft first and psRight second.  It works the answer
  out in a matrix of its own, so psOut may be psLeft or psRight.
- [`Float4x4Inverse`] calls Inverse on psIn.
- [`Float4x4LookAtRH`] makes a view from an eye, a point looked at and an up direction, in right-handed axes: through
  it the point looked at is on the negative z axis.  With the eye at the point looked at its three axis rows come out
  all zeros.  [`Float4x4PerspectiveFovRH`] makes a perspective projection from the angle of view from top to bottom,
  the width over the height and the near and far distances; a point put through it as an [`SFloat32Vec4`] and divided
  by its w has a z of 0 at the near distance and 1 at the far.  Nothing calls either.
- [`Float4x4Equals`] compares the two matrices' bytes, so 0 and -0 differ.
- [`Float4x4RotationQuaternion`] makes the matrix of a rotation held as a unit [`SQuaternion`], and
  [`QuaternionRotationMatrix`] the quaternion of a matrix whose x, y and z rows are units at right angles.
- [`Float4x4Decompose`] splits a matrix into a scale along each axis, a rotation and a position, and
  [`Float4x4Compose`] puts them back together.  Each row is made at right angles to those before it, so a shear is
  lost.  A mirrored matrix comes out with a negative z scale, so that its rotation is still a rotation, and a row of
  no length is taken as lying along its own axis with a scale of 0.

Who uses it: SupportLib's scenes keep one for each connection's local and world transform ([`CConnection`]) and its
animation blends two by taking them apart ([`CConnectionAnimation::GetMatrix`]); [`CShapeTransform`] keeps a matrix
and its inverse; [`SFloat32Bounds::AddTransformed`] moves a box by one.

It is a primitive type, [`PT_M4x4float32`], named "Float4x4": [`DataIOInit`] adds its Save and Load to
[`gcDataTypesIO`] under that name, and StandardLib saves and loads a matrix that is a field of an object through them
(a field declared with [`U_4x4Float32`]).

[`NAMED_CLASS`] writes three members, which have no sections of their own: StaticClassName and ClassName return
"SFloat4x4", and ClassSize returns 64.  Nothing calls them on a matrix.

### [`SFloat4x4::x`]

The first row: where the x axis goes, and a fourth number, 0 in a transform.

### [`SFloat4x4::y`]

The second row: where the y axis goes, and a fourth number, 0 in a transform.

### [`SFloat4x4::z`]

The third row: where the z axis goes, and a fourth number, 0 in a transform.

### [`SFloat4x4::pos`]

The fourth row: where the origin goes, which is the translation, and a fourth number, 1 in a transform.

### [`SFloat4x4::Init`]

Sets the matrix.  Init() sets the identity: 1 down the diagonal and 0 elsewhere.

Init(psX, psY, psZ, psPos) is meant to set the four rows from three axes and a position, and doesn't.  This is a bug:
each row's third number is set from the vector's y, not its z, so an x axis of (1, 2, 3) is stored as (1, 2, 2).  It
also sets the position row's fourth number to 0, where every other maker sets 1, so the result moves no point even
with the z put right.  Nothing calls it.

### [`SFloat4x4::Zero`]

Sets all 16 numbers to 0.

### [`SFloat4x4::Save`]

Writes the four rows to pcFileWriter, x first, each as its four [`float32`]s in the machine's byte order
([`SVec4::Save`]): 64 bytes.

- Returns: true if any of the four rows was written.  This is a bug: the rows' results are joined with or, so a write
  that fails after the first row still returns true.  It is false only when all four fail.

### [`SFloat4x4::Load`]

Reads the four rows from pcFileReader in the order Save wrote them.

- Returns: true if any of the four rows was read.  This is a bug, the same as Save's: a file that ends after two rows
  returns true, with z and pos not read.

### [`SFloat4x4::Fix`]

Rounds each of the 16 numbers to the nearest 1/65,536 ([`SFloat32Vec4::Fix`], [`BINARY_PRECISION`]), so that matrices
that differ only in their last bits become the same.  Nothing calls it.

### [`SFloat4x4::Identity`]

Sets the identity, by calling Init().

### [`SFloat4x4::Inverse`]

Works out the matrix that undoes this one: the adjoint (Adjoint) with every number divided by the determinant
(Determinant).  It builds the answer in a matrix of its own and copies it to psOut at the end, so psOut may be this
matrix.

It refuses when the determinant is within 0.00001 of zero ([`SMALL_NUMBER`]): it returns false and writes neither
psOut nor pfDeterminant.  That limit is a plain number, not a share of the matrix's size, so a sound matrix that only
scales by 0.01 has a determinant of 0.000001 and isn't inverted.  SupportLib's scene picking scales a world matrix up
by its largest number before inverting it for that reason ([`SupportLib/ScenePick.cpp`]).

- `psOut`: where the inverse goes; untouched on false.
- `pfDeterminant`: where the determinant goes, or [`NULL`] if it isn't wanted; untouched on false.
- Returns: false if the determinant is too near zero to divide by.

### [`SFloat4x4::Adjoint`]

Sets psOut to the adjoint: the transpose of the matrix of cofactors, each a 3x3 determinant ([`det3x3`]) worked out in
[`float64`] and stored as a [`float32`].  This matrix times its adjoint is the determinant down the diagonal.  psOut
must not be this matrix: it is written a number at a time.  Inverse is its only caller.

### [`SFloat4x4::Determinant`]

Returns the determinant of all 16 numbers, expanded along the first row in [`float64`] and returned as a [`float32`].
For a transform it is the volume a unit cube comes out as, negative if the transform mirrors;
[`CScenePickMesh::PickSkinned`] gives up on a bone whose matrix has a negative one.

### [`SFloat4x4::At`]

Returns the z row as a vector of three: a pointer to z's first three numbers, not a copy.  The name is a camera's, for
the direction it looks along.  Nothing calls it.

### [`SFloat4x4::Up`]

Returns the y row as a vector of three: a pointer to y's first three numbers, not a copy.  Nothing calls it.

### [`SFloat4x4::Across`]

Returns the x row as a vector of three: a pointer to x's first three numbers, not a copy.  Nothing calls it.

### [`SFloat4x4::Pos`]

Returns the position row as a vector of three: a pointer to pos's first three numbers, not a copy.  Nothing calls it.

### [`SFloat4x4::Print`]

Appends the four rows to psz, each as `[1.00,0.00,0.00,0.00]` ([`SFloat32Vec4::Print`]).  With bOneLine the rows
follow each other with nothing between and the numbers aren't padded.  Without it each row ends in a new line and
every number is right aligned in a column wide enough for the longest whole part in the matrix; a minus sign isn't
counted, so a negative number with the longest whole part overruns its column by one.

The numbers are written by the number system: before [`NumberInit`] has been called they come out empty.

- `bOneLine`: one line with no padding, or four aligned lines.
- `iWholeNumbers`: not used.  It is overwritten before it is read, with 0 for one line and the widest whole part
  otherwise.
- `iDecimals`: how many digits follow the decimal point, 2 if it isn't given.

### [`SFloat4x4::Dump`]

Prints the matrix as four aligned lines: it makes a [`CChars`], fills it with Print and writes it with
[`CChars::Dump`].  It is for a debugger.
