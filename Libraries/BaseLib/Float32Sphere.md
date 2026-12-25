## [`SFloat32Sphere`]

A ball: a centre and a radius.  A point exactly on its surface counts as outside it.  It is public fields with no
constructor, in the caller's units.  SupportLib's sphere shape, [`CSphere`], holds one and answers its distance and
its bounds with it.

Distance is how far a point is from the surface, negative inside and positive outside.  Contains is a distance below
zero, so a point exactly on the surface is outside, as it is for a [`CShape`].

### [`SFloat32Sphere::sCenter`]

The middle of the ball.

### [`SFloat32Sphere::fRadius`]

How far the surface is from the centre.  Nothing checks that it isn't negative.

### [`SFloat32Sphere::Init`]

Sets the sphere.  Init(psCenter, fRadius) and Init(x, y, z, fRadius) set the centre and the radius as given.

Init(psPoints, uiStride, uiNumPoints) makes a sphere around points: its centre is their average, and its radius the
distance from there to the furthest of them.  The sphere reaches every point.  The furthest point is on its surface, so
Contains doesn't count that one as inside.  It isn't the smallest ball that holds the points.  No points makes a sphere
at the origin with a radius of 0.

- `psPoints`: the first point of an array.
- `uiStride`: how many bytes from one point to the next.
- `uiNumPoints`: how many points.

### [`SFloat32Sphere::Distance`]

Returns how far psPosition is from the sphere's surface: its distance from the centre less the radius, so negative
inside.

### [`SFloat32Sphere::Contains`]

Whether something is inside the sphere.  Contains(psPosition) is whether a point's Distance is below zero.
Contains(psTriangle) is whether all three of a triangle's corners are, which for a ball means the whole triangle is.
A point on the surface isn't inside.

### [`SFloat32Sphere::Volume`]

Returns the ball's volume: four thirds of pi times the radius cubed.

### [`SFloat32Sphere::IntersectionVolume`]

Returns the volume the two balls share.  It is 0 when their centres are further apart than their radii added; the
smaller ball's volume when that one is wholly inside the other; and otherwise the volume of the lens where they
overlap, from the two radii and the distance between the centres.  Two unit balls one unit apart share 1.309.  Nothing
outside the tests calls it.

### [`SFloat32Sphere::GetBounds`]

Sets psDest to the box along the axes that just holds the ball: the centre less the radius, and plus it, in each axis.
