# Intermediate Representation

Between the C++ and the processors is an intermediate representation (IR).  The front end writes
it, the [optimiser](optimiser.md) improves it, and each back end turns it into its processor's
assembly, which the back end's own [peephole passes](peephole.md) then tidy.  The IR is the same
for both processors, which is why one optimiser serves the W65C816 and the 65C64.

```text
C++ ──► front end ──► IR ──► optimiser and inliner ──► IR ──► back end ──► assembly ──► peephole passes ──► assembly
```

It is a variant of [QBE](https://c9x.me/compile/)'s, with an LLVM like text form:

- A function is a list of blocks.  A block is a list of small, fixed size instructions and ends
  with exactly one jump.
- Values are in SSA form: each temporary is defined once, and phi instructions at the start of a
  block join the values that reach it from each predecessor.
- Signed overflow wraps around.  The one undefined behaviour a pass may reason about is marked on
  the instruction: an `add`, `sub`, `mul`, `neg` or `shl` of a signed C++ type is `nsw` (below).
- There are no aggregate types.  The front end has already laid out classes and structs as bytes
  and does the calling convention's work itself, so the IR only sees integers, floats and pointers.

The [IR design page](design/ir.md) says why each of these was chosen.

## Types

<!-- tests TestIRDefaultSpace TestCPP65TargetsPointerBytes TestIRRoundTripSpaces -->

| Type | Meaning |
|---|---|
| `i1` | A condition: made by comparisons, read by `brif` and `phi`.  Never in memory and never an argument. |
| `i8`, `i16`, `i32`, `i64` | Integers.  Signed or unsigned is in the operation (`sdiv` or `udiv`, `slt` or `ult`), not the type. |
| `f32`, `f64` | IEEE floats (`long double` is `f64`). |
| `#!text ptr`, `ptr.space` | A pointer in the module's first address space, or a named one. |

`i8` and `i16` are values in their own right, not only memory types, because the W65C816 works in
16 bits: a `short` added to a `short` is an `i16` add, one instruction.  Loads and stores have no
alignment, as neither processor faults on an unaligned access.

A module names its address spaces first, each with its pointers' size (`space default 4`), and the
first is what a plain `#!text ptr` is in.  The front end makes one, `default`, whose pointers are 4
bytes on both processors (`#!case TestCPP65TargetsPointerBytes`); a text with no `space` line gets
that one when it first uses a pointer (`#!case TestIRDefaultSpace`).  A pointer in another space is
written with its name (`ptr.near`), and `spacecast` converts it to another space
(`#!case TestIRRoundTripSpaces`).

## Instructions

<!-- tests TestIRModuleOpcodes TestIROpcodeClasses TestIRComparisonOpcodes TestIRComparisonColumns
TestIRCompareIntegers -->

Each instruction has an opcode, flags, a result type, a result temporary, up to two operands and
the source token it was written for, which gives its line.  An operand is a temporary (`%name`), a
constant, or a symbol (`@name`).

| Group | Instructions |
|---|---|
| Integer arithmetic | `add sub mul sdiv udiv srem urem neg` |
| Bits | `and or xor not shl lshr ashr` |
| Conversions | `sext zext trunc`, written `op S v to T`, as the conversions among the floats and the pointers below are; `copy T v` |
| Comparisons | `eq ne slt sle sgt sge ult ule ugt uge`, giving an `i1` |
| Floats | `fadd fsub fmul fdiv fneg feq fne flt fle fgt fge fordered funordered sitof uitof ftosi ftoui fext ftrunc` |
| Stack objects | `slot ptr size, align` (an object in the frame: every local, before promotion), `argaddr` (where the caller put an argument) |
| Pointers | `ptradd` (a pointer plus a byte offset), `ptrtoi`, `itoptr`, `spacecast` |
| Memory | `load`, `store` |
| Calls | `call`, with an `arg` per argument kept straight before it; `thrown` (straight after a call: whether it left with an exception) |

Floats stay instructions until the back end turns them into soft float calls, so the optimiser can
fold `1.0f + 2.0f`, share a repeated `x * y` and remove one nothing uses.

The opcodes are one table ([`IROpcode.h`]), the same for both processors: the IR has no target's
opcodes, and a name or number past the table is no opcode (`#!case TestIRModuleOpcodes`).  The table
says what passes ask of an opcode, which each would otherwise list for itself
(`#!case TestIROpcodeClasses`):

- whether it is integer arithmetic;
- whether it keeps its result's low bits from its operands' low bits alone
  (`add sub mul and or xor`);
- whether it may overflow as a signed number (`add sub mul neg shl`);
- whether it is a division or a conversion;
- whether it is signed or unsigned, and a signed one's unsigned twin (`slt`'s is `ult`, `sdiv`'s is
  `udiv`);
- for a division, the remainder of the same division, and for a remainder its quotient (`sdiv`'s is
  `srem`).

Each integer comparison has an inverse, true exactly when it is false (`slt` and `sge`), and a
swapped form, true of the operands the other way round (`uge` and `ule`).  Only `eq` and `ne` are
commutative (`#!case TestIRComparisonOpcodes`, `#!case TestIRComparisonColumns`).

A comparison sees only its type's bits, and a signed one sign extends from the type's width: as
`i8`, `0xFF` is less than 1 signed and more unsigned, and `0x1FF` equals `0xFF`
([`IRCompareIntegers`], `#!case TestIRCompareIntegers`).

### Flags

<!-- tests TestIRRoundTripFlags TestIRVerifierFlagErrors TestCPPIRNoSignedWrap -->

Flags follow the opcode in the text form:

| Flag | On | Means |
|---|---|---|
| `volatile` | `load`, `store`, `slot` | The access happens exactly as written.  A slot of a variable a debugger reads is volatile, so its value is always in memory. |
| `inbank` | `ptradd` | The result is in the pointer's 64KB bank.  Kept for near and far W65C816 pointers: the front end doesn't write it and neither back end reads it. |
| `inarray` | `ptradd` | The result is inside an array of under 64KB starting at the pointer. |
| `thiscall` | `call` | The first argument is a member function's `this` (in X on the 65C64). |
| `hot` | `sdiv`, `udiv`, `srem`, `urem` | The profile found this division hot: a target may spend memory on it (the W65C816 reads a table). |
| `nsw` | `add`, `sub`, `mul`, `neg`, `shl` | Of a signed C++ type, so it doesn't overflow in a program without undefined behaviour.  In a constant's IR an overflow means it isn't a constant; a counter stepped by an `nsw` add may be widened by sign extending it (`#!case TestIROptimiserSignExtendedCounters`).  A pass that rewrites one so that it may overflow, or moves it to where it may not have run, takes the flag off. |

A flag on an opcode that the table doesn't allow it on (`add hot`, `load inbank`, `ptradd volatile`)
is an error of the verifier's (`#!case TestIRVerifierFlagErrors`), and every allowed one prints and
parses back as it was (`#!case TestIRRoundTripFlags`).  `nsw` is allowed on the opcodes that can
overflow, not through the table's column of flags: `#!case TestCPPIRNoSignedWrap` prints and parses
`add nsw i32 %a, %b` and the other four, and has `udiv nsw` refused.

### Jumps

<!-- tests TestIRThrow -->

A block ends with one of these, and only a block's end may hold one:

| Jump | Does |
|---|---|
| `jmp block` | Goes to the block. |
| `brif %c, then, else` | Goes to `then` if the `i1` is true, else to `else`. |
| `ret T value` | Returns, or `ret` for none. |
| `throw` | Leaves the function with an exception. |
| `unreachable` | Can't be reached. |

An exception is passed back as a flag, not found through unwinding tables.  A function is left by
`ret` or `throw`, and `thrown` straight after a call reads which happened, so a program without
`throw` compiles to the same bytes as one built without exceptions.

A `throw`, like `ret` and `unreachable`, has no successors.  The block passes treat it as they treat
a `ret`: an empty block before one is skipped, a block that only jumps to one ends in it, and code
after it that nothing else reaches goes (`#!case TestIRThrow`).

## Functions, blocks and phis

<!-- tests TestIRCopyFunction -->

```text
function i32 @_Sum__FPii(ptr %p, i32 %n)
{
entry:
	jmp loop
loop:
	%s = phi i32 [entry, 0], [body, %s2]
	%i = phi i32 [entry, 0], [body, %i2]
	%c = slt i32 %i, %n
	brif %c, body, exit
body:
	%o = shl i32 %i, 2
	%a = ptradd ptr %p, %o
	%v = load i32 %a
	%s2 = add i32 %s, %v
	%i2 = add i32 %i, 1
	jmp loop
exit:
	ret i32 %s
}
```

- The first block is the entry.  Blocks are named `name:`; unnamed ones print as numbers.
- A phi names, for each predecessor, the value that arrives from it.  Phis are kept apart from the
  instructions, at the block's start, so passes walk instructions without stepping over them.
- A function's attributes follow its parameters: `local` (the unit's own, not `.global`), `weak`,
  `noreturn`, `inline`, `noinline`, `thiscall`, and `...` for a variadic function.
- A function copied under another name ([`CIRModule::CopyFunction`], as the interprocedural passes
  copy one for a constant argument, `_Sum__K1_3`) has its own blocks, phis and source lines, and
  outlives the function.  It is `local`, and keeps the function's `regcall` and `nothrow` and its
  `restrict` parameters; asked for again by the same name, it is the first copy
  (`#!case TestIRCopyFunction`).

### Locals, parameters and SSA

<!-- tests TestCPP65IRAnonymousLocals -->

The front end doesn't build SSA itself.  It writes every local as a `slot` and reads every
parameter through its `argaddr`, as clang writes allocas, so every C++ lvalue is an address:

```text
	%x = slot ptr 4, 4
	store i32 0, %x
	%v = load i32 %x
	%w = add i32 %v, 1
	store i32 %w, %x
```

The optimiser's [promotion passes](optimiser.md#slots-and-promotion) then turn every slot whose
address doesn't escape into temporaries and phis.  Promotion runs again after inlining, so a slot
that stops escaping once a callee is inlined becomes temporaries too.

An anonymous `struct` or `union` in a function is a slot of its own, and each of its members is a
`ptradd` of its offset into that slot (`#!case TestCPP65IRAnonymousLocals`).

### Calls

<!-- tests TestCPP65IRCalls TestIRThrown TestIRNoThrow -->

Inside the IR a call's arguments are `arg` instructions kept straight before it, which keeps every
instruction the same size.  The text form writes them in brackets after the callee:

```text
	%r = call thiscall i32 @_CArray__Get__Fi(ptr %this, i32 5)
	%t = thrown i1
	brif %t, cleanup, next
```

`thrown` and its branch are written after every call that may throw: in a program built with
exceptions, a call of any function not declared `noexcept`, and any call through a pointer.  With
nothing to clean up, the branch goes straight to the function's `throw`.  The
[interprocedural passes](optimiser.md#whole-unit-passes) find the functions that never throw, so
their calls lose these.

A variadic call writes `...` between the named arguments and the rest
(`call void @printf(ptr @Str3, ..., i32 %r1, f64 %ff)`), and a variadic function reads its unnamed
arguments through `argaddr`, as it reads its named ones (`#!case TestCPP65IRCalls`).

`thrown` speaks of the call straight before it, and nothing may come between them:

- The verifier refuses a `thrown` that isn't straight after a call, or isn't `i1`.
- Two `thrown`s are never shared as one value, as each is its own call's.
- A `thrown` that nothing reads goes.
- No pass moves an instruction in between.

For a back end that branches on the carry at the call, each `thrown` gets a `brif` of its own
straight after it, unless it is already the last instruction of its block and read only by the
block's `brif`.  The rest of the block becomes a block of its own, where the `thrown`'s value is a
phi of the two ways.  The blocks only an exception reaches go after the others, so each call's
normal way falls through (`#!case TestIRThrown`).

A function marked `nothrow` is never left with an exception.  The `thrown` after a call of it is
false, so the code only its exception reaches goes.  The verifier refuses a `nothrow` function that
can reach a `throw`, not counting a way that a `brif` can't take: one on a constant, or on the
`thrown` of a call of another `nothrow` function (`#!case TestIRNoThrow`).

## What the front end writes

<!-- tests TestCPP65IRArithmetic TestCPP65IRControl TestCPP65IRMemory TestCPP65IRMembers
TestCPP65IRObjectPlaces TestCPP65IRZeroedArrays TestCPP65IRScalarConstruct -->

[`CCPP65IRFrontEnd`] writes every function body of a program as IR, whatever C++ it holds.  Its
tests compile small programs, count the functions written as IR and run them on the 65C64:

- Integers narrower than `int` are widened by their own signedness (`sext` for `char`, which is
  signed, and `short`; `zext` for `unsigned char`) before arithmetic, and a signed `/` or `%` by a
  power of two ends as shifts and adds that round towards zero (`#!case TestCPP65IRArithmetic`).
- `for`, `while`, `do`, `switch`, `goto`, `&&`, `||` and `?:` are blocks and `brif`s
  (`#!case TestCPP65IRControl`).
- Operands are written in the order C++17 later fixed, where C++14 leaves them unsequenced
  ([intro.execution] p15, [expr.call] p8): in `a[i]` the array before the index; in `a = b` and
  `a += b` the right before the left, an object's `operator=` and `operator+=` too; in a member
  function's call the object before the arguments; in `a << b` the left first; and in a call through
  a pointer to a function or to a member function, the callee (the object, then the pointer) before
  the arguments (`#!case TestCPP65IRMemory`).
- A member function takes `this` as its first argument (`thiscall`), a virtual call loads the
  function from the vtable, and a pointer converted to a second base is moved to it, a null one
  staying null (`#!case TestCPP65IRMembers`).
- `__func__` is a string of the function's name; objects that need no constructor are locals,
  members and array elements like any other; and a derived object bound to a reference to its second
  base is that base's address (`#!case TestCPP65IRObjectPlaces`).
- The elements an initialiser leaves out of an array that isn't `volatile` are zeroed together, a 4
  byte `store` at a time (in a loop when there are more than four), when they are more than 16
  bytes; otherwise, and always in a `volatile` array, each element is stored
  (`#!case TestCPP65IRZeroedArrays`).
- `T()` and `T{}` of a type that isn't a class are 0 of that type, and `T(v)` and `T{v}` are casts,
  in a template, through a typedef and in a constant (`char gac[int(2) + 1]`)
  (`#!case TestCPP65IRScalarConstruct`).

## Globals

<!-- tests TestIRSymbolAttributes TestIRRoundTripRegisterCall TestIRRoundTripNoWrites -->

A module also holds its globals, as data:

```text
global @gTable, align 4, local { i32 1, i32 2, ptr @Str3+4, zero 52 }
global @Str3, local, constant { bytes "hello\00" }
```

`constant` data is never written, so a load from it with a known offset is folded to its value.

### Symbol attributes

A symbol, a global's or a function's, has a set of attributes:

| Attribute | Says |
|---|---|
| `local` | It is the unit's own. |
| `restrict` | A pointer variable declared `restrict`: what it points at is reached no other way.  A parameter can be one too, `ptr restrict %p`. |
| `nowrites` | A function that writes no memory its callers can see. |
| `nothrow` | A function that never throws. |
| `regcall` | A function whose arguments a back end may pass in registers. |

`restrict`, `nowrites` and `nothrow` let the optimiser keep more values known across calls.  The
text form writes the attributes after the spaces, a line each, every `restrict` first, then
`regcall`, `nowrites` and `nothrow` (`regcall @_F__Fii`) (`#!case TestIRRoundTripRegisterCall`,
`#!case TestIRRoundTripNoWrites`).  A symbol named in another module, as an inlined function's
callee is, takes all of them with it but `local` (`#!case TestIRSymbolAttributes`).

## Text form

<!-- tests TestIRRoundTripLoop TestIRRoundTripEverything TestIRRoundTripNumbered
TestIRParseForwardReferences TestIRParserErrors TestIRLarge TestIRBuild -->

The IR prints and parses back exactly, so each pass is tested with the IR text before it and the
text expected after it: every opcode, constant and kind of global
(`#!case TestIRRoundTripEverything`), and the loop above (`#!case TestIRRoundTripLoop`).  A block
may be named in a jump before its label, and the blocks keep their labels' order
(`#!case TestIRParseForwardReferences`).  The parser says where it fails, as "(line, column):
message [token]" (`#!case TestIRParserErrors`), and neither it nor the printer slows down with a
function of 5,000 blocks or a phi of 5,000 arguments (`#!case TestIRLarge`).

- Temporaries are `%name`, symbols `@name`.  A temporary or block without a name prints as a number,
  in the order of definition or of the blocks, and parses back without one
  (`#!case TestIRRoundTripNumbered`); a second temporary given a name already used prints as `%s.1`
  (`#!case TestIRBuild`).
- The type after the opcode is the result's, except that comparisons give their operands' type,
  `store` and `arg` give the value's, and conversions are `op S v to T`, `S` being the operand's
  type.
- Floating point constants are written as their bits in hexadecimal (`f64 0x3FF0000000000000`),
  so they print and parse exactly.
- Each instruction keeps the source token it was written for, whose line is shown in listings and
  goes into the line table that [profiling](testing.md) reads.  An inlined instruction keeps both
  its own place in the callee and its call's place in the caller.

## Verifier

<!-- tests TestIRVerifierErrors TestIRVerifierBroken TestIRVerifierUnusedOperand -->

A verifier ([`CIRVerifier`], which the front end runs through [`CCPP65IRFrontEnd::VerifyIR`])
checks each function, in every build, once the front end and the optimiser are done with it and
again after inlining:

- each block ends with a jump, and only there;
- each phi has one argument for each predecessor;
- each temporary is defined once, before its uses (its definition dominates them);
- each operand has the type its opcode needs, and `arg`s are straight before their `call`.

It also refuses these, each said as "@function block: message [name]"
(`#!case TestIRVerifierErrors`):

- a function with no blocks;
- an entry block that has predecessors;
- a `brif` on what isn't an `i1`, or to the same block both ways;
- a `ret` of another type than the function's;
- a conversion between types it can't convert (`sext i32 to i16`).

It checks what no text can say too, as a pass can leave it (`#!case TestIRVerifierBroken`):

- a jump to another function's block;
- predecessors that aren't the blocks that jump there;
- a phi in the entry block;
- a phi argument from a block that isn't a predecessor, or two from one;
- a result an opcode can't have;
- an opcode or address space the module hasn't;
- a variadic call with more named arguments than arguments;
- an operand the opcode doesn't take (a `neg` left with a second operand), which the printer would
  otherwise drop (`#!case TestIRVerifierUnusedOperand`).

IR that doesn't verify is a mistake of the front end or a pass.  The function is reported as an
error, or, after inlining, keeps the code it had before.  It is still an error after inlining when
the unit's functions it calls have changed since that code was written (an argument removed, or a
call sent to a copy for a constant argument), as the old code would no longer match them.

## Analyses

<!-- tests TestIRDominators TestIRDominanceFrontiers TestIRLoops TestIRLiveness TestIRSSAUpdater
TestIREdgeCondition -->

The passes and the back ends ask a few analyses of a function's blocks and temporaries (the
optimiser's own, of ranges, definitions and addresses, are on
[its design page](design/ir.md#analyses)):

- [`CIRDominators`]: the dominator tree of the blocks the entry reaches (a block dominates itself;
  one that nothing reaches has no dominator), and each block's dominance frontier: the blocks where
  its dominance ends, a join after a diamond and a loop's head after its latch
  (`#!case TestIRDominators`, `#!case TestIRDominanceFrontiers`).
- [`CIRLoops`]: each loop's head, latches, preheader, parent and depth, its blocks (in the
  function's order too) and exits, and whether a value is the same all through it
  (`#!case TestIRLoops`).
- [`CIRLiveness`], the back ends': where each temporary is live, over positions numbered through the
  blocks, and a weight of its definition and uses, each counting 8 to the power of its loop depth
  (the depth no more than 5) (`#!case TestIRLiveness`).
- [`CIRSSAUpdater`]: for a value a pass defines in several blocks, the value at any block's start or
  end, with the phis needed where the definitions join; a block no definition reaches reads 0
  (`#!case TestIRSSAUpdater`).
- [`SIREdgeCondition`]: what a `brif` on an integer comparison says on one way out: the comparison
  on the way taken when it is true, and its inverse on the other.  It can be turned round to put a
  given value on its left, or so that every greater-than and less-or-equal is written as its swapped
  form, so that `a > b` and `b < a` read the same (`#!case TestIREdgeCondition`).

## Running the IR

<!-- tests TestIRInterpreterIntegers TestIRInterpreterControl TestIRInterpreterMemory
TestIRInterpreterPointers TestIRInterpreterFloats TestIRInterpreterThrow -->

[`CIRInterpreter`] runs a function's IR on the host, which is how a constant expression is worked
out ([Front End Design](design/front-end.md#constant-expressions)).

- Integers wrap to their type, and signed and unsigned operations differ as their opcodes say
  (`#!case TestIRInterpreterIntegers`).
- Phis are read together, before any is written, and a function may call itself
  (`#!case TestIRInterpreterControl`).
- Memory is objects: slots, arguments where the caller put them, and globals.  A pointer is an
  object and an offset, however it is carried: copied a piece at a time as integers, compared,
  subtracted or called through (`#!case TestIRInterpreterMemory`,
  `#!case TestIRInterpreterPointers`).
- Floats are the host's `float` and `double` (`#!case TestIRInterpreterFloats`).
- `thrown` after a call that returned is false (`#!case TestIRInterpreterThrow`).

What it can't work out has no value, and it says why:

| Gives no value | Shown by |
|---|---|
| A division by 0, or of the least number by -1; a shift by the width or more | `#!case TestIRInterpreterIntegers` |
| More steps or calls inside calls than its limits; a call of a function it hasn't the IR of | `#!case TestIRInterpreterControl` |
| A read or write outside an object, or through a null pointer or one made from a number; a read of what was never written; a write to `constant` data; a read of a global that isn't `constant`; a local of a function that has returned | `#!case TestIRInterpreterMemory` |
| Pointers to different objects compared; a pointer used as a number | `#!case TestIRInterpreterPointers` |
| A float converted to an integer that can't hold it | `#!case TestIRInterpreterFloats` |
| A `throw` | `#!case TestIRInterpreterThrow` |

## What comes next

- [Optimiser](optimiser.md): every pass that improves the IR, in the order they run, with examples.
- [Peephole Passes](peephole.md): what each back end does to its assembly after writing it.
- [IR design](design/ir.md): why the IR is built the way it is, and the optimiser's design.
