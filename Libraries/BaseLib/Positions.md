## [`CPositionColumn`]

The ys at one x of a [`CPositions`], in the order they were added.  [`CPositions`] keeps an array of them
([`CArrayPositionColumn`]), one for each x it has been given.  Each y is kept once.  [`CalculateLineJunctions`] reads
a column with GetX, NumYs and GetY to visit every point.

### [`CPositionColumn::miX`]

The x of every point in the column.  Init sets it.

### [`CPositionColumn::maiYs`]

The ys of the column's points, each once, in the order they were first added.  Kill frees it.

### [`CPositionColumn::Init`]

Initialises the column for one x, with no ys.

### [`CPositionColumn::Kill`]

Frees the array of ys.

### [`CPositionColumn::Add`]

Adds a y to the end of the column, unless the column has it already ([`CArrayInt::AddIfUnique`], which looks through
the whole array).

### [`CPositionColumn::GetX`]

Returns the column's x.

### [`CPositionColumn::NumYs`]

How many points the column has.

### [`CPositionColumn::GetY`]

Returns the y at an index, 0 for the first added.  The index isn't checked here.

## [`CPositions`]

A set of grid points grouped by x, each point kept once: the points at which lines are looked at for junctions.  The
points are in columns ([`CPositionColumn`]), one for each x, kept in an array in the order the x's were first added, and
a map from an x to its column's index ([`CHashMapIntTemplate`]) finds one.  Within a column the ys are in the order they
were first added.  Adding a point that is there already changes nothing.

A caller fills one with Init(pacLines), which adds both ends of every line, or with Init() and Add, and adds any other
points it wants looked at.  Two lines that cross in both their middles have no end there, so they are split there only
if the caller adds the crossing itself.  It then gives it to [`SplitLines`], which passes it to
[`CalculateLineJunctions`]; that walks the columns with NumColumns and GetColumn and asks a [`CLinePositionCache`]
about each point.  CalculatePositions gives the points in sorted order instead, which only TestLine uses.

It owns its columns, which Kill frees.  A point can't be removed.

### [`CPositions::macColumns`]

The columns, in the order their x's were first added.

### [`CPositions::mcColumnIndices`]

The map from an x to the index of its column in macColumns.  Add puts an x in it when it makes the column.

### [`CPositions::Init`]

Initialises the set.  Init() leaves it empty.  Init(pacLines) then adds the start and the end of every line of the
array, whatever the line's direction, so a slanted line's ends are in it too.

### [`CPositions::Kill`]

Kills every column, then the map and the array of columns.

### [`CPositions::Add`]

Adds a point, unless the set has it.  Add(ps) takes the point and Add(x, y) its coordinates.  It finds the column for
x through the map, or makes one at the end of the array and puts its index in the map, and then adds y to the column
([`CPositionColumn::Add`]).

### [`CPositions::NumColumns`]

How many different x's the set's points have.

### [`CPositions::GetColumn`]

Returns the column at an index, 0 for the x first added.  The pointer is good until a point with a new x is added.

### [`CPositions::NumPositions`]

How many points the set has: it adds up the columns' counts each time it is called.

### [`CPositions::CalculatePositions`]

Adds every point to pasPositions, which the caller has initialised, sorted by x and then by y.  It sorts a copy of the
x's and, for each, a copy of that column's ys; the set's own order isn't changed.
