## [`SFloat32Triangle`]

A triangle, facing the side its corners go anticlockwise from.  It has no inside, so its distance from a point is
never negative.  It is its three corners and nothing else, public, with no constructor.  Its normal is the cross
product of the second corner less the first and the third less the first, the same rule as a plane made from three
points ([`SFloat32Plane::Init`]) and as a ray's front face ([`SFloat32Ray::MeetTriangle`]).

Having no inside, it has no Contains.  A triangle with no area, its corners in a line or in one place, is allowed: it
has no normal and no plane, and ClosestPoint still answers.

It is for asking about one face: how near a point it comes ([`CMeshFaceTree::Nearest`] makes one of each face it
measures) or which way it faces ([`CSurroundings::Meets`]).  SupportLib's meshes keep their faces as indexes of corners,
and a ray is given three points, not a triangle ([`SFloat32Ray::MeetTriangle`]).

### [`SFloat32Triangle::asPositions`]

The three corners, in the order that says which way the triangle faces.

### [`SFloat32Triangle::Init`]

Copies the three corners.

### [`SFloat32Triangle::GetNormal`]

Sets psDest to the triangle's unit normal, which it takes from the triangle's plane (GetPlane).  If the triangle has
no area it sets psDest to zero.

- Returns: false if the triangle has no area.

### [`SFloat32Triangle::GetPlane`]

Sets psDest to the plane the triangle lies in, facing the way the triangle does ([`SFloat32Plane::Init`] from the
three corners).  If the triangle has no area the plane's normal and distance are set to zero.

- Returns: false if the triangle has no area.

### [`SFloat32Triangle::Area`]

Returns the triangle's area: half the length of the cross product of two of its sides.

### [`SFloat32Triangle::GetCenter`]

Sets psDest to the average of the three corners.

### [`SFloat32Triangle::GetBounds`]

Sets psDest to the smallest box along the axes that holds the three corners.

### [`SFloat32Triangle::ClosestPoint`]

Sets psDest to the point of the triangle nearest psPosition: a corner, a point on an edge, or a point inside it.  It
works out which of those seven regions psPosition is over from dot products with two sides, taking the corners and
edges in turn and the inside last, as Ericson's Real-Time Collision Detection does (5.1.5).

A triangle whose corners are in a line is answered by its edges, and one whose corners are all in one place by its
first corner, at the first test.  The inside case divides by a sum that it first checks isn't zero, answering the
first corner if it is: the products of a triangle small enough can all underflow to 0.

### [`SFloat32Triangle::Distance`]

Returns how far psPosition is from the triangle: the length from it to ClosestPoint.  It is never negative, and is 0
for a point on the triangle.
