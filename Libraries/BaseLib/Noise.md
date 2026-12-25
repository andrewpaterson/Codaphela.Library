## [`SCellularNoise`]

Worley's cellular noise at a point: how far the two nearest points are.  The noise (Worley, 1996) puts one point
somewhere in each cube of a lattice in space, and what it gives at a position is the distance to the nearest of
those points, the distance to the second nearest, and a number that belongs to the nearest point.
[`CellularNoise`] fills one in for a position and a seed.  ProceduralLib's cells texture is made from it.

It is one of the header's noises for procedural textures and shapes.  Each is a function of a point in space and a
seed, the same on every machine, with nothing to set up; a unit of space is one lattice cube, so features are
about a unit across:

- [`NoiseHash`] mixes a lattice point and a seed to 32 bits, and [`NoiseHashUnit`] makes a hash a number from 0
  up to, but never, 1.
- [`GradientNoise`] is Perlin's improved noise (2002): -1 to 1, 0 at every lattice point, smooth.
- [`FractalNoise`] adds octaves of gradient noise, each twice as fine and half as strong as the one before.
  [`EFractalNoise`] says how: [`FN_Sum`] adds them (clouds, stone), [`FN_Turbulence`] adds their absolute values
  (marble's veins, fire) and [`FN_Ridged`] squares one less their absolute values (sharp ridges).
- [`CellularNoise`] is this struct's.

[`FractalNoise`] and [`CellularNoise`] take the width of what is looking (a texel, in the noise's units) and give their
average over that width, not their value at the point, so something sampled coarsely is the blur of the same thing
sampled finely and not its flicker.  [`GradientNoise`] and the hashes give the value at the point.

[`NoiseKept`] says how much of a noise's difference from its mean is left at a width: all of it at a
point, none from two and a half units, smoothly between.  For the cellular noise that means each of the three
numbers moves toward its mean over all space as the width grows (0.5201, 0.7167 and 0.5), and the nearest point's
number is blended with the second nearest's within half a width of the edge between their cells, so a cell's edge
isn't a step finer than a texel.

### [`SCellularNoise::fNearest`]

The distance to the nearest point (F1): 0 at the point, rising to the edge of its cell.  It draws pebbles and
scales.

### [`SCellularNoise::fSecond`]

The distance to the second nearest point (F2).  fSecond less fNearest is 0 along the cells' edges, which draws
cracks and mortar.

### [`SCellularNoise::fCell`]

The nearest point's own number, from 0 to 1: the same all over its cell, so it gives each cell a colour or a
height of its own.
