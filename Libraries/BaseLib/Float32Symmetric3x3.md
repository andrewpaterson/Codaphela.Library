## [`SFloat32Symmetric3x3`]

A 3x3 matrix equal to its transpose, held as its six numbers.  They are the three on the diagonal and the three above
it; the three below are the same numbers and aren't kept.  It is a value of six [`float32`]s with no constructor, and
it can't be saved.

It is for sums of squares.  A least squares fit of a point to planes has a matrix A with a row for each plane, and
solves with A'A, which is symmetric: Init() starts it at zero, AddOuter adds a row's share, and PseudoInverseMultiply
solves it for a right hand side as far as it can be solved.  ProceduralLib fits a vertex of a surface to the planes
that cross its cell this way ([`SIsosurfaceFit`], which keeps one as its A'A): the planes often leave a direction
undecided, a flat face or a straight edge, and the cut-off keeps the answer from running off along it.

Eigen is the solver underneath: cyclic Jacobi, which turns the matrix a pair of axes at a time until what is off the
diagonal is nothing beside what is on it.  [`FLOAT32_SYMMETRIC_3X3_SWEEPS`], 16, is the most sweeps it makes; the
header says a 3x3 needs four or five to reach [`float32`]'s precision.

### [`SFloat32Symmetric3x3::xx`]

The first number of the diagonal: row x, column x.

### [`SFloat32Symmetric3x3::xy`]

The number at row x, column y, which is also the one at row y, column x.

### [`SFloat32Symmetric3x3::xz`]

The number at row x, column z, which is also the one at row z, column x.

### [`SFloat32Symmetric3x3::yy`]

The second number of the diagonal: row y, column y.

### [`SFloat32Symmetric3x3::yz`]

The number at row y, column z, which is also the one at row z, column y.

### [`SFloat32Symmetric3x3::zz`]

The third number of the diagonal: row z, column z.

### [`SFloat32Symmetric3x3::Init`]

Sets the six numbers: Init() to zero, Init(fXX, fXY, fXZ, fYY, fYZ, fZZ) to those given.

### [`SFloat32Symmetric3x3::AddOuter`]

Adds the vector times itself to the matrix: xx grows by x times x, xy by x times y, and so on for all six.  That is
what A'A grows by when A gets the vector as another row.  [`SIsosurfaceFit::Add`] adds a plane's normal, scaled by the
root of its weight, this way.

### [`SFloat32Symmetric3x3::Multiply`]

Sets psDest to the matrix times psVector.  It copies the vector's three numbers first, so psDest may be psVector.

### [`SFloat32Symmetric3x3::Eigen`]

Works out the matrix's three eigenvalues and their eigenvectors, and leaves the matrix itself unchanged.  The values
come out largest first, by their signed value, so a negative one is last however large.  The vectors are units at
right angles to each other, each in the place of its value.

It copies the matrix into a full 3x3 and makes up to 16 sweeps.  A sweep first compares the squares off the diagonal
with those on it, and stops when the first are under 1e-14 of the second.  Otherwise it takes the pairs of axes (x,
y), (x, z) and (y, z) in turn and, for each whose number isn't already zero, turns the matrix in that pair's plane by
the angle that makes the number zero, 45 degrees at most.  The turns multiplied together are the eigenvectors, and
what is left on the diagonal the eigenvalues.  A matrix of all zeros stops at once, with values of 0 and the three
axes as its vectors.

- `pafValues`: an array of three, for the eigenvalues.
- `pasVectors`: an array of three, for the eigenvectors.

### [`SFloat32Symmetric3x3::PseudoInverseMultiply`]

Sets psDest to the pseudo inverse of the matrix times psVector: the solution of matrix times psDest equals psVector,
as far as the matrix decides one.  It calls Eigen, and for each eigenvector adds the vector times (its dot with
psVector, divided by its eigenvalue).  An eigenvector whose value is 0, or whose value's size is under fCutOff times
the largest value's size, is left out, so nothing is added along a direction the matrix says nothing about.  A matrix
of all zeros gives a psDest of zero.

A cut-off of 0 leaves out only an eigenvalue of exactly 0.  One that should be 0 may come out of Eigen as a very small
number instead, so a caller whose matrix may have one passes a cut-off: [`SIsosurfaceFit::Solve`] passes
[`ISOSURFACE_FIT_CUT_OFF`].

- `psDest`: where the answer goes.  It is zeroed before psVector is read, so it must not be psVector.
- `fCutOff`: the share of the largest eigenvalue's size below which an eigenvalue counts as zero.
