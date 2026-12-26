## [`CFloat64SkylineMatrix`]

A symmetric matrix held as its lower triangle's envelope, for Cholesky.  The envelope (the skyline) is each row
from its first column that may not be zero to the diagonal; the rows are kept end to end in one array of
[`float64`]s.  The upper triangle is the lower one mirrored, so it isn't kept.

It is kept this way because Cholesky factoring (A = L L') fills nothing outside the envelope: L fits where A was,
and Factor works in place.  A matrix whose entries keep near its diagonal, because its unknowns were numbered so
(as reverse Cuthill-McKee does, [`Float64SparseColumnOrder`]), factors in about its size times its envelope's
width squared, and then solves exactly but for rounding.

How it is driven: Init with every row's first column, which fixes the envelope; Add the entries of the lower
triangle; Factor once; Solve for each right hand side; Kill.  [`CFloat64SparseLeastSquares`] drives one so, for
the normal equations of a least squares problem.

Nothing checks a row or a column.  An entry added outside the envelope, or above the diagonal, is added to
another row's entry or to memory outside the values.  After Factor the values are L's: Add and Get then act on
the factor, not on the matrix that was built.

### [`CFloat64SkylineMatrix::maiFirsts`]

Each row's first column: the envelope's left edge.  Init copies it from its caller's array.

### [`CFloat64SkylineMatrix::mauiStarts`]

Where each row's first value is in mafValues, with one more number after the last row's: the count of values.
Init works it out from the firsts.

### [`CFloat64SkylineMatrix::mafValues`]

The values: each row from its first column to its diagonal, the rows end to end.  Init sets them to zero; Add adds
to them; Factor replaces them with L's.

### [`CFloat64SkylineMatrix::miSize`]

The matrix's size: how many rows, and so how many columns.

### [`CFloat64SkylineMatrix::Init`]

Initialises a matrix of iSize rows with the envelope given, every value zero.

- `paiFirsts`: iSize numbers, each row's first column that may not be zero, no more than the row's own number.
  They are copied.
- `iSize`: the rows, which is also the columns.
- Returns: false if there is no memory for it.  Kill is still owed, and nothing else may be called.

### [`CFloat64SkylineMatrix::Kill`]

Frees the three arrays.

### [`CFloat64SkylineMatrix::Add`]

Adds fValue to the entry at iRow, iColumn; entries start at zero, so the first Add sets one.  The place must be
in the lower triangle (iColumn no more than iRow) and in the envelope (iColumn no less than the row's first).
Neither is checked.

### [`CFloat64SkylineMatrix::Get`]

Returns the entry at iRow, iColumn.  Either triangle may be asked: a place above the diagonal is answered from its
mirror below.  A place outside the envelope is zero.

### [`CFloat64SkylineMatrix::Factor`]

Factors the matrix into L, where A = L L', in place: the values become L's, row by row.  It stops at the first
row whose diagonal comes out zero, less or a NaN, leaving the rows before it factored, that row factored but for its
diagonal, and the rows after it untouched.

- Returns: false if the matrix isn't positive definite; it is then neither A nor L.

### [`CFloat64SkylineMatrix::Solve`]

Solves L L' x = b for x, once Factor has returned true: forward through L, then back through its transpose.
Nothing checks that the matrix was factored.

- `pafX`: gets the answer, miSize numbers.  It can be pafB, which is then overwritten.
- `pafB`: the right hand side, miSize numbers.

### [`CFloat64SkylineMatrix::Row`]

Returns a pointer to index a row's values by column: Row(iRow)[iColumn] is the entry.  The pointer is set back
by the row's first column, so it points before the row's own values, and is valid only from the row's first column
to its diagonal.
