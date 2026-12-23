## [`SQuaternion`]

Four float32s, x, y, z and w: a rotation when its length is 1.  A rotation by an angle about a unit axis is the axis
times the sine of half the angle in x, y and z, and the cosine of half the angle in w; (0, 0, 0, 1) is no rotation.  A
quaternion and its negative are the same rotation.  Angles are in radians and turn the way [`SFloat4x4`]'s rotations
do.

The struct itself only holds the four numbers and does plain arithmetic on them, which isn't rotating.  There is no
product of two quaternions, no turning of a vector by one and no maker from an axis and an angle: a caller makes the
matrix.  The default constructor sets nothing.  It can't be saved, though [`Quaternion.h`] includes the file classes.

Its operators, which the class pages don't list as members, so they are described here:

- `+=` and `-=` add the other quaternion's four numbers to this one's, or subtract them, and return this one.  The sum
  of two rotations isn't the two rotations one after the other.
- `*=` multiplies the four numbers by a number and returns this quaternion.  It changes the length, so a rotation
  scaled this way isn't a rotation until it is normalised.
- `/=` divides the four numbers by a number, by multiplying each by one over it.  Dividing by 0 gives infinities.
- `+` and `-` with nothing on their left return a copy, and a copy with all four numbers negated, which as a rotation
  is the same rotation.
- `+` and `-` between two quaternions return a new one whose four numbers are the sums, or the differences.
- `*` and `/` by a number return a new quaternion scaled, or divided as `/=` divides.  A function declared as the
  struct's friend takes the number on the left, `2.0f * sQuaternion`.
- `==` is whether all four numbers are exactly equal, and `!=` whether any differs.  A rotation and its negative
  aren't equal by it, and two rotations worked out in different ways seldom are.

The rotation work is in functions beside it, each taking where to put its answer first:

- [`QuaternionDot`] returns the sum of the four products of two quaternions' numbers: 1 for the same unit quaternion,
  -1 for its negative.
- [`QuaternionNormalize`] makes psIn one unit long into psOut, dividing in [`float64`].  One of no length becomes no
  rotation, (0, 0, 0, 1).
- [`QuaternionSlerp`] makes the rotation fT of the way from psFrom to psTo, turning at a steady rate: 0 is psFrom and
  1 is psTo.  It goes the shorter way round: when the two quaternions' dot is negative it takes psTo's negative, which
  is the same rotation.  Where they are nearly the same (a dot over 0.9995) it blends the numbers in a straight line,
  as the steady formula divides by almost nothing there.  The answer is normalised.
- [`Float4x4RotationQuaternion`] and [`QuaternionRotationMatrix`], in [`Float4x4.h`], turn a unit quaternion into a
  matrix and a matrix of unit rows at right angles into a quaternion; [`Float4x4Decompose`] and [`Float4x4Compose`]
  take a matrix apart into a scale, a rotation and a position and put it back.

Its users take matrices apart to work on the rotation: SupportLib's animation blends two keys' rotations with
[`QuaternionSlerp`] ([`CConnectionAnimation::GetMatrix`]), and Sculpt reads a placed shape's angles from the rotation
of its matrix.

[`NAMED_CLASS`] writes three members, which have no sections of their own: StaticClassName and ClassName return
"SQuaternion", and ClassSize returns 16.

### [`SQuaternion::w`]

The four numbers, declared in one line as x, y, z and w.  In a rotation x, y and z are the unit axis's x, y and z
times the sine of half the angle, and w is the cosine of half the angle: 1 for no rotation.  They are public and
nothing keeps their length at 1.

### [`SQuaternion::SQuaternion`]

Makes a quaternion.  SQuaternion() sets nothing, so the four numbers are whatever was in its memory.  SQuaternion(pf)
copies four [`float32`]s from an array, in the order x, y, z, w.  SQuaternion(x, y, z, w) sets the four numbers.  None
of them normalises.
