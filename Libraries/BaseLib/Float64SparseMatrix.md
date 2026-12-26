## [`CFloat64SparseMatrix`]

A matrix most of whose numbers are zero, held as its entries.  An entry is a row, a column and a value, kept in
three arrays side by side and added in any order.  Two entries at one place add.  Multiplying a vector by the
matrix or by its transpose looks at each entry once, so it costs the entries, not rows times columns.

It is for linear least squares problems too big to solve as a full matrix: SupportLib's mesh unwrapping solves for
a chart's UVs this way.  The numbers are [`float64`] throughout, as a big system's sums lose a float32's precision.

The header's functions solve with one:

- [`Float64SparseSolve`] solves A x = b for a square, symmetric, positive definite A by conjugate gradients.
- [`Float64SparseLeastSquares`] finds the x for which |A x - b| is least, for any A whose columns are independent,
  by conjugate gradients on the normal equations A'A x = A'b without making A'A (CGLS).
- [`Float64SparseLeastSquaresDirect`] finds the same x directly, by making A'A and factoring it; a
  [`CFloat64SparseLeastSquares`] is that kept for many right hand sides.
- [`Float64SparseColumnOrder`] numbers the columns so that columns sharing a row are near each other (reverse
  Cuthill-McKee), which keeps the factored matrix's envelope narrow.

The two conjugate gradient solvers take a first guess in pafX (zeros will do) and leave the answer there.  They
stop when the residual is no more than fTolerance of what it would be at x = 0, or after iMaxIterations, and
return how many iterations they made, or -1 if they didn't get there, the matrix wasn't as they need it, or there was no
memory to work in.
Float64SparseSolve refuses one that isn't square before it starts, and stops at one that turns out not to be positive
definite.  It doesn't check that the matrix is symmetric.

Nothing checks an entry's row or column against the matrix's size: Multiply writes outside its vector for one
that is out of range.  Entries can't be changed or taken out, only added.

### [`CFloat64SparseMatrix::maiRows`]

Each entry's row.

### [`CFloat64SparseMatrix::maiColumns`]

Each entry's column.

### [`CFloat64SparseMatrix::mafValues`]

Each entry's value.  The three arrays are the same length, and an entry is the same index in each.

### [`CFloat64SparseMatrix::miNumRows`]

How many rows the matrix has.  Init sets it; the entries aren't checked against it.

### [`CFloat64SparseMatrix::miNumColumns`]

How many columns the matrix has.

### [`CFloat64SparseMatrix::Init`]

Initialises a matrix of the size given with no entries: every number in it is zero.

### [`CFloat64SparseMatrix::Kill`]

Frees the entries.

### [`CFloat64SparseMatrix::Add`]

Appends an entry.  One at a place that has an entry already isn't joined to it: both are kept, and they add when
the matrix is used.  A value of zero is kept as an entry too.

- Returns: false if there is no memory for the entry, which isn't added.  The matrix is then not the one that was
  meant, so it mustn't be solved with.

### [`CFloat64SparseMatrix::NumRows`]

Returns how many rows the matrix has.

### [`CFloat64SparseMatrix::NumColumns`]

Returns how many columns the matrix has.

### [`CFloat64SparseMatrix::NumEntries`]

Returns how many entries were added, which is no fewer than the places that aren't zero.

### [`CFloat64SparseMatrix::Get`]

Returns the number at iRow, iColumn: the sum of the entries there, zero if there are none.  It looks at every
entry, so it is for tests, not for work.

### [`CFloat64SparseMatrix::Multiply`]

Multiplies a vector by the matrix: pafDest = A x.

- `pafDest`: gets the product, NumRows numbers; it must not be pafVector.
- `pafVector`: x, NumColumns numbers.

### [`CFloat64SparseMatrix::MultiplyTranspose`]

Multiplies a vector by the matrix's transpose: pafDest = A' x.

- `pafDest`: gets the product, NumColumns numbers; it must not be pafVector.
- `pafVector`: x, NumRows numbers.

## [`CFloat64SparseLeastSquares`]

A least squares problem factored once, to solve for many right sides.  It finds the x for which |A x - b| is
least, as [`Float64SparseLeastSquaresDirect`] does, but keeps the factored matrix so that each further b costs
only a solve.  A is kept, by pointer: it mustn't change or be killed before this is.  SupportLib's rigid
unwrapping factors once this way and solves for each axis.

Init makes the normal equations' matrix A'A as a [`CFloat64SkylineMatrix`], with the unknowns numbered by
[`Float64SparseColumnOrder`] so that its envelope is narrow, and Cholesky factors it.  The answer is exact but
for rounding, in about the unknowns times the envelope's width squared.  That beats conjugate gradients where the
system is a mesh's, which needs about as many iterations as there are unknowns.

### [`CFloat64SparseLeastSquares::mpcA`]

The matrix A, the caller's.  Solve multiplies by its transpose.

### [`CFloat64SparseLeastSquares::maiPlaces`]

Each column's place in the factored order: unknown i is row and column maiPlaces[i] of mcNormal.

### [`CFloat64SparseLeastSquares::mcNormal`]

A'A in the factored order; after Init, its Cholesky factor.

### [`CFloat64SparseLeastSquares::mafRight`]

Solve's working vector, one number for each unknown: the right hand side A'b in the factored order, then the
answer in that order.  Because it is the object's, two threads can't Solve with one object at once.

### [`CFloat64SparseLeastSquares::mbFactored`]

Whether Init made the matrix and factored it, which is what Init returns.  Nothing reads it: Solve doesn't check it.

### [`CFloat64SparseLeastSquares::Init`]

Builds and factors the normal equations for pcA.  It numbers the columns ([`Float64SparseColumnOrder`]), works out the
first column of each row of A'A, adds the products of each row of A into A'A, and factors.  The first column of a row
of A'A is the least place, in that numbering, that shares a row of A with it.  When it returns false Kill is still
owed; Solve must not be called.

- `pcA`: the matrix; kept, not copied.
- Returns: false if A's columns aren't independent, which shows as A'A not being positive definite, or there is no
  memory for it.

### [`CFloat64SparseLeastSquares::Kill`]

Frees the working vector, the factored matrix and the places.  A is the caller's and is left alone.

### [`CFloat64SparseLeastSquares::Solve`]

Solves for one right hand side: it works out A'b, puts it in the factored order, solves with the factor
([`CFloat64SkylineMatrix::Solve`]) and puts the answer back in A's column order.  It doesn't check that Init
succeeded.

- `pafX`: gets the answer, one number for each of A's columns.
- `pafB`: the right hand side, one number for each of A's rows.
