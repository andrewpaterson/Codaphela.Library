# Optimiser

The optimiser improves the [IR](ir.md) of one function at a time, before a back end turns it into
assembly.  It is shared by both processors: each target chooses which passes it runs, and tells the
passes what its processor finds cheap.  After the back end has written the assembly, its own
[peephole passes](peephole.md) tidy what is left.

The examples on this page are IR text, cut down to show what each pass does.  The real IR of any
function is in the compiler's listings ([Listings, Profiling and Testing](testing.md)).

## How it runs

### A unit's way through

<!-- tests TestCPP65IRStringCompare -->

1. **Each function** is written as IR by the front end, optimised, checked by the verifier and
   given to the back end.
2. **When the whole unit is written**, the [whole-unit passes](#whole-unit-passes) look at all its
   functions together, then the [inliner](#inlining) puts small functions into their callers.  A
   function that inlined anything is optimised again and inlined into again, up to four rounds,
   since optimising can turn an indirect call into a direct one.  A function whose IR changed is
   given to the back end again.
3. **The back end** finishes each function once the unit's calls are known.

### Pipeline

<!-- tests TestIRPassTable -->

The passes run as a *pipeline* ([`CIRPipeline::SetStandard`]):

- **Round passes** run in order, over and over, until a whole round changes nothing, or 16 rounds
  have run.  One pass's work often lets another do more (promotion makes values that folding can
  work out, folding makes branches that the block passes remove), so the rounds repeat.
- **After passes** run once, when the rounds are done, each followed by a few tidy-up passes only if
  it changed something.

One table holds every pass's name and a sentence saying what it does, and a pipeline only says
which of them run, in what order: a target takes a pass out of the standard pipeline rather than
building its own (`#!case TestIRPassTable`).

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

### Order of the round passes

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
| 19 to 32 | RotateLoops, LessLoopTests, ReplaceLoopCounters, NarrowCounters, ReduceMultiplies, ReplaceExitValues, DeleteDeadLoops, ReduceStrength, SplitLoopAddresses, HoistInvariants, SinkLoads, HoistCommon, UnswitchLoops, ReplaceLoopIdioms | [Loops](#loops), [Counters](#loop-counters), [Addresses](#addresses), [Idioms](#loop-idioms) |
| 33, 34 | RemoveDeadCode, SinkComparisons | [Blocks](#blocks-and-dead-code) |

After the rounds: NarrowMultiplies (then FoldConstants and RemoveDeadCode), and BiasSignedIndices
(then RemoveCommonSubexpressions, HoistInvariants and RemoveDeadCode).

## Blocks and dead code

<!-- tests TestIROptimiserKnownBranches TestIROptimiserTailRecursion TestIROptimiserSinkAndHoist
TestIROptimiserThreadedOwnValue -->

**SimplifyCFG** keeps the flow graph small:

- a block no way reaches goes;
- a jump to a block that only jumps on goes straight to where that one goes;
- a block whose only successor has no other predecessor is joined to it;
- a `brif` on a constant becomes a `jmp`, and so does a `brif` on a value that a branch on the way
  to its block already decided, whatever else the block does first
  (`#!case TestIROptimiserKnownBranches`);
- a jump into a small block of phis that decides a branch is threaded through it, to the block the
  branch would choose ([`CIRBlockPasses::ThreadPhis`]).  Not when the block's phis take one of its
  own values back from another block, as a loop's test that makes the next value does
  (`int n = 0; while (n ^= 3)`): a way in that skipped the block would come round to it without that
  value made (`#!case TestIROptimiserThreadedOwnValue`, `#!case Diff07ToggledLoop`).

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

A call is the last thing a function does when the function returns its result as it is (or returns
nothing), perhaps through a block that only returns.  With exceptions the call may also be tested,
its exception going straight on.  It isn't taken when an address in the function's frame may be seen
outside it (passed, stored, returned): the call that is gone may have been reading it; nor in a
variadic function (`#!case TestIROptimiserTailRecursion`).  A call of another function in that place
stays a call in the IR, and the 65C64's back end makes it a jump (the W65C816's too, but its tail
calls are off by default: [Tail calls](design/ir.md#tail-calls)).

**RemoveDeadCode**: an instruction without effects whose result nothing uses goes.

**SinkComparisons**: an integer comparison that only a `brif` reads moves to the end of the
`brif`'s block, so the back end can join the comparison and the branch, without keeping a true or
false value in a register.  It doesn't move into a loop it wasn't in
(`#!case TestIROptimiserSinkAndHoist`).

## Slots and promotion

<!-- tests TestIROptimiser TestIROptimiserUnifySlotTypes TestIROptimiserSplitSlots
TestIROptimiserSplitSlotNames -->

The front end writes every local as a `slot` (see
[Locals, parameters and SSA](ir.md#locals-parameters-and-ssa)).  These passes turn them into SSA
temporaries:

- **UnifySlotTypes**: a slot whose pointer is also loaded or stored as an integer (a struct returned
  through memory and copied as words) is loaded and stored only as a pointer, so it can be split.
- **SplitSlots**: a slot only loaded and stored at constant offsets that don't overlap, such as an
  object's fields, becomes one slot for each offset, in the entry block wherever the slot was made
  (`#!case TestIROptimiserSplitSlots`).  A variable's slot is named for a debugger, in a release
  build too; once split, the slot loses the name, so a debugger says the variable isn't kept rather
  than reading a slot that nothing stores to (`#!case TestIROptimiserSplitSlotNames`).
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

<!-- tests TestIROptimiserTimesZero TestIROptimiserIntegerOffsets TestIROptimiserPointerOffsets
TestIROptimiserPointerConstantWidth TestIROptimiserConstantsRight TestIROptimiserFoldedInlinedPhis
TestIROptimiserNarrowedComparisonPhi -->

**FoldConstants**:

- an instruction of constants is its result (`add i32 2, 3` is `5`), floats included;
- identities are simplified (`x + 0` and `x * 1` are `x`, `x * 0` and `x & 0` are `0`, for example:
  `#!case TestIROptimiserTimesZero`);
- constants added and taken one after another are one `add` or `sub` (`(x + 8) + 8 - 1` is
  `x + 15`), but not through a sum something else uses too (`#!case TestIROptimiserIntegerOffsets`),
  and a pointer's constant offsets are added together (`#!case TestIROptimiserPointerOffsets`);
- a pointer constant made from an integer keeps only its space's width: `0x10000` as a 2 byte
  pointer is 0 (`#!case TestIROptimiserPointerConstantWidth`);
- `x * 2^n` is `x << n`, and an unsigned `x / 2^n` is `x >> n`;
- constants go on the right of commutative operations, so later passes find one shape (`256 * a`
  is a shift as `a * 256` is);
- a `sext` of a value that is never negative (its top bit clear, or kept 0 or more by the branches
  to it) is a `zext` (`#!case TestIROptimiserConstantsRight`);
- a comparison that a dominating branch already decided is that constant;
- an extension of a phi of constants is the phi widened ([`CIRFoldingPasses::ConvertPhi`]), unless
  something else uses the phi too: `(l = x != 0) || l` zero extends `l`'s phi and compares it with 0
  twice, and once [`CIRRangePasses::NarrowComparison`] has made the first comparison read the narrow
  phi, widening it would leave an `i8` comparison of an `i16` phi
  (`#!case TestIROptimiserNarrowedComparisonPhi`, `#!case Diff05AssignedComparison`).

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

<!-- tests TestIROptimiserFoldNullTests TestIROptimiserNarrowTruncations
TestIROptimiserGuardedMultiples TestCPP816GuardedIndices -->

These passes use what is known about a value's range: from its type, from an extension, from
an `and` with a constant, or from a branch that dominates it (`if (i < 10)`).  A branch against a
value that isn't a constant counts too, when that value's own range is known: after
`first <= index && index <= last`, all three of them bytes, `index - first` is 0 to 255
(`#!case TestIROptimiserGuardedMultiples`).

- **FoldNullTests**: `p == 0` and `p != 0` of a pointer that can't be null there (for example one
  a dominating branch has already tested, a constant offset from one, or a slot's address) are false
  and true.  A phi of a tested pointer and an untested one may be null
  (`#!case TestIROptimiserFoldNullTests`).
- **NarrowTruncations**: a `#!text trunc` of an `add`, `sub`, `mul`, `and`, `or`, `xor` or shift
  left by a constant, which nothing but the `#!text trunc` uses, is the same operation done narrow
  (`#!case TestIROptimiserNarrowTruncations`).  This undoes C's promotion of `char` and `short` to
  `int`, which matters on the W65C816, where 16 bits is one instruction and 32 bits two or more.
- **NarrowMultiplies** (after the rounds): a multiply of extended `i8` or `i16` values whose product
  fits 16 bits is a 16 bit multiply, extended.  A multiply by a constant already written as shifts,
  adds and subtracts counts as one.  A pointer plus a zero extended 16 bit offset that the range
  keeps under 64KB is then marked `inarray`, staying in the object, so a back end may add to the
  offset in 16 bits: the W65C816 indexes it through Y (`#!case TestCPP816GuardedIndices`).

## Divisions

<!-- tests TestIROptimiserConstantDivisions TestIROptimiserAddShiftDivisions
TestIROptimiserDivisionCosts TestIROptimiserCounterDivisions TestIROptimiserSharedDivisions
TestCPP816BoundedRemainders TestCPP816ConstantDivisions TestCPP816CounterDivisions
TestCPP816DivisibilityTests TestCPP816DivisionRanges TestCPP816SharedDivisions
TestCPP816WideDivisors TestCPP65IRSharedDivides -->

Neither processor divides cheaply: the W65C816 calls a runtime routine, and the 65C64's
`#!text div` takes a cycle per bit.  These passes avoid dividing wherever they can.

- **BoundDivisions**: `x / c` or `x % c` where `x` is known to be below `c` is `0` or `x`; where `x`
  is below `2c` it is a compare and a subtract.  A signed one of an `x` never negative is the same.
  It runs before ConstantDivisions, so `(i + 1) % 624` of a loop counter below 624 is a compare and
  a subtract, not a multiply (`#!case TestCPP816BoundedRemainders`).
- **SignedPowerDivisions**: a signed `x / 2^n` or `x % 2^n` is shifts and an add, which rounds
  towards zero as C++ requires.
- **ReduceDivisions** (W65C816): a loop counter divided by a constant each time round has its
  quotient and remainder stepped beside the counter: the remainder counts up and wraps, the
  quotient goes up when it does.  It takes only a counter that can't wrap: one stepped by 5 up to a
  bound that isn't known is left as it is (`#!case TestIROptimiserCounterDivisions`,
  `#!case TestCPP816CounterDivisions`).
- **DivisibilityTests** (W65C816): `x % c == 0` and `x % c != 0`, `c` above 2 and not a power of 2,
  are a multiply by the modular inverse of `c`'s odd part, a rotate by the power of 2 in `c` and a
  compare, with no divide: for 16 and 32 bit `x`, signed and unsigned
  (`#!case TestCPP816DivisibilityTests`).
- **ConstantDivisions**: `x / c` and `x % c`, with `x` in a known range, are a multiply by a
  reciprocal and a shift.  It checks the reciprocal is exact for every value of the range (up to
  131,072 values).  On the W65C816 it does this only where the target's costs say the multiply is
  cheaper than the divide routine, and a byte division the profile found hot (`hot`) reads a table
  instead.  `x / c` and `x % c` of one `x` are priced together.  `x`'s range is narrowed by the
  branches on the way to the divide, and for an even `c = 2^k * m` whose product won't fit, `x >> k`
  may be multiplied by `m`'s reciprocal instead (`#!case TestCPP816DivisionRanges`).  An `x` whose
  range is too wide to check stays a divide (`#!case TestIROptimiserConstantDivisions`).  On the
  W65C816 a reciprocal whose multiply would itself be runtime calls stays the divide, and `x / c`
  beside `x % c` stays one divide where the routine leaves the remainder
  (`#!case TestIROptimiserDivisionCosts`); `x / 255` and `x % 255` of an `x` of at most 65279 are
  `(x + (x >> 8) + 1) >> 8` in 16 bits where that is cheapest
  (`#!case TestIROptimiserAddShiftDivisions`).  A 32 bit divide by a wide constant `2^k * m` (`m`
  under 65536) that isn't made a multiply is a shift and the runtime's narrow divide by `m`
  (`#!case TestCPP816WideDivisors`).
- **ShareDivisions**: `x % d` next to `x / d` in one block comes from the divide itself on a target
  whose divide leaves the remainder (the 65C64's unsigned ones, all of the W65C816's), or else is
  `x - (x / d) * d` on a target whose divides are runtime calls: one divide for two, either way
  round (`#!case TestCPP816SharedDivisions`, `#!case TestIROptimiserSharedDivisions`).  Where
  ConstantDivisions runs, a constant `d` is left to it: on the 65C64 preferring speed, a 32 bit
  `x / 10` and `x % 10` of any `x` are two divides (`#!case TestCPP65IRSharedDivides`).

```text
before:                              after (x known to be below 1000):
	%q = udiv i16 %x, 10                 %w = zext i16 %x to i32
	                                     %m = mul i32 %w, 6554
	                                     %s = lshr i32 %m, 16
	                                     %q = trunc i32 %s to i16
```

(6554 / 65536 is just over 1/10, and close enough for every `x` below 1000.)

## Memory

<!-- tests TestIROptimiserRestrict TestIROptimiserRestrictParameters TestIROptimiserNoWritesCalls
-->

**RemoveRedundantLoads**: a load of what is known to be in memory is that value.  A value is known
after a load or a store of the same address, along a single predecessor or where every
predecessor agrees, until something that may change it: a store that may alias, or a call that
may write memory.  Different globals and different slots never alias.  Pointers declared
`restrict`, and calls of functions known to write no memory (`#!case TestIROptimiserNoWritesCalls`),
let more stay known.  A pointer loaded from a `restrict` global aliases no other symbol; a
`restrict` parameter, and pointers stepped from it through phis, aliases no symbol, plain parameter
or other `restrict` pointer.  A `restrict` global and a plain parameter may alias
(`#!case TestIROptimiserRestrict`, `#!case TestIROptimiserRestrictParameters`).

A load from `constant` data at a known offset, or from data the front end knows the contents of,
is its value.

## Addresses

<!-- tests TestIROptimiserMergeAddressPhis TestCPP816MergedAddressPhis
TestIROptimiserBiasSignedIndices TestCPP816BiasedIndices TestCPP816BiasedIndicesInOneBlock
TestCPP816ScaledIndices TestCPP816ShiftedWordIndices TestCPP816NarrowSubscripts -->

- **MergeAddressPhis** (W65C816): a phi of pointers that are one base plus different `i16`
  indices, used only as a load's or store's address, is the base plus a phi of the indices, so the
  base is added once.  A phi also used otherwise (returned) stays a phi of pointers, and so does a
  choice between two bases (`#!case TestIROptimiserMergeAddressPhis`,
  `#!case TestCPP816MergedAddressPhis`).
- **SplitLoopAddresses**: in a loop, `p + (a + i)` with `p` and `a` unchanged by the loop is
  `(p + a) + i`, and HoistInvariants then moves `p + a` out of the loop.
- **BiasSignedIndices** (W65C816, after the rounds): `p + sext(x)`, `x` an `i16`, is
  `(p - 32768) + zext(x ^ 32768)`.  The W65C816 adds Y to an address as an unsigned 16 bit value,
  so a signed index can go in Y once it is biased; the biased base is then hoisted out of the loop
  (`#!case TestCPP816BiasedIndices`).  A scaled index whose range is known is biased by its lowest
  value instead: `p + sext(h) * 2` with `h = x >> 2` (-8192 to 8191) is
  `(p - 16384) + zext(h * 2 + 16384)`.  A scaled index of any `i16` doesn't fit 16 bits, and stays
  (`#!case TestIROptimiserBiasSignedIndices`, `#!case TestCPP816ScaledIndices`,
  `#!case TestCPP816ShiftedWordIndices`).

Before the optimiser, the W65C816's front end works out the offset of `array[index]` of an array
(not a pointer) under 64KB in 16 bits, as an index outside the array is undefined; through a pointer
into the array, a negative index still works (`#!case TestCPP816NarrowSubscripts`).

## Loops

<!-- tests TestIROptimiserRotateLoops TestIROptimiserExitValues TestCPP816ExitValues
TestIROptimiserLoopInvariants TestIROptimiserSinkLoads TestIROptimiserHoistableDivisions -->

- **RotateLoops**: a loop whose head tests and whose end jumps back to it tests at the bottom
  instead, so each time round is one branch.  The test is copied to before the loop (up to 8
  instructions).
- **LessLoopTests**: `a <= b` as the loop's condition is `a < b + 1`, where `b + 1` can't wrap;
  the 65C64 branches on "less than" in one instruction.
- **ReplaceExitValues**: a value stepped each time round a loop that goes round a known number of
  times is worked out from that number where the loop is left, so code after the loop doesn't need
  the loop's last value.  The number is known only for a loop entered only when it goes round at
  least once: unguarded, a loop until `x` is `x0 + d` goes round 65536 times when `d` is 0
  (`#!case TestIROptimiserExitValues`, `#!case TestCPP816ExitValues`).
- **DeleteDeadLoops**: a loop that does nothing, and whose values nothing outside it reads, goes.
- **HoistInvariants**: an instruction in a loop whose operands the loop doesn't change moves to
  the block before the loop.  A divide moves only when it can't trap: by a constant other than 0,
  and other than -1 when it is signed (`#!case TestIROptimiserHoistableDivisions`).  What moves is
  marked with the loop's own line, the `for` or `while` that enters it, not the line it came from:
  a debugger's breakpoint on that line then stops only in the loop, not once before it
  (`#!case TestIROptimiserLoopInvariants`).
- **SinkLoads**: a load whose only use is in another block moves to just before that use, so a
  path that doesn't need it doesn't load it.  Not when something on the way may write what it
  reads, nor into a loop it isn't in (`#!case TestIROptimiserSinkLoads`).
- **HoistCommon**: the same instruction in both blocks a `brif` goes to is worked out once, before
  the branch (`#!case TestIROptimiserSinkAndHoist`).
- **UnswitchLoops**: a small loop that branches on a condition that is the same each time round
  becomes two loops, one for each way, with the test outside.  Loops of up to 48 instructions, up
  to four in a function each time (`#!case TestIROptimiserLoopInvariants`).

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

<!-- tests TestIROptimiserLoopCounters TestIROptimiserNarrowCounters TestCPP816NarrowCounters
TestIROptimiserReduceMultiplies TestIROptimiserSignExtendedCounters
TestIROptimiserZeroExtendedCounters TestCPP816IntIndexPointers TestCPP816UnsignedCounterAsShort -->

These passes work on a loop's *counters*, values that go up or down by the same amount each time
round:

- **ReplaceLoopCounters**: a loop with two counters that tests only one of them tests the other
  instead, and the first one goes (linear test replacement).  Only for a loop entered only when it
  goes round: unguarded, a count of 0 goes round once, where the other counter's `!=` test would go
  round 65535 times (`#!case TestIROptimiserLoopCounters`).
- **NarrowCounters** (W65C816): a 32 bit counter whose start and bound fit 16 bits counts in
  16 bits; its other uses get it sign extended (`#!case TestIROptimiserNarrowCounters`,
  `#!case TestCPP816NarrowCounters`).
- **ReduceMultiplies**: a multiply of a counter by a value the loop doesn't change is a value of
  its own, stepped by that amount each time round, also when the counter is stepped on only some
  ways round (`#!case TestIROptimiserReduceMultiplies`).
- **ReduceStrength**: an address worked out from a counter each time round (`p + i * size`) is a
  pointer of its own, stepped by `#!text size`.  It takes an `int` counter sign extended in the
  index, and a zero extended 16 bit counter only when it is proved not to wrap
  (`#!case TestIROptimiserZeroExtendedCounters`, `#!case TestCPP816IntIndexPointers`).  A sign
  extended counter is taken only when its step can't overflow, as a signed `int`'s can't (a
  product of one that ReduceMultiplies made can't either): an `unsigned short` counter used as a
  `short` goes from 32767 to -32768, and its address goes back with it
  (`#!case TestIROptimiserSignExtendedCounters`, `#!case TestCPP816UnsignedCounterAsShort`).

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

<!-- tests TestCPP816LoopIdioms -->

**ReplaceLoopIdioms**: a loop of the right shape is a call of the library function that does the
same: filling memory is [`memset`], copying it [`memmove`], measuring a string [`strlen`],
comparing [`memcmp`], and looking for a byte [`memchr`] or [`strchr`].  The library's own versions
of those functions keep their loops, and a loop over a known count of 16 bytes or fewer stays a
loop, as the call would cost more.  A copy up into memory it overlaps repeats the first bytes, as
the loop does, so it stays a loop (`#!case TestCPP816LoopIdioms`).

## Whole-unit passes

<!-- tests TestIRInterproceduralOneValue TestIRInterproceduralCopies
TestIRInterproceduralRecursiveCopies TestIRInterproceduralNotSpecialised TestCPP816ConstantArguments
TestIRInterproceduralDeadArguments TestIRInterproceduralNoWrites TestIRInterproceduralNoThrow -->

Before inlining, [`CIRInterprocedural`] looks at a unit's functions together:

- **Constant arguments**: a function the unit alone calls (its address never taken), always with the
  same constant for a parameter, has the constant put in for the parameter's uses, though the calls
  still pass it (`#!case TestIRInterproceduralOneValue`); one called with a few different constants
  gets a copy for each, named for the parameter and the value, and goes once nothing else names it
  (`#!case TestIRInterproceduralCopies`, `#!case TestCPP816ConstantArguments`).  Up to three values,
  three rounds, functions up to 4,000 instructions.  A parameter is specialised only when it pays:
  when it, or a value worked out from it, is a shift's count or a multiply's or divide's operand, or
  is passed on to such a parameter (`#!case TestIRInterproceduralNotSpecialised`).  A function that
  calls itself with constants gets copies that call each other
  (`#!case TestIRInterproceduralRecursiveCopies`).
- **Unused arguments**: an argument the callee never reads is no longer passed.  A member function's
  `this` stays, and nothing goes from a function that another unit can call, whose own address is
  taken, or one of whose parameters has its address taken
  (`#!case TestIRInterproceduralDeadArguments`).
- **Functions that write no memory** are marked, so values loaded before a call of one stay known
  after it.  A store to the function's own slot doesn't count; a call of another unit's function
  does (`#!case TestIRInterproceduralNoWrites`).
- **Functions that never throw** are marked, so their callers lose the `thrown` tests after calls
  of them.  A function that tests a call through a pointer, or a call of another unit's function,
  may throw (`#!case TestIRInterproceduralNoThrow`).

## Inlining

<!-- tests TestCPP65IRDevirtualise TestCPP65IRInlineConstants TestCPP816InlineCopies
TestIRInlineRecursive TestCPP816InlineBufferIntoRecursion TestIRInterproceduralRecursion
TestCPP816NoInline TestCPP816InlineObjectParameters TestIRInlineThrows TestIRInlineForwarders
TestIRInlineLocations -->

The inliner ([`CIRInliner`]) replaces a call by a copy of the callee: the call's block is split, the
arguments become the parameters, each `ret` jumps to the rest of the block, and the call's result is
a phi there.  It decides by size, with limits the target sets, then by the rules below them:

| Limit | 65C64 | W65C816 |
|---|---|---|
| Callee instructions | 24 | 64 |
| ... where the call is in a loop | 48 | 128 |
| ... where the profile says the call is hot | not used: the 65C64 takes no profile | 192 |
| Calls inlined into one function at a time | 32 | 64 |
| Callee instructions preferring size, wherever the call is | 4 | 4 |

- Each constant argument whose parameter the callee compares or branches on allows 8 more
  instructions, as those comparisons fold away once inlined (`#!case TestCPP65IRInlineConstants`).
- All the copies of one callee into one caller must fit the limit together, so a function called
  from many places in one function stays a call (`#!case TestCPP816InlineCopies`).
- No function grows past 4,096 instructions by inlining: a W65C816 function must fit in a 64KB bank.
- A function that calls itself is inlined once into a caller (`#!case TestIRInlineRecursive`);
  variadic functions aren't inlined.
- A callee with more than 256 bytes of slots (a buffer on the stack) isn't copied into a function
  that may call itself, directly or round a cycle of the unit's functions: each level of the
  recursion would carry it (`#!case TestCPP816InlineBufferIntoRecursion`,
  `#!case TestIRInterproceduralRecursion`).
- A function declared `__attribute__((noinline))`, before the declaration, after its parameters or
  on its definition, is never inlined (`#!case TestCPP816NoInline`).
- A callee that takes its parameters' addresses (an object passed by value) gets a slot in the
  caller laid out as its parameters, with the arguments stored to it, so what it does to its copy
  stays its own (`#!case TestCPP816InlineObjectParameters`).
- A callee inlined at a call tested for an exception sends its throws to the caller's code for the
  exception, and its returns go on with no test left.  A call of a callee that throws, not tested,
  stays a call (`#!case TestIRInlineThrows`).
- On the W65C816 a function that only passes a call on (a forwarder) is a jump to its callee, so
  a forwarder has its callee inlined only when the callee is no bigger than a forwarder, the call is
  hot or it passes a constant the callee compares: otherwise the copy would save only the jump, and
  copy the callee's work (`#!case TestIRInlineForwarders`).
- An inlined instruction keeps its place in the source: its token in the callee, inside an inline of
  the callee at the call's location, so a debugger can show both (`#!case TestIRInlineLocations`).
- Indirect calls through known data, such as a virtual call on an object of a known class or a call
  through a constant table, become direct calls, which can then be inlined
  (`#!case TestCPP65IRDevirtualise`).

### Inlining across units

<!-- tests TestIRImportsCalls TestIRImportsRestrict TestIRImportsNoWrites TestIRImportsArriveInOrder
TestIRImportsArriveStale TestIRImportsMissed TestIRImportsResumedOnce TestIRImportsReplay
TestIRImportsIsAsFound TestIRImportsResumeChanged -->

Each unit exports copies of its small functions with external linkage once they are optimised, and
another unit's inliner takes them by name.  A function that names its unit's own symbols isn't
exported, but one that calls another function by name is, the callee called the same way there
(`#!case TestIRImportsCalls`).  What is known of a symbol goes with it: a `restrict` global stays
`restrict` (`#!case TestIRImportsRestrict`), and a function known to write no memory is known so in
the units it is inlined into; what a unit works out about its own static functions doesn't go
(`#!case TestIRImportsNoWrites`).

Units compiled at the same time take turns, so each finds what it would if they were compiled one
after another: a unit exports only in its turn, its place in the order the units are compiled.  A
unit that arrives before its turn is parked, and resumed when the turn before it ends
(`#!case TestIRImportsArriveInOrder`).  A unit may look for functions before its turn, keeping the
names it didn't find, and what was known of the symbols of those it did.  When one it didn't find is
exported before the unit's turn, the unit is resumed to do its work again.  In its turn it does the work
again only if one has been exported since, or more is known of one of those symbols
(`#!case TestIRImportsArriveStale`, `#!case TestIRImportsMissed`,
`#!case TestIRImportsResumedOnce`).

What a unit takes and what it exports can be recorded, and exported again by a later build without compiling
the unit (`#!case TestIRImportsReplay`).  That is done only if, in its turn, the unit would take the same
again: the same functions, none where it found none, and the same known of their symbols
(`#!case TestIRImportsIsAsFound`).  When a unit before it exports something else than it did, those waiting
that took it are compiled without waiting for their turns (`#!case TestIRImportsResumeChanged`).  [Building
a program](inside.md#building-a-program) says what
uses this.

## Profile-guided optimisation

<!-- tests TestCPP816ProfileGuidedInlining TestCPP816ProfileGuidedDivisionTables
TestCPP816ProfileRegisterEntries -->

On the W65C816, a build can use a profile of an earlier run: one the IDE's Profile command
measured, which a solution's build reads from beside its startup project
([Program's profile](building.md#programs-profile)), or one the Lib65 suites' runner wrote
([Listings, Profiling and Testing](testing.md)):

- the inliner inlines the hottest calls first, and a hot call may inline a larger callee
  (`#!case TestCPP816ProfileGuidedInlining`);
- a hot byte division reads a table instead of multiplying by a reciprocal
  (`#!case TestCPP816ProfileGuidedDivisionTables`);
- the back end aligns hot frames to a page.

A function compiled from other code since the profile was taken starts with no profile
(`#!case TestCPP816ProfileGuidedInlining`), and its frame is aligned or not as without one.  A call
is counted where it arrives, at a function's register entry as well as its stack entry, so a call
through a pointer, which comes in by the stack entry and goes on to the register entry, counts once
(`#!case TestCPP816ProfileRegisterEntries`).

## More

- [IR design](design/ir.md): why the optimiser is built this way, its groups of passes and their
  shared analyses, and what was measured to choose each target's pipeline.
- [Peephole Passes](peephole.md): what the back ends do to the assembly after the optimiser.
