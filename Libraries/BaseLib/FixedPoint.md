## [`SFixed`]

A fixed point number whose format is part of its type.  A fixed point number is an integer that holds a value
multiplied by two to the power of its fraction bits: with 8 fraction bits, 1.5 is held as 384.  Everything done to
one is integer arithmetic, so the results are the same in every build and on every compiler, where floating
point's last bits can change with optimisation.  The rasterisers and the TrueType reader work in these so that a
picture is the same picture everywhere.

The three template arguments are the format:

- `M` is the integer type that holds the value ([`int16`], [`int32`], [`int64`]).
- `N` is the type a multiply widens to, at least as wide as M, as in [`SVec2`], [`SVec3`] and [`SVec4`].
- `BITS` is how many of the bits are the fraction.

Because the format is in the type, two formats can't be mixed by mistake: adding a number with 8 fraction bits to
one with 16 doesn't compile.  Values are only made and converted by name (FromInt, FromFloat, FromRaw, To,
ToFloor); there is no constructor and nothing converts silently.  A library names its formats with typedefs, such
as [`SCoverageSubpixel`] and [`STrueTypeF2Dot14`].

The arithmetic keeps its bits in the type too.  Multiplying never loses any: the result is an N whose fraction
bits are both operands' added.  Dividing by another fixed point number takes the divisor's fraction bits away.  To
brings a result back to a format, rounding to the nearest, and ToFloor rounding down.

Rounding is to the nearest, halves away from zero, unless a function says otherwise.  Nothing checks for
overflow: a result that doesn't fit its type is undefined.  Working values are 64 bit, so a format can't use more.

The operators are the arithmetic and the comparisons, and none has more to say than this:

- Unary `-`, and `+`, `-`, `+=` and `-=` between two numbers of one format, work on the held integers.  They are
  exact unless the result doesn't fit M.
- `==`, `!=`, `<`, `<=`, `>` and `>=` compare the held integers of two numbers of one format.
- `*` multiplies by a number with the same M and N, which may have other fraction bits (OTHER).  It multiplies the
  held integers as Ns and returns an SFixed of N with BITS + OTHER fraction bits, so no bit of the product is
  lost.  To brings it back to a format.

The class also has the typedefs Storage (M) and Wide (N) and the constant Bits (BITS), which To and ToFloor read
from the format they convert to.  The header's free functions do the rounding: [`DivideRound`],
[`DivideFloor`] and [`DivideCeiling`] divide 64 bit integers to the nearest, down and up; [`FixedFromFloat`] and
[`FloatToIntScaled`] turn a [`float32`] into a scaled integer the same way in every build.

### [`SFixed::miRaw`]

The value multiplied by two to the power of BITS: the number as it is held.

### [`SFixed::FromRaw`]

Makes a number from its held form: iRaw is the value already multiplied by two to the power of BITS.

### [`SFixed::FromInt`]

Makes the number that is the whole number i.  One too big for M's whole bits doesn't fit, and isn't checked.

### [`SFixed::FromFloat`]

Makes the nearest number to f ([`FixedFromFloat`]).  A half rounds up here, toward positive infinity, not away
from zero.  The scaled value passes through an [`int32`], so it is right only for formats whose values fit in 32
bits.

### [`SFixed::ToFloat`]

Returns the value as a [`float32`]: ToDouble's answer, narrowed.

### [`SFixed::ToDouble`]

Returns the value as a [`float64`]: the held integer divided by two to the power of BITS.  It is exact for held
values of up to 53 bits.

### [`SFixed::Floor`]

Returns the greatest whole number that isn't more than the value: -1.5 gives -2.  It is an arithmetic shift right
by BITS.

### [`SFixed::Ceiling`]

Returns the least whole number that isn't less than the value: -1.5 gives -1 ([`DivideCeiling`]).

### [`SFixed::Round`]

Returns the nearest whole number, halves away from zero: 1.5 gives 2 and -1.5 gives -2 ([`DivideRound`]).

### [`SFixed::Fraction`]

Returns the value less its Floor: what is left above the whole number below it, from 0 up to but not 1.  For -1.25
that is 0.75.

### [`SFixed::DivideRound`]

Divides by a fixed point number of any storage type and fraction bits that widens to the same N, rounding the quotient
to the nearest, halves away from zero.  The held integers are divided, so the quotient's fraction bits are this number's
less the divisor's: to keep precision, the number divided needs more fraction bits than the divisor (a product has).
Dividing by zero isn't checked.

- Returns: the quotient, an SFixed of N with BITS - OTHER fraction bits.

### [`SFixed::DivideFloor`]

Divides as DivideRound does, but rounds the quotient down, toward negative infinity.

- Returns: the quotient, an SFixed of N with BITS - OTHER fraction bits.

### [`SFixed::To`]

Converts to the format F, another SFixed type.  If F has as many fraction bits or more, the held value is shifted
up and nothing is lost.  If it has fewer, the value is rounded to the nearest F can hold, halves away from zero.
A value too big for F's storage isn't checked.

### [`SFixed::ToFloor`]

Converts to the format F as To does, but when F has fewer fraction bits it rounds down, toward negative infinity.
