## [`CLine`]

A line between two points on a whole number grid, with its direction.  Only horizontal and vertical lines are worked
on: a line at a slant, or of no length, is held with the direction [`LD_Cannot`], and most of the class passes it by.
It is a value of three fields: a start, an end, and the direction from the start to the end ([`ELineDirection`]),
which Init works out each time the line is set.  It allocates nothing and has no Kill.  Its array is [`CArrayLine`].

The lines are for the wires of a circuit drawing, ported from Logicim's Line.  A wire is a horizontal or a vertical
line, and that is what the class works on:

- A line whose ends share an x is [`LD_North`] when y goes up from the start to the end and [`LD_South`] when it goes
  down.
- A line whose ends share a y is [`LD_West`] when x goes up and [`LD_East`] when it goes down.  The names are
  Logicim's, not a map's.
- Any other line, one at a slant or one whose ends are the same point, is [`LD_Cannot`].  It can be held, but no point
  is on it (IsPositionOn), it overlaps nothing (GetOverlap) and Extend leaves it alone.  It can still touch another
  line: Touches answers [`LO_Orthogonal`] when one of its ends is on a horizontal or vertical line.

Coordinates are [`int32`]s in grid units and are added and subtracted as [`int32`]s, so GetCenter, GetLength and
GetBoundingBox wrap for ends more than 2,147,483,647 apart (GetCenter: that add up to more).

Its users are the functions and classes beside it: [`MinimiseLines`] merges lines that run along each other (through
[`CLineBucket`], with GetOverlap and Extend), [`CLinePositionCache`] finds a line by a point on it (IsPositionOn) and
splits it, [`CPositions`] collects lines' ends, and [`LineOverlapLength`] measures what two lines share.  Nothing
outside TestBaseLib's TestLine uses any of them yet.

### [`CLine::msStart`]

The point the line starts at.  Init sets it, and GetStart returns a pointer to it.

### [`CLine::msEnd`]

The point the line ends at.  Init sets it, and GetEnd returns a pointer to it.

### [`CLine::meDirection`]

The direction from msStart to msEnd.  Init sets it from the four coordinates ([`CalculateLineDirection`]), and nothing
else writes it: a caller that changes a point through GetStart or GetEnd leaves it stale.

### [`CLine::Init`]

Sets the start and the end and works out the direction.  Init(psStart, psEnd) copies two points, Init(iStartX,
iStartY, iEndX, iEndY) takes the four coordinates, and Init(pcLine) copies another line's start and end.  Any two
points are taken, so the line may be [`LD_Cannot`]; InitOrthogonal is the one that refuses.

### [`CLine::InitOrthogonal`]

Sets the line from two points only if it would be horizontal or vertical with a length, and otherwise leaves the line
as it was.  It is Logicim's Line.createLine.

- Returns: false if either pointer is [`NULL`] or the line would be [`LD_Cannot`].

### [`CLine::GetStart`]

Returns a pointer to the start, which the caller may read or write.  Writing it doesn't update the direction.

### [`CLine::GetEnd`]

Returns a pointer to the end, which the caller may read or write.  Writing it doesn't update the direction.

### [`CLine::GetDirection`]

Returns the direction Init worked out.

### [`CLine::GetMinimumX`]

Returns the smaller of the two ends' x.

### [`CLine::GetMinimumY`]

Returns the smaller of the two ends' y.

### [`CLine::GetMaximumX`]

Returns the larger of the two ends' x.

### [`CLine::GetMaximumY`]

Returns the larger of the two ends' y.

### [`CLine::GetCenter`]

Sets psCenter to the point halfway between the ends: each coordinate is the two ends' added and divided by two,
rounded towards zero, so the middle of -3 and 0 is -1.

### [`CLine::GetBoundingBox`]

Sets psPosition to the corner with the smallest x and y, and psDimension to the width and the height in grid units.  A
horizontal line's height is 0 and a vertical line's width is 0.

### [`CLine::GetLength`]

Returns the line's length in grid units: the difference in x for an east or west line, the difference in y for a north
or south one.  For a line that is neither it returns the straight length rounded to the nearest whole number, worked
out in [`float64`]: 5 for a line from (0, 0) to (3, 4), and 0 for a line whose ends are one point.

### [`CLine::IsPositionOn`]

Whether a point is on the line, its two ends included.  IsPositionOn(ps) takes a point and IsPositionOn(x, y) its
coordinates.  It reads the direction, so it is always false for an [`LD_Cannot`] line, even for that line's own ends.

### [`CLine::IsEastWest`]

Whether the line is horizontal: its direction is [`LD_West`] or [`LD_East`].

### [`CLine::IsNorthSouth`]

Whether the line is vertical: its direction is [`LD_North`] or [`LD_South`].

### [`CLine::GetX`]

Returns the start's x, which is the x of the whole of a north or south line.  If the two ends' x differ it logs an
error ([`gcLogger`]) and returns the start's x all the same.  [`CLinePositionCache::AddVerticalLine`] keys a vertical
line by it.

### [`CLine::GetY`]

Returns the start's y, which is the y of the whole of an east or west line.  If the two ends' y differ it logs an
error ([`gcLogger`]) and returns the start's y all the same.  [`CLinePositionCache::AddHorizontalLine`] keys a
horizontal line by it.

### [`CLine::GetOverlap`]

Returns how much of this line pcOther covers, for two lines on the same row or the same column.  Both must be vertical
with the same x, or both horizontal with the same y; anything else, an [`LD_Cannot`] line included, is [`LO_None`].
CalculateOverlap then compares their extents along the shared axis:

- [`LO_Fully`]: pcOther covers all of this line.
- [`LO_Center`]: pcOther is inside this line and reaches neither of its ends.
- [`LO_Start`]: pcOther covers this line's start and not all of it.
- [`LO_End`]: pcOther covers this line's end and not all of it.
- [`LO_None`]: they share nothing.

[`CLineBucket::Overlaps`] calls it with ends counting, to decide which lines [`MinimiseLines`] merges.

- `bEndInclusive`: whether two lines that only meet end to end overlap.  With it they answer [`LO_Start`] or
  [`LO_End`], without it [`LO_None`].

### [`CLine::Touches`]

Returns how the two lines meet, lines at right angles included.  It tries three things in order and returns the first
that isn't [`LO_None`]: GetOverlap with ends counting; whether an end of pcOther is on this line; whether an end of
this line is on pcOther.  The last two answer [`LO_Orthogonal`], which is a T or a corner.  Two lines that cross
through each other's middles don't touch.

The end tests don't ask what kind of line the end belongs to.  A slanted line, or one whose ends are one point,
answers [`LO_Orthogonal`] with a horizontal or vertical line that one of its ends is on, though the two aren't at
right angles.  Two slanted lines never touch, as no point is on either.

### [`CLine::Extend`]

Grows this line to cover pcOther as well, if both are vertical with the same x or both horizontal with the same y;
otherwise it does nothing.  It doesn't ask whether they overlap, so a gap between them is covered too: (0, 0) to (10,
0) extended by (20, 0) to (30, 0) is (0, 0) to (30, 0).  The grown line is set again from its lowest coordinate to its
highest, so a south line comes out north and an east line west, even when pcOther was inside it and its extent didn't
change.  [`CLineBucket::Merge`] grows a bucket's line with it.

### [`CLine::Equals`]

Whether the two lines have the same start and the same end.  A line and the same line the other way round aren't
equal.

### [`CLine::Print`]

Appends the line to psz as its start and end, `(0, 0) -> (10, 0)`.

### [`CLine::Dump`]

Prints the line and a new line: it makes a [`CChars`], fills it with Print and writes it with [`CChars::Dump`].
Nothing calls it; it is for a debugger.

### [`CLine::CalculateOverlap`]

Returns how one extent along an axis covers another; GetOverlap calls it with y extents for vertical lines and x
extents for horizontal ones.  It answers [`LO_None`] when the extents are apart, or only meet at an end and
bEndInclusive is false, then [`LO_Fully`], [`LO_Center`], [`LO_Start`] and [`LO_End`] in that order.  If none fits it
logs an error and returns [`LO_None`]; read through, the four cases leave no overlap for that to happen to when iStart
and iEnd are iMinimum and iMaximum in either order.

- `iLineMinimum`: the other line's lowest coordinate along the axis.
- `iLineMaximum`: the other line's highest.
- `iMinimum`: this line's lowest.
- `iMaximum`: this line's highest.
- `iStart`: this line's start along the axis, which is iMinimum or iMaximum.
- `iEnd`: this line's end along the axis.
- `bEndInclusive`: whether extents that share only an end point overlap.

### [`CLine::TouchesOrthogonal`]

Returns [`LO_Orthogonal`] if pcOther's start or its end is on this line (IsPositionOn), and [`LO_None`] otherwise.
Touches calls it both ways round.  It is false whenever this line is [`LD_Cannot`], and doesn't look at pcOther's
direction at all.
