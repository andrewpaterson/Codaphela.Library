# Runtime Routines

The code the compiler writes calls a routine where the processor can't do an operation in a few
instructions: on the W65C816 multiplies, divides, shifts of 32 and 64 bits by a count known only
when the program runs, and counting zeros; on both processors floating point, the 65C64's signed
divides, and loops that fill, copy, compare or search memory.  This page lists each routine by
the name a listing shows, the operation that calls it, where its arguments and its result are,
what it may change, and the tables the code reads, so that a listing can be read and assembly can
call a routine or stand in for one.  The registers and frames named here are those of
[Calling Conventions](calling.md); floating point values are the formats of
[Data Layout](data.md#floating-point).

The routines that throw and catch exceptions, and those the compiler writes for objects
(`dynamic_cast`, pure virtual functions, static local guards), are on other pages:
[Routines on other pages](#routines-on-other-pages) lists their names.  How Libc65 writes the
routines, how fast they are and where the maths tables are loaded is Libc65's:
[W65C816 Runtime](../../hcp65/runtime/w65c816.md).

## Where the routines come from

| | 65C64 | W65C816 |
|---|---|---|
| Multiply, unsigned divide | the `#!text mul` and `#!text div` instructions, in line | Libc65's `R816_` routines |
| Signed divides | `R_DivideSigned`, `R_DivideSigned64`, written by the unit | Libc65's `R816_` routines |
| Shifts by a count not constant | instructions, in line | in line to 16 bits; `R816_` routines for 32 and 64 |
| Counting zeros | a loop in line | Libc65's `R816_` routines and byte tables |
| Tables the code reads | none | `R816_Bits<n>` and `R816_UTable<c>`, written by the unit; MathMult |
| `float` and `double` | Libc65's `softfloat.asm` | Libc65's `softfloatW65C816.asm`, or `softfloat.cpp` compiled |
| Memory and strings | Libc65's `string.asm` | Libc65's `stringW65C816.asm` and `stringW65C816_16.asm` |

A routine or table the unit writes is in a COMDAT section of its own name, written by each unit
that calls it, and the linker keeps one.  Libc65's are linked as libraries, each in a section of
its own, so a program holds only those it calls ([`CCPP65Builder::AddRuntime`] adds the `R816_`
files, [`CCPP65Builder::AddLibc65`] the rest).

## Which operation calls what

| Operation | 65C64 | W65C816 |
|---|---|---|
| `*` of 8 bits (only the low byte kept) | `#!text mul` | MathMult read in line; `R816_Mul16` without the maths tables |
| `*` of 16 bits | `#!text mul` | `R816_Mul16`; in a loop, with the tables, its code in line |
| `*` of 32 bits | `#!text mul` | `R816_Mul32` |
| `*` of 64 bits | `#!text mul` | `R816_Mul64`; `R816_UMulWide32` when both high halves are 0 |
| unsigned `/` and `%` | `#!text div` | `R816_UDiv16`, `R816_URem16`, `R816_UDiv32` ... `R816_URem64` |
| signed `/` and `%` | `R_DivideSigned`, `R_DivideSigned64` | `R816_SDiv16`, `R816_SRem16` ... `R816_SRem64` |
| `/` and `%` of 8 bits by a constant, hot | `#!text div` | `R816_UTable<c>`, `R816_STable<c>` read in line |
| `<<`, `>>` of 32 or 64 bits by a variable | in line | `R816_Shl32`, `R816_LShr32`, `R816_AShr32`, `R816_Shl64` ... |
| `1 << n` of 16, 32 or 64 bits | in line | `R816_Bits16`, `R816_Bits32`, `R816_Bits64` read in line |
| `__builtin_clz`, `__builtin_ctz` | a loop | `R816_Clz16` ... `R816_Ctz32`; 64 bits read `R816_Clz8`, `R816_Ctz8` |
| `__builtin_popcount` | a loop | a loop |
| `__builtin_bcd_add`, `__builtin_bcd_subtract` | refused | `R816_BcdAdd`, `R816_BcdSubtract` |
| `+`, `-`, `*`, `/`, comparisons, conversions of floats | `_SoftFloatAdd` ... | `_SoftFloatAdd.dp` ... |
| unary `-` of a float | the sign bit flipped in line | the sign bit flipped in line |
| a loop that fills, copies, compares or searches | `_memset.aby` ... | `_memset.axy`, `_memset32.axy` ... |
| `__builtin_memcpy` (a count over 64 bytes, or not constant) | `_memcpy.aby` | `_memcpy.axssy` |
| an object's copy of over 64 bytes (8 preferring size) | `_memcpy.aby` | `R816_CopyBytes` |

Signed and unsigned multiplies have the same low bits, so each width has one multiply.  An 8 bit
multiply or divide is the IR's, when the optimiser finds that only a byte of the result is kept,
as in `(unsigned char)(a * b)`; otherwise C++'s promotions make it 16 bits on the W65C816.  A
multiply or divide by a constant may become shifts and adds, or a multiply, before it gets here
([Optimiser](../optimiser.md)).

## The W65C816's integer routines

### How they are called

<!-- tests TestIR816BackendRuntimeRoutines -->

The routines are called with `jsl` and return with `rtl`, with A, X and Y 16 bits wide on the way
in and out.  Each keeps D, the data bank, S and the mode, and may change A, X, Y and the flags.
They take their operands in one of three ways.

**Scratch routines** (the 16 and 32 bit multiplies, divides and shifts) run on the caller's D.
Every compiled function's frame starts with 22 bytes of scratch, D + 1 to D + 22, its own values
from D + 23, and a scratch routine works in them:

| Bytes | Use |
|---|---|
| D + 15 | Operand a: 2 or 4 bytes, the low word first |
| D + 19 | Operand b |
| D + 5 to D + 22 | What the routine may change; nothing else of the caller's direct page changes |

Nothing is pushed, so there is nothing to remove after the call.  A 16 bit result is in A, a 32
bit result in A (the low word) and X (the high word).

**Pushed routines** (the 64 bit multiply and divides, the zero counts and BCD) are called as a C
function with every argument pushed: the last first, each in 16 bit words, a 64 bit value as four
words with its low word at the lowest address and a pointer as 4 bytes.  A 64 bit result is
written through a pointer pushed after the arguments, so that it is the first, at S + 4 after the
`jsl`.  The caller removes the arguments.  Besides what they write through a pointer, they
change nothing of the caller's frame but the remainder a 64 bit divide leaves at D + 5 to D + 12.

**Frame routines** (the 64 bit shifts) shift a value where it is in the caller's frame.

A 64 bit divide, `x / n` of two `long long`s, the quotient written to D + 25:

```text
		pha						; n's top word, then its other three
		pei [D + 37]
		pei [D + 35]
		pei [D + 33]
		pei [D + 31]			; x, four words
		pei [D + 29]
		pei [D + 27]
		pei [D + 25]
		pea 0					; where the quotient goes: D + 25, in bank 0
		tdc
		clc
		adc 25
		pha
		jsl R816_SDiv64
		tsc						; the 20 bytes removed
		clc
		adc 20
		tcs
```

`#!case TestIR816BackendRuntimeRoutines` calls every multiply and divide routine in both of
Libc65's math files with operands of every size and the edge values (0, 1, `$7F` to `$100`,
`$7FFF` to `$10000`, `$7FFFFFFF` to `$100000000`), and checks the result against the host's, the
remainder left at D + 5, that nothing else of the caller's direct page changed, and that S is
back where it was.

### Multiplies

<!-- tests TestCPP816WideMultiplies TestIR816BackendMathSafe -->

| Routine | Operands | Result | Called for |
|---|---|---|---|
| `R816_Mul16` | scratch: a and b, 16 bits | A | `*` of 16 bits, and of 8 bits without the maths tables |
| `R816_Mul32` | scratch: a and b, 32 bits | A and X | `*` of 32 bits |
| `R816_UMulWide32` | scratch: a and b, 32 bits, unsigned | 64 bits, D + 5 to D + 12 | `*` of 64 bits, high halves 0 |
| `R816_Mul64` | pushed: the result's pointer, a, b | written through the pointer | any other `*` of 64 bits |

Each gives the low bits of the product: as many as the operands have, but
`R816_UMulWide32`'s 64.  The compiler calls `R816_UMulWide32` when it can see that both 64 bit
operands are under 2<sup>32</sup>: a constant that is, a 32 bit value converted, a value anded
with one, or one shifted right by 32 or more, as in `(x & 0xFFFFFFFF) * (y >> 32)`
(`#!case TestCPP816WideMultiplies`, which calls both 64 bit routines).

With the maths tables (the default), an 8 bit multiply reads its product from MathMult in line,
and a 16 bit multiply inside a loop is `R816_Mul16`'s code in line, saving the call; outside a
loop the shorter call is kept.  Without them (`MathTables` `false`,
[Compile Options](options.md#the-maths-tables)) the code reads no table: an 8 bit multiply calls
`R816_Mul16` and nothing names MathMult (`#!case TestIR816BackendMathSafe`, which runs the back
end's arithmetic tests that way).  The routines are the same, called the same way, in both math
files ([Which file holds each](#which-file-holds-each)).

### Divides and remainders

<!-- tests TestCPP816Divide64 TestCPPCallsDivideEdges -->

| Routine | Operands | Result | Called for |
|---|---|---|---|
| `R816_UDiv16`, `R816_URem16` | scratch: dividend a, divisor b, 16 bits | A | unsigned, 8 and 16 bits |
| `R816_SDiv16`, `R816_SRem16` | scratch, 16 bits; 8 bits sign extended | A | signed, 8 and 16 bits |
| `R816_UDiv32`, `R816_URem32` | scratch, 32 bits | A and X | unsigned, 32 bits |
| `R816_SDiv32`, `R816_SRem32` | scratch, 32 bits | A and X | signed, 32 bits |
| `R816_UDiv64`, `R816_URem64` | pushed: the result's pointer, a, b | written through the pointer | unsigned, 64 bits |
| `R816_SDiv64`, `R816_SRem64` | pushed: the result's pointer, a, b | written through the pointer | signed, 64 bits |

A signed quotient is rounded towards zero, and a remainder has the dividend's sign, so that
`(a / b) * b + a % b` is `a` ([expr.mul] p4; `#!case TestCPP816Divide64` checks the four sign
combinations at 64 bits).  C++ leaves the rest undefined ([expr.mul] p4); here it is as
`#!case TestCPPCallsDivideEdges` shows.  The most negative value divided by -1 gives itself and a
remainder of 0, at every width on both processors.  A divide by 0 neither stops nor traps:

| Divide by 0 | 65C64, every width | W65C816, 16 bits | W65C816, 32 bits | W65C816, 64 bits |
|---|---|---|---|---|
| unsigned `/` | all ones | all ones | all ones | depends on the dividend |
| signed `/` | -1, or 1 for a negative dividend | the same | the same | depends on the dividend |
| `%` | the dividend | the dividend | the low byte of the dividend's magnitude, with its sign | the dividend |

The 8 and 16 bit types are divided as `int`: 32 bits on the 65C64, 16 on the W65C816.

Every divide (`UDiv` and `SDiv`) also leaves the remainder at the caller's D + 5: 2, 4 or 8 bytes,
the 64 bit ones too, though they work in a frame of their own.  When `x % d` comes straight after
`x / d` with the same operands, signed or unsigned, the compiler reads the remainder from there
instead of calling again (`#!case TestCPP816SharedDivisions`).

### Shifts

<!-- tests TestIR816BackendShiftRoutines -->

| Routine | Value | Count | Result | Called for |
|---|---|---|---|---|
| `R816_Shl32` | scratch a, 32 bits | A | A and X | `<<` of 32 bits |
| `R816_LShr32` | scratch a, 32 bits | A | A and X | `>>` of an unsigned 32 bits |
| `R816_AShr32` | scratch a, 32 bits | A | A and X | `>>` of a signed 32 bits |
| `R816_Shl64`, `R816_LShr64`, `R816_AShr64` | 8 bytes at D + X | A | in place | the same of 64 bits |

They are called for a shift whose count isn't a constant; a shift by a constant, and any of 8 or
16 bits, is done in line.  Only the count's low 6 bits are used: a 32 bit value shifted by 32 to
63 is all zeros, or all sign bits for `R816_AShr32`.  C++ leaves a count as wide as the value or
wider undefined ([expr.shift] p1).  The 64 bit ones change only the value's bytes and the scratch
bytes.  `#!case TestIR816BackendShiftRoutines` shifts two values by every count with each of the
six.

### Counting zeros

<!-- tests TestCPPCallsZeroCountRoutines -->

| Routine | Argument | Result | Called for |
|---|---|---|---|
| `R816_Clz16`, `R816_Ctz16` | pushed: the value, 2 bytes | A | `__builtin_clz`, `__builtin_ctz` |
| `R816_Clz32`, `R816_Ctz32` | pushed: the value, 4 bytes | A | `__builtin_clzl`, `__builtin_ctzl` |

The value is pushed and the caller removes it after the call (`ply`), as for a C function;
`#!case TestCPPCallsZeroCountRoutines` calls both this way from assembly.  The count of 0 is the
width, 16 or 32.  The 64 bit counts (`__builtin_clzll`, `__builtin_ctzll`)
are in line: the value is narrowed by halves to the byte the count ends in, whose count is read
from `R816_Clz8` or `R816_Ctz8` ([Tables the code reads](#tables-the-code-reads)).
`__builtin_popcount` is a loop in line.  [Extensions](extensions.md#counting-bits) has what each
gives.

### Packed BCD

<!-- tests TestCPPCallsBcdRoutines -->

| Routine | Arguments | Result | Called for |
|---|---|---|---|
| `R816_BcdAdd` | pushed: `d`, `s`, `w`, `c` | A: the carry out | `__builtin_bcd_add` |
| `R816_BcdSubtract` | as `R816_BcdAdd`, the borrow for the carry | A: the borrow out | `__builtin_bcd_subtract` |

They are called as C functions: `c` pushed first, then `w`, then the pointers `s` and `d` as 4
bytes each, so `d` is first above the return address, and the caller removes the 12 bytes.  They
work in decimal mode and return with it off (`#!case TestCPPCallsBcdRoutines`).  The builtins are
the W65C816's only; the 65C64 refuses them ([Extensions](extensions.md#packed-bcd)).

### Object copies

<!-- tests TestCPP816ObjectCopies -->

| Routine | Arguments | Result | Called for |
|---|---|---|---|
| `R816_CopyBytes` | pushed: `d`, `s`, `n` | none | an object's copy of over 64 bytes (8 preferring size) |

An object's bytes are copied (an assignment, a trivial copy constructor, an object passed or
returned by value) as a constant `memcpy`'s are: up to 64 bytes, 8 where the build prefers size,
by loads and stores in place (a 2 byte load and store at a time on the W65C816), and past that by
a call ([Extensions](extensions.md#__builtin_memcpy-and-memcpy-copied-in-place)).  The W65C816
calls `R816_CopyBytes`, not [`memcpy`], which changes its own code: an interrupt handler may copy
an object while the code it interrupted is copying one.  It is called as a C function: the 32 bit
count `n` pushed first, then the pointers `s` and `d` as 4 bytes each, and the caller removes the
12 bytes.  It copies 2 bytes a turn, about 12 cycles a byte, across banks and past 64 KB
(`#!case TestCPP816ObjectCopies`).  The 65C64 calls Libc65's
[`memcpy`], reentrant there (`#!case TestCPP65IRObjectCopies`).  Written out a piece at a time
whatever its size, a copy was about 6 bytes of code a byte on the W65C816, and one of over about
10 KB was more than a bank holds.

### Tables the code reads

<!-- tests TestCPP816BitTable64 -->

| Table | Holds | From | Read for |
|---|---|---|---|
| `R816_Bits16`, `R816_Bits32`, `R816_Bits64` | 64 entries of 2, 4 or 8 bytes: 1 << k | the unit | `1 << n` |
| `R816_UTable<c>`, `R816_STable<c>` | 256 words: b / c and b % c | the unit | a hot 8 bit `/` or `%` by c |
| `R816_Clz8`, `R816_Ctz8` | 256 bytes: each byte's leading or trailing zeros | Libc65 | the zero counts |
| MathMult | 128KB: the products of two bytes | Libc65, or the kernal's | multiplies, the soft float's `*` and `/` |
| MathInvertHigh | 128KB: the upper half of a table of reciprocals | Libc65, or the kernal's | the soft float's `/` |

`1 << n`, n not a constant, reads entry n & 63 of `R816_Bits<n>` (`lda [R816_Bits32 + X]:24`, X
being n times the entry's size) instead of shifting: it is a bitmap's mask, and `(1 << n) - 1` the
soft float's rounding mask.  `#!case TestCPP816BitTable64` checks every n of 64 bits, and that no
`R816_Shl64` is called.

`R816_UTable<c>` and `R816_STable<c>` (`R816_UTable10`) are read for an 8 bit divide or remainder
by a constant c of 3 or more (and under 128 for a signed one) that a profile-guided build finds
hot: the value doubled indexes the table, and the quotient is the entry's low byte, the remainder
its high byte.

MathMult and MathInvertHigh are Garth Wilson's tables.  They aren't in the program: they must be
in memory when the code runs.  An HCP65 program finds the kernal's; a program for anything else
links Libc65's copy ([The maths tables](../../hcp65/runtime/w65c816.md#the-maths-tables)).

### Which file holds each

The `R816_` routines are Libc65's assembly, in three files.  The builder links the first and one
of the other two, chosen by [`CCPP65Builder::SetMathTables`] (the `MathTables` option).

| File | Holds |
|---|---|
| `IRW65C816Runtime-Common.asm` | The divides, `R816_Mul64`, the shifts, BCD, the zero counts and their tables. |
| `IRW65C816Runtime-MathTables.asm` | `R816_Mul16`, `R816_Mul32` and `R816_UMulWide32`, reading MathMult. |
| `IRW65C816Runtime-MathSafe.asm` | The same three, reading no table, and `R816_UMul16`, which they call. |

`R816_Mul64` calls `R816_UMulWide32` and `R816_Mul32`, so it reads MathMult exactly when they do.

## The 65C64's signed divides

<!-- tests TestCPPCallsSignedDivideRoutines -->

| Routine | Operands | Result | Called for |
|---|---|---|---|
| `R_DivideSigned` | the dividend in A, the divisor in B | the quotient in A, the remainder in B | 8 to 32 bits |
| `R_DivideSigned64` | the same, A and B 64 bits wide | the same, 64 bits wide | 64 bits |

The 65C64's `#!text div` is unsigned, so a signed divide calls one of these, which divides the
magnitudes and gives the quotient and remainder their signs, rounded as the W65C816's are.  Each
is called with `jsr` and returns with `ret`; it may change A, B, X, Y, W and the flags, keeps V
and S, and uses no pseudo registers.  The 64 bit caller makes A and B 64 bits wide before the call
and 32 after.  Each unit that calls one writes it, in a COMDAT section of its name.  `%` takes
the remainder from B.  Assembly may call one as the compiled code does, in a unit that divides
(`#!case TestCPPCallsSignedDivideRoutines`).

```text
		cpy B, A				; the divisor
		cpy A, X				; the dividend
		jsr R_DivideSigned
		add [0], A				; the quotient
```

## Floating point

Neither processor has floating point instructions: each operation on a `float` or `double` (or a
`long double`, which is a `double`) is a call of Libc65's soft float, but a negation, which flips
the sign bit in line.  The routines are C functions with C linkage, declared in Libc65's
[`Libc65/softfloat.cpp`] (their label is the name with an underscore in front), taking and giving
a float's bits as an integer: [`uint32_t`] for a `float`, [`uint64_t`] for a `double`.

### Names

<!-- tests TestIR65BackendSoftFloatNames -->

| Operation | `float` | `double` | Returns |
|---|---|---|---|
| `+` | `SoftFloatAdd` | `SoftDoubleAdd` | the sum's bits |
| `-` | `SoftFloatSubtract` | `SoftDoubleSubtract` | the difference's bits |
| `*` | `SoftFloatMultiply` | `SoftDoubleMultiply` | the product's bits |
| `/` | `SoftFloatDivide` | `SoftDoubleDivide` | the quotient's bits |
| comparisons | `SoftFloatCompare` | `SoftDoubleCompare` | an `int`: -1, 0, 1, or 2 for a NaN |
| from an integer | `SoftFloatFrom<integer>` | `SoftDoubleFrom<integer>` | the value's bits |
| to an integer | `SoftFloatTo<integer>` | `SoftDoubleTo<integer>` | the integer |
| `float` to `double` | `SoftFloatToDouble` | | the `double`'s bits |
| `double` to `float` | | `SoftDoubleToFloat` | the `float`'s bits |

The integer is `Int` for a signed 32 bit integer and for every integer narrower than 32 bits,
signed or not (it is converted as an [`int32_t`], sign or zero extended, and a conversion to it
goes through `Int` and keeps the low bits), `Unsigned` for an unsigned 32 bit one, and `LongLong`
and `UnsignedLongLong` for 64 bits: `SoftDoubleFromInt` for an `unsigned char`,
`SoftFloatToUnsigned` for an `unsigned long`, `SoftDoubleToUnsignedLongLong`.
`#!case TestIR65BackendSoftFloatNames` checks the names, and what each comparison takes from the
compare's result:

| Comparison | True when the compare gives |
|---|---|
| `<` | -1 |
| `<=` | -1 or 0 |
| `==` | 0 |
| `!=` | anything but 0, so a NaN too |
| `>` | 1 |
| `>=` | 0 or 1 |

`SoftFloatSqrt` and `SoftDoubleSqrt` are there too, for Libc65's [`sqrtf`] and [`sqrt`]; the
compiler doesn't call them.

### What they give

<!-- tests TestCPP816Floats -->

Each gives the bits a PC's SSE gives: rounded to the nearest, ties to even; subnormals, both zeros,
infinities and NaNs as [Data Layout](data.md#floating-point) has them; an operation that has no
value gives the default NaN (`0xFFC00000`, `0xFFF8000000000000`), a NaN operand comes back
quietened (the first, if both are NaNs), and a conversion to an integer that is out of range, or
of a NaN, gives the most negative integer.  `#!case TestCPP816Floats` runs BaseLib's float helpers
and quaternions on the W65C816 with the soft float in assembly and compares every result with the
host's, bit for bit.

### On the 65C64

The operands are pushed, the right one first, so that the left is the first argument at
`[5 + S]`, each at its size: 4 bytes for a `float` or a 32 bit integer, 8 for a `double` or a 64
bit integer.  An integer narrower than 32 bits is pushed as a 4 byte `int`, sign or zero extended.
The routine is called at its plain label with `jsr`, and the caller removes the operands.  The
result is in A, all 8 bytes of it for a `double` or a 64 bit integer, the caller making A 64 bits
wide to store it.  A routine may change A, B, X, Y, W and the flags; it keeps V and S, and uses no
pseudo registers, so a value kept in one lives across the call.

```text
		cpy A, [0]				; d, 64 bits wide
		psh A					; d + d: the right operand, then the left
		cpy A, [0]
		psh A
		wth A, 32
		jsr _SoftDoubleAdd
		add S, 16
		wth A, 64
		cpy [0], A				; the sum, all of A
```

`softfloat.asm` also has register entries (`_SoftFloatAdd.ab`, `_SoftFloatToInt.a` ...) for C++
that calls these functions by name; the compiler's float operations call the plain labels.

### On the W65C816

<!-- tests TestCPP816FrameOperandFloats TestCPPCallsSoftFloatFrame -->

With the assembly units (on, [Compile Options](options.md#assembly-units-and-the-soft-float))
the routines are `softfloatW65C816.asm`'s, and the compiler calls their **frame operand entries**,
the name with `.dp` after it (`_SoftFloatAdd.dp`).  The operands stay in the caller's frame:

| Register | Holds on entry |
|---|---|
| X | The offset from D of the first operand |
| Y | The offset from D of the second, for an operation with two |
| A | The offset from D where a 64 bit result is written, which may be an operand's own |

A result of 32 bits comes back in A (the low word) and X (the high word); the compare's `int` in
A.  Nothing is pushed or removed.  An operand that isn't in the frame (a constant, a global) is
copied there first, the first to D + 5 and the second to D + 15, and an integer narrower than 32
bits is extended to 32 at D + 5 before a conversion from it.  The routine keeps D, the data bank
and the 16 bit widths, may change A, X, Y and the flags, and changes nothing of the caller's
frame but a 64 bit result's place, its scratch bytes and operands included.  It makes a frame of
its own of 186 bytes or more, rounded down to a page boundary, so a call takes up to about 450
bytes of stack (`#!case TestCPPCallsSoftFloatFrame`, a `double` divide from assembly with a
direct page of its own).  The multiply and divide read
MathMult, and the divide MathInvertHigh, whichever math file the program has.

```text
		ldx 23					; f * f: both operands at D + 23
		ldy 23
		jsl _SoftFloatMultiply.dp
		sta [D + 23]			; the product's low word
		stx [D + 25]
		ldx 27					; d + d, the sum written over d at D + 27
		ldy 27
		lda 27
		jsl _SoftDoubleAdd.dp
```

`#!case TestCPP816FrameOperandFloats` runs every operation, comparison and conversion this way and
compares the results with the host's.  The plain labels (`_SoftFloatAdd`) are the stack entries,
for function pointers and assembly: every argument pushed as a C function's, a 64 bit result
through a pointer pushed after them.

### On the W65C816, without the assembly units

<!-- tests TestCPP816RegisterFloats TestCPPCallsSoftFloatWithoutAssembly -->

Without the assembly units `softfloat.cpp` is compiled, and each routine is called as the C
function it is ([Calling Conventions](calling.md)): at its register entry when an argument goes in
a register, the rest pushed, a 64 bit result through a hidden pointer that comes first.  So
`_SoftFloatAdd.ax` takes a in A and X and b pushed, `_SoftDoubleAdd.ax` the result's pointer in A
and X and both operands pushed, and `_SoftDoubleCompare`, whose operands are each too wide for the
registers, is called at its plain label with both pushed (`#!case TestCPP816RegisterFloats`).  A
conversion from an integer of 32 bits or fewer pushes it extended to 32 bits, sign or zero: to a
`float` at the plain label (`_SoftFloatFromInt`), to a `double` at `_SoftDoubleFromInt.ax`, whose
result pointer is in A and X (`#!case TestCPPCallsSoftFloatWithoutAssembly`).
Without register arguments ([`CCPPCompileOptions::mbRegisterArguments`] off) every routine is
called at its plain label with everything pushed.  The caller removes what it pushed, and a call
may change what any call may.

## Memory and string functions

<!-- tests TestCPP816StringRegisters TestCPP816MathRegisters -->

The optimiser makes a loop that fills, copies, compares or searches memory a call of the C
library function that does the same ([Optimiser](../optimiser.md#loop-idioms)), and
`__builtin_memcpy` of a count over the in-line limit is a call of [`memcpy`]
([Extensions](extensions.md)).  They are Libc65's functions, called as any function is, by name at
the register entry [Calling Conventions](calling.md) names for them:

| The loop | 65C64 | W65C816 | W65C816, 32 bit count |
|---|---|---|---|
| fills | `_memset.aby` | `_memset.axy` | `_memset32.axy` |
| copies | `_memmove.aby` | `_memmove.axssy` | `_memmove32.ax` |
| compares | `_memcmp.aby` | `_memcmp.axssy` | `_memcmp32.ax` |
| measures a string | `_strlen.a` | `_strlen.ax` | `_strlen32.ax` |
| looks for a byte | `_memchr.aby` | `_memchr.axy` | `_memchr32.axy` |
| looks for a character in a string | `_strchr.ab` | `_strchr.axy` | |
| `__builtin_memcpy` | `_memcpy.aby` | `_memcpy.axssy` | |

On the W65C816 [`size_t`] is 16 bits, so the function itself is called only when the count
is known to fit: the loop's counter is 16 bits or fewer and steps a byte at a time.  Otherwise the
function's 32 bit form ([`memset32`] and the others, Libc65's own) is called with a 32 bit count.
On the 65C64 [`size_t`] is 32 bits and there is one form.

The W65C816's [`memcpy`], [`memmove`] and [`memset`], and their 32 bit forms, change their own
code (a block move's banks), so they aren't reentrant: an interrupt handler mustn't call one, or
have a loop the optimiser turns into one, while the program may be in one.  An object's copy
doesn't call them ([Object copies](#object-copies)).  Write such a loop in
a handler so that it isn't one of the idioms ([Optimiser](../optimiser.md#loop-idioms)), or copy
in assembly.

Libc65's functions written in assembly have both entries, as compiled functions do: the register
entry that C++ calls by name, and the plain label that a call through a pointer reaches with every
argument pushed.  `#!case TestCPP816StringRegisters` calls the string functions both ways
(`_strlen.ax`, `_strchr.axy`, `_memcpy32.ax`, `_memset32.axy`) and compares their results with
the host's, and `#!case TestCPP816MathRegisters` does the same for `<math.h>`'s (`_fabs.ax`,
`_sqrt.ax`, `_ldexp.axssssy`).

## Routines on other pages

The exception routines are on [Exception Unwinding](unwinding.md#the-runtimes-routines),
`dynamic_cast`'s and the other routines for objects on
[Objects at Run Time](objects.md#routines-the-compiler-writes), and the start-up's on
[Start-up and Exit](startup.md).

| Routines | Page |
|---|---|
| [`__AllocateException`], [`__FreeException`], [`__Throw`], [`__Match`], [`__MatchExact`], [`__BeginCatch`] | Exception Unwinding |
| [`__EndCatch`], [`__Rethrow`], [`__Terminate`], [`__Unexpected`], [`__ThrowBadException`] | Exception Unwinding |
| [`__ThrowBadCast`], [`__ThrowBadTypeid`], [`__ThrowBadArrayNewLength`], [`__CurrentException`] | Exception Unwinding |
| [`__ExceptionPtrCopy`], [`__ExceptionPtrRelease`], `R_DestroyThrown<type>`, `R_Exceptions` | Exception Unwinding |
| `R_DynamicCast`, `R_Pure`, `R_BadCast`, `R_RecursiveInit` | Objects at Run Time |
| `R_Initialise<n>`, `R_Finalise<n>`, `R_RunExitLists`, `__RunAtExit` | Start-up and Exit |
