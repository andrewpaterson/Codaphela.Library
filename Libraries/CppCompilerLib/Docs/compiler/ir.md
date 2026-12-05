# Intermediate Representation

<!-- tests-planned
TestCPP65IRAnonymousLocals TestCPP65IRArithmetic TestCPP65IRBlockFunctions TestCPP65IRCalls TestCPP65IRClassMembers
TestCPP65IRControl TestCPP65IRDeferredBodies TestCPP65IRMembers TestCPP65IRMemory TestCPP65IRObjectPlaces
TestCPP65IRScalarConstruct TestCPP65IRTemplateInstances TestCPP65IRZeroedArrays TestIRBuild TestIRCompareIntegers
TestIRComparisonColumns TestIRComparisonOpcodes TestIRCopyFunction TestIRDefaultSpace TestIRDominanceFrontiers
TestIRDominators TestIREdgeCondition TestIRInterpreterControl TestIRInterpreterFloats TestIRInterpreterIntegers
TestIRInterpreterMemory TestIRInterpreterPointers TestIRInterpreterThrow TestIRLarge TestIRLiveness TestIRLoops
TestIRModuleOpcodes TestIRNoThrow TestIROpcodeClasses TestIRParseForwardReferences TestIRParserErrors
TestIRRoundTripEverything TestIRRoundTripFlags TestIRRoundTripLoop TestIRRoundTripNoWrites TestIRRoundTripNumbered
TestIRRoundTripRegisterCall TestIRRoundTripSpaces TestIRSSAUpdater TestIRSymbolAttributes TestIRThrow TestIRThrown
TestIRVerifierBroken TestIRVerifierErrors TestIRVerifierFlagErrors TestIRVerifierUnusedOperand
-->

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
- Signed overflow wraps around: there is no undefined behaviour for a pass to reason about.
- There are no aggregate types.  The front end has already laid out classes and structs as bytes
  and does the calling convention's work itself, so the IR only sees integers, floats and pointers.

The [IR design page](design/ir.md) says why each of these was chosen.

## Types

| Type | Meaning |
|---|---|
| `i1` | A condition: made by comparisons, read by `brif` and `phi`.  Never in memory and never an argument. |
| `i8`, `i16`, `i32`, `i64` | Integers.  Signed or unsigned is in the operation (`sdiv` or `udiv`, `slt` or `ult`), not the type. |
| `f32`, `f64` | IEEE floats (`long double` is `f64`). |
| `#!text ptr`, `ptr.space` | A pointer in the module's first address space, or a named one. |

`i8` and `i16` are values in their own right, not only memory types, because the W65C816 works in
16 bits: a `short` added to a `short` is an `i16` add, one instruction.  Loads and stores have no
alignment, as neither processor faults on an unaligned access.

## Instructions

Each instruction has an opcode, flags, a result type, a result temporary, up to two operands and
the source line it came from.  An operand is a temporary (`%name`), a constant, or a symbol
(`@name`).

| Group | Instructions |
|---|---|
| Integer arithmetic | `add sub mul sdiv udiv srem urem neg` |
| Bits | `and or xor not shl lshr ashr` |
| Conversions | `copy sext zext trunc`, written `op T v to T` |
| Comparisons | `eq ne slt sle sgt sge ult ule ugt uge`, giving an `i1` |
| Floats | `fadd fsub fmul fdiv fneg feq fne flt fle fgt fge fordered funordered sitof uitof ftosi ftoui fext ftrunc` |
| Stack objects | `slot ptr size, align` (an object in the frame: every local, before promotion), `argaddr` (where the caller put an argument) |
| Pointers | `ptradd` (a pointer plus a byte offset), `ptrtoi`, `itoptr`, `spacecast` |
| Memory | `load`, `store` |
| Calls | `call`, with an `arg` per argument kept straight before it; `thrown` (straight after a call: whether it left with an exception) |

Floats stay instructions until the back end turns them into soft float calls, so the optimiser can
fold `1.0f + 2.0f`, share a repeated `x * y` and remove one nothing uses.

### Flags

Flags follow the opcode in the text form:

| Flag | On | Means |
|---|---|---|
| `volatile` | `load`, `store`, `slot` | The access happens exactly as written.  A slot of a variable a debugger reads is volatile, so its value is always in memory. |
| `inbank` | `ptradd` | The result is in the pointer's 64KB bank: the W65C816 adds only the low 16 bits. |
| `inarray` | `ptradd` | The result is inside an array of under 64KB starting at the pointer. |
| `thiscall` | `call` | The first argument is a member function's `this` (in X on the 65C64). |
| `hot` | `sdiv`, `udiv`, `srem`, `urem` | The profile found this division hot: a target may spend memory on it (the W65C816 reads a table). |

### Jumps

A block ends with one of these, and only a block's end may hold one:

| Jump | Does |
|---|---|
| `jmp block` | Goes to the block. |
| `brif %c, then, else` | Goes to `then` if the `i1` is true, else to `else`. |
| `ret T value` | Returns, or `ret` for none. |
| `throw` | Leaves the function with an exception. |
| `unreachable` | Can't be reached. |

An exception is a flag, not a table.  A function is left by `ret` or `throw`, and `thrown`
straight after a call reads which happened, so a program without `throw` compiles to the same
bytes as one built without exceptions.

## Functions, blocks and phis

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

### Locals, parameters and SSA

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

### Calls

Inside the IR a call's arguments are `arg` instructions kept straight before it, which keeps every
instruction the same size.  The text form writes them in brackets after the callee:

```text
	%r = call thiscall i32 @_CArray__Get__Fi(ptr %this, i32 5)
	%t = thrown i1
	brif %t, cleanup, next
```

`thrown` and its branch are only written where the callee may throw and the caller has something
to clean up.  The [interprocedural passes](optimiser.md#whole-unit-passes) find the functions that
never throw, so their calls lose these.

## Globals

A module also holds its globals, as data:

```text
global @gTable, align 4, local { i32 1, i32 2, ptr @Str3+4, zero 52 }
global @Str3, local, constant { bytes "hello\00" }
```

`constant` data is never written, so a load from it with a known offset is folded to its value.
A symbol may also be `restrict` (a pointer variable declared `restrict`: what it points at is
reached no other way), `nowrites` (a function that writes no memory its callers can see) or
`nothrow`, which let the optimiser keep more values known across calls.

## Text form

The IR prints and parses back exactly, so each pass is tested with the IR text before it and the
text expected after it.

- Temporaries are `%name`, symbols `@name`.
- The type after the opcode is the result's, except that comparisons give their operands' type,
  `store` and `arg` give the value's, and conversions are `op T v to T`.
- Floating point constants are written as their bits in hexadecimal (`f64 0x3FF0000000000000`),
  so they print and parse exactly.
- Each instruction keeps its source line, shown in listings and used for the line table that
  [profiling](testing.md) reads.  An inlined instruction keeps both its own line and its caller's.

## The verifier

A verifier ([`CCPP65IRFrontEnd::VerifyIR`]) checks each function, in every build, once the front
end and the optimiser are done with it and again after inlining:

- each block ends with a jump, and only there;
- each phi has one argument for each predecessor;
- each temporary is defined once, before its uses (its definition dominates them);
- each operand has the type its opcode needs, and `arg`s are straight before their `call`.

IR that doesn't verify is a mistake of the front end or a pass.  The function is reported as an
error, or, after inlining, keeps the code it had before.

## What comes next

- [Optimiser](optimiser.md): every pass that improves the IR, in the order they run, with examples.
- [Peephole Passes](peephole.md): what each back end does to its assembly after writing it.
- [IR design](design/ir.md): why the IR is built the way it is, and the optimiser's design.
