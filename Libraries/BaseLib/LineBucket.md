## [`CLineBucket`]

Lines on one row or column, and the one line that covers them all.  It is the working record of [`MinimiseLines`],
which makes a bucket for every line it is given and merges buckets until no two overlap:

1. Init starts a bucket with one line: that line is its covering line, and the only line in its array.
2. For each bucket, MinimiseLines asks Overlaps of every bucket after it.  When one overlaps it calls Merge, which
   takes that bucket's lines, grows the covering line over its covering line and kills it, and then MinimiseLines
   removes it from its array ([`CArrayLineBucket`]) and compares the grown bucket with those after it again.
3. At the end MinimiseLines adds each bucket's covering line (GetLine) to its output and kills the bucket.

Overlaps is true only for horizontal lines on the same y or vertical lines on the same x that share a point, ends
counting ([`CLine::GetOverlap`]).  So a bucket made from a slanted line, or one whose ends are one point, never merges
and comes out as it went in.

A bucket owns its array of lines, which Kill frees.  The lines are copies.  MinimiseLines never reads them: only
TestLine does, through GetLines, to check which lines went into which bucket.

### [`CLineBucket::mcLine`]

The covering line.  Init copies it from the bucket's first line, and Merge grows it ([`CLine::Extend`]).  Once grown
it runs from its lowest coordinate to its highest, whichever way the first line ran.

### [`CLineBucket::macLines`]

Copies of the lines the bucket was made from: the first line, then each merged bucket's lines in the order they were
merged.  Kill frees it.

### [`CLineBucket::Init`]

Initialises the bucket from one line: copies pcLine as the covering line, initialises the array and adds a copy of
pcLine to it.

### [`CLineBucket::Kill`]

Frees the array of lines.

### [`CLineBucket::Merge`]

Takes another bucket into this one: adds copies of pcOther's lines to this bucket's array, grows the covering line
over pcOther's covering line ([`CLine::Extend`]), and kills pcOther.  The caller still has to remove pcOther from
whatever holds it.

It doesn't check that the two overlap.  Extend covers a gap between two lines on the same row or column, and does
nothing for lines that aren't on the same one, in which case pcOther's lines are taken and the covering line doesn't
cover them.  [`MinimiseLines`] calls it only after Overlaps.

### [`CLineBucket::Overlaps`]

Whether the two buckets' covering lines are on the same row or the same column and share at least a point:
[`CLine::GetOverlap`] with ends counting isn't [`LO_None`].  Lines that cross or meet at right angles don't overlap.

### [`CLineBucket::GetLine`]

Returns a pointer to the covering line.

### [`CLineBucket::GetLines`]

Returns a pointer to the array of the lines that went into the bucket.
