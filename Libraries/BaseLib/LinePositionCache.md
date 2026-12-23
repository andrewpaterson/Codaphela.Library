## [`CLineRow`]

The lines of a [`CLinePositionCache`] on one x, or on one y.  The cache keeps two arrays of them ([`CArrayLineRow`]):
a row for each y that has a horizontal line, and one for each x that has a vertical line.  A row is its coordinate and
an array of copies of the lines, in the order the cache added them.  The cache makes a row the first time a line with
its coordinate is added and never removes it, so a row can be empty after a split.

### [`CLineRow::miKey`]

The coordinate the row's lines share: the y of a row of horizontal lines, the x of a row of vertical ones.  Init sets
it.  Nothing reads it but GetKey, which nothing calls: the cache finds a row through its maps, not by this.

### [`CLineRow::macLines`]

The row's lines.  [`CLinePositionCache::AddLine`] adds to it, and [`CLinePositionCache::RemoveLine`] removes from it,
through GetLines.  Kill frees it.

### [`CLineRow::Init`]

Initialises the row for one coordinate, with no lines.

### [`CLineRow::Kill`]

Frees the array of lines.

### [`CLineRow::GetKey`]

Returns the coordinate the row's lines share.

### [`CLineRow::GetLines`]

Returns a pointer to the row's array of lines, which the cache reads, adds to and removes from.

## [`CLinePositionCache`]

Horizontal and vertical lines, found by the points they pass through.  A pointer to a line that it returns is good
only until the cache next changes: the lines are elements of arrays, and Split removes and adds them.

It is Logicim's LinePositionCache.  Init copies the lines it is given into rows ([`CLineRow`]): each horizontal line
into the row of its y, each vertical line into the row of its x.  Lines that are neither ([`LD_Cannot`]: slanted, or
with both ends one point) are left out, so they aren't among what GetLines returns.  The cache keeps copies, so the
caller's array can go.

The rows of each kind are in an array in the order their coordinate was first met, and a map from the coordinate to
the row's index in the array ([`CHashMapIntTemplate`]) finds one.  A point's line is then looked for among the lines
of one row only.

Its user is [`LineSplitter.h`]:

1. [`SplitLines`] makes a cache of the lines (Init), or is given one.
2. [`CalculateLineJunctions`] asks GetHorizontalLine and GetVerticalLine at each point of a [`CPositions`], and makes
   a junction of each point where both answer and at least one of the two lines carries on through.
3. SplitLines calls Split at each junction, then GetLines for the pieces.

Split and the two Get functions look only at the first line of the row that the point is on.  So the cache is for
lines that have been merged ([`MinimiseLines`]), where no two lines of a row share a point but at their ends.  With
two lines of a row lying over each other, a split at a point that is the end of the first and the middle of the second
cuts neither.

### [`CLinePositionCache::macVerticalRows`]

A row for each x that a vertical line was added at, in the order the x's were first met.  Each holds that x's north
and south lines.

### [`CLinePositionCache::mcVerticalIndices`]

The map from an x to the index of its row in macVerticalRows.  AddLine puts an x in it when it makes the row.

### [`CLinePositionCache::macHorizontalRows`]

A row for each y that a horizontal line was added at, in the order the y's were first met.  Each holds that y's east
and west lines.

### [`CLinePositionCache::mcHorizontalIndices`]

The map from a y to the index of its row in macHorizontalRows.  AddLine puts a y in it when it makes the row.

### [`CLinePositionCache::Init`]

Initialises the two arrays and the two maps, then adds a copy of each line of pacLines: a north or south line with
AddVerticalLine, an east or west line with AddHorizontalLine, and no other.

### [`CLinePositionCache::Kill`]

Kills every row of both arrays (KillRows) and the two maps.

### [`CLinePositionCache::Split`]

Cuts the vertical line and the horizontal line through a point in two at that point.  Split(ps) takes the point and
Split(x, y) its coordinates.

For each of the two it takes the first line of the point's row that the point is on.  If the point is strictly between
the line's ends, it removes the line and adds two in its place, one from the line's lowest end to the point and one
from the point to its highest end.  So both halves run north, or west, whichever way the line ran, and they go after
the other lines of their row.  A point that is a line's end, or on no line, changes nothing.

Pointers the cache returned earlier are stale after a split that cut a line.

### [`CLinePositionCache::GetHorizontalLine`]

Returns the first line of row y that the point (x, y) is on, its ends included ([`CLine::IsPositionOn`]), or [`NULL`]
if there is no row for y or no line of it is there.

### [`CLinePositionCache::GetVerticalLine`]

Returns the first line of column x that the point (x, y) is on, its ends included, or [`NULL`] if there is no row for
x or no line of it is there.

### [`CLinePositionCache::TouchesLine`]

Whether any line of the cache passes through the point or ends there: GetVerticalLine or GetHorizontalLine finds one.

### [`CLinePositionCache::GetLines`]

Adds a copy of every line to pacLines, which the caller has initialised: the horizontal lines first, a row at a time
in the order the rows were made and each row's lines in the order they were added, then the vertical lines the same
way.

### [`CLinePositionCache::AddVerticalLine`]

Adds a copy of a vertical line to the row of its x ([`CLine::GetX`]), through AddLine.

### [`CLinePositionCache::AddHorizontalLine`]

Adds a copy of a horizontal line to the row of its y ([`CLine::GetY`]), through AddLine.

### [`CLinePositionCache::AddLine`]

Adds a copy of pcLine to the row for iKey, making the row first if the map has none: the new row goes at the end of
pacRows and its index into the map.

- `pacRows`: the array of rows, vertical or horizontal.
- `pcIndices`: that array's map from a coordinate to a row's index.
- `iKey`: the coordinate the line is filed under.
- `pcLine`: the line to copy.

### [`CLinePositionCache::RemoveLine`]

Removes a line from the row for iKey, the lines after it moving down.  pcLine must point at a line in that row, as
GetLine returns: its index is worked out from its address ([`CArrayTemplate::GetIndex`]) and passed on without
checking that one was found.  The row stays, and keeps its place, when its last line goes.  It does nothing if there
is no row for iKey.

- `pacRows`: the array of rows, vertical or horizontal.
- `pcIndices`: that array's map from a coordinate to a row's index.
- `iKey`: the coordinate of the line's row.
- `pcLine`: the line in the row to remove.

### [`CLinePositionCache::GetLine`]

Returns the first line of the row for iKey that the point (x, y) is on, or [`NULL`].  GetHorizontalLine calls it with
the horizontal rows and y as the key, GetVerticalLine with the vertical rows and x.

- `pacRows`: the array of rows to look in.
- `pcIndices`: that array's map from a coordinate to a row's index.
- `iKey`: the coordinate of the row.
- Returns: a pointer into the row's array, good until the cache next changes.

### [`CLinePositionCache::KillRows`]

Kills each row of an array of rows, then the array.
