# Optimiser

<!-- tests-planned
TestCPP65IRDevirtualise TestCPP65IRInlineConstants TestCPP65IRSharedDivides TestCPP65IRStringCompare
TestCPP816BiasedIndices TestCPP816BiasedIndicesInOneBlock TestCPP816BoundedRemainders TestCPP816ConstantArguments
TestCPP816ConstantDivisions TestCPP816CounterDivisions TestCPP816DivisibilityTests TestCPP816DivisionRanges
TestCPP816ExitValues TestCPP816GuardedIndices TestCPP816InlineBufferIntoRecursion TestCPP816InlineCopies
TestCPP816InlineObjectParameters TestCPP816IntIndexPointers TestCPP816LoopIdioms TestCPP816MergeLoop
TestCPP816MergedAddressPhis TestCPP816NarrowCounters TestCPP816NarrowSubscripts TestCPP816NoInline
TestCPP816ProfileGuidedDivisionTables TestCPP816ProfileGuidedInlining TestCPP816ProfileRegisterEntries
TestCPP816ScaledIndices TestCPP816SharedDivisions TestCPP816ShiftedWordIndices TestCPP816UnsignedCounterAsShort
TestCPP816WideDivisors TestIRImportsArriveInOrder TestIRImportsArriveStale TestIRImportsCalls TestIRImportsMissed
TestIRImportsNoWrites TestIRImportsRestrict TestIRImportsResumedOnce TestIRInlineForwarders TestIRInlineLocations
TestIRInlineRecursive TestIRInlineThrows TestIRInterproceduralCopies TestIRInterproceduralDeadArguments
TestIRInterproceduralNoThrow TestIRInterproceduralNoWrites TestIRInterproceduralNotSpecialised
TestIRInterproceduralOneValue TestIRInterproceduralRecursion TestIRInterproceduralRecursiveCopies TestIROptimiser
TestIROptimiserAddShiftDivisions TestIROptimiserBiasSignedIndices TestIROptimiserConstantDivisions
TestIROptimiserConstantsRight TestIROptimiserCounterDivisions TestIROptimiserDivisionCosts TestIROptimiserExitValues
TestIROptimiserFoldNullTests TestIROptimiserFoldedInlinedPhis TestIROptimiserGuardedMultiples
TestIROptimiserHoistableDivisions TestIROptimiserIntegerOffsets TestIROptimiserKnownBranches
TestIROptimiserLoopCounters TestIROptimiserLoopInvariants TestIROptimiserMergeAddressPhis
TestIROptimiserNarrowCounters TestIROptimiserNarrowTruncations TestIROptimiserNoWritesCalls
TestIROptimiserPointerConstantWidth TestIROptimiserPointerOffsets TestIROptimiserReduceMultiplies
TestIROptimiserRestrict TestIROptimiserRestrictParameters TestIROptimiserRotateLoops TestIROptimiserSharedDivisions
TestIROptimiserSignExtendedCounters TestIROptimiserSinkAndHoist TestIROptimiserSinkLoads
TestIROptimiserSplitSlotNames TestIROptimiserSplitSlots TestIROptimiserTailRecursion TestIROptimiserTimesZero
TestIROptimiserUnifySlotTypes TestIROptimiserZeroExtendedCounters TestIRPassTable
-->

The optimiser improves the [IR](ir.md) of one function at a time, before a back end turns it into
assembly.  It is shared by both processors: each target chooses which passes it runs, and tells the
passes what its processor finds cheap.  After the back end has written the assembly, its own
[peephole passes](peephole.md) tidy what is left.

The examples on this page are IR text, cut down to show what each pass does.  The real IR of any
function is in the compiler's listings ([Listings, Profiling and Testing](testing.md)).

## How it runs

### A unit's way through

1. **Each function** is written as IR by the front end, optimised, checked by the verifier and
   given to the back end.
2. **When the whole unit is written**, the [whole-unit passes](#whole-unit-passes) look at all its
   functions together, then the [inliner](#inlining) puts small functions into their callers.  A
   function that inlined anything is optimised again and inlined into again, up to four rounds,
   since optimising can turn an indirect call into a direct one.  A function whose IR changed is
   given to the back end again.
3. **The back end** finishes each function once the unit's calls are known.

### The pipeline

The passes run as a *pipeline* ([`CIRPipeline::SetStandard`]):

- **Round passes** run in order, over and over, until a whole round changes nothing, or 16 rounds
  have run.  One pass's work often lets another do more (promotion makes values that folding can
  work out, folding makes branches that the block passes remove), so the rounds repeat.
- **After passes** run once, when the rounds are done, each followed by a few tidy-up passes only if
  it changed something.

Analyses (the dominator tree, each temporary's definition and uses, the loops) are worked out when a
pass first asks for one, and kept until a pass changes the function.  Each pass counts its runs, how
many functions it changed and its time in the unit's statistics, so a pass that never changes
anything shows up (`TEST_PROJECT65_COMPILE_STATS`, [Listings, Profiling and Testing](testing.md)).

Every search has a limit, so a large function stays quick to optimise: a pass looks only so many
instructions back, copies loops only so big, keeps only so many values known at once.

### Each target's choice

A target builds its own pipeline from the standard one ([`CCPPTarget::BuildPipeline`]), and its
choices depend on whether the build prefers speed or size:

| | W65C816 | 65C64 |
|---|---|---|
| Preferring speed | Every pass. | Every pass but DivisibilityTests, ReduceDivisions, MergeAddressPhis, NarrowCounters and BiasSignedIndices: the 65C64 has a divide instruction, 32 bit registers and indexed addresses, so these don't pay. |
| Preferring size | Not RotateLoops or UnswitchLoops: they copy code. | As preferring speed, and also not ConstantDivisions, NarrowMultiplies, RotateLoops or UnswitchLoops. |

Neither target runs EliminateTailRecursion in code for a debugger, nor with tail calls turned off
([`CCPPCompileOptions::mbTailCalls`], on by default): a debugger would lose the calls' frames.

The target also tells the passes what they need to know: whether a load can add a pointer and an
index for nothing (the 65C64's indexed addresses), which divides leave their remainder too, and,
on the W65C816, how many cycles each runtime divide costs, so a division by a constant becomes a
multiply only where that is cheaper.

### The order of the round passes

| # | Pass | Group |
|---|---|---|
| 1 | SimplifyCFG | [Blocks](#blocks-and-dead-code) |
| 2 to 4 | UnifySlotTypes, SplitSlots, PromoteSlots | [Slots and promotion](#slots-and-promotion) |
| 5 | RemoveTrivialPhis | [Blocks](#blocks-and-dead-code) |
| 6 | EliminateTailRecursion | [Blocks](#blocks-and-dead-code) |
| 7 | FoldConstants | [Folding](#folding-and-shared-work) |
| 8, 9 | FoldNullTests, NarrowTruncations | [Ranges](#what-a-known-range-allows) |
| 10 to 15 | BoundDivisions, SignedPowerDivisions, ReduceDivisions, DivisibilityTests, ConstantDivisions, ShareDivisions | [Divisions](#divisions) |
| 16, 17 | RemoveCommonSubexpressions, RemoveRedundantLoads | [Folding](#folding-and-shared-work), [Memory](#memory) |
| 18 | MergeAddressPhis | [Addresses](#addresses) |
| 19 to 32 | RotateLoops, LessLoopTests, ReplaceLoopCounters, NarrowCounters, ReduceMultiplies, ReplaceExitValues, DeleteDeadLoops, ReduceStrength, SplitLoopAddresses, HoistInvariants, SinkLoads, HoistCommon, UnswitchLoops, ReplaceLoopIdioms | [Loops](#loops), [Counters](#loop-counters), [Idioms](#loop-idioms) |
| 33, 34 | RemoveDeadCode, SinkComparisons | [Blocks](#blocks-and-dead-code) |

After the rounds: NarrowMultiplies (then FoldConstants and RemoveDeadCode), and BiasSignedIndices
(then RemoveCommonSubexpressions, HoistInvariants and RemoveDeadCode).

## Blocks and dead code

**SimplifyCFG** keeps the flow graph small:

- a block no way reaches goes;
- a jump to a block that only jumps on goes straight to where that one goes;
- a block whose only successor has no other predecessor is joined to it;
- a `brif` on a constant becomes a `jmp`;
- a jump into a small block of phis that decides a branch is threaded through it, to the block the
  branch would choose.

**RemoveTrivialPhis**: a phi whose arguments are all one value is that value, and a phi the same as
an earlier phi of its block is that phi.

**EliminateTailRecursion**: a function that calls itself as the last thing it does goes back to
its start instead, with the call's arguments as its parameters.  Each parameter becomes a phi at the
start, of the parameter on the way in and of each such call's argument:

```text
function i32 @Sum(i32 %n, i32 %a)          function i32 @Sum(i32 %n, i32 %a)
{                                          {
entry:                                     0:
    %z = eq i32 %n, 0                          jmp entry
    brif %z, yes, no                       entry:
yes:                                           %n1 = phi i32 [0, %n], [no, %m]
    ret i32 %a                                 %a1 = phi i32 [0, %a], [no, %b]
no:                                            %z = eq i32 %n1, 0
    %m = sub i32 %n, 1                         brif %z, yes, no
    %b = add i32 %a, %n                    yes:
    %r = call i32 @Sum(i32 %m, i32 %b)         ret i32 %a1
    ret i32 %r                             no:
}                                              %m = sub i32 %n1, 1
                                               %b = add i32 %a1, %n1
                                               jmp entry
                                           }
```

The last thing a function does is a call whose result it returns as it is (or, for a function that
returns nothing, any call before its `ret`), perhaps through a block that only returns it; with
exceptions the call may also be tested, its exception going straight on.  Not when an address in
the function's frame may be seen outside it (passed, stored, returned): the call that is gone may
have been reading it.  A call of another function in that place becomes a jump in the
[back ends](design/ir.md#tail-calls).

**RemoveDeadCode**: an instruction without effects whose result nothing uses goes.

**SinkComparisons**: an integer comparison that only a `brif` reads moves to the end of the
`brif`'s block, so the back end can join the comparison and the branch, without keeping a true or
false value in a register.

## Slots and promotion

The front end writes every local as a `slot` (see [Locals, parameters and SSA](ir.md#locals-parameters-and-ssa)).
These passes turn them into SSA temporaries:

- **UnifySlotTypes**: a slot whose pointer is also loaded or stored as an integer (a struct returned
  through memory and copied as words) is loaded and stored only as a pointer, so it can be split.
- **SplitSlots**: a slot only loaded and stored at constant offsets that don't overlap, such as an
  object's fields, becomes one slot for each offset.
- **PromoteSlots**: a slot or `argaddr` that is only loaded from and stored to, whose address goes
  nowhere else, becomes temporaries, with phis where control flow joins.

```text
before:                              after:
	%x = slot ptr 4, 4
	store i32 0, %x
	jmp loop                             jmp loop
loop:                                loop:
	%v = load i32 %x                     %v = phi i32 [entry, 0], [loop, %w]
	%w = add i32 %v, 1                   %w = add i32 %v, 1
	store i32 %w, %x
```

## Folding and shared work

**FoldConstants**:

- an instruction of constants is its result (`add i32 2, 3` is `5`), floats included;
- identities are simplified (`x + 0` and `x * 1` are `x`, for example);
- `x * 2^n` is `x << n`, and an unsigned `x / 2^n` is `x >> n`;
- constants go on the right of commutative operations, so later passes find one shape;
- a comparison that a dominating branch already decided is that constant.

**RemoveCommonSubexpressions**: an instruction without effects that is the same as one that
dominates it is that one's result (value numbering).  Commutative operations match either way
round.

```text
before:                              after:
	%a = mul i32 %x, %y                  %a = mul i32 %x, %y
	...                                  ...
	%b = mul i32 %y, %x                  (uses of %b use %a)
```

## What a known range allows

These passes use what is known about a value's range: from its type, from an extension, from
an `and` with a constant, or from a branch that dominates it (`if (i < 10)`).

- **FoldNullTests**: `p == 0` and `p != 0` of a pointer that can't be null there (for example one
  a dominating branch has already tested) are false and true.
- **NarrowTruncations**: a `#!text trunc` of an `add`, `sub`, `mul`, `and`, `or`, `xor` or shift left by a
  constant is the same operation done narrow.  This undoes C's promotion of `char` and `short` to
  `int`, which matters on the W65C816, where 16 bits is one instruction and 32 bits two or more.
- **NarrowMultiplies** (after the rounds): a multiply of extended `i8` or `i16` values whose product
  fits 16 bits is a 16 bit multiply, extended.

## Divisions

Neither processor divides cheaply: the W65C816 calls a runtime routine, and the 65C64's `div` takes
a cycle per bit.  These passes avoid dividing wherever they can.

- **BoundDivisions**: `x / c` or `x % c` where `x` is known to be below `c` is `0` or `x`; where `x`
  is below `2c` it is a compare and a subtract.
- **SignedPowerDivisions**: a signed `x / 2^n` or `x % 2^n` is shifts and an add, which rounds
  toward zero as C++ requires.
- **ReduceDivisions** (W65C816): a loop counter divided by a constant each time round has its
  quotient and remainder stepped beside the counter: the remainder counts up and wraps, the
  quotient goes up when it does.
- **DivisibilityTests** (W65C816): `x % c == 0` is a multiply by `c`'s modular inverse and a
  compare, with no divide.
- **ConstantDivisions**: `x / c` and `x % c`, with `x` in a known range, are a multiply by a
  reciprocal and a shift.  It checks the reciprocal is exact for every value of the range (up to
  131,072 values).  On the W65C816 it does this only where the target's costs say the multiply is
  cheaper than the divide routine, and a division the profile found hot (`hot`) of a byte reads a
  table instead.  `x / c` and `x % c` of one `x` are priced together.
- **ShareDivisions**: `x % d` next to `x / d` is `x - (x / d) * d`, or comes from the divide itself
  on a target whose divide leaves the remainder: one divide for two.

```text
before:                              after (x known to be below 1000):
	%q = udiv i16 %x, 10                 %w = zext i16 %x to i32
	                                     %m = mul i32 %w, 6554
	                                     %s = lshr i32 %m, 16
	                                     %q = trunc i32 %s to i16
```

(6554 / 65536 is just over 1/10, and close enough for every `x` below 1000.)

## Memory

**RemoveRedundantLoads**: a load of what is known to be in memory is that value.  A value is known
after a load or a store of the same address, along a single predecessor or where every
predecessor agrees, until something that may change it: a store that may alias, or a call that
may write memory.  Different globals and different slots never alias.  Pointers declared
`restrict`, and calls of functions known to write no memory, let more stay known.

A load from `constant` data at a known offset, or from data the front end knows the contents of,
is its value.

## Addresses

- **MergeAddressPhis** (W65C816): a phi of pointers that are one base plus different `i16`
  indices is the base plus a phi of the indices, so the base is added once.
- **SplitLoopAddresses**: in a loop, `p + (a + i)` with `p` and `a` unchanged by the loop is
  `(p + a) + i`, and HoistInvariants then moves `p + a` out of the loop.
- **BiasSignedIndices** (W65C816, after the rounds): `p + sext(x)`, `x` an `i16`, is
  `(p - 32768) + zext(x ^ 32768)`.  The W65C816 adds Y to an address as an unsigned 16 bit value,
  so a signed index can go in Y once it is biased; the biased base is then hoisted out of the loop.

## Loops

- **RotateLoops**: a loop whose head tests and whose end jumps back to it tests at the bottom
  instead, so each time round is one branch.  The test is copied to before the loop (up to 8
  instructions).
- **LessLoopTests**: `a <= b` as the loop's condition is `a < b + 1`, where `b + 1` can't wrap;
  the 65C64 branches on "less than" in one instruction.
- **ReplaceExitValues**: a value stepped each time round a loop that goes round a known number of
  times is worked out from that number where the loop is left, so code after the loop doesn't need
  the loop's last value.
- **DeleteDeadLoops**: a loop that does nothing, and whose values nothing outside it reads, goes.
- **HoistInvariants**: an instruction in a loop whose operands the loop doesn't change moves to
  the block before the loop.
- **SinkLoads**: a load whose only use is in another block moves to just before that use, so a
  path that doesn't need it doesn't load it.
- **HoistCommon**: the same instruction in both blocks a `brif` goes to is worked out once, before
  the branch.
- **UnswitchLoops**: a small loop that branches on a condition that is the same each time round
  becomes two loops, one for each way, with the test outside.  Loops of up to 48 instructions, up
  to four in a function each time.

```text
before:                              after RotateLoops:
	jmp head                             %c0 = slt i32 0, %n
head:                                    brif %c0, body, exit
	%i = phi i32 [entry, 0], [body, %j]  body:
	%c = slt i32 %i, %n                  %i = phi i32 [entry, 0], [body, %j]
	brif %c, body, exit                  ...
body:                                    %j = add i32 %i, 1
	...                                  %c = slt i32 %j, %n
	%j = add i32 %i, 1                   brif %c, body, exit
	jmp head
```

## Loop counters

These passes work on a loop's *counters*, values that go up or down by the same amount each time
round:

- **ReplaceLoopCounters**: a loop with two counters that tests only one of them tests the other
  instead, and the first one goes (linear test replacement).
- **NarrowCounters** (W65C816): a 32 bit counter whose start and bound fit 16 bits counts in
  16 bits.
- **ReduceMultiplies**: a multiply of a counter by a value the loop doesn't change is a value of
  its own, stepped by that amount each time round.
- **ReduceStrength**: an address worked out from a counter each time round (`p + i * size`) is a
  pointer of its own, stepped by `#!text size`.  It takes an `int` counter sign extended in the
  index, and a zero extended 16 bit counter only when it is proved not to wrap.

```text
before:                              after ReduceStrength:
loop:                                loop:
	%i = phi i32 [entry, 0], [loop, %j]  %i = phi i32 [entry, 0], [loop, %j]
	                                     %a = phi ptr [entry, %p], [loop, %b]
	%o = shl i32 %i, 2
	%a = ptradd ptr %p, %o
	%v = load i32 %a                     %v = load i32 %a
	...                                  ...
	%j = add i32 %i, 1                   %j = add i32 %i, 1
	                                     %b = ptradd ptr %a, 4
```

## Loop idioms

**ReplaceLoopIdioms**: a loop of the right shape is a call of the library function that does the
same: filling memory is [`memset`], copying it [`memmove`], measuring a string [`strlen`],
comparing [`memcmp`], and looking for a byte [`memchr`] or [`strchr`].  The library's own versions
of those functions keep their loops, and a loop over a known count of 16 bytes or fewer stays a
loop, as the call would cost more.

## Inlining

The inliner ([`CIRInliner`]) replaces a call by a copy of the callee: the call's block is split,
the arguments become the parameters, each `ret` jumps to the rest of the block, and the call's
result is a phi there.  It decides by size, with limits the target sets:

| Limit | 65C64 | W65C816 |
|---|---|---|
| Callee instructions | 24 | 64 |
| ... where the call is in a loop | 48 | 128 |
| ... where the profile says the call is hot | 96 | 192 |
| Calls inlined into one function at a time | 32 | 64 |
| Preferring size | 4 | 4 |

- Each constant argument whose parameter the callee compares or branches on allows 8 more
  instructions, as those comparisons fold away once inlined.
- All the copies of one callee into one caller must fit the limit together, so a function called
  from many places in one function stays a call.
- No function grows past 4,096 instructions by inlining: a W65C816 function must fit in a 64KB bank.
- A function that calls itself is inlined once into a caller; variadic functions aren't inlined.
- Small functions are also inlined *across units*: each unit's small functions are kept after it is
  compiled.  Functions that name a unit's own symbols (its string literals, static globals and
  static functions) aren't shared.
- Indirect calls through known data, such as a virtual call on an object of a known class or a call
  through a constant table, become direct calls, which can then be inlined.

## Whole-unit passes

Before inlining, [`CIRInterprocedural`] looks at a unit's functions together:

- **Constant arguments**: a function the unit alone calls, always with the same constant for a
  parameter, has the constant put in; one called with a few different constants gets a copy for
  each (up to three values, three rounds, functions up to 4,000 instructions).
- **Unused arguments**: an argument the callee never reads is no longer passed.
- **Functions that write no memory** are marked, so values loaded before a call of one stay known
  after it.
- **Functions that never throw** are marked, so their callers lose the `thrown` tests after calls
  of them.

## Profile-guided optimisation

On the W65C816, a build can use a profile of an earlier run (see
[Listings, Profiling and Testing](testing.md)):

- the inliner inlines the hottest calls first, and a hot call may inline a larger callee;
- a hot byte division reads a table instead of multiplying by a reciprocal;
- the back end aligns hot frames to a page.

## More

- [IR design](design/ir.md): why the optimiser is built this way, its groups of passes and their
  shared analyses, and what was measured to choose each target's pipeline.
- [Peephole Passes](peephole.md): what the back ends do to the assembly after the optimiser.
