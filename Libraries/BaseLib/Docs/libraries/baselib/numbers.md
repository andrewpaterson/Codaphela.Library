# Numbers and Maths

This page covers BaseLib's numbers past the plain C++ types.  The largest part is [`CNumber`], a decimal number that
is exact to a chosen number of digits.  Around it are the small helpers for integers, floats and characters, the float
printer, fixed point, the random number generator, noise, two matrix classes for large systems of equations, and the
calculator, which parses an expression and evaluates it.

The number types themselves ([`int32`], [`float64`], [`size`]) are on [Types and Objects](types.md#number-types).

## Parts

| Header | What it holds |
|---|---|
| [`Number.h`], [`NumberControl.h`] | [`CNumber`] and the scratch memory its arithmetic works in. |
| [`Numbers.h`] | Constants: pi and its like as floats, the tolerance of a float compare, and [`KB`], [`MB`] and [`GB`]. |
| [`IntegerHelper.h`] | Bits in arrays, flags, powers of two, alignment, bytes and byte order, compares for a sort, BCD words. |
| [`FloatHelper.h`] | Comparing floats with a tolerance, rounding to a binary place, a not-a-number value, small formulas. |
| [`FloatPrinter.h`] | A `float` or a `double` as text. |
| [`FixedPoint.h`] | Division of integers with a stated rounding, and [`SFixed`], a fixed point number. |
| [`CharHelper.h`] | [`IsWhitespace`]. |
| [`MersenneTwister.h`], [`StdRandom.h`] | The random number generator. |
| [`Noise.h`] | Hash, gradient, fractal and cellular noise at a point in space. |
| [`Float64SparseMatrix.h`], [`Float64SkylineMatrix.h`] | Sparse matrices of doubles and the solvers for them. |
| [`Calculator.h`] and the files beside it | The calculator: its symbols, parser, expression classes, variables and error text. |

## CNumber

A [`CNumber`] is a decimal number with a fixed number of whole number digits and a fixed number of decimals.  Both are
chosen when it is made: 26 and 16 if nothing is said ([`DEFAULT_WHOLE_NUMBERS`], [`DEFAULT_DECIMALS`]).

Its arithmetic is in decimal, so a value written in decimal is held exactly: 0.1 is 0.1, and 0.1 + 0.2 equals 0.3.  A
`double` can't do that.  The price is speed: a sum takes a few hundred times longer than a double's, and a logarithm a
few thousandths of a second ([What it costs](#what-it-costs)).

It is not arbitrary precision.  A number never grows.  A result that doesn't fit is cut or becomes an error, and a
flag says which.

### Layout

A number is a header, [`CNumberDetail`], with its digits after it.  The header is five [`int16`]s, 10 bytes:

- the most whole number digits and the most decimals it can hold;
- the positions of its first and its last digit that isn't 0;
- its flags: negative, and the four of [Errors and lost digits](#errors-and-lost-digits).

**Digits are numbered from the decimal point.**  Whole number digits count up from 1: the units are digit 1, the tens
digit 2.  Decimals count down from -1: the tenths are digit -1.  There is no digit 0.  So in 123.45 the first digit is
3 and the last is -2.  Zero is the number whose first and last digits are both 1, whose units digit is 0, and which
isn't negative.

**The digits are packed BCD** in [`uint16`] words, [`CNumber::mauiDigits`]: four digits a word, the least significant
digit in the low four bits, the least significant word first.  [Packed BCD](#packed-bcd) says how the arithmetic uses
them.

The whole number digits and the decimals are each rounded up to whole words ([`NUMBER_WORD_DIGITS`]).  So the decimal
point is always between two words, and the same digit of two numbers is in the same place of the same word counted
from the point, whatever their sizes.  The digits a number has room for but may not use stay 0.

Every digit outside the first and last is 0, the spare ones included.  The arithmetic relies on it: it works only on
the words between the two ends.  A number that keeps this rule is "clean" ([`CNumber::IsClean`]), and
[`CNumber::Clean`] finds the ends again and zeroes what is outside them.

### Sizes

`NUMBER_SIZE(whole, decimals)` is a number's size in bytes: 10 for the header and 2 for each word.

| Whole, decimals | Words | Bytes |
|---|---|---|
| 26, 16 (the default) | 11 | 32 |
| 4, 2 | 2 | 14 |
| 5, 40 | 12 | 34 |
| 1, 255 | 65 | 140 |

A [`CNumber`] object is the default size.  A number of another size is a [`CNumber`] laid over a block of the right
size: `UNumber(whole, decimals)` declares a union of the two, and its member `c` is the number.

```text
UNumber(4, 100)  uRoot;

uRoot.c.Init(2, 4, 100);
uRoot.c.SquareRoot();      1.4142135623730950488...  to 100 decimals
```

**How a size is chosen.**  Every function that makes a number has a form that takes the two counts, and a plain form
that takes the defaults.  The size never changes afterwards.  An operation changes the number it is called on and
gives its result that number's size; the other number may be any size.

The counts are [`int16`]s.  Pi and e are kept to 255 decimals, so a number with more decimals than that gets no more
of them: [`CNumber::Pi`] for 300 decimals stopped at 255 and set no flag.

### Errors and lost digits

A number carries four flags besides its sign.

| Flag | Set when | The number then |
|---|---|---|
| Not a number | Text with no digits in it, a logarithm of 0 or less, an arc sine outside -1 to 1. | Has no value.  Prints `Not a number`. |
| Overflow | The result needs more whole number digits than there are. | Has no value, only a sign.  Prints `Positive overflow` or `Negative overflow`. |
| Division by zero | A division by 0. | Has no value.  Prints `Division by zero`. |
| Underflow | Decimals that weren't all 0 were dropped. | Is still a number: the value cut short. |

The first three are errors: [`CNumber::IsError`] is true for them.  Adding, subtracting, multiplying or dividing with
an error gives the error back, so a long sum needs one test at its end.  Two overflows of opposite signs make a
not-a-number.  Not every function built on those four looks for an error first: [Not done](#not-done) has the ones
that were seen not to.

**Lost decimals are cut, never rounded.**  1 / 3 is 0.3333333333333333 and 2 / 3 is 0.6666666666666666, both with
underflow set; 1 / 8 is 0.125 with nothing set.  Underflow is not an error and nothing stops on it.  A sum also takes
the underflow of the number added, so the flag says some digit was lost somewhere on the way to this value.

A copy to a smaller size follows the same rules.  Copied into a number of 4 and 2, 123.456 became 123.45 with
underflow, and 123456 became an overflow.

### Making a number

[`CNumber::Init`] takes nothing (the number is then 0), an [`int32`], a [`float32`], text, or another number, each
with and without the two counts.  [`CNumber::Zero`], [`CNumber::One`], [`CNumber::Pi`] and [`CNumber::E`] make those
values, and [`CNumber::NotANumber`], [`CNumber::Overflow`] and [`CNumber::DivisionByZero`] make the errors.

**From text**, the rules are few, and nothing is refused that has a digit in it.

- The digits are read in order, with one `.` for the decimal point.  A second `.` makes a not-a-number.
- A `-` before the first digit makes the number negative.  A `-` after a digit makes a not-a-number.
- Every other character is stepped over without a word: spaces, letters, a `+`, an `e`.
- Text with no digit is a not-a-number.  More whole number digits than fit is an overflow.  Decimals past the last are
  dropped, and underflow is set only if one of them isn't 0.

| Text | Number |
|---|---|
| `007`, `+7`, ` 7 ` | 7 |
| `.5`, `5.` | 0.5, 5 |
| `--5` | -5 |
| `12abc34` | 1234 |
| `1e5` | 15 |
| `-`, `abc`, `1-2`, `1.2.3`, the empty text | Not a number |
| `0.12345678901234567` | 0.1234567890123456, with underflow |

So the text must be checked before it gets here if a wrong character is to be an error.  [`CTextParser::GetNumber`]
does that for the parsers: it finds where a number ends and gives only that span to Init ([Parsers and
Markup](parsers-and-markup.md#what-it-reads)).

**From a float**, [`CNumber::Init(float32)`] takes the float's bits apart and adds a power of two for each set bit of
its mantissa, then rounds to 8 significant digits: 0.1f becomes 0.1 and 123456.789f becomes 123456.79.  It is right
only for floats between about 0.004 and 2,147,483,648 ([Not done](#not-done)).  An infinity becomes an overflow, a
float's not-a-number a not-a-number.

### Scratch memory

The arithmetic needs working numbers: a product is built in one, and a sine in several.  They come from
[`gcNumberControl`], a [`CNumberControl`], which is a stack of memory ([`CMemoryStackExtended`], on
[Memory](memory.md#memory-given-back-all-at-once)).  A function takes the numbers it needs from the top and gives them
back before it returns, so nothing is allocated or freed for a sum.

[`NumberInit`] makes it and [`NumberKill`] frees it.  The stack grows in pieces of 1 MB on the hosts and 32 KB on the
W65C816, or of the size given to NumberInit.

A program that uses a [`CNumber`] for more than holding a value must call NumberInit first: printing, adding and
everything past them use the scratch memory.  Only the float printer checks.  Without NumberInit a number could be
made, and the first print of it crashed.

There is one scratch memory and no lock on it, so only one thread at a time can do arithmetic with numbers or print a
float.  This is read from the code.

### Packed BCD

The arithmetic is done a word at a time with [`BCDAdd`] and [`BCDSubtract`] ([`IntegerHelper.h`]).  Each adds or
subtracts a run of words, four decimal digits a word, and returns the carry or the borrow.

- On the hosts and the 65C64 they are C++.  A word is added in binary with 6 more in each digit, so a digit that
  reaches 10 carries out of its four bits, and the 6 is taken off the digits that didn't carry.
- On the W65C816 they are macros for the compiler's `__builtin_bcd_add` and `__builtin_bcd_subtract`, which call
  runtime routines that loop over the words in the processor's decimal mode.

| Operation | How |
|---|---|
| Add, subtract | The words that line up, then the carry or borrow rippled on up ([`CNumber::PrivateAddWords`], [`CNumber::PrivateRipple`]). |
| Multiply | The multiples of the number by 1 to 9, each made from the one before by one BCD add as the digits need them; each digit's multiple added in, shifted to its power of ten ([`CNumber::PrivateAddPlaced`]). |
| Divide | Restoring division ([`CNumber::PrivateDivide`]): the divisor taken off until it borrows, then added back once. |
| Shift | Digits moved a word at a time, each word put together from the two it takes its digits from ([`CNumber::PrivateShiftNibbles`]). |
| Clean | The first and last digits that aren't 0 found by scanning words ([`CNumber::PrivateFindEnds`]). |
| Zeroing a range | Masks from tables ([`CNumber::PrivateZeroPositions`]): no shifts by a variable count, which the W65C816 does a bit at a time. |

The digits were once a `char` each.  They are packed because the W65C816 has a decimal mode, in which its add works on
four packed digits at once.  A measurement on the W65C816 simulator of 2026-10-30 had TestNumber at 70.3 thousand
million instructions with a digit a char and 13.0 thousand million in packed BCD.  It wasn't run again for this page.

### Operations

Each operation changes the number it is called on and returns it, so calls chain.

| Group | Functions |
|---|---|
| Arithmetic | Add, Subtract, Multiply, Divide, Increment, Decrement, Negate, Absolute, Inverse, Squared, Cubed |
| Powers and roots | Power, Root, SquareRoot, CubeRoot, Exponential, Logarithm to a base, NaturalLogarithm, CommonLogarithm, BinaryLogarithm |
| Angles | Sine, Cosine, Tangent, ArcSine, ArcCosine, ArcTangent, the three hyperbolic ones, DegreesToRadians, RadiansToDegrees |
| Parts | Integer, Fractional, Truncate to a number of decimals, Shift by decimal places, RoundSignificant |
| Compares | Equals, GreaterThan, LessThan and their or-equals forms, IsZero, IsOdd, IsNegative |
| Truth | LogicalNot, LogicalOr, LogicalAnd: anything but 0 is true, and the answer is 1 or 0 |

Modulus, Floor and Ceiling are declared too and are wrong or unfinished, so they aren't in the table.  [Not
done](#not-done) has them, with the faults of the functions that are.

**Add and subtract** look at the two signs and then add or subtract the digits.  The other number's decimals below
this number's last one are left out, with underflow set if any isn't 0.  A carry past the top digit is an overflow.

**Multiply** works in a number three decimals longer than the result, so the digits that will be cut still carry into
the ones kept.  For each digit of the multiplier it adds that multiple of the multiplicand, shifted to the digit's
place.  The nine multiples are made only as digits ask for them, each by one add to the one before.  The work is the
number of digits in one number times the words in the other.

**Divide** is long division, a digit at a time from the top.  Each digit is found by taking the divisor off until it
borrows and adding it back once.  It stops when nothing is left or when the decimals run out, and sets underflow in
the second case.

**Roots.**  A root that is a whole number, SquareRoot and CubeRoot among them, is Newton's method
([`CNumber::PrivateIntegerRoot`]).  It starts at 1, works three decimals longer than the number, and stops when two
steps agree to the number's own decimals.  Every step has a power and a divide in it.  Any other root is e to the
logarithm divided by the root.

**Powers.**  A power that is a whole number is made by squaring and multiplying ([`CNumber::PrivateIntegerExponent`]):
the power's bits are taken one at a time, so a power of 1,000 is about 15 multiplies.  A negative one is the inverse
of the positive.  Any other power is e to the logarithm times the power, worked with twice the decimals.

**Exponential** splits the number.  e to the whole part is a whole number power of e.  e to the fraction is the series
1 + x + x * x / 2 and so on, with as many terms as there are working decimals.

**Logarithm** to a base finds the whole part by multiplying or dividing by the base until the number is between 1 and
the base.  It then finds the fraction a binary digit at a time: square the number, and if it has passed the base,
divide by the base and add that binary place to the answer.  NaturalLogarithm does this to base e with three or more
decimals to spare.  The base must be 1 or more.

**Sine and cosine** take whole turns off the angle, fold it into a quarter turn and sum the Taylor series, working six
decimals longer plus the number's whole number digits ([`NUMBER_TRIGONOMETRY_GUARD_DECIMALS`]).  So the sine of a very
large angle is still right: the sine of 100,000,000,000,000,000,000 came out as -0.6452512852657808, which is correct.
Tangent is the sine over the cosine.

**ArcTangent** inverts a number above 1, halves the angle three times so the series converges quickly, sums the series
and multiplies by 8.  ArcSine is the arc tangent of x over the square root of 1 - x * x, and ArcCosine is a quarter
turn less the arc sine.  The hyperbolic sine and cosine are made from exponentials.

### What it costs

The times below are for one call on a default number of about 20 digits, in a 32 bit Debug build on the machine this
page was written on.  They moved by a factor of two between runs.  Read them as sizes, not as measurements.

| Operation | Microseconds |
|---|---|
| Add | 0.3 |
| From text | 1 |
| To text | 6 |
| Multiply | 6 to 9 |
| Divide | 20 to 50 |
| Sine, hyperbolic tangent | 500 to 1,200 |
| Square root | 600 to 1,600 |
| Common logarithm | 1,200 to 1,600 |
| Natural logarithm, exponential, arc tangent | 2,000 to 3,700 |
| Cube root | 3,500 to 4,400 |
| A power that isn't a whole number | 15,000 to 19,000 |

The simple operations are quick enough for anything.  The others are thousands of multiplies and divides each, and a
power that isn't a whole number is a logarithm and an exponential at twice the decimals.  They suit a value worked out
once, not a loop.

### To text and to other types

[`CNumber::Print`] appends the plain digits: `123000000000`, `0.00001`, `-12.5`.  An error prints as its name.  A
number that isn't clean has ` (Unclean!)` after it, which is how a fault in the arithmetic shows.

[`CNumber::PrintFloating`] writes the way a float is written, for the float printer:

| Number | Text |
|---|---|
| 1234.5 | `1234.5` |
| 1 | `1.` |
| 12,345,678 | `12345678.` |
| 12,300,000 | `1.23e+7` |
| 123,000,000,000 | `1.23e+11` |
| 0.0001 | `0.0001` |
| 0.00001 | `1.e-5` |
| An overflow | `inf` or `-inf` |
| A not-a-number, a division by zero | `nan` |

A whole number is written out if its last digit that isn't 0 is its units, or if it has 8 digits or fewer and at most
three zeros at its end.  A fraction is written out if it starts in its first four decimals.  The rest get an exponent.
The function returns false for an error.

[`CNumber::IntValue`] gives an [`int32`] and drops the fraction.  [`CNumber::FloatValue`] and [`CNumber::DoubleValue`]
give floats.  Both kinds are right only for values that fit: see [Not done](#not-done).

### Who uses it

- [`CTextParser::GetNumber`], and through it the JSON and YAML parsers and the markup tree's number attributes
  ([Parsers and Markup](parsers-and-markup.md)).
- [Calculator](#calculator): every value in it is a default [`CNumber`].
- [The float printer](#printing-a-float), which is why a string can't have a float appended before NumberInit.
- GerberLib, for the coordinates and the macro values of a Gerber file, which it mostly turns into doubles at once.
- StandardLib, as a field type of an object ([`PT_Number`]).

The only program that calls [`NumberInit`] outside the tests is the HCP65's DeviceROM.

## Constants and sizes

[`Numbers.h`] has three kinds of thing.

- **Sizes.**  [`KB`], [`MB`] and [`GB`] are written after a number: `16 KB` is 16,384.  Each is a multiply by a `long
  long`, so the result is 64 bits wide on every target.
- **Constants as floats**: [`N_PI`], [`N_E`], [`N_SQRT2`], the logarithms [`N_LN2`], [`N_LN10`],
  [`N_LOG2E`] and [`N_LOG10E`], and [`N_2_SQRTPI`], two over the square root of pi.
  [`N_PI_64`] is pi as a double.  [`Deg2Rad`] turns degrees into radians and [`Deg2Dot`] gives the cosine of an angle
  in degrees, the value a dot product is compared with.
- **Tolerances.**  [`SMALL_NUMBER`] is 0.00001, what two floats may differ by and still be equal.
  [`BINARY_PRECISION`] is -16, the binary place a vector's Fix rounds its elements to.  [`LARGE_NUMBER`] is
  10,000,000.

[`CORRUPT_MEMORY`] is also here: the address below which a pointer is taken to be bad, 16 KB on the hosts.
StandardLib's pointers and the logger compare a pointer with it before they use it.

## Integer helpers

[`IntegerHelper.h`] is some hundred small functions.  The table groups them and names the ones the code uses most.

| Group | Functions | Notes |
|---|---|---|
| Bits in an array | [`GetBit`], [`SetBit`], [`SetBits`], [`CopyBits`], [`CountBits`] | Bit 0 is the lowest bit of the first byte.  [`GetBitReverseHiLo`] and [`CopyBitsReverseHiLo`] count from each byte's highest bit.  [`CountBitsSingly`] is a slow CountBits to test it against. |
| Two and four bits | [`GetCrumb`], [`GetNybble`] | The two or four bits at an index in an array, counted from the low end of the first byte: byte 0x1B holds the crumbs 3, 2, 1, 0. |
| Finding a bit | [`FindFirstSetBit`], [`FindFirstClearBit`], [`FindLastSetBit`], [`FindLastClearBit`], [`FindNextSetBit`], [`FindNextClearBit`] | The length is in bits.  They return [`ARRAY_ELEMENT_NOT_FOUND`] when there is none.  On the W65C816 the First and Last ones are assembly in Libc65. |
| Large arrays | [`GetBitLarge`], [`SetBitLarge`], [`FindFirstSetBitLarge`], [`FindFirstClearBitLarge`], [`FindLastSetBitLarge`], [`FindLastClearBitLarge`], [`FindNextSetBitLarge`], [`FindNextClearBitLarge`] | The same with [`lsize`] counts, for more bits than a [`size`] counts on the W65C816. |
| Flags | [`SetFlagByte`], [`SetFlagShort`], [`SetFlagInt`], [`SetFlagLong`], [`SetFlagSize`], [`FixBool`] | Set or clear the bits of a mask by a bool.  FixBool makes a number or a pointer into exactly true or false. |
| Powers of two | [`GetPowerOf2SizeUp`], [`GetPowerOf2SizeDown`], [`GetPowerOf2SizeAuto`], [`GetLogBase2`], [`IsPowerOfTwo`] | Up is the smallest power not below the number and Down the largest not above.  Auto goes down from one and a half times the number: 682 gives 512 and 683 gives 1,024.  [`TruncateLowBits`] and [`GetBestHighBit`] are a second pair that round down and up: 5 gives 4 and 8. |
| Alignment | [`CalculateStride`], [`CalculateOffset`] | A size rounded up to a multiple of the alignment (5 at 4 is 8), and how far an offset is past one. |
| Bytes | [`GetLowByte`], [`GetHighByte`], [`SetLowByte`], [`SetHighByte`], [`GetHighNybble`], [`GetLowNybble`], [`GetByte`] | The halves of a 16 bit word and of a byte.  The processor simulators use them most. |
| Byte order | [`ReverseShortEndianness`], [`ReverseIntEndianness`], [`ReverseLongEndianness`], [`ReverseEndianness`], [`ReverseBytes`] | ReverseEndianness takes a pointer and a size of 2, 4 or 8, and does nothing for another size.  ReverseBytes reverses any length. |
| Compares for a sort | [`CompareByte`], [`CompareShort`], [`CompareInt`], [`CompareSize`], [`CompareLong`]; largest first, [`CompareByteReverse`], [`CompareShortReverse`], [`CompareIntReverse`], [`CompareLongReverse`] | They take two pointers and return -1, 0 or 1, as `#!text qsort` wants.  CompareByte compares signed bytes. |
| Swapping | [`SwapInt16`], [`SwapUint16`], [`SwapInt32`], [`SwapUint32`], `#!text SwapInt`, [`SwapByte`], [`SwapSize`], `#!text SwapBit` | Exchange the values at two pointers.  SwapBit exchanges two bits of one byte or 16 bit word. |
| Finding a value | [`FindFirstInt`], [`FindFirstByte`] | The index of the first element equal to the one given, by a linear search.  FindFirstInt returns [`ARRAY_ELEMENT_NOT_FOUND`] when there is none and FindFirstByte, which takes an [`lsize`] length, [`ARRAY_LARGE_ELEMENT_NOT_FOUND`]. |
| Small arithmetic | [`Min`], [`Max`], [`Absolute`], [`IntAbs`], [`SquareRoot`], [`LargestInt`], [`CountDigits`] | Min and Max are for [`size`].  The integer SquareRoot is the root rounded down, found by halving a range, and -1 for a negative number.  CountDigits is the number of decimal digits.  IntAbs is Absolute for an [`int32`]. |
| BCD | [`BCDAdd`], [`BCDSubtract`] | [Packed BCD](#packed-bcd) above. |

There is no arithmetic that checks for overflow.  Nothing here adds or multiplies two integers and says whether the
result fitted.

Some answers at the edges are not what the name promises.  [`IsPowerOfTwo`] of 0 is true.  [`CountDigits`] of 0 is 0,
and so is CountDigits of the most negative number of each width.  [`Absolute`] of the most negative number is that
number.  [`GetPowerOf2SizeUp`] and [`GetBestHighBit`] of a number above 2,147,483,648 are 0, because the answer
doesn't fit.  All of these were seen in a test program.

[`IsWhitespace`] in [`CharHelper.h`] is true for a space and a tab, and for a newline and a carriage return unless the
caller says not.  It is false for a form feed and a vertical tab.

## Float helpers

**Comparing.**  [`FloatEqual`] is true when two floats differ by no more than a tolerance, [`SMALL_NUMBER`] if none is
given.  The others use [`SMALL_NUMBER`] too:

| Test | Floats | Doubles | True when the first is |
|---|---|---|---|
| Greater | [`FloatGreaterThan`] | [`DoubleGreaterThan`] | above the second by more than the tolerance |
| Less | [`FloatLessThan`] | [`DoubleLessThan`] | below it by more than the tolerance |
| Greater or equal | [`FloatGreaterThanOrEqual`] | [`DoubleGreaterThanOrEqual`] | above it, or below by no more than the tolerance |
| Less or equal | [`FloatLessThanOrEqual`] | [`DoubleLessThanOrEqual`] | below it, or above by no more than the tolerance |

FloatEqual has a form for doubles, and `#!text LongDoubleEqual` is it for a [`float128`].

The tolerance is a difference, not a ratio.  So 1 and 1.000009 are equal, and 10,000,000 and 10,000,001 aren't, though
as floats they are nearer to each other in proportion.  A compare of large values needs its own tolerance.
[`Float32ToleranceForDecimals`] and [`Float64ToleranceForDecimals`] give the tolerance for a number of decimals: 0.001
for 3.

**Rounding to a binary place.**  [`TruncateFloat`] and [`RoundFloat`] take a float and a binary exponent, and give the
float as a multiple of two to that exponent.  An exponent of 0 gives a whole number, -1 a multiple of a half and 2 a
multiple of four.  They work on the float's bits, clearing the mantissa bits below the place.

- TruncateFloat goes toward zero: 5.75 at 0 is 5 and -5.75 is -5.
- RoundFloat adds half the place first, away from zero: 2.5 at 0 is 3 and -2.5 is -3.

A vector's Fix rounds its elements with [`BINARY_PRECISION`], to multiples of 1/65,536, so values that differ only by
rounding become equal.  The double forms are wrong for negative values ([Not done](#not-done)).

**The rest** are small formulas.

- [`NormaliseFloat`] gives where a position is in a range, and [`InterpolateFloat`] the value between two at a
  position.  Given a minimum and a maximum, NormaliseFloat's answer goes from 0 to 1; given only a size, from -1 to 1.
  [`NormaliseDouble`] and [`InterpolateDouble`] are the same for doubles.
- [`SwapFloat`] exchanges two floats.
- [`det2x2`] and [`det3x3`] are determinants.
- [`CosSinDegrees`] gives a cosine and sine that are exactly 0, 1 or -1 at multiples of 90 degrees.
- [`minf`] and [`maxf`], [`Square`] and the float [`SquareRoot`] are what their names say.
- [`FloatWholeNumbers`] counts the digits before the decimal point and stops at 8.

**A value for "no number".**  [`Float32NotANumber`] and [`Float64NotANumber`] return the float whose bits are all
ones, kept in [`gf32Nan`] and [`gf64Nan`].  [`IsNotANumber`] is true for that one pattern only.  It is a mark a
program puts in a float to say nothing is there, and it is not a test for a not-a-number from arithmetic: the square
root of -1 and 0 / 0 both gave false.

## Printing a float

[`FloatToString`] and [`DoubleToString`] in [`FloatPrinter.h`] write a float into the caller's buffer.  Appending a
float to a [`CChars`] goes through them.

**The method** is exact.  A float is a whole number times a power of two, and every such value has an exact decimal
expansion.  The printer makes a [`CNumber`] big enough for it, adds the power of two for each set bit of the mantissa,
and has the float's value to its last digit.  It then rounds that to 9 significant digits for a `float` and 17 for a
`double`, and writes it with [`CNumber::PrintFloating`].

Nine and seventeen digits are enough to read any float back as the same float.  Three thousand floats and three
hundred doubles were printed and read back with the C library, and all came back the same.

**It isn't the shortest text that reads back.**  0.1f prints as `0.100000001` and 0.3 as `0.29999999999999999`, where
`0.1` and `0.3` would read back the same.  A caller who wants the short form asks for a number of decimals.

| Call | Text |
|---|---|
| 1.0f | `1` |
| 1.5f | `1.5` |
| 0.1f | `0.100000001` |
| 123456789.0f | `123456792` |
| 1e10f | `1.e+10` |
| 1e-10f | `1.00000001e-10` |
| 0.0f, -0.0f | `0` |
| An infinity | `inf`, `-inf` |
| 3.14159274f to 2 decimals | `3.14` |
| 1.0f to 3 decimals | `1.000` |
| 999.999f to 2 decimals | `1000.00` |
| 2.5f to 0 decimals | `3` |
| 1.5f with the f | `1.5f` |
| 1.0f with the f | `1.f` |

**Decimals.**  With a number of decimals the value is rounded to them, halves away from zero, and zeros are added to
make up the count.  Without, a `.` left at the end is taken off.

**The f.**  The last argument asks for a float literal as C++ writes one: the `.` is kept and an `f` is added for a
`float`.  For a `double` nothing is added and the `.` is kept.  Zeros aren't added in this form, whatever decimals are
asked for.

**What can go wrong.**

- [`NumberInit`] must have been called.  If not, the function logs an error and returns [`NULL`], with the buffer as
  it was.
- Text longer than the buffer is cut with no sign of it.
- A not-a-number writes nothing to the buffer at all ([Not done](#not-done)).

**It is slow**, because it is exact.  0.1f took about 700 microseconds, 1e-30f about 5,000, and the double 1e-300
about 150,000: a seventh of a second, as its expansion has more than 300 decimals.  The C library printed the same
double in about one microsecond.  So it suits a log line or a saved file, not a table of a million values.

[`LogString.h`] has functions of the same two names that take only the value and return a text from the logger's ring
of buffers ([Errors and Logging](errors.md#strings-for-a-message)).  They call these.

## Fixed point

[`FixedPoint.h`] is for arithmetic that must give the same answer in every build.  Floats don't: an optimised build
can join a multiply and an add into one step that rounds once, so its last bits differ from a Debug build's.  Integers
do.  The rasterisers and the font code use it so a shape covers the same pixels in every build.

**Division with a stated rounding.**  C++ division rounds toward zero, which is rarely what geometry wants.

| Function | 7 / 2 | -7 / 2 |
|---|---|---|
| [`DivideRound`]: to the nearest, halves away from zero | 4 | -4 |
| [`DivideFloor`]: down | 3 | -4 |
| [`DivideCeiling`]: up | 4 | -3 |

**From a float.**  [`FixedFromFloat`] gives a float as a whole number of a count of fraction bits: 384 is 1.5 with 8
bits.  [`FloatToIntScaled`] multiplies by any scale: 0.5 by 255 is 128.  Both round to the nearest with halves upward.

**[`SFixed`]** is a fixed point number as a type.  `SFixed<M, N, BITS>` holds an integer of type M that counts units
of 1 / 2^BITS, and N is a wider type for its products.  The count of bits is part of the type, so the compiler refuses
a sum of two numbers of different formats.

- [`SFixed::FromInt`], [`SFixed::FromFloat`] and [`SFixed::FromRaw`] make one; `ToFloat` and `ToDouble` read it.
- [`SFixed::Floor`], [`SFixed::Ceiling`] and [`SFixed::Round`] give a whole number, and [`SFixed::Fraction`] the part
  above the floor.
- Adding, subtracting and comparing need the same format.
- **Multiplying loses nothing.**  The product of a format of A bits and one of B bits is a new type with A + B bits,
  in the wider integer.  [`SFixed::To`] then brings it to the format wanted, rounding to the nearest, and
  [`SFixed::ToFloor`] rounding down.
- [`SFixed::DivideRound`] and [`SFixed::DivideFloor`] give a quotient with A - B bits.

The formats are named where they are used: a rasteriser's sub-pixel position has 4 or 8 bits and its areas 16, and a
TrueType font's fixed number is 16.16 and its 2.14.

## Random numbers

[`CMersenneTwister`] is the MT19937 generator: 32 bit numbers, a state of 624 words (2,500 bytes an object), and a
sequence far longer than any program uses.

**Seeding.**  [`CMersenneTwister::Init`] with a seed starts a sequence that is the same every time.  With no seed it
mixes the time, the processor clock and an address from the stack, so two generators made one after the other differ.
That seed can be guessed.  Nothing here is fit for keys, tokens or anything else that must not be predicted.

**The same on every target.**  The generator is BaseLib's own code and uses only 32 bit integer arithmetic, so a
seeded sequence doesn't depend on the target or its C++ library.  Seed 5,489 gives 3,499,211,612 and then 581,869,302
on the hosts, and the compiler's tests check the same numbers from code compiled for the W65C816.  A test, a generated
map or a simulation that is given a seed repeats.

**A range.**  [`CMersenneTwister::Next`] with a least and a greatest value returns a number from the first to the
second, both included.  It throws away the few 32 bit numbers that would make some values likelier than others, so
every value is equally likely.  A greatest value not above the least returns the least.

[`CRandom`] is a wrapper of a [`CMersenneTwister`] with only the range form.  It gives the same numbers for the same
seed.  The code outside the tests uses [`CRandom`].

| Use | Seed |
|---|---|
| [`CArrayBlockBase::Shuffle`], when it isn't given a generator | none: a different order each run |
| The index tree's random eviction ([`CIndexTreeEvictionStrategyRandom`]) | given by its maker |
| MicroprocessorLib's circuit simulation, for the state chips power up in | given, so a run repeats |
| SupportLib's tile map generator | its caller's generator, or none |
| The IDE, for a new project's GUID | the time and a count |

## Noise

[`Noise.h`] gives a value for a point in space that looks random and is the same every time for the same point and
seed.  The functions need no setup and keep nothing between calls.  ProceduralLib's solid textures are made from them.

| Function | What it gives |
|---|---|
| [`NoiseHash`] | 32 bits from three whole coordinates and a seed.  [`NoiseHashUnit`] is the same as a float from 0 to just under 1. |
| [`GradientNoise`] | Smooth noise from -1 to 1 that is 0 at every whole point (Perlin's improved noise).  It can also return its slope. |
| [`FractalNoise`] | Several octaves of gradient noise added, each at twice the frequency and half the strength of the one before. |
| [`CellularNoise`] | Space cut into cells around scattered points (Worley's noise): the distances to the nearest and the second nearest point, and a number for the cell ([`SCellularNoise`]). |

**Fractal noise** has three kinds ([`EFractalNoise`]).  [`FN_Sum`] adds the octaves as they are.  [`FN_Turbulence`]
adds their absolute values, which gives creases.  [`FN_Ridged`] turns the creases into ridges.  Each octave has its
own seed and is moved off the whole points, so the octaves' zeros don't line up.

**Cellular noise** puts one point in each unit cube, placed by the cube's hash.  It searches the 27 cubes around the
point asked for, and further only when the nearest point found could still be beaten.

**Filtering.**  Noise finer than a pixel flickers when the view moves.  FractalNoise and CellularNoise take a width,
the size of the area the value stands for, in the noise's own units.  [`NoiseKept`] says how much of a pattern of that
size survives: all of it at a width of 0, none from two and a half units, smoothly between.  An octave that is too
fine is replaced by its mean value, so a texture fades to its average colour with distance and doesn't change
brightness.

The gradient noise takes the dot product with its twelve directions by adding and subtracting, with no multiply, which
matters on the 65C64 and the W65C816.

## Sparse matrices

Two classes hold a large matrix of doubles that is mostly zeros, and four functions solve equations with them.  They
exist for SupportLib's mesh unwrapping, which finds texture coordinates for every vertex of a mesh at once: thousands
of unknowns, and a handful of numbers a row.

**[`CFloat64SparseMatrix`]** is a list of entries: a row, a column and a value each, in three arrays.  Entries are
added in any order, and two at the same place add up.  It can multiply a vector by the matrix or by its transpose,
which is all an iterative solver needs.  Reading one element ([`CFloat64SparseMatrix::Get`]) scans every entry, so it
is for tests.

**[`CFloat64SkylineMatrix`]** holds the lower half of a symmetric matrix.  For each row it keeps the run from the
row's first column that isn't zero to the diagonal, with the rows end to end in one array.  That shape is what a
Cholesky factor needs: factoring fills zeros in only inside those runs.  [`CFloat64SkylineMatrix::Factor`] factors it
in place and returns false if the matrix isn't positive definite, and [`CFloat64SkylineMatrix::Solve`] then solves for
a right hand side.

| Solver | For | Method |
|---|---|---|
| [`Float64SparseSolve`] | A x = b, A symmetric and positive definite | Conjugate gradients.  Returns the number of steps, or -1 if it didn't reach the tolerance. |
| [`Float64SparseLeastSquares`] | The x that makes A x nearest to b | Conjugate gradients on the normal equations, without forming A'A. |
| [`Float64SparseLeastSquaresDirect`] | The same | Forms A'A as a skyline matrix, factors it and solves.  One call. |
| [`CFloat64SparseLeastSquares`] | The same, for several b | Factors once in Init; each Solve is then two passes over the factor. |

**Ordering.**  How long the skyline's runs are depends on the order of the unknowns.  [`Float64SparseColumnOrder`]
puts them in reverse Cuthill-McKee order, which keeps unknowns that share an equation near each other, and the direct
solvers use it without being asked.

**Who uses which.**  The conformal unwrap calls Float64SparseLeastSquaresDirect.  The rigid unwrap makes a
[`CFloat64SparseLeastSquares`] once and solves with it for each axis.  Only the tests call the two conjugate gradient
solvers.  A direct solve fails, returning false, when the columns of A aren't independent.

[`CFloat64SkylineMatrix::Add`] doesn't check that an element is inside its row's run.  This is read from the code.

## Calculator

The calculator turns the text of an expression into a tree and works out its value.  Its operator table can be
replaced, so the same parser reads another notation.

### Its classes

| Class | What it does |
|---|---|
| [`CCalculatorSymbols`] | The table of operators: each one's text and its precedence. |
| [`CCalculatorParser`] | Reads text with a [`CTextParser`] and returns an expression or a variable's definition. |
| [`CCalculator`] | Builds the tree from a list of operators and operands, keeps the variables and the error text, and evaluates. |
| [`CCalcExpression`] and its classes | The tree: a constant ([`CCalcConstExpression`]), a variable ([`CCalcVariable`]), a unary or a binary operation ([`CCalcUnaryExpression`], [`CCalcBinaryExpression`]), brackets ([`CCalcParentheses`]). |
| [`CCalcVariableDefinition`] | A name and the expression it stands for. |
| [`CCalculatorVariables`] | Every expression and definition added, which it owns, and the definitions by name. |
| [`CCalculatorError`] | The error text. |

```text
cSymbols.Init(false);
cCalculator.Init(&cSymbols);
cParser.Init(&cCalculator);

cCalculator.Add(cParser.Parse("x = 3 * 2"));
cCalculator.Add(cParser.Parse("y = x + 1"));
cCalculator.Add(cParser.Parse("x * y"));
cResult = cCalculator.Eval();                 42
```

### Operators

[`CCalculatorSymbols::Init`] with false fills the table below.  With true, or nothing, the table is empty and the
caller fills it with [`CCalculatorSymbols::SetOperator`], giving each operator of [`ECalcOperator`] a text and a
level.

The lower the level, the tighter the operator binds.

| Level | Operators | Meaning |
|---|---|---|
| 0 | `+` `-` before a value | The sign. |
| 1 | `^^` | Power.  It has a symbol and nothing works it out: an expression with it is an error. |
| 2 | `++` `--` `!` `~` | One more, one less, logical not, bitwise not.  All are written before their value. |
| 3 | `/` `%` | Divide, modulus. |
| 4 | `*` | Multiply. |
| 5 | `+` `-` | Add, subtract. |
| 6 | `<<` `>>` | Shifts. |
| 7 | `<` `>` `<=` `>=` | Compares. |
| 8 | `==` `!=` | Equal, not equal. |
| 9 | `&` | Bitwise and. |
| 10 | `^` | Bitwise exclusive or. |
| 11 | `|` | Bitwise or. |
| 12 | `&&` | Logical and. |
| 13 | `||` | Logical or. |
| 14 | `=` | Assignment: only after a name at the start of the text. |

**Operators of the same level group from the left.**  `10 - 3 - 2` is `(10 - 3) - 2`, and `5 > 3 > 1` is `(5 > 3) >
1`, which is 0.

**Divide binds tighter than multiply.**  That is not C's rule, where they are equal.  `2 * 6 / 3` is `2 * (6 / 3)`,
and `4 * 2 / 8 * 3` is `(4 * (2 / 8)) * 3`.  With whole answers nothing shows.  With lost decimals it does: the order
decides which division is cut.  Whether `%` is meant to bind tighter than `*` too the code doesn't say; with modulus
not working there is nothing to see.

The rest follows C: shifts below sums, compares below shifts, `&` below `==`.  So `1 & 3 == 3` is `1 & (3 == 3)`, as
it is in C.

### Parsing

[`CCalculatorParser::Parse`] takes text, or a [`CTextParser`] that is already part of the way through a text.  It
reads one expression and returns it, and the caller gives it to [`CCalculator::Add`].

1. If the text starts with a name and the assignment symbol, what follows is that name's definition.
2. It then reads operators and operands in turn into a list: any number of operators, then one operand, and again.
3. An operand is an expression in brackets, a number or a name.
4. It stops at the first thing that is none of these, and builds the tree from the list.

An operator's text is tried in the order of [`ECalcOperator`], which has the two-character operators first.  So `--2`
is "one less than 2" and is 1, and `3--2` is an error.  A space parts them: `2 - -3` is 5.

**Numbers.**  A number is hexadecimal with `0x` in front, or a decimal read by [`CTextParser::GetNumber`], with an `L`
allowed after it.  There are no exponents, no octal and no binary: `1e5` and `0b101` are errors, and `077` is 77.

**Building the tree** ([`CCalculator::BuildExpression`]) works on the list.

1. A `+` or `-` that starts the list or follows another operator is marked as a sign.
2. The operator with the lowest level is found, the leftmost if there are several.
3. A unary operator takes the operand on its right, a binary one the operands on both sides, and the three or two
   items become one.
4. This repeats until one item is left.

If the item beside an operator isn't an operand, that is an error.  It means two signs can't follow each other: `- -2`
and `!!1` are errors, though `-(-2)` is 2.  `!-1` works, because the sign has the lower level and is taken first.

**What is left unread.**  Parse stops without an error at text it doesn't know, once it has an expression: `3 $` is 3
and `1,5` is 1.  A caller that wants the whole text used must look at where its [`CTextParser`] stopped.

### Evaluating

[`CCalculator::Eval`] with an expression works out that expression.  With none it works out the last expression added,
passing over definitions.  It returns a [`CNumber`] of the default size, and a not-a-number if there is an error or
nothing to evaluate.

Every value is a decimal number, so sums are exact where a float's aren't: `0.1 + 0.2 == 0.3` is 1.  Division is cut
at 16 decimals: `1 / 3 * 3` is 0.9999999999999999.

| Operators | How they are worked out |
|---|---|
| `+` `-` `*` `/` | [`CNumber`] arithmetic. |
| Compares | 1 or 0. |
| `&&` `||` `!` | Anything but 0 is true.  Both sides are always worked out. |
| `&` `|` `^` `~` `<<` `>>` | On the values as [`int32`]s, with the fraction dropped. |
| `++` `--` | The value plus or minus 1.  Nothing is stored: there is nothing to store to. |

A division by zero and an overflow are not calculator errors.  The answer is a number with that flag set, and the
caller tests it.

### Variables

A definition is kept as its expression, not as a value.  A [`CCalcVariable`] looks its name up when it is evaluated
and evaluates the definition's expression then.  So a definition may come after the expression that uses it, and all
that matters is that it is there when Eval is called.

```text
x + 1
x = 4          Eval of the first line is 5
```

A name with no definition is an error, `Variable [x] is not assigned.`, and the value is a not-a-number.

A name can be defined once.  A second definition of the same name is refused by the map with a logged error, and the
first stays.

### Errors

The calculator has one error text ([`CCalculatorError`]).  Each error is appended to it, with nothing between two
messages.

- [`CCalculator::HasError`] and [`CCalculator::GetError`] read it, and [`CCalculator::ClearError`] empties it.
- While it holds an error, every later Parse fails too and Eval returns a not-a-number.  It must be cleared before the
  calculator is used again.
- Text that can't be parsed adds `Cannot evaluate expression [` and the text.
- A list that can't be built into a tree adds a message with the list as it began and as it stood when it stopped.

A calculator is made to pass its errors on or not.  By default each message also goes to [`gcUserError`], which logs
it as a fatal error and keeps the first ([Errors and Logging](errors.md#users-error)).  A program that shows the
error itself gives Init false for this.

### Who uses the calculator

GerberLib does, for the arithmetic in a Gerber file's aperture macros.  It fills its own table: `x` is multiply, there
are no compares or bit operators, and the levels are its own.  It parses with [`CCalculatorParser`] and then walks the
tree itself with its macro's variables.  It doesn't call Eval.

Nothing else does: not the assembler, the IDE or LogiCim.

## Tests

TestBaseLib has a file for each part.

| Test | What it checks |
|---|---|
| TestNumber | Add, subtract, multiply and divide; making numbers from text and the constants; the errors; whole number powers, powers, roots; the natural logarithm and the exponential; the sines, the arc functions and the hyperbolic ones against known digits; copying between sizes; underflow; IntValue and DoubleValue; the packed layout. |
| TestCalculator | Each kind of operator, signs, names, definitions and their evaluation, a parser of the caller's, a table of the caller's, precedence, brackets and shifts. |
| TestFloatPrinter | Floats across their whole range at nine digits and doubles at sixteen, rounding to decimals of positive and negative values, the smallest floats, and that the scratch memory is given back. |
| TestIntegerHelper | Finding bits, each finder against [`GetBit`] bit by bit, the Large forms, counting and setting bits, byte order, BCD adds and subtracts. |
| TestFloatHelper, TestNumbers | Truncating and rounding floats and doubles, and the compares with a tolerance. |
| TestFixedPoint | The three divisions, the conversions, rounding, the integer square root and [`SFixed`]. |
| TestNoise | The hash, the filter, gradient noise's values and slope, fractal noise with and without a width, cellular noise and its cell edges. |
| TestFloat64SparseMatrix | Multiplying, both conjugate gradient solvers, the skyline factor, the ordering and the direct solve. |

HCP65's TestBaseLib65 runs TestBaseLib's tests compiled for the 65C64 and the W65C816.

What has no test:

- [`CMersenneTwister`] and [`CRandom`] in TestBaseLib.  The sequence and the range are checked only by the compiler's
  tests, which compile the generator for the W65C816 and compare it with the host.
- [`IsWhitespace`].
- [`CNumber::Init(float32)`] past four values, all between 0.06 and 800.  The faults below are outside that.
- The rounding of negative doubles.
- A not-a-number given to the float printer, and the smallest doubles.
- The calculator's modulus and power, two signs in a row, a name defined twice or by itself.  TestCalculator has a
  test of the logical not that nothing calls.
- A root or a power of 0, of a negative number or of an error.

## Not done

Each fault below was seen in a test program written for this page, unless it says it is read from the code.

### In CNumber

- **A root can run for ever.**  [`CNumber::PrivateIntegerRoot`] loops until two steps are equal and has no count of
  steps and no test for an error.  The square root of a negative number, of a not-a-number and of the largest number a
  size holds never returned.  Nor did the cube root of 0, or the root 0 or -1 of 2.  A program that takes a root of a
  value it was given must test the value first.
- **A power of an error can write outside the number.**  An error copied to another size keeps only its flags; its
  first and last digits are whatever the scratch memory held.  [`CNumber::Exponential`] doesn't test for an error and
  uses them.  -8 to the power 0.5 gave 1 with no flag in one run and crashed in [`CNumber::PrivateZeroPositions`] in
  another.  0 to the power 0.5 gave 1.
- **A whole number power past 32,767 is wrong.**  The power is narrowed to an [`int16`].  1.00001 to the power 40,000
  gave 0.7746385672816767, which is the power -25,536, and to the power 65,536 gave 1.  The power 32,768 never
  returned: negated, it is still negative as an [`int16`], and the loop that halves it never reaches 0.
- **Negative zero.**  -1 + 1, -1 - -1 and the negation of 0 give a zero with its negative flag set.  It prints as `-0
  (Unclean!)` and doesn't equal 0.
- **[`CNumber::Modulus`] does nothing.**  It returns the number as it was: 7 modulus 3 is 7.
- **[`CNumber::Floor`] and [`CNumber::Ceiling`] are wrong below zero.**  Floor drops the fraction, so the floor of
  -1.5 is -1.  Ceiling drops it and adds 1, so the ceiling of -1.5 is negative zero.
- **[`CNumber::Init(float32)`] is right only for small exponents.**  The power of two for a bit is made only for
  exponents from -31 to 30; past them it is left unset, and 31 shifts into the sign.  -0.0f makes a negative zero.  A
  float's lowest bit is 23 places below its highest, so a float below about 0.004 can have one.  4,294,967,296 became
  0, 1e10f became 1,410,065,400, 0.001f became a not-a-number and 1e-12f became 0.
- **[`CNumber::Init(int32)`] of the most negative number** makes a number whose digits aren't digits.
- **Roots come out short.**  The cube root of 27 is 2.9999999999999999, of 8 is 1.9999999999999999, and of 1 is
  0.9999999999999999.  The root 0.5 of 2, which is 4, is 3.9999999999999999.  The arithmetic cuts, and nothing rounds
  the answer.
- **A negative root is wrong.**  The root -2 of 4 gave -0.5.  It should be 0.5.
- **The logarithms to base 10 and 2 lose their last digits.**  [`CNumber::Logarithm`] has no decimals to spare, where
  the natural logarithm has three.  The common logarithm of 2 came out as 0.3010299956639785 and should end 9811.
- **The sized [`CNumber::Half`] makes 2.**  The form with the two counts sets the units digit to 2.  The plain form
  makes 0.5.  Nothing calls the sized form.
- **[`CNumber::IntValue`] wraps.**  3,000,000,000 gave -1,294,967,296.  [`CNumber::DoubleValue`] is wrong above about
  18,000,000,000,000,000,000, because it goes through a [`uint64`].
- **[`CNumber::SetDigit`] cleans the wrong side when it sets a digit to 0.**  123 with its hundreds set to 0
  printed `023 (Unclean!)`.
- **The logical functions and Ceiling are right only at the default size.**  [`CNumber::LogicalNot`],
  [`CNumber::LogicalOr`], [`CNumber::LogicalAnd`] and [`CNumber::Ceiling`] make their 0 and 1 with the plain forms,
  which write a default sized number over this one or over a smaller working number.  This is read from the code.
- **A logarithm to base 1 never returns.**  Nor, by reading, does a negative whole number power of ten digits or
  more.
- **Compares don't look at errors.**  5 is greater than a not-a-number and greater than a positive overflow.
  [`CNumber::Equals`] is false when the number it is called on is an error, so a not-a-number doesn't equal itself.
- **Equals depends on which side is asked.**  It compares to the decimals of the number it is called on.  A number of
  two decimals holding 1.55 equals 1.555, and 1.555 doesn't equal it.
- **The tangent of a quarter turn is a large number**, 52,000,000,000,000,000 or so, and not an error.
- Nothing in the number's own functions tests that [`NumberInit`] was called.
- [`CTypeParser::ParseNumber`], which would read a number as a value of the type [`PT_Number`], isn't written: it
  returns an error for every text.  This is read from the code.
- Nothing calls [`CNumber::Antilog`], [`CNumber::BinaryLogarithm`], [`CNumber::CommonLogarithm`],
  [`CNumber::CubeRoot`], [`CNumber::Floor`] or [`CNumber::IsEven`].  Only tests call
  [`CNumber::ArithmeticGeometricMean`] and [`CNumber::DegreesToRadians`].

### In the helpers

- **The double forms of [`TruncateFloat`] and [`RoundFloat`] are wrong for negative values.**  The mask that takes the
  exponent out of the bits takes the sign with it.  -5.75 truncated to a whole number stayed -5.75, and -2.4 rounded
  to one gave -2.9.  The float forms are right.  The double vectors' Fix rounds with these.
- **[`SetByte`] puts the byte in the wrong place.**  It shifts the position left by 8, where it means to multiply it
  by 8, and then shifts the byte by that: 0xAB at position 1 gave 0x000000AB.  Nothing calls it.
- **[`FindNextSetBit`] can find a bit past the array's end.**  With an array of 12 bits and bit 13 set in its last
  byte, a search from bit 9 returned 13.  The Large form returned that there was none.  Its only user is the FAT
  cluster cache.
- **[`CompareByteReverse`] compares 16 bits**, not 8.  Two equal bytes with different bytes after them compared as
  different.  Nothing calls it.
- **[`Deg2Rad`] doesn't bracket its argument.**  `Deg2Rad(90 + 90)` is 2.07 and not pi.  Only [`Deg2Dot`] uses it,
  with one name.
- [`CalculateOffset`] returns 0 for an offset of -8 with an alignment of 4 or 8, and what the alignment gives for
  every other.  The code doesn't say why -8 is singled out.
- Nothing outside the tests calls [`IsPowerOfTwo`], [`GetBestHighBit`], most of the Swap functions or the Reverse
  compares, or uses [`LARGE_NUMBER`].  Nothing at all calls [`FindFirstInt`] or `#!text SwapBit`.  [`FixedFromFloat`]
  is called only by [`SFixed::FromFloat`].

### In the float printer

- **A not-a-number writes nothing.**  The text is made in a string of the function's own and never copied to the
  buffer, which is returned as it was.  A caller that prints the buffer prints what was there before.
- **The smallest doubles are wrong.**  A double below about 2.2e-308 is printed with the float's exponent: 1e-310 gave
  `5.2829453113566363e-41`.  The smallest floats are right.
- With the f asked for, the decimals asked for aren't made up with zeros: 1.0f to 2 decimals is `1.f`.
- The [`FloatToString`] of [`LogString.h`] pads to nine decimals when no count is given: 1.25f is `1.250000000`.  Its
  default of -1 is taken as an unsigned number.
- Outside the tests only the HCP65's DeviceROM calls [`NumberInit`].  In every other program the printer logs an error
  and returns [`NULL`], and a float appended to a string adds nothing.

### In the calculator

- **A name defined by itself crashes.**  `y = y + 1` and then `y + 0` ran out of stack and ended the program.
  Evaluating a variable has no test for a loop.
- **The calculator's not-a-number isn't a whole number.**  [`CCalculator::Eval`] and [`CCalcVariable::Evaluate`]
  make it on a [`CNumber`] that was never initialised, and [`CNumber::NotANumber`] sets only its flag and its two
  digit positions.  With a name that has no definition as the whole expression, cleaning the answer read memory
  that was never set, and one run ended with the stack overwritten.
- **An error doesn't change the answer.**  `1 == x` with no `x` returns 0 with the error set, so a caller must ask
  [`CCalculator::HasError`] before it trusts a value.
- **Changing an operator after a parse breaks the table.**  [`CCalculatorSymbols::SetOperator`] doesn't mark the
  table as changed, so the highest level kept is stale: with add's level set to 20 after one parse, `1 + 2` failed.
- **A table with no assignment symbol** takes any text that starts with a name as a definition, and a symbol
  that is a letter is confused with the names beside it: with `x` as multiply, `2 x x1` fails.
- **A name can't be given a new value.**  The second definition is refused and logged, and the calculator's own error
  isn't set.
- **Modulus does nothing**, as the number's doesn't: `7 % 3` is 7.
- **Power isn't written.**  `^^` is in the table and `2 ^^ 3` is an error.
- **Negative zero shows here.**  `-1 + 1 == 0` is 0, while `1 - 1 == 0` is 1.  `-1 + 1` by itself prints 0, because
  Eval cleans its answer.
- **Hexadecimal is 32 bits and signed.**  `0xFFFFFFFF` is -1 and `0x100000000` is 0.
- **Bit operators and shifts work on 32 bits.**  `1.9 << 1` is 2.  A shift of 32 or more is whatever the processor
  does: `1 << 32` was 1 and `1 << 40` was 256 on the hosts.  The code doesn't settle it.
- **A name can't end the text.**  `x` by itself fails with `Cannot evaluate expression`, because the test for an
  assignment runs off the end.  `x + 0` works, and so does `x;` from a caller's parser.
- **A name can't start a compare.**  `x == 1` is taken as an assignment of `= 1` and fails.  `1 == x` works.
- **`5.` is an error**, though `.5` is 0.5.
- With skipping of spaces turned off, `1 + 2` is 1: the parse stops at the space and says nothing.
- An operator that nothing can evaluate sets [`gcUserError`] directly, whatever the calculator was told about passing
  errors on.  This is read from the code.
