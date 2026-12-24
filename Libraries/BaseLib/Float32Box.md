## [`SFloat32Box`]

A box turned any way: a centre, three axes and how far it reaches along each.  The axes are unit vectors at right
angles to each other, which nothing checks, and each half length is how far the box reaches from its centre along its
axis, in the caller's units.  A point exactly on its surface counts as outside it.  It is public fields with no
constructor.  SupportLib's box shape, [`CBox`], holds one and answers its distance with it.

Nothing here turns a box to fit points.  Init(psCenter, ...) keeps the axes it is given, and the other two make a box
along the world's axes from an [`SFloat32Bounds`], putting the longest side first.  Distance takes the axes to be
units at right angles and doesn't check: with others what it returns isn't the distance.

Distance is how far a point is from the surface, exactly: negative inside and positive outside.  Contains is a
distance below zero, so a point exactly on the surface is outside, as it is for a [`CShape`].

### [`SFloat32Box::sCenter`]

The middle of the box.

### [`SFloat32Box::asAxes`]

The three directions the box's sides run along: unit vectors at right angles to each other.  Axis 0 is the longest
after an Init from a bounds or from points.

### [`SFloat32Box::afHalfLengths`]

How far the box reaches from its centre along each axis, half its length that way.  afHalfLengths[i] goes with
asAxes[i].

### [`SFloat32Box::Init`]

Sets the box.

Init(psCenter, psAxis0, fHalfLength0, psAxis1, fHalfLength1, psAxis2, fHalfLength2) copies the centre, the three axes
and their half lengths as given.  The caller gives unit axes at right angles; the order is the caller's.

Init(psBounds) makes the box of a bounds: its centre, the x, y and z axes, and half its size along each.  It then
sorts the three by half length, the longest first, an axis's length moving with it.  Axes of the same length keep the
order x, y, z.  An empty bounds ([`SFloat32Bounds::IsEmpty`]) has no size and no place, and gives a box that is a
point at the origin.

Init(psPoints, uiStride, uiNumPoints) makes the bounds of the points ([`SFloat32Bounds::Init`]) and then the box of
that bounds.  So it is along the world's axes however the points lie, and no points gives a point at the origin.

- `psPoints`: the first point of an array.
- `uiStride`: how many bytes from one point to the next.
- `uiNumPoints`: how many points.

### [`SFloat32Box::Distance`]

Returns how far psPosition is from the box's surface, negative if it is inside.  It takes the point's offset from the
centre, measures it along each axis by a dot product, and gives those three and the half lengths to
[`Float32CenteredBoxDistance`].

### [`SFloat32Box::Contains`]

Whether psPosition is inside the box: its Distance is below zero.  A point on the surface isn't inside.

### [`SFloat32Box::Volume`]

Returns the box's volume: eight times the three half lengths multiplied together.

### [`SFloat32Box::GetCorner`]

Sets psDest to one of the box's eight corners: the centre plus or minus each axis times its half length.

- `iCorner`: which corner, 0 to 7.  Bit i set takes the far end of axis i, clear the near end; higher bits are
  ignored.

### [`SFloat32Box::GetBounds`]

Sets psDest to the box along the world's axes that holds this one: it empties psDest and adds the eight corners.
[`CBox::GetBounds`] returns it.
