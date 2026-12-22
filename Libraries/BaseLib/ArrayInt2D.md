## [`CArrayInt2D`]

A grid of ints, row after row in one array; rows and columns can be inserted.  The cell at column x and row y is
element `x + y * width` of a [`CArrayInt`].  Inserting or removing a row moves the rows after it once; inserting or
removing a column moves the array's tail once for every row, from the last row up.  It was meant to become a
`#!text CArrayTemplate2D<int>`, which hasn't been written.

Only its test uses it.  Its interface reads and writes cells as uint while the array keeps ints, so a value is
converted each way.  New cells aren't cleared: each holds what [`CArrayTemplateBase::InsertNumAt`] leaves there,
the value that was moved out of it or memory never written.

Positions aren't checked except by SafeGet and SafeSet.  A grid with a width and no height, or a height and no
width, holds nothing; its array gets cells only once both are set (SetSize).

### [`CArrayInt2D::mcArray`]

The cells, row after row: width times height ints.

### [`CArrayInt2D::miWidth`]

How many columns the grid has.

### [`CArrayInt2D::miHeight`]

How many rows the grid has.

### [`CArrayInt2D::Init`]

Initialises the grid empty: no columns and no rows.

### [`CArrayInt2D::Kill`]

Frees the cells.

### [`CArrayInt2D::AddColumn`]

Inserts a column before the last one, not after it: it calls InsertColumns at width - 1.  The new column holds the
last column's values, as [`CArrayTemplateBase::InsertNumAt`] leaves them, and the last column moves to the new
end, so the grid reads as though the last column had been copied.  In a grid with rows and no columns it inserts
nothing but still counts a column, and the array is then too small.

- Returns: the width before; the index of the column that moved, not of the new one.

### [`CArrayInt2D::AddRow`]

Inserts a row before the last one, not after it: it calls InsertRows at height - 1.  As with AddColumn the new row
holds the last row's values.  In a grid with columns and no rows it inserts nothing but still counts a row.

- Returns: the height before.

### [`CArrayInt2D::InsertColumn`]

Inserts a column before column iColumn (InsertColumns).

### [`CArrayInt2D::InsertRow`]

Inserts a row before row iRow (InsertRows).

### [`CArrayInt2D::InsertColumns`]

Inserts iCount columns before column iColumn, into each row from the last up, and adds them to the width.  iColumn
equal to the width adds them at the right.

### [`CArrayInt2D::InsertRows`]

Inserts iCount rows before row iRow, and adds them to the height.  iRow equal to the height adds them at the
bottom.

### [`CArrayInt2D::RemoveColumn`]

Removes column iColumn (RemoveColumns).

### [`CArrayInt2D::RemoveRow`]

Removes row iRow (RemoveRows).

### [`CArrayInt2D::RemoveColumns`]

Removes iCount columns from column iColumn, from each row from the last up, and takes them off the width.  The
columns must be in the grid.

### [`CArrayInt2D::RemoveRows`]

Removes iCount rows from row iRow, keeping the others' order, and takes them off the height.  The rows must be in
the grid.

### [`CArrayInt2D::SetColumns`]

Sets the width, adding columns at the right or removing them from there.  With no rows it only sets the width.

### [`CArrayInt2D::SetRows`]

Sets the height, adding rows at the bottom or removing them from there.  With no columns it only sets the height.

### [`CArrayInt2D::SetSize`]

Sets the width (SetColumns), then the height (SetRows).  From an empty grid the first sets only the width, and the
second inserts all the cells.

### [`CArrayInt2D::Get`]

Returns the cell at column x and row y, without checking either.

### [`CArrayInt2D::Set`]

Sets the cell at column x and row y to uiValue, without checking either.

### [`CArrayInt2D::SafeGet`]

Returns the cell at column x and row y, or uiNullValue if the position is outside the grid.

### [`CArrayInt2D::SafeSet`]

Sets the cell at column x and row y to uiValue; it does nothing if the position is outside the grid.

### [`CArrayInt2D::Fill`]

Sets every cell from column iX1 and row iY1 up to, but not including, column iX2 and row iY2 to uiValue.  The
rectangle isn't checked.

### [`CArrayInt2D::CountFill`]

Numbers the cells of the same rectangle as Fill, 0, 1, 2 and on, along each row and then down.  Its test uses it to
see where cells have moved to.
