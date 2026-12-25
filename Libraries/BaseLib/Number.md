## [`CNumberDetail`]

A [`CNumber`]'s header: its precision, where its digits are and its flags.  It is the fixed part at the front of
every number, five [`int16`]s in 10 bytes, with the digits after it.  It is a class of its own so that
[`NUMBER_SIZE`] can add its size to the digits' for a number of any precision.

Its fields are protected: [`CNumber`], which derives from it, reads and sets them, and other code goes through
[`CNumber`]'s functions.

Digits are numbered from the decimal point.  Whole number digits count up from 1: the units are digit 1 and the
tens digit 2.  Decimals count down from -1: the tenths are digit -1.  There is no digit 0.

### [`CNumberDetail::miMaxWholeNumbers`]

The most whole number digits the number can hold.  The Init that makes the number sets it, and it doesn't change
until the number is initialised again.

### [`CNumberDetail::miMaxDecimals`]

The most decimals the number can hold, set as miMaxWholeNumbers is.

### [`CNumberDetail::miFirstDigit`]

The number's first digit that isn't 0, the most significant: 3 for 123.45, -2 for 0.05.  Zero's is 1.  An error
made by [`CNumber::NotANumber`], [`CNumber::Overflow`] or [`CNumber::DivisionByZero`] has 0 here, which is no
digit.

### [`CNumberDetail::miLastDigit`]

The number's last digit that isn't 0, the least significant: -2 for 123.45, 3 for 1200.  Zero's is 1.  It is never
above miFirstDigit in a number that has a value.

### [`CNumberDetail::miFlags`]

The number's flags, a bit each: [`NUMBER_FLAGS_NEGATIVE`], [`NUMBER_FLAGS_NAN`], [`NUMBER_FLAGS_OVERFLOW`],
[`NUMBER_FLAGS_UNDERFLOW`] and [`NUMBER_FLAGS_DIVISION_BY_ZERO`].

## [`CNumber`]

A decimal number of fixed precision, kept in packed BCD.  It holds a fixed count of whole number digits and a
fixed count of decimals, both chosen when it is made: 26 and 16 if nothing is said ([`DEFAULT_WHOLE_NUMBERS`],
[`DEFAULT_DECIMALS`]).  Its arithmetic is decimal, so a value written in decimal is held exactly: 0.1 is 0.1.  It
never grows: a result that doesn't fit is cut short or becomes an error, and a flag says which.  The calculator,
the text parser's numbers, the markup tree's number attributes, the float printer and the Gerber readers use it.

**Its size.**  A number is its header ([`CNumberDetail`]) and then its digits, four to a 16 bit word, so its size
depends on its precision: [`NUMBER_SIZE`] bytes.  A CNumber object has room for the default precision, 32 bytes.
A number of another precision is a CNumber laid over memory of the right size: [`UNumber`] declares a union of
the two, and [`CNumberControl::Add`] gives working ones.  Initialising a plain CNumber at a larger precision
writes past its end.

**Making one.**  Every function that makes a number has a form that takes the two counts and a plain form that
makes the default precision.  They all initialise: what the number held before, its precision included, is
replaced.  There is no Kill, as a number owns nothing.

**Its digits.**  Digits are numbered from the decimal point, 1 for the units upward and -1 for the tenths
downward, with no digit 0.  The header keeps the first and the last digit that isn't 0, and every digit outside
them is 0.  A number that keeps that rule is clean, and the arithmetic relies on it: it works only between the two
ends.  Zero is the number whose first and last digits are both 1, whose units digit is 0 and which
isn't negative.

**Errors.**  Not a number, overflow and division by zero are errors (IsError): the number then has no value.  Adding,
subtracting, multiplying or dividing with an error gives an error, so a chain of them needs one test at its end.
Underflow isn't an error: it says that decimals which weren't all 0 were dropped on the way to this value.  Dropped
decimals are cut, but for the roots, the powers that aren't whole, the exponential, the logarithms and Init from a
float, which work with decimals to spare and round.

**The operations.**  Each changes the number it is called on and returns it, so calls chain.  The other number
may be of any precision; the result has this number's.  Anything past holding a value takes working numbers from
[`gcNumberControl`], so [`NumberInit`] must have been called, and only one thread at a time can work with
numbers.

What to watch for, each said again at its function:

- IntValue, LongValue, ULongValue, FloatValue and DoubleValue are right only for values that fit what they go through.
- Every compare with an error on either side is false, so a GreaterThan that is false doesn't mean less than or equal.
- IsPositive, IsZero and IsInteger don't look for an error.
- Init from text steps over any character it doesn't know.

### [`CNumber::mauiDigits`]

The digits, packed BCD: four digits to a [`uint16`], the least significant digit in a word's low four bits and
the least significant word first.  The decimals and the whole numbers are each rounded up to whole words
([`NUMBER_WORD_DIGITS`]), so the decimal point is between two words and the same digit of two numbers is in the
same place counted from the point, whatever their precisions.  The array is declared with the default precision's
11 words; a number of another precision has as many as NumWords says, in the memory it is laid over.

### [`CNumber::Init`]

Initialises the number: at the default precision, or at iMaxWholeNumbers and iMaxDecimals in the forms that take
them.

- With nothing more, the number is 0.
- From an [`int32`] or an [`int64`], it is that whole number.  One with more digits than iMaxWholeNumbers is an
  overflow.
- From a [`float32`], it takes the float's bits apart and works its value out exactly in a working number: the
  mantissa, a whole number of 24 bits, times a power of two.  It rounds that to 8 significant digits and then to
  iMaxDecimals: 0.1f is 0.1 and 4294967296.0f is 4,294,967,300.  An infinity or a float too large for the number is an
  overflow, and a float's not-a-number a not-a-number.
- From text, it reads the digits in order with one `.` as the decimal point and a `-` before the first digit as
  the sign.  A second `.`, or a `-` after a digit, makes a not-a-number, and so does text with no digit.  Every
  other character is stepped over silently, so `1e5` is 15: a caller that wants a wrong character to be an error
  checks the text first.  More whole number digits than fit is an overflow.  Decimals past the last are dropped,
  with underflow only if one of them isn't 0.  iLen is how many characters to read, 0 for all of a C string.  A text
  of 64 characters or more needs memory, and makes a not-a-number without it.
- From another number, it copies the value.  Between the same precisions the bytes are copied.  Otherwise
  PrivateCopy moves the digits: a value with too many whole number digits becomes an overflow, and decimals that
  don't fit are cut, with underflow.

On the W65C816 there are also `#!text Init(int16)` forms, which call the [`int32`] ones: an `int` is 16 bits
there and would match none of the others exactly.

- Returns: the number.

### [`CNumber::Zero`]

Initialises the number as 0, at the default precision or the one given.  It is Init with nothing more.

### [`CNumber::One`]

Initialises the number as 1, or as -1 if bPositive is false, at the default precision or the one given.

### [`CNumber::Two`]

Initialises the number as 2, or as -2 if bPositive is false, at the default precision or the one given.

### [`CNumber::Half`]

Initialises the number as 0.5, or -0.5 if bPositive is false, at the default precision or the one given.

### [`CNumber::Pi`]

Initialises the number as pi, or minus pi if bPositive is false ([`CNumberControl::Pi`]).  The plain form copies
the default precision's pi.  The sized form cuts the pi kept to 255 decimals to the precision given.

The number has underflow set, as pi's decimals past its last are dropped, and so has what is worked out with it.  Only
one with 255 decimals or more doesn't.

### [`CNumber::E`]

Initialises the number as e, or minus e if bPositive is false, as Pi does ([`CNumberControl::E`]).  It has underflow
set, as pi has.

### [`CNumber::Digit`]

Initialises the number with one digit that isn't 0.  cValue is a value, not a character: 1 to 9, or -1 to -9 for
a negative number.  Anything else makes a not-a-number, except that 0 makes 0.

Digit(cValue) puts the digit in the units: the number is cValue.  Digit(iDigit, cValue) puts it at the digit
iDigit, so Digit(3, 7) is 700 and Digit(-2, -7) is -0.07; iDigit 0, which is no digit, makes a not-a-number, and
one outside the precision an overflow or an underflow (SetDigit).  Each has a form that takes the two counts.

### [`CNumber::Copy`]

Initialises the number as a copy of pcNumber's value, as Init from a number does.  The plain form makes this
number the default precision whatever pcNumber's is; the sized form makes it the precision given.  pcNumber may be
this number, to change its precision where it is; there must be room for the new one.

### [`CNumber::BinaryOne`]

Initialises the number as 2 to the power iBinaryExponent, at the precision given.  From 0 to 30 it is Init with the
bit shifted, and above that 2 is raised to the power.  A negative power is 0.5 raised to it in a working number with a
decimal for each binary place, which holds it exactly; decimals past the last are then cut, with underflow.

### [`CNumber::NotANumber`]

Makes the number a not-a-number: sets its first and last digits to 0, which is no digit, and sets the flag.  The
digits and the other flags stay as they were.

- Returns: the number.

### [`CNumber::Overflow`]

Makes the number an overflow of the sign given: sets its first and last digits to 0, the sign and the flag.

- `iSign`: below 0 for a negative overflow; otherwise positive.
- Returns: the number.

### [`CNumber::DivisionByZero`]

Makes the number a division by zero: sets its first and last digits to 0 and sets the flag.

- Returns: the number.

### [`CNumber::SetFirstNonZerotDigit`]

Sets which digit is the first that isn't 0.  It only writes the header's field: the caller answers for the
digits agreeing with it.  Valid digits are from the most whole numbers down to 1 and from -1 down to the most
decimals.

### [`CNumber::SetLastNonZeroDigit`]

Sets which digit is the last that isn't 0, the digit itself included.  It only writes the header's field; the
first is never below the last.

### [`CNumber::SetSign`]

Sets the negative flag if iSign is below 0 and clears it otherwise, so 0 is positive.

### [`CNumber::GetSign`]

Returns -1 if the negative flag is set and 1 if not.  It is 1 for zero.

### [`CNumber::SetFlag`]

Sets the flag bits in iFlag, leaving the others.

### [`CNumber::SetPositive`]

Clears the negative flag if bPositive is true, and sets it if not.

### [`CNumber::ClearFlag`]

Clears the flag bits in iFlags, leaving the others.

### [`CNumber::GetMaxWholeNumbers`]

Returns the most whole number digits the number can hold.

### [`CNumber::GetMaxDecimals`]

Returns the most decimals the number can hold.

### [`CNumber::GetFirstNonZeroDigit`]

Returns the first digit that isn't 0, as the header has it.

### [`CNumber::GetLastNonZeroDigit`]

Returns the last digit that isn't 0, as the header has it.

### [`CNumber::GetWholeNumbers`]

How many whole number digits the number uses: 3 for 123.45, 0 for 0.05, and 1 for zero.

### [`CNumber::GetDigitsBetween`]

How many digits there are from one digit down to another, both included, allowing for there being no digit 0.
With no arguments it counts from the number's first digit to its last: the significant digits, 5 for 123.45 and 2
for 1200.  It is 0 if iFirst is below iLast.

### [`CNumber::IsNAN`]

Whether the not-a-number flag is set.

### [`CNumber::IsUnderflow`]

Whether the underflow flag is set: decimals that weren't all 0 were dropped somewhere on the way to this value.

### [`CNumber::IsOverflow`]

Whether the overflow flag is set.

### [`CNumber::IsNegative`]

Whether the negative flag is set.  It is set for a negative zero too.

### [`CNumber::IsPositive`]

Whether the number is above zero: not negative and not zero.  It doesn't look for an error.

### [`CNumber::IsPositiveOrZero`]

Whether the negative flag is clear.

### [`CNumber::IsClean`]

Whether the header's first and last digits aren't 0 themselves, the digits outside them all are, and the number isn't a
negative zero.  It copies the number to the scratch pad, cleans the copy and compares.  It is false for every error, as
Equals is.

Print marks a number that isn't clean, which is how a fault in the arithmetic shows.

### [`CNumber::IsDivisionByZero`]

Whether the division by zero flag is set.

### [`CNumber::IsError`]

Whether the number is an overflow, a not-a-number or a division by zero.  Underflow isn't an error.

### [`CNumber::SetDigit`]

Sets one digit to cValue, a value from 0 to 9, and keeps the header's first and last digits right.

- A digit above the most whole numbers makes the number an overflow.  One below the most decimals sets underflow and
  changes nothing else.  Digit 0 sets the not-a-number flag, unless cValue is the character `.`.
- A value from 1 to 9 is written, and the first or last digit moves out to it if it is outside them.
- A 0 is written, and if the digit was the first or the last, that end is found again: 123 with its digit 3 set to 0
  is 23.
- Any other value makes a not-a-number.

### [`CNumber::SetDigitUnsafe`]

Writes cValue to a digit's four bits and nothing else: no check of the digit or the value, and the header's first
and last digits aren't touched.  Digit 0 is ignored.  The Init functions fill a number with it and then set the
ends themselves.

### [`CNumber::Clean`]

Finds the first and last digits that aren't 0 again, looking between the ones the header has, and zeroes every
digit outside them.  A number left with no digit becomes zero.  A number with an error flag set (IsError) is left as
it is, so an overflow keeps its sign.

### [`CNumber::CleanRight`]

Finds the last digit that isn't 0 again, looking between the header's first and last.  If none is found the
number becomes zero.

### [`CNumber::CleanLeft`]

Finds the first digit that isn't 0 again, looking between the header's first and last.  If none is found the
number becomes zero.

### [`CNumber::DigitPosition`]

Returns where a digit's four bits are in mauiDigits, counted in digits from the least significant end: digit -1
is just below the point, which is at the decimals rounded up to whole words.  iDigit must not be 0.

### [`CNumber::PositionDigit`]

Returns the digit that is at a position: DigitPosition's inverse.

### [`CNumber::PrivateFindNonZero`]

Finds the first digit that isn't 0 between the header's first and last digits, which it clips to the precision.
A word that is all zeros is passed over in one step.

- `bDown`: true to look from the top down, for the highest; false from the bottom up, for the lowest.
- Returns: the digit's position, or -1 if every digit is 0.

### [`CNumber::GetNibble`]

Returns the digit at a position: the four bits of it.  The position isn't checked.

### [`CNumber::SetNibble`]

Writes a digit's four bits at a position.  Neither the position nor the value is checked.

### [`CNumber::NumWords`]

How many words of digits the number has for its precision ([`NUMBER_WORDS`]).

### [`CNumber::MinimumPosition`]

Returns the position of the smallest decimal the number can hold.  The positions below it are the spare digits of
the decimals' last word, which stay 0.

### [`CNumber::PrivateZeroPositions`]

Zeroes the digits at the positions from iHigh down to iLow, with masks for the two end words and whole words
between.  It does nothing if iHigh is below iLow.

### [`CNumber::PrivateShiftNibbles`]

Moves the digits from iFirst down to iLast up by iShift places, or down if it is negative, a word at a time: each
word is put together from the two its digits come from.  Zeros come in behind, and digits moved below the smallest
decimal are lost.  The caller has checked for overflow and sets the new first and last digits.

### [`CNumber::PrivateCompareDigits`]

Compares uiDigits digits of this number, from iFirst down, with pcOther's from iOtherFirst down.

- Returns: 1 or -1 by the first digit that differs, 1 if this number's is the greater; 0 if none does.

### [`CNumber::OffsetDigit`]

Returns the digit iOffset places above iCurrentDigit, or below it for a negative offset, stepping over the digit
0 that doesn't exist: one above -1 is 1.  A current digit of 0 gives 0.

### [`CNumber::RoundSignificant`]

Rounds the number to iSignificantDigits significant digits, halves away from zero: 123.456 to four digits is
123.5, and 999.96 is 1000.  A number with no more digits than that, and a count of 0 or less, are left alone.  Init
from a float and the float printer call it.  PrivateRounded is what rounds to a count of decimals.

### [`CNumber::PrivateZeroDigits`]

Zeroes the digits from iFirst down to iLast.  It does nothing if iFirst is below iLast.

### [`CNumber::PrivateZeroEnds`]

Zeroes every digit above the header's first digit and below its last, to the ends of the precision.

### [`CNumber::IsInteger`]

Whether the number has no decimals: its last digit is a whole number digit.  It is true for zero.  It doesn't
look for an error.

### [`CNumber::Equals`]

Whether the two numbers have the same sign and the same digits, compared to the decimals of whichever has more.  It is
false if either is an error, so a not-a-number doesn't equal itself.  A negative zero doesn't equal zero.

### [`CNumber::GreaterThan`]

Whether this number is greater than pcNumber, by their signs and then their digits.  Zero is neither above nor
below itself whatever its sign flag.  Every compare with an error on either side is false.

### [`CNumber::LessThan`]

Whether this number is less than pcNumber: whether pcNumber is greater than it.

### [`CNumber::GreaterThanOrEquals`]

Whether this number is greater than or equal to pcNumber, as GreaterThan compares.

### [`CNumber::LessThanOrEquals`]

Whether this number is less than or equal to pcNumber: whether pcNumber is greater than or equal to it.

### [`CNumber::IsZero`]

Whether the number is zero: its first and last digits are both 1 and its units digit is 0.  It doesn't look at
the sign, so it is true for a negative zero.  An error isn't zero: its first and last digits are 0.

### [`CNumber::IsOdd`]

Whether the number is an odd whole number.  It is false for an error, for a number with decimals and for one that
ends in a zero.  The sign isn't looked at: -3 is odd.

### [`CNumber::PrivateAdd`]

Adds pcNumber's digits to this number's, taking no notice of either sign: Add and Subtract call it once they have
looked at the signs.  An error on either side makes this number the error (PrivateError).  pcNumber's decimals
below this number's smallest are left out, with underflow.  A sum that needs more whole number digits than there
are becomes an overflow of this number's sign.  It then finds the first and last digits again.

### [`CNumber::PrivateSubtract`]

Takes pcNumber's digits from this number's, taking no notice of either sign.  This number's must be the greater
or equal: the caller sees to it.  Errors and lost decimals are handled as in PrivateAdd.

### [`CNumber::PrivateSubtractFrom`]

Makes this number pcNumber less itself, taking no notice of either sign.  pcNumber's digits must be the greater or
the same: Add and Subtract, which call it, see to it, and set the sign after it.

### [`CNumber::PrivateAddWords`]

Adds pcNumber's digits from iFirst down to iLast to this number's, a packed BCD word at a time ([`BCDAdd`]), or
subtracts them ([`BCDSubtract`]), then ripples the carry or borrow on up.  The words of the two numbers line up
because the point is on a word boundary in both.  pcNumber's digits below this number's smallest decimal are
left out.  Both numbers must be clean.

- `bSubtract`: true to subtract.
- Returns: the carry, or the borrow, out of this number's top word: 1 or 0.

### [`CNumber::PrivateRipple`]

Carries, or borrows, uiCarry into the word iWord and on up the words for as long as it goes on: a word of 9999
carries on and becomes 0, a word of 0 borrows on and becomes 9999, and the first word that is neither takes the
1.

- Returns: the carry or borrow out of the top word; 0 if uiCarry was 0.

### [`CNumber::PrivateLowestLast`]

Works out the last digit a sum will have, the lower of this number's and pcNumber's, and makes it this number's
last digit.  If pcNumber's is below this number's smallest decimal it is clipped to that, and underflow is set.

- Returns: this number's last digit afterwards.

### [`CNumber::PrivateAboveMaximum`]

Whether any of the top word's spare digits, above the most whole numbers, isn't 0: a carry went past the largest
digit the number can hold.

### [`CNumber::PrivateFindEnds`]

Finds the first and last digits that aren't 0 again (CleanLeft, CleanRight), without zeroing anything.

### [`CNumber::PrivateNoDigits`]

Makes the header that of zero, for a number whose digits are all 0: first and last digit 1, and not negative.

### [`CNumber::PrivateAddPlaced`]

Adds a run of packed BCD words to this number's, moved up by iShift digits, or down for a negative shift.
Multiply adds each line of its long multiplication with it.  Digits that land below the smallest decimal are left
out.

- `pauiSource`: the words to add, iSourceWords of them.
- `pauiPlaced`: working room as long as this number's digits, where the moved words are put together.
- Returns: false if a digit lands above the most whole numbers or a carry goes past it.

### [`CNumber::PrivateGetSign`]

Returns -1 if the number is below zero, 0 if it is zero, whatever its sign flag, and 1 if it is above.

### [`CNumber::PrivateIsAbove`]

Whether this number is greater than pcNumber, or equal to it if bOrEqual, by their signs and then their digits.
GreaterThan and GreaterThanOrEquals are this.

### [`CNumber::PrivateCompareMagnitude`]

Compares this number's digits with pcNumber's, taking no notice of either sign.  Zero is tested for first, as its
first digit is the units and would look greater than any number below 1.

- Returns: 1 if this number's are the greater, -1 if they are the less, and 0 if they are the same.

### [`CNumber::PrivateGreaterThan`]

Whether this number's digits are greater than pcNumber's, taking no notice of either sign
(PrivateCompareMagnitude).

### [`CNumber::PrivateGreaterThanOrEquals`]

Whether this number's digits are greater than or the same as pcNumber's, taking no notice of either sign
(PrivateCompareMagnitude).

### [`CNumber::PrivateDivide`]

Finds one digit of a long division.  It takes pcDivisor from this number, the part of the dividend in hand, until
that borrows, and adds it back once; what is left in this number is the remainder.  Both must be positive and of
the same decimals.

- `pbExact`: set to whether the remainder is zero.
- Returns: how many times the divisor went, 0 to 9.

### [`CNumber::PrivateUnderflow`]

Sets this number's underflow flag if pcNumber's is set, so a result carries the lost digits of what went into it.

### [`CNumber::PrivateNAN`]

Makes this number a not-a-number if pcNumber is one.

- Returns: true if either is a not-a-number.

### [`CNumber::PrivateOverflow`]

Makes this number an overflow of pcNumber's sign if pcNumber is one.  If both are overflows and their signs
differ, this number becomes a not-a-number.

- `bNegate`: true to take pcNumber's sign as the other one, for a subtraction.
- Returns: true if either is an overflow.

### [`CNumber::PrivateDivisionByZero`]

Makes this number a division by zero if pcNumber is one.

- Returns: true if either is a division by zero.

### [`CNumber::PrivateError`]

Carries an error into this number before an operation: a not-a-number first, then an overflow, then a division by
zero, from pcNumber or already in this number.  If there is none it carries pcNumber's underflow flag over.

- `bNegate`: true for a subtraction, which turns the sign of an overflow in pcNumber round (PrivateOverflow).
- Returns: true if this number is now an error, and the operation should stop.

### [`CNumber::PrivateProductError`]

Does what PrivateError does for a multiplication or a division: an overflow on either side becomes one with the sign
of the two numbers' signs multiplied.

- Returns: true if this number is now an error, and the operation should stop.

### [`CNumber::PrivateIntegerRoot`]

Replaces the number, which has to be above 0, with its iRoot'th root, for an iRoot of 2 to 9, by Newton's method.
PrivateRoot calls it, on a working number.

The first guess is a power of ten that isn't below the root, taken from where the number's first digit is.  From there
each step gives a smaller guess, until the steps are down to digits the number doesn't have.  So it stops at the first
step that isn't smaller, or that is an error, and always ends.  Each step is a whole number power, a divide, two
multiplies and an add.  The working numbers have iRoot more whole number digits than the number, as the guess's power
can be that much larger.

The answer is cut, and its last few decimals can be wrong: PrivateRoot gives it decimals to spare.

- `iRoot`: which root, 2 to 9.

### [`CNumber::PrivateRoot`]

Replaces the number with its pcRoot'th root.  Root, SquareRoot and CubeRoot are this.

It answers what has no root first.  An error on either side gives the error.  The root 0 is a division by zero.  0 has
the root 0, but for a negative pcRoot, which is a division by zero.  A negative number has only the roots that are odd
whole numbers, so the cube root of -27 is -3 and its square root is a not-a-number.

The rest is worked out in a working number and rounded to this one's decimals (PrivateRounded).  A whole root below 10
goes to PrivateIntegerRoot, with three decimals to spare for a square root and twice the decimals for the others,
whose steps divide by smaller numbers.  Any other root is e to the power of the natural logarithm divided by the root,
with a decimal to spare for each whole number digit the answer can have.  A negative root is one over the positive
one.

- Returns: the number.

### [`CNumber::PrivateRounded`]

Makes this number pcNumber's value rounded to this one's decimals, halves away from zero.  This number keeps its
precision.  It adds 5 at the first digit that will be lost and cuts there.  A value whose digits past the last weren't
all 0 sets underflow, as cutting them does.  The roots, the powers that aren't whole, the exponential, the logarithms
and Init from a float end with it.

- `pcNumber`: the number to round, which is changed.

### [`CNumber::PrivateIntegerExponent`]

Raises the number to a whole number power.  Both forms answer a power of 0 with 1.

The form that takes an [`int32`] does 1, 2 and 3 directly.  Any other power goes to PrivateWholePower, and a negative
one to PrivateInversePower.

The form that takes a number calls the first if the power has nine digits or fewer.  A longer one is copied to a
working number, which PrivateWholePower or PrivateInversePower halves until it is 0: a number to the power
10,000,000,001 takes 34 halvings and 33 squarings.

### [`CNumber::PrivateWholePower`]

Raises the number to a whole number power above 0 by squaring and multiplying: it squares the number once for each bit
of the power after the first, and multiplies the answer by the squares whose bits are 1.  It works with three decimals
to spare and one more for each digit of the power, since each squaring doubles what the last decimal is out by.  The
answer is cut.  Each PrivateIntegerExponent calls it with one of the two arguments.

- `uiExponent`: the power, when pcExponent is NULL.
- `pcExponent`: the power as a number, or NULL.  It is left 0.

### [`CNumber::PrivateInversePower`]

Makes the number 1 divided by its power, as PrivateWholePower raises it.  0 is a division by zero, and an error is
left as it is.

A number below 1 is turned over first and raised after, with a decimal to spare for each whole number digit, because
its power would have few digits left or none: 0.5 to the power -40 is 1,099,511,627,776.  Any other is raised and then
turned over.  If its power overflows, one over it is smaller than the number can hold, and the answer is 0 with
underflow.

- `uiExponent`: how many times, when pcExponent is NULL.
- `pcExponent`: how many times as a number, or NULL.  It is left 0.

### [`CNumber::PrivateIntegerFactorial`]

Initialises the number, at the precision given, as the factorial of iN: 1 multiplied by each whole number up to
iN, stopping if that overflows.  The factorial of 0 is 1.  A negative iN makes a not-a-number.  Only the tests
call it.

### [`CNumber::PrivateSine`]

Replaces the number, an angle in radians, with its sine, to the number's own decimals
(PrivateTrigonometricSeries).  Sine and Tangent call it on a working number with decimals to spare.

- Returns: the number.

### [`CNumber::PrivateCosine`]

Replaces the number, an angle in radians, with its cosine, as PrivateSine does.

- Returns: the number.

### [`CNumber::PrivateTrigonometricSeries`]

Replaces the number, an angle in radians, with its sine or its cosine.  It takes whole turns off the angle to
bring it between minus pi and pi, folds that into a quarter turn either side of 0 (the sine is the same there and
the cosine negated), and sums the Taylor series until a term is zero to the number's decimals.

- `bCosine`: true for the cosine, false for the sine.

### [`CNumber::PrivateArcTangent`]

Replaces the number with its arc tangent in radians, to the number's own decimals.  A number above 1 is inverted
first, as its arc tangent is a quarter turn less its inverse's.  The angle is then halved three times, so the
series converges by two digits a term, the series is summed, and the sum is multiplied by 8.  Zero is left as it
is.

### [`CNumber::PrivateHyperbolic`]

Replaces the number with its hyperbolic sine or cosine, for HyperbolicSine and HyperbolicCosine: e to the number
and e to minus the number, subtracted or added, then halved.  It works with one more whole number digit, as e to the
number can be twice the answer, and does nothing to a number that is an error.

- `bCosine`: true for the cosine, false for the sine.
- Returns: the number.

### [`CNumber::PrivateConvertAngle`]

Turns the number from radians to degrees or from degrees to radians, for RadiansToDegrees and DegreesToRadians.  It
takes pi to the whole number digits' count more decimals than the number has, and does nothing to a number that is
an error.

- `bToDegrees`: true from radians to degrees, false from degrees to radians.
- Returns: the number.

### [`CNumber::PrivateCompareToOne`]

Compares the number, without its sign, to 1.

- Returns: -1 if it is below 1, 0 if it is 1, and 1 if it is above.

### [`CNumber::PrivateDigit`]

Puts cValue, -9 to 9, at iDigit of this number, which the caller has just made 0, and sets its sign, for each form of
Digit.  Any other value makes a not-a-number.

- Returns: the number.

### [`CNumber::PrivateInit`]

Zeroes the whole number, header and digits, for a precision, and sets the two counts: the default's, or the ones
given.  The first and last digits are left 0, for the caller to set.  Every Init starts with it but those from another
number.

### [`CNumber::PrivateWholeDigits`]

Puts uiNumber's decimal digits above the iCount whole digits already set, then finishes the number: its first digit,
and what CleanRight does.  Init from a whole number ends with it, having set the sign and, for an [`int64`], as many
of the lowest digits as leave the rest in 32 bits.

- Returns: this number, which is an overflow if there are more digits than it holds.

### [`CNumber::PrivateCopy`]

Makes this number a copy of pcNumber at another precision: it sets the counts, zeroes the digits and copies
pcNumber's digits one at a time to the same places counted from the point.  A first digit that doesn't fit makes
an overflow of pcNumber's sign.  Decimals that don't fit are cut, with underflow, and a number all of whose
digits are below the smallest decimal becomes zero with underflow.

If pcNumber is an error it copies the flags and leaves the number with no digits: its first and last digits are 0, as
NotANumber leaves them.

### [`CNumber::PrivateEquals`]

Whether the two numbers have the same sign and the same digits down to iDecimals decimals.  It is false if either
number is an error.  Equals calls it with the decimals of whichever has more.

### [`CNumber::Add`]

Adds pcNumber to the number.  It looks at the two signs: like signs add the digits, and unlike signs take the
smaller digits from the greater and give the answer the sign of the greater.  pcNumber's decimals below this
number's smallest are left out, with underflow; a sum too large is an overflow; an error on either side gives the
error.  Two overflows of opposite signs give a not-a-number.

A sum of zero has no sign.

- Returns: the number.

### [`CNumber::Subtract`]

Subtracts pcNumber from the number, by the signs as Add does.  A difference of zero has no sign.  An overflow in
pcNumber gives one of the other sign, and two overflows of the same sign give a not-a-number.

- Returns: the number.

### [`CNumber::Multiply`]

Multiplies the number by pcMultiplicand.  It is long multiplication in a working number three decimals longer:
for each digit of pcMultiplicand it adds that multiple of this number, moved to the digit's place.  The multiples
by 1 to 9 are made only as digits ask for them, each by one add to the one before.  The product is then cut to
this number's decimals, with underflow if digits that weren't 0 were lost.  A product too large is an overflow
with the product's sign, and so is a product with one; another error on either side gives the error; a zero on
either side gives zero.

- Returns: the number.

### [`CNumber::Divide`]

Divides the number by pcDivisorIn.  It is long division a digit at a time from the top (PrivateDivide), in working
numbers three decimals longer.  It stops when nothing is left, or when the decimals run out, which sets underflow:
1 / 3 is 0.3333333333333333 with underflow, and 1 / 4 is 0.25 with none.  The quotient is cut, not rounded.

A divisor of zero makes the number a division by zero.  A quotient too large is an overflow with the quotient's sign,
and so is one with an overflow on either side.  Another error on either side gives the error.

- Returns: the number.

### [`CNumber::Inverse`]

Replaces the number with 1 divided by it.  The inverse of zero is a division by zero.

### [`CNumber::Negate`]

Changes the number's sign.  Zero stays zero, which has no sign.

### [`CNumber::Absolute`]

Clears the negative flag.

### [`CNumber::Decrement`]

Subtracts 1 from the number.

### [`CNumber::Increment`]

Adds 1 to the number.

### [`CNumber::Power`]

Raises the number to the power pcExponentIn.  A whole number power is made by squaring and multiplying
(PrivateIntegerExponent), and its lost decimals are cut.  Any other power is e to the power of the number's natural
logarithm times the exponent, worked with a decimal to spare for each whole number digit and five more, and rounded.

An error on either side gives the error.  0 to a negative power is a division by zero, and to any other that isn't
whole it is 0.  A negative number has no power that isn't whole: it gives a not-a-number.  0 to the power 0 is 1.

- Returns: the number.

### [`CNumber::Root`]

Replaces the number with its pcRoot'th root, rounded.  PrivateRoot says which numbers have one and how it is worked
out.

- Returns: the number.

### [`CNumber::Exponential`]

Replaces the number with e to the power of the number.  It splits the number: e to the whole part is a whole number
power of e, inverted for a negative one, and e to the fraction is the series 1 + x + x * x / 2 and so on, with as many
terms as there are working decimals.  It works with the number's decimals, its whole numbers and three more, since the
whole part's power can fill the whole number digits, and rounds the answer.  Zero gives 1.  An error is left as it is.

### [`CNumber::Logarithm`]

Replaces the number with its logarithm to the base pcBase, rounded.  PrivateLogarithm works it out with decimals to
spare (PrivateLogarithmDecimals).

For a base between 1 and 2 it divides the number's natural logarithm by the base's instead, as dividing by a base just
above 1 until nothing is left could take for ever.  Such a base's natural logarithm is close to 0, so two more
decimals are kept for each place down to the first digit of the base's fraction that isn't 0: two for a base of 1.5, six
for 1.005.

The logarithm of zero or of a negative number is a not-a-number, and so is one to a base of 1 or less.  The logarithm
of 1 is 0.  An error on either side gives the error.

- Returns: the number.

### [`CNumber::PrivateLogarithm`]

Replaces the number, which has to be above 0, with its logarithm to the base pcBase, which has to be above 1.  It
finds the whole part by dividing by the base until the number is below it, then the fraction a binary place at a time:
square the number, and if it has reached the base, divide by the base and add that place.  A number below 1 is
inverted first and the answer negated.  Its working numbers have the whole number digits that the inverse and the
square need, so only an answer that doesn't fit the number is an overflow.

It works at the number's own decimals, so its last ones can be wrong.  Logarithm and NaturalLogarithm call it on a
working number with some to spare.

### [`CNumber::PrivateLogarithmDecimals`]

How many decimals a logarithm is worked out to: the number's own and five to spare, six above 50 decimals and seven
above 100.

### [`CNumber::NaturalLogarithm`]

Replaces the number with its logarithm to base e, worked with decimals to spare (PrivateLogarithmDecimals) and
rounded.  The logarithm of zero or of a negative number is a not-a-number, and an error is left as it is.

### [`CNumber::PrivateLogarithmTo`]

Replaces the number with its logarithm to a whole number's base (Logarithm), the base made as a working number of
the number's own size.

### [`CNumber::CommonLogarithm`]

Replaces the number with its logarithm to base 10 (PrivateLogarithmTo).

### [`CNumber::BinaryLogarithm`]

Replaces the number with its logarithm to base 2 (PrivateLogarithmTo).

### [`CNumber::PrivateWholeRoot`]

Replaces the number with its iRoot'th root, rounded (PrivateRoot), iRoot made as a working number of the number's
own size.

### [`CNumber::SquareRoot`]

Replaces the number with its square root, rounded (PrivateRoot).  The square root of a negative number is a
not-a-number.

### [`CNumber::CubeRoot`]

Replaces the number with its cube root, rounded (PrivateRoot).  The cube root of a negative number is negative: that
of -27 is -3.

### [`CNumber::Squared`]

Multiplies the number by itself.

### [`CNumber::Cubed`]

Multiplies the number by itself twice.

### [`CNumber::Modulus`]

Replaces the number with what is left of it when pcNumber is taken from it as many whole times as it goes.  The answer
has this number's sign, as C's `%` has it: 7 modulus 3 is 1, -7 modulus 3 is -1 and 7 modulus -3 is 1.  Neither number
has to be whole: 5.5 modulus 0.4 is 0.3.

It is worked out by long division in numbers with room for both, so it is exact however many times pcNumber goes.  A
pcNumber of 0 is a division by zero, and an error on either side gives the error.  The calculator's modulus operator
calls it ([`CCalcOperator::Evaluate`]).

- Returns: the number.

### [`CNumber::ArithmeticGeometricMean`]

Replaces the number with the arithmetic-geometric mean of it and pcOther, rounded.  It takes the two's arithmetic mean
and their geometric mean, again and again, with three decimals to spare.  After the first step the arithmetic mean is
the larger and falls, so it stops when that no longer falls or the two are equal.  A negative number on either side
gives a not-a-number, and an error the error.  Only the tests call it.

### [`CNumber::LogicalNot`]

Makes the number 1 if it was zero and 0 if it wasn't.  The number keeps its precision.  The calculator's operators
call the three logical functions.

### [`CNumber::LogicalOr`]

Makes the number 0 if both it and pcRight are zero, and 1 otherwise.  The number keeps its precision.

### [`CNumber::LogicalAnd`]

Makes the number 0 if it or pcRight is zero, and 1 otherwise.  The number keeps its precision.

### [`CNumber::Sine`]

Replaces the number, an angle in radians, with its sine.  It works in a number with the whole number digits' count
and six more decimals ([`NUMBER_TRIGONOMETRY_GUARD_DECIMALS`]), so that a large angle keeps its decimals when
whole turns are taken off it.  An error is left as it is.

### [`CNumber::Cosine`]

Replaces the number, an angle in radians, with its cosine, worked as Sine is.

### [`CNumber::Tangent`]

Replaces the number, an angle in radians, with its tangent: its sine over its cosine, worked as Sine is.  Where
the cosine is zero to the working decimals the answer is a division by zero; a quarter turn's cosine isn't quite
zero there, so its tangent is a very large number and not an error.

### [`CNumber::ArcSine`]

Replaces the number with its arc sine in radians, from minus a quarter turn to a quarter turn: the arc tangent of
x over the square root of 1 - x * x, and a quarter turn itself for 1 and -1.  A number outside -1 to 1 becomes a
not-a-number.

### [`CNumber::ArcCosine`]

Replaces the number with its arc cosine in radians, from 0 to a half turn: a quarter turn less its arc sine.  A
number outside -1 to 1 becomes a not-a-number.

### [`CNumber::ArcTangent`]

Replaces the number with its arc tangent in radians, from minus a quarter turn to a quarter turn
(PrivateArcTangent, with six decimals to spare).

### [`CNumber::HyperbolicSine`]

Replaces the number with its hyperbolic sine: e to the number less e to minus the number, halved
(PrivateHyperbolic).

### [`CNumber::HyperbolicCosine`]

Replaces the number with its hyperbolic cosine: e to the number plus e to minus the number, halved
(PrivateHyperbolic).

### [`CNumber::HyperbolicTangent`]

Replaces the number with its hyperbolic tangent, worked from e to minus twice the number's size so that a large
number doesn't overflow.  Past the reach of the working decimals the answer is 1 less their last digit, with the
number's sign: below 1, as the true value is.

### [`CNumber::DegreesToRadians`]

Multiplies the number by pi and divides it by 180, with pi taken to the whole number digits' count more decimals.

### [`CNumber::RadiansToDegrees`]

Multiplies the number by 180 and divides it by pi, with pi taken to the whole number digits' count more decimals.

### [`CNumber::Shift`]

Multiplies the number by 10 to the power iOffset by moving its digits: up for a positive offset, down for a
negative one.  123.456 shifted by 2 is 12345.6.  A digit moved above the most whole numbers makes an overflow.
Digits moved below the smallest decimal are lost, with underflow; if all go, the number is zero with underflow.
Zero and an error are left as they are.

- Returns: the number.

### [`CNumber::Truncate`]

Zeroes the digit given and every digit below it, with no rounding: 123.456 truncated at -2 is 123.4, and at 2 is
100.  A digit above the most whole numbers zeroes them all, and one below the smallest decimal none.

### [`CNumber::TruncateHigh`]

Zeroes the digit given and every digit above it: 123.456 truncated high at 2 is 3.456.  A digit below the smallest
decimal zeroes them all, and one above the most whole numbers none.

### [`CNumber::Integer`]

Drops the decimals: Truncate at -1.  The whole part keeps its sign, so -1.5 becomes -1.

### [`CNumber::Fractional`]

Drops the whole number digits: TruncateHigh at 1.  The fraction keeps the number's sign.

### [`CNumber::Ceiling`]

Replaces the number with the smallest whole number that isn't below it: the ceiling of 1.5 is 2 and of -1.5 is -1.  An
error is left as it is.  The float printer calls it.

### [`CNumber::Floor`]

Replaces the number with the largest whole number that isn't above it: the floor of 1.5 is 1 and of -1.5 is -2.  An
error is left as it is.  Only the tests call it.

### [`CNumber::IntValue`]

Returns the whole part as an [`int32`], with its sign; the decimals are dropped.  A value that doesn't fit gives the
nearest that does, 2,147,483,647 or -2,147,483,648.  An error gives 0.

### [`CNumber::LongValue`]

Returns the whole part as an [`int64`], in the same way: the decimals are dropped, a value that doesn't fit gives the
nearest that does, and an error gives 0.

### [`CNumber::FloatValue`]

Returns the value as a [`float32`] (PrivateFloatValue).

### [`CNumber::DoubleValue`]

Returns the value as a [`float64`] (PrivateFloatValue).

### [`CNumber::PrivateFloatValue`]

Returns the value as a [`float128`], which FloatValue and DoubleValue round.  It is made from the whole part and the
decimals ([`ConvertDecimalFixedPointToLongDouble`]), each taken through a [`uint64`] (ULongValue, DecimalValue).  A
number with more than 19 digits ([`NUMBER_UINT64_DIGITS`]) on either side of the point is made from its first 19
digits and a power of ten.

### [`CNumber::ULongValue`]

Returns the whole part as a [`uint64`].  The sign is multiplied in, so a negative number comes back as the
two's complement of its size: FloatValue and DoubleValue undo that.  A whole part of 20 digits or more can wrap.

### [`CNumber::DecimalValue`]

Returns the decimals as a whole number: 456 for 123.456.

- `puiNumDecimals`: gets how many decimals that is, 3 for 123.456, so that 0.05 (5, with 2) can be told from 0.5;
  NULL if it isn't wanted.
- Returns: the decimals' digits as a number; 0 for a whole number.

### [`CNumber::GetDigitUnsafe`]

Returns the value of a digit, 0 to 9.  Despite its name it checks the digit: 0, and a digit outside the
precision, give 0.  It doesn't look at the first and last digits, so it reads what is there in a number that
isn't clean.

### [`CNumber::SafeGetDigit`]

Returns the value of a digit, 0 to 9, or 0 for a digit outside the number's first and last digits or outside the
precision.

### [`CNumber::Print`]

Appends the number to pcChars as plain digits: `123000000000`, `0.00001`, `-12.5`.  An error is appended as its
name: `Not a number`, `Division by zero`, `Positive overflow` or `Negative overflow`.  A number that isn't clean
has ` (Unclean!)` after it.

### [`CNumber::PrintFloating`]

Appends the number to pcChars the way a float is written, for the float printer.

- A number with whole digits and decimals is written out in full (`123.456`).
- A whole number is written out with a `.` after it if its last digit that isn't 0 is its units, or if it has 8 digits
  or fewer and at most three zeros at its end (`1200.`).  Any other gets an exponent (`1.23e+11`).
- A fraction is written out if it starts in its first four decimals (`0.0001`), and gets an exponent otherwise
  (`1.e-5`).
- A not-a-number and a division by zero are `nan`, and an overflow `inf` or `-inf`.

A number that isn't clean has ` (Unclean!)` after it, as Print gives it.

- Returns: false for an error; true otherwise.

### [`CNumber::PrivatePrintDigits`]

Appends the number's digits from iFirst down to iLast to pcChars, for PrintFloating.  Both are on one side of the
point.  It appends none if iFirst is below iLast.

### [`CNumber::PrivatePrintScientific`]

Appends the number's digits from iFirst down to iLast to pcChars with the point after the first of them, then `e` and
the exponent, for PrintFloating.  Both digits are on one side of the point.

### [`CNumber::Dump`]

Prints the number to the program's output as Print writes it ([`CChars::Dump`]), with a new line after it unless
bNewLine is false.

### [`CNumber::ByteSize`]

Returns the number's size in bytes for its precision, header and digits ([`NUMBER_SIZE`]): 32 for the default.
