# Calling Conventions

How compiled code calls a function and returns from it on each processor: which registers a call
keeps and which it may change; where each argument goes; how a variadic call and an object passed
or returned by value are made; where `this` and the result are; what a frame looks like from
outside; and the two entries a function with register arguments has.  This is enough to write
assembly that calls compiled code, or that compiled code calls, and to find a function's arguments
and locals in a debugger.  How the labels are made from C++ names is on
[Names](names.md); how the runtime's own routines (multiply, divide, shifts, the soft float) are
called is on [Runtime Routines](runtime.md); how an exception leaves a function is on
[Exception Unwinding](unwinding.md).

Each processor has one convention, used for every function whatever its linkage: C++ and
`extern "C"` functions, members, constructors, lambdas' functions, thunks and the routines the
compiler writes are all called the same way.  The calling convention keywords other compilers take
(`__cdecl`, `__stdcall`, `__fastcall` ...) are accepted and ignored ([Extensions](extensions.md)).
N4140 leaves all of this to the implementation; the only part of the language it touches is the
order in which a call's arguments are worked out, which it leaves unsequenced ([expr.call] p8): the
compiler works them out right to left, the order they are pushed, whether the call is by name or
through a pointer (`#!case TestCPPCallsArgumentOrder`).

One compile option changes the convention: `RegisterArguments`
([`CCPPCompileOptions::mbRegisterArguments`], on) passes a call's first arguments in registers.
Off, every argument is pushed and every function has only its plain label
([Compile Options](options.md#register-arguments)).  The option is the whole program's, so every
unit and library of a program is built with the same convention.

## At a glance

| | 65C64 | W65C816 |
|---|---|---|
| Call and return | `jsr`, `ret` (a 4 byte return address) | `jsl`, `rtl` (a 3 byte return address) |
| Register arguments | A, B and Y, an argument of 32 bits or less each | A, X and Y, a word each |
| Pushed arguments | the last first, each at its own size | the last first, each in 16 bit words |
| `this` | X | the first argument |
| Removed by | the caller | the caller |
| Results | A (all 64 bits of it for a 64 bit value) | A, or A and X; 64 bits through a hidden pointer |
| Objects returned | through a pointer the caller passes | through a pointer the caller passes |
| Kept by a call | V, S, `[$80]` to `[$FF]`, the registers' widths | D, S, the data bank, the mode |
| May change | A, B, X, Y, W, `[$00]` to `[$7F]`, the flags | A, X, Y, the flags |
| Frame pointer | V | D |

## Registers

<!-- tests TestCPPCallsKeptRegisters -->

### 65C64

| Register | Use | Across a call |
|---|---|---|
| A | Expression values, the first register argument, and the result | May change |
| B | The right operand of an operator, and the second register argument | May change |
| X | Addresses, and `this` in a call of a member function | May change |
| Y | Scratch, and the third register argument | May change |
| V | The frame pointer | Kept |
| W | Scratch, and the step count of `#!text mul` and `#!text div` | May change |
| S | The stack pointer | Kept |

A, B, X and Y are 32 bits wide at every call and return.  Code that changes a width sets it
back.  Values of 8 or 16 bits are read and written with [`cpyx`](../../65c64/instructions/cpyx.md),
which extends them into the 32 bit register.  A holds 64 bits: a 64 bit value is worked on with A
64 bits wide (`wth A, 64`), and a 64 bit result is all of A, though A is 32 bits wide at the
return: the caller makes A 64 bits wide to read it all (`#!case TestCPPCallsKeptRegisters`).

A function that needs no frame may keep a value of its own in V; it pushes V first and pulls it
before it returns, so V is kept either way.  W and B may hold a function's values between calls
([Compile Options](options.md#65c64s-v-w-and-b)).  Of the three only V is kept: with those options
or without them, W and B may change across any call.

#### W

W is a register like any other: compiled code keeps values in it, and a call may change it.
Don't count on it being 0 at a call or a return.

`#!text mul` and `#!text div` count their steps in W from 0, so compiled code sets it to 0 just
before one (and leaves that out when W is known to be 0 already):

```text
	cpy W, 0
	mul
```

#### Pseudo registers

The first 256 bytes of memory, `0000:0000` to `0000:00FF`, are the *pseudo registers*: 32 bit
places that the compiler uses like extra registers, as a 6502 program uses the zero page.  They
are reached with one word [offset addressing](../../65c64/operands.md#address-offset): slower than
a register, but quicker to reach than the frame.  They are written `[n]`, whatever W holds.

| Pseudo registers | Across a call |
|---|---|
| `[$00]` to `[$7F]` | May change |
| `[$80]` to `[$FF]` | Kept: a function that uses one pushes it in its prologue and pulls it before it returns |

A function without a frame keeps values that live across its calls in `[$80]` up, and works in
`[$00]` up: assembly that calls one finds `[$80]` to `[$FF]` as it left them and can't count on
`[$00]` to `[$7F]` (`#!case TestCPPCallsKeptRegisters`).  The runtime routines use no pseudo
registers.

### W65C816

| Register | Use | Across a call |
|---|---|---|
| A | The first register argument word, and the result's low word | May change |
| X | The second register argument word, and a 32 bit result's high word | May change |
| Y | The third register argument word, and scratch | May change |
| D | The frame: each function points it at its own | Kept |
| S | The stack pointer, in bank 0 | Kept |
| B (the data bank) | Not used by compiled code, which reaches memory with long addresses | Kept |
| P | m and x clear (A, X and Y 16 bits wide), native mode | The mode kept; the flags may change |

A, X and Y are 16 bits wide (`rep (m, x)`) at every function's entry and exit.  Code that wants 8
bits switches to them around the instruction and back.  Compiled code's `adc` and `sbc` are
binary: the decimal flag is clear, as the processor's reset leaves it.  Nothing clears it: neither
the start-up nor compiled code has a `cld` (or a `sed`), so it is clear when `main` is entered only
because reset left it so, and assembly that sets it must clear it before it calls compiled code
or returns to it.  Compiled code never changes the data bank, so a call keeps whatever B the
caller set (`#!case TestCPPCallsKeptRegisters`).  The carry flag at a return means something only
in a program built with exceptions ([below](#carry-flag)).

A function's frame is its own direct page ([Frames](#w65c816s-frames)), so it saves and
restores D, and nothing else of its caller's frame needs saving: a call doesn't touch its caller's
direct page, except a runtime routine's, which works in its caller's scratch bytes
([Runtime Routines](runtime.md)).

## Arguments

<!-- tests TestCPP65GeneratorConvention TestIR816BackendParameterPlaces
TestCPPCallsArgumentOrder -->

A call's arguments are converted to their parameters' types, then passed in the order of the
parameters, with the hidden ones first:

1. On the W65C816, the pointer a 64 bit result is written through
   ([Results](#results)).
2. `this`, in a call of a member function ([this](#this)).  On the 65C64 it is always in X and
   takes no other place.
3. In a call of a base version of a constructor or destructor of a class with virtual bases, a
   pointer to its entries in the VTT ([Objects at Run Time](objects.md#virtual-bases)).
4. The address an object returned by value is to be made at
   ([Objects returned by value](#objects-returned-by-value)).
5. The parameters, left to right.

Arguments that don't go in registers ([Register arguments](#register-arguments)) are pushed, the
last first, so the first is at the lowest address, just above the return address.  The caller
removes them after the call: on the 65C64 with `add S, n`, on the W65C816 with a `ply` for each
word up to 4 bytes (Y is free after a call) and with `tsc`, `clc`, `adc n`, `tcs` past that.  When
the caller tests the carry flag after the call, for an exception ([Carry flag](#carry-flag)),
the W65C816 pulls up to 8 bytes with `ply` instead, since the `adc` would change the carry
([Exception Unwinding](unwinding.md#carry-flag) has the rest).

| Argument | 65C64 | W65C816 |
|---|---|---|
| `bool`, `char` and the other 8 bit types | 1 byte | 1 word, the high byte 0 |
| `short`, `wchar_t`, `char16_t` | 2 bytes | 1 word |
| `int` | 4 bytes | 1 word |
| `long`, `char32_t`, `float`, pointers, references | 4 bytes | 2 words, the low word first |
| `long long`, `double`, `long double` | 8 bytes | 4 words, the low word first |
| an object passed as its bytes | its size | its size, rounded up to a word |
| an object passed by address | 4 bytes | 2 words |

On the 65C64 an argument takes exactly its own size and nothing is aligned: `Sum(char, short, int,
unsigned char)` called with everything pushed takes 1 + 2 + 4 + 1 bytes
(`#!case TestCPP65GeneratorConvention`).  On the W65C816 every argument is whole words, and a
narrow one is zero extended in its word: a `char` of -3 is the word `$00FD`, and a `bool` is 0 or
1.  A pointer's fourth byte is always 0 ([Data Layout](data.md#pointers-and-references)).

An argument isn't promoted beyond its parameter's type: a `char` parameter is passed as a
`char`.  Only a variadic function's extra arguments are promoted
([Variadic functions](#variadic-functions)).

The bytes of the pushed arguments are the called function's while it runs: it may write over an
argument it has finished with, and an object passed as its bytes is changed in place
(`#!case TestIR816BackendParameterPlaces`).  Nothing past the last pushed argument is written.  A
caller can't count on what its pushed arguments hold after the call.

```text
	.org $2000
	psh 3:32		; the second argument
	psh 2:32		; the first argument
	jsr Add			; Add(2, 3), every argument pushed
	add S, 8		; remove the arguments
	stp

Add:
	cpy A, [5 + S]		; the first argument, above the return address
	cpy B, [9 + S]		; the second
	add A, B
	ret			; the result is in A
```

The 65C64's stack is post-decrement: S points at the byte below the last value pushed.  On entry
the return address is at `[1 + S]` and the first pushed argument at `[5 + S]`.  On the W65C816 the
return address is at `[S + 1]` to `[S + 3]` and the first pushed argument word at `[S + 4]`.

### Register arguments

<!-- tests TestCPP65RegisterArguments TestCPP816RegisterArguments -->

With the `RegisterArguments` option, a call by name of a function that isn't variadic and has no
parameter of class type passes its first arguments in registers, whether the function has C++ or
C linkage.  Every caller works the same rule out from the declaration's parameter types alone:

- The arguments are taken in order, the hidden ones first (but the 65C64's `this`, which is in X).
  Each takes the next free registers when it fits in them: on the 65C64 one register, A, then B,
  then Y, for an argument of 32 bits or less; on the W65C816 one register a word, A, then X, then
  Y, for an argument whose words all fit in those left.
- An argument that doesn't fit is pushed, and a later, smaller one may still take a register.  On
  the 65C64 a `long long` or `double` is always pushed.  On the W65C816 a 64 bit argument is always
  pushed, and a 32 bit one needs two registers in a row: A and X, or X and Y.
- The registers are used from the first: no argument skips a free register.

A function that takes arguments in registers has two labels.  Its code is at its label plus a
**suffix** naming where each argument is: a dot, then a letter for each unit of each argument (a
word on the W65C816, 32 bits on the 65C64), for a register `a`, `b` or `y` on the 65C64 and `a`, `x`
or `y` on the W65C816, or `s` for a pushed one; the pushed ones at the end are left out.  The caller
calls that label.  A caller and a definition that disagree don't link.  A function none of whose
arguments go in a register has only its plain label.

| Function | 65C64 | W65C816 |
|---|---|---|
| `int Add(int, int)` | `_Add__Fii.ab` | `_Add__Fii.ax` |
| `long Mix(char, long, short, int)` | `_Mix__Fclsi.aby` | `_Mix__Fclsi.axy` |
| `long Mixed(long, long, int)` | `_Mixed__Flli.aby` | `_Mixed__Flli.axssy` |
| `int Four(int, int, int, int)` | `_Four__Fiiii.aby` | `_Four__Fiiii.axy` |
| `long long Wide(long long, int)` | `_Wide__Fxi.ssa` | `_Wide__Fxi.axssssy` |
| `long long Twice(int, long long)` | `_Twice__Fix.a` | `_Twice__Fix.axy` |
| `int Sum(const short*, unsigned short)` | `_Sum__FPKst.ab` | `_Sum__FPKst.axy` |
| `extern "C" long CAdd(long, int)` | `_CAdd.ab` | `_CAdd.axy` |

`Wide` on the W65C816 takes its hidden result pointer in A and X, `a` pushed (four words) and `b`
in Y.  `Four`'s fourth argument is pushed on both.  On the 65C64 `Wide`'s `a` is pushed and `b`
is in A; its suffix names both of `a`'s units, `ss`, before `b`'s `a`
(`#!case TestCPP65RegisterArguments`, `#!case TestCPP816RegisterArguments`).

A call through a pointer to a function or a vtable, and a call from a thunk, pushes every
argument and calls the plain label ([Stack entry](#stack-entry)).  A call by name is
always made at the register entry.

### Narrow arguments and results in registers

<!-- tests TestCPPCallsNarrowArguments -->

A caller zero extends a register argument narrower than its register: on the 65C64 an 8 or 16 bit
argument fills the 32 bit register with zeros above it, and on the W65C816 an 8 bit argument has a
high byte of 0 in its word, as on the stack.  The called function counts on that.  An unsigned
argument is used as it came: `int WidenU(unsigned char c) { return c; }` called by assembly with
`$ABCDEFFD` in A on the 65C64 returns all of it, and with `$12FD` on the W65C816 returns `$12FD`.  A
signed one is sign extended by the called function: on the 65C64 from the argument's own bits, so
the bits above don't matter; on the W65C816 from its word, on the assumption that the high byte is
0, so a `signed char` given `$12FD` comes out `$11FD`, not -3.  Assembly that calls compiled code
passes narrow arguments zero extended.

A narrow result is the other way: the caller extends or masks it itself and reads only its own
bits, so a function written in assembly may return a `char` with anything above it
(`#!case TestCPPCallsNarrowArguments`).

### Stack entry

A function with register arguments keeps its plain label as an entry for callers that push every
argument: function pointers, vtables, thunks, assembly, and every caller when the
`RegisterArguments` option is off.  Its arguments are then all on the stack, as a function without
register arguments takes them (the hidden ones in the order above).  The entry loads the
registers from the stack and goes on to the register entry:

- On the 65C64 it loads A, B and Y from the stack.  When the function takes no other argument on
  the stack it falls through into the body.  Otherwise it pushes the stacked arguments again, so
  they are just above a return address, calls the body, removes them and returns.  `this` is in X
  at either entry.
- On the W65C816 it loads Y, X and A from the stack and moves the pushed words down over the
  register words, to just above the return address, where the body wants them; the words left
  above them are the caller's to remove, as always.  When all three registers hold arguments and
  A's word is in the way, it pushes the stacked words again instead, calls the body, removes them
  and returns.

`Mix` on the 65C64, both entries:

```text
_Mix__Fclsi:					; every argument pushed: c, l, s, i
		cpy A, [12 + S]			; i, pushed again
		psh A
		wth Y, 16
		cpy Y, [14 + S]			; s, into Y
		wthx Y, 32
		cpy B, [10 + S]			; l, into B
		wth A, 8
		cpy A, [9 + S]			; c, into A
		wthx A, 32
		jsr _Mix__Fclsi.aby
		add S, 4
		ret
		.global _Mix__Fclsi.aby
_Mix__Fclsi.aby:				; c in A, l in B, s in Y, i at [5 + S]
		...
```

and `Sum(const short* p, unsigned short n, long k)` on the W65C816, which takes `p` in A and X,
`n` in Y and `k` on the stack: all three registers are taken and A's word is in the way, so the
plain label pushes `k` again and calls the body:

```text
_Sum__FPKstl:					; every argument pushed: p, n, k
		lda [S + 12]			; k's two words, pushed again
		pha
		lda [S + 12]
		pha
		lda [S + 12]			; n, into Y
		tay
		lda [S + 10]			; p's high word, into X
		tax
		lda [S + 8]				; p's low word, into A
		jsl _Sum__FPKstl.axy
		...
```

Hand-written assembly that C++ calls by name defines the suffixed label if the C++ declaration
gives it register arguments, and the plain label too if it may be called through a pointer or
with the option off.  Libc65's `stringW65C816.asm` defines both for each of its functions.
Assembly that calls a C++ function may call either: the plain label with everything pushed is the
simpler.

## Variadic functions

<!-- tests TestLibc65StdargArguments TestCPP816VariadicObjectParameters -->

A variadic function takes every argument on the stack, its named ones too, and has only its plain
label.  The extra arguments are pushed after the default argument promotions: `bool`, `char`,
`short` and the other types narrower than `int` become `int`, an unscoped enumeration its promoted
type, and `float` becomes `double` ([expr.call] p7).  Each is then pushed at its own size as
above: on the 65C64 a promoted `char` is 4 bytes and a `double` 8; on the W65C816 a promoted `char`
is 1 word.  A named parameter keeps its own size: on the 65C64 a `char` named last is 1 byte.

`Sum(char n, ...)` called as `Sum(2, c, s, f, ll)`, with `c` a `char`, `s` a `short`, `f` a
`float` and `ll` a `long long`, pushes 1 + 4 + 4 + 8 + 8 = 25 bytes on the 65C64 and
2 + 2 + 2 + 8 + 8 = 22 on the W65C816.

[`va_list`] is Libc65's `char*` ([`Libc65/stdarg.h`]), pointing at the next argument.  [`va_start`]
points it just past the last named parameter, where the caller pushed the first extra argument: the
address of the parameter plus its size, rounded up to a word on the W65C816, so after a `char` or
`bool` it skips 2 bytes there and 1 on the 65C64.  `va_arg(ap, T)` reads a `T` there and steps past
it, so it must be given the promoted type.  [`va_copy`] copies the pointer and [`va_end`] clears it
(`#!case TestLibc65StdargArguments`).  A variadic function's parameters stay where they were pushed,
in a debug build too, so [`va_start`] finds them.

A named parameter of a class that isn't trivially copyable is passed by the address of a copy the
caller makes and destroys, as in any call (`#!case TestCPP816VariadicObjectParameters`).  The
compiler supports no other object in a variadic call: a trivially copyable object as a named
parameter, an object as the last named parameter, and an object as an extra argument (*"Objects
cannot be passed by value by the compiler yet"*) are refused.  C++14 accepts all three, the last
for a trivially copyable class ([expr.call] p7).

## Objects passed by value

<!-- tests TestCPP65IRObjectsByValue TestCPP816ObjectArguments TestCPPCallsParameterLifetimes -->

How an object is passed depends on its class:

- **Passed as its bytes**: a class that declares no copy or move constructor, and none of whose
  bases and members does, whatever its destructor.  The caller copies it onto the stack, a
  piece at a time (4 bytes, then 2 and 1 for what is left), so its bytes lie in order where the
  parameter is, and the called function uses them in place.  The parameter is the called
  function's: it destroys it at its end.  An argument made for the call (a call's result,
  `Class(...)`, one a converting constructor makes) is made straight into a temporary the caller
  doesn't destroy.  An object of a class with a vtable is copied through a temporary of the
  parameter's class, so the parameter's vtable pointer is its own class's: a derived object passed
  as its base is a base.
- **Passed by address**: a class with a copy or move constructor, its own or a base's or a
  member's.  The caller makes a copy with the constructor in a temporary of its own, passes its
  address, and destroys the copy at the end of the full expression, as the Itanium C++ ABI does.
  The called function works on the caller's copy.

A parameter passed as its bytes is destroyed as the function returns, before the rest of the full
expression with the call.  A copy passed by address is destroyed at the end of that full expression
(`#!case TestCPPCallsParameterLifetimes`).  N4140 ends a parameter's lifetime when the function
returns ([expr.call] p4), so the second differs from C++14's text; later standards leave the choice
to the implementation, and g++ destroys both at the end of the full expression, as the Itanium C++
ABI has it.

An object argument is copied when it is worked out, so an argument to its left that changes it
doesn't change the copy (`#!case TestCPP65IRObjectsByValue`).  A copy constructor with more
parameters, all with defaults, is a copy constructor here too.

A function with a parameter of class type, passed either way, takes no register arguments: every
argument is pushed, so an object's pieces stay together where its caller pushed them
(`#!case TestCPP816ObjectArguments`).  The rule is the declaration's, so it holds even where the
class isn't complete.  A pointer or reference to an object is an ordinary argument.

## this

On the 65C64 `this` is in X in every call of a member function, by name, through a vtable, a
pointer to a member function or a thunk, and whether or not the other arguments are in registers.
It takes no other register and no place on the stack.

On the W65C816 `this` is the first argument, the hidden 64 bit result pointer aside: in A and X
with register arguments, the first pushed otherwise.  A member function that returns 64 bits
takes its result pointer in A and X and so `this` on the stack.  Through a vtable or a pointer,
`this` is the first word pair pushed, just above the return address.

| Member | 65C64 | W65C816 |
|---|---|---|
| `int CObj::Get(int k)` | `this` X, `k` A: `.a` | `this` A and X, `k` Y: `.axy` |
| `SPair CObj::Pair(int k)` | `this` X, result A, `k` B: `.ab` | `this` A, X, result pushed, `k` Y: `.axssy` |
| `long long CObj::Big(int k)` | `this` X, `k` A: `.a` | result A, X, `this` pushed, `k` Y: `.axssy` |

A lambda's function's `this` is its closure.

## Results

<!-- tests TestCPP816ReturnedObjectSlots TestCPPCallsObjectResultAddress -->

| Result | 65C64 | W65C816 |
|---|---|---|
| `void` | nothing | nothing |
| 8 and 16 bits, `int` | A | A |
| 32 bits: `long`, `float`, pointers, references | A | A (low word) and X (high word) |
| 64 bits: `long long`, `double`, `long double` | A, 64 bits | through the hidden result pointer |
| An object | made at the result address; the address in A | made at the result address; the address in A and X |

On the W65C816 a function returning 64 bits is given a hidden pointer, its first argument, and
writes the value through it.  The caller passes the address of a place in its own frame.

### Objects returned by value

Every object is returned through memory, however small: there is no return in registers.  The
caller passes the address of the memory the result is to be made in, as the argument after
`this` (and the VTT pointer), and the function makes the result there, then returns that address,
in A on the 65C64 and in A and X on the W65C816, a member function too
(`#!case TestCPPCallsObjectResultAddress`).
For an object initialised from the call (`SPair p = Make();`) the address is the object's own,
so it is made in place; otherwise it is a temporary of the caller's, which the caller destroys
at the end of the full expression.  A function may make a trivially copyable result in its own
frame first and copy it to the address before it returns (`#!case TestCPP816ReturnedObjectSlots`).

## Calls through pointers

A call through a pointer to a function, a vtable's slot or a pointer to a member function pushes
every argument and calls the function's plain label.  The address is a function's plain label,
whether or not it has register arguments ([Objects at Run Time](objects.md#virtual-calls) says
how a virtual call finds it).

On the 65C64 `jsr` takes the address from a register (`jsr X`; not X when `this` is there, nor W
or B), from memory where the pointer is kept (`jsr [1 + V]`, `jsr [8]`), or from A, where it is
loaded otherwise:

```text
		cpy X, [_gp]			; the pointer
		psh 100:32				; the arguments, all pushed
		psh 4:16
		cpy A, V
		add A, 1
		psh A
		jsr X
		add S, 10
```

The W65C816 has no `jsl` through a pointer, so the caller pushes a return address and the target
less 1, then "returns" into it with `rtl` (which adds 1 to the low 16 bits only).  With the
pointer on the direct page, its high word is pushed with a byte's room below it, and the target's
low word less 1 written over that byte and the high byte:

```text
		phk						; the return bank
		per L10 - 1				; the return offset
		pei [D + 28]			; the target's bank and high byte
		phb						; a byte's room
		lda [D + 27]			; the target's low word
		dec A
		sta [S + 1]
		rtl
L10:
```

and otherwise the bank is pushed through an 8 bit A:

```text
		phk
		per L3 - 1
		sep m
		lda [D + 29]			; the target's bank
		pha
		rep m
		lda [D + 27]			; the target's offset, less 1
		dec A
		pha
		rtl
L3:
```

## Frames

<!-- tests TestCPP816AlignedFrames TestCPP816AlignedFrameUnreadArguments TestCPP816AlignedBigFrameArguments -->

A frame is what a function keeps on the stack between its caller's arguments and its own calls:
the link to its caller, its saved registers, its locals and its temporaries.  No frame records
anything for an exception or for walking the stack ([Exception Unwinding](unwinding.md)); a
debugger reads where each function's frame is from the unit's debug records
([Debug Records](debug.md)).  Neither processor's code ever writes below S, where an interrupt
pushes: S is moved down before a frame is written.

### 65C64's frames

A function with local variables keeps the caller's V on the stack and points V at its own frame:

```text
	.org $2000
Function:
	psh V
	sub S, 16		; the frame: 16 bytes of locals
	cpy V, S
	cpy A, [1 + 16 + 8 + V]	; the first argument
	cpy [1 + V], A		; the first local
	add S, 16
	pul V
	ret
```

| Place | What |
|---|---|
| `[1 + n + V]` | The local n bytes into the frame |
| `[1 + frame + V]` | The caller's V |
| `[1 + frame + 4 + V]` | The return address |
| `[1 + frame + 8 + n + V]` | The pushed argument n bytes after the first |

The frame is the locals, each aligned to its size (4 bytes at most), rounded up to 4 bytes.
Places from V don't move when values are pushed, which places from S do.  `main`'s first local
is at `$1F:FFF4` when it is entered from the start-up: the return address at `$1F:FFFC`, the
caller's V below it, then the local (`#!case TestCPP65GeneratorConvention`).

A function with nothing in its frame doesn't set V up.  It reads its pushed arguments from S, as
`Add` does above, and keeps its values in registers and pseudo registers; it pushes V only when
it keeps a value in it.  A register argument whose address is taken is stored in the frame.

### W65C816's frames

The direct page is the frame.  A function points D at its own stack frame, so its locals, its
temporaries and its arguments are all direct page operands, and every addressing mode works on
them: `inc [D + n]`, `pei [D + n]`, and following a far pointer straight from a local with
`lda [[D + n]:24 + Y]`.  Each function has its own D, so nothing needs saving across calls.

```text
_Dot__FPC6SPointPC6SPoint.ax:
		phd						; the caller's D
		phx						; the register arguments, into the frame's top
		pha
		tsc
		sec
		sbc 30					; the rest of the frame
		tcs
		tcd						; D = S
		...
		tay						; keep the result's low word
		tdc
		clc
		adc 34					; S back above the frame and the register words
		tcs
		tya
		pld
		rtl
```

| Place | What |
|---|---|
| `[D + 1]` to `[D + 22]` | Scratch bytes: a pointer being followed, a call's result, a runtime routine's operands |
| `[D + 23]` on | Temporaries, then the locals |
| the frame's top | The words that came in registers, A's lowest |
| `[D + frame + 1]` | The caller's D |
| `[D + frame + 3]` | The return address, 3 bytes |
| `[D + frame + 6 + n]` | The pushed argument n bytes after the first |

`Add(int, int)` with its arguments in A and X has a 28 byte frame: `a` at `[D + 25]`, `b` at
`[D + 27]`, the caller's D at `[D + 29]`.  A function whose code never uses its frame keeps none:
with `phd`, `tsc`, `tcd` and no frame, its first pushed argument is at `[D + 6]`; with no `D + n`
at all it doesn't save or set D.

A frame of more than 256 bytes has its far part, past what `[D + n]` reaches, reached through X.
A frame over 48KB is an error at the function's definition, with the frame's size: *"The frame is too
big for the W65C816's stack (bytes) [50038]"* (`#!case TestCPPDclLargestArray`).

### Aligned frames

A direct page access costs a cycle more when D isn't on a page boundary.  For a function that
makes many direct page accesses, the prologue rounds D and S down to the page (`and 0xFF00`),
copies the arguments up to the frame, and keeps S as it was in the frame for the epilogue.  The
places from D are the same as in any frame, but the link isn't there: S as it was is kept at
`[D + frame + 1]`, where the caller's D would be, and the caller's D and the return address are
above that S.  It costs up to 255 bytes of stack a call, so it is only done where it pays and
never for a function that may recurse, that is variadic, or that ends in a jump to another:

- **Estimated** (the default): a function with loops whose direct page accesses, weighted 8 for each
  loop they are in, are at least 3 times what aligning costs a call.
- **Measured** (profile guided): a profiled run ([`CAsm65ProfiledCore::Run`], into a
  [`CAsmProfile`]) counts each function's direct page accesses and calls, and whether it was ever
  entered again while running.  [`CCPP65Builder::SetFrameProfile`] gives that to the back end, which
  aligns a function never seen recursing whose accesses are at least 3 times the cost and that saves
  at least a ten thousandth of the profiled cycles.

`#!case TestCPP816AlignedFrames` has both: estimated, three functions with loops are aligned and
the one that calls itself isn't; measured, a loop that ran 3 times once isn't worth it.  Only the
argument words the function reads are copied: an argument it ignores, or a `long`'s high word
when only the low word is used, isn't, so a debugger reads nothing meaningful there
(`#!case TestCPP816AlignedFrameUnreadArguments`).  An aligned frame of more than 256 bytes pushes
its pushed arguments and then its register words into place, and keeps S as it was in two bytes
of the page (`#!case TestCPP816AlignedBigFrameArguments`).

```text
_Sum__FPKstl.axy:
		phd
		phy						; the register words
		phx
		pha
		tsc
		tax						; S as it is, to copy from
		sec
		sbc 47
		and 0xFF00				; D and S on a page
		tcs
		tcd
		lda [1 + X]:24			; p, n and k copied up to where they go
		sta [D + 33]
		...
		txa
		clc
		adc 6
		sta [D + 39]			; S as it was after phd, where the caller's D would be
		...
		lda [D + 39]			; the epilogue: S back
		tcs
		tya
		pld
		rtl
```

## Carry flag

<!-- tests TestCPPCallsCarryClearAtReturn -->

In a program built with exceptions every function returns with the carry flag clear, or set
when an exception is leaving it, and a caller tests it after a call that may throw.  A function
compiled from C++ clears it whatever it was when the function was called, a `noexcept` one too
(`#!case TestCPPCallsCarryClearAtReturn`).  Without exceptions the carry at a return means
nothing.

Assembly called from C++ must follow the rule as well:

- Called through a pointer, it returns with the carry clear (a `clc` before its `rtl` on the
  W65C816, `add S, 0` before its `ret` on the 65C64), unless it passes on an exception.
- Called by name, it is declared `noexcept`, so its caller ignores the carry.

[Exception Unwinding](unwinding.md#carry-flag) has the rule, and
[Assembly and exceptions](unwinding.md#assembly-and-exceptions) what assembly must do.

## Tail calls and forwarders

A call that is the last thing a function does, with its arguments all in registers, may be a jump
([Compile Options](options.md#tail-calls)):

- on the 65C64 (`jmp`) with [`CCPPCompileOptions::mbTailCalls`], on by default;
- on the W65C816 (`jml`) with [`CCPPCompileOptions::mbW65C816TailCalls`] too, off by default;
- on the W65C816 whatever the options, when the function only passes its own arguments on to
  another, where they already are, and returns what the other returns.

The jumping function then has no frame on the stack when the callee runs, and the callee returns to
its caller's caller.  None of these is done in code built for the debugger.

## Interrupts

The compiler has no interrupt functions: an interrupt handler is written in assembly, and calls
compiled code as any assembly does.  Before it calls a C++ function, it saves what a call may
change and what the interrupted code counts on:

- on the 65C64, A, B, X, Y and W (and their widths), and the pseudo registers `[$00]` to `[$7F]`;
- on the W65C816, A, X and Y.

It calls in the state a call wants: on the 65C64 the registers 32 bits wide; on the W65C816 native
mode, m and x clear and the decimal flag clear.

It must not let an exception leave the C++ it calls
([Exception Unwinding](unwinding.md#assembly-and-exceptions)).  On the W65C816 it may call
[`memcpy`], [`memmove`] and [`memset`] while the program is in one: they run their block moves from
the stack ([Runtime Routines](runtime.md#memory-and-string-functions)).  Which library functions it
may call is on [Libc65](../libc65.md#reentrancy).

This is all the support there is, and it is meant to be: what a handler saves is the handler's to
decide, and the compiler adds nothing to the functions it calls.
