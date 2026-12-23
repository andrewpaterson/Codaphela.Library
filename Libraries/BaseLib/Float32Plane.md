## [`SFloat32Plane`]

A plane, and the half space behind it: a unit normal and a distance along it.  A point exactly on the plane counts as
outside the half space.  The plane is the points whose dot product with the normal equals the distance, so the
distance is how far the plane is from the origin, measured along the normal and negative if the normal points back
towards the origin.  It is public fields with no constructor; its array is [`CArrayFloat32Plane`].

As a half space its inside is behind it, the side the normal points away from.  Distance is negative there and
positive in front, and Contains is a distance below zero, so a point exactly on the plane is outside, as it is for a
[`CShape`].  Flip turns it round.

Distance, Contains and ClosestPoint take the normal to be a unit and don't check.  Only Init(psNormal, psPoint), and
Init from three points through it, make it one.

Its users: SupportLib's half space shape holds one ([`CHalfSpace`]); [`CQuickHull`] keeps one for each triangle of the
hull it grows, made from the triangle's three points, and asks Distance to see which points are in front of it;
[`SFloat32Triangle::GetPlane`] makes a triangle's.

### [`SFloat32Plane::sNormal`]

The direction the plane faces, a unit vector.  A failed Init from three points leaves it all zeros.

### [`SFloat32Plane::fDistance`]

The dot product of the normal with any point of the plane: how far along the normal the plane is from the origin.

### [`SFloat32Plane::Init`]

Sets the plane, in one of three ways.

Init(psUnitNormal, fDistance) copies the two as given.  The caller gives a unit normal.

Init(psNormal, psPoint) makes the plane through a point facing along psNormal, which needn't be a unit: it is
normalised ([`Float32Vec3Normalise`]), and the distance is the unit normal's dot with the point.  A psNormal of no
length isn't checked for: the normal and the distance come out as not-a-numbers.

Init(ps1, ps2, ps3) makes the plane through three points.  Its normal is the cross product of ps2 less ps1 and ps3
less ps1, so it faces the side the three points go anticlockwise seen from.  For three points in a line, or fewer than
three different ones, it sets the normal and the distance to zero and returns false; the other two return nothing.

- Returns: false if the three points don't make a plane.

### [`SFloat32Plane::Distance`]

Returns how far psPosition is from the plane: positive in front of it, the side the normal points to, negative behind
it and 0 on it.

### [`SFloat32Plane::Contains`]

Whether psPosition is behind the plane: its Distance is below zero.  A point on the plane isn't.

### [`SFloat32Plane::ClosestPoint`]

Sets psDest to the point of the plane nearest psPosition: psPosition moved back along the normal by its Distance.

### [`SFloat32Plane::Flip`]

Turns the plane to face the other way, negating the normal and the distance.  The plane is the same points; its inside
becomes its outside.
