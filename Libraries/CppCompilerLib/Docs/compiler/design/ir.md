# IR and Optimiser Design

How the compiler's intermediate representation, its front end and its optimiser are built, and why.  [The IR](../ir.md)
says what the IR is (types, instructions, text form, verifier), [Optimiser](../optimiser.md) what each pass does and in
what order, and [Inside the Compiler](../inside.md) where they sit among the stages; this page is for changing them.
The back ends that read the IR have their own pages: [65C64 back end](65c64.md) and [W65C816 back end](w65c816.md); the
C++ front end that drives the IR front end is [Front end](front-end.md).

## Why there is an IR

[`CCPPUnit`] once walked the syntax tree and wrote 65C64 assembly as it went: every value ended in A, every local had
its own place in the frame and nothing saw further than one expression.  The IR is there so the compiler can optimise.
The generator kept all its C++ work (overloads, conversions, templates, temporaries, destructors, `this` adjustments,
class layout, labels) and the IR front end took over only the code inside functions, one kind of C++ at a time, with
every suite passing at each step: a function the IR front end couldn't write went to the old generator.

The measure that justified it was the map benchmark, the instructions TestMapStringIntAndPointer runs on the 65C64
(2026-10-25): 2.33 billion with the direct generator, 1.32 billion after the first register allocation and inlining,
0.917 billion after the second round of passes, and 0.898 billion with the text passes.  The direct generator has since
been removed: a function the front end can't write is now an error that names the front end's own file and line
([`CCPP65IRFrontEnd::SetUnsupported`]), which says which construct to support next.  A function past a limit of the
target's ([`CIRBackend::PastLimit`]: the W65C816's frame) is an error that gives only the limit, as its C++ isn't at
fault ([`CCPP65IRFrontEnd::ReportUnsupported`]).

The first rounds of optimising went in this order: measure, then inlining and cheaper calls, then loops.

## IR's choices

The IR is a variant of QBE, in this library, with phi instructions, signed overflow that wraps and an LLVM like text;
the rest are choices made while building it.

| Choice | Why |
|---|---|
| Fixed size instructions ([`SIRInstruction`]: an opcode, flags, a type, a result, two operands, a source) in an array per block, as QBE's | Cheap to copy, scan and insert; no allocation per instruction. |
| Operands are [`SIRReference`]s (a kind and an index into the function's temporaries or constants, or the module's symbols), not pointers | A block's array can grow or be rebuilt without breaking anything that names a value. |
| Phis kept apart from instructions, at a block's start; each block ends in an [`SIRJump`] that is not an instruction | Passes walk instructions without stepping over phis or jumps. |
| Calls are an `arg` per argument straight before the `call` | Keeps the instruction fixed size; the verifier holds args to that place. |
| SSA, made by promoting slots afterwards ([`CIRPromotionPasses`]), not while writing | The front end writes every C++ lvalue as an address, which keeps it simple; promotion also catches slots that stop escaping after inlining.  (Building SSA while writing, Braun et al. 2013, was the first plan.  [`CIRSSAUpdater`] uses Braun's method for passes that give a value several definitions.) |
| `i8` and `i16` are values, not only memory types | The W65C816 works in 16 bits and QBE only has 32 and 64 bit values. |
| `i1` only for conditions, never in memory or an argument | A comparison can be joined with the branch that reads it, and a W65C816 comparison stays out of the accumulator. |
| No aggregate types | The front end has already laid out classes and does the calling convention's work. |
| Floats stay instructions until the back end makes them soft float calls | Folding, value numbering and dead code see them; as calls they would be opaque. |
| Signed overflow wraps | No undefined behaviour to reason about in the passes.  The front end marks the arithmetic of a signed C++ type `nsw` ([`IRF_NoSignedWrap`]): [`CIRInterpreter`] refuses an overflow in a constant expression, as C++ requires, and ReduceStrength may step a pointer for a sign extended counter whose step is `nsw`.  A pass that rewrites an instruction so that it may overflow where it didn't (narrowing it, adding up its constants when they don't fit), or moves it to where it may not have run (hoisting), takes the flag off; nothing else reads it. |
| No alignment on loads and stores | Neither processor faults on an unaligned access. |
| Address spaces in the type (`ptr.space`), `spacecast`, and `inbank` on `ptradd` | Kept room for near and far W65C816 pointers.  Neither target uses more than the default space: the front end declares one space of the target's pointer size ([`CIRModule::AddDefaultSpace`]), and the W65C816 went to 4 byte pointers everywhere. |
| An exception is a flag, not a table: a function is left by `ret` or `throw`, and `thrown` straight after a call reads which | No unwinder and no tables; a program without `throw` compiles to the same bytes.  Both back ends carry the flag in the carry. |
| Symbol attributes as one bit set ([`CIRModule::SetSymbolAttributes`]): restrict, local, regcall, nowrites, nothrow | One parse, one print, one copy rule.  Restrict, regcall, nowrites and nothrow are carried when a function is copied into another module ([`IRSA_Carried`]); local must not be, and a unit exports no mark of its own local symbols ([`CIRImports::IsLocalSymbol`]). |
| Debug value markers ([`SIRDebugValue`]) kept beside a block's instructions, not among them | No pass counts or uses them, so the code is the same with and without a debugger's information. |
| The text prints and parses back exactly ([`CIRPrinter`], [`CIRParser`], floats as their bits) | A pass is tested with IR text in and the IR text expected out. |

The opcode table ([`IROpcode.h`]) drives the printer, parser and verifier, and holds what passes ask
of an opcode: pure, commutative, may trap, signed or unsigned, its unsigned twin, a division's partner.  A pass
asks the table ([`IRDivisionPartner`], [`IRUnsignedOpcode`] ...) rather than listing opcodes itself.

The first design had two levels in the same structures, the second being machine IR after instruction selection (target
opcodes numbered after the generic ones), then legalisation and linear scan allocation.  That was not how the back ends
were built: each lowers the IR straight to assembly text and works on the text ([`CIR65Code`], [`CIRW65C816Code`]).  The
target opcodes, which only a test used, were taken out: [`IRO_NumGeneric`] is now one past the table.

## IR front end

[`CCPP65IRFrontEnd`] writes a function body as IR after [`CCPPUnit`] has set the function up.  It is one front end for
both processors.  How it writes what C++ leaves to it:

- Every local is a `slot` and every parameter is read through its `argaddr`, where the caller pushed it, as clang
  writes allocas.  Promotion makes them temporaries.
- A result narrower than 4 bytes is an `i32` on a target that returns results widened ([`CCPPTarget::WidensResults`],
  the 65C64: the caller gets A extended by the C++ type's signedness), so the front end extends before `ret` and
  truncates after `call` ([`CCPP65IRFrontEnd::ReturnIRType`]).
- A member function's call has `thiscall` (the 65C64 passes `this` in X).
- An object used as a value is its address.  A function returning one takes a hidden pointer and returns it; the
  caller passes a temporary, or the object being initialised, which is made in place.
- Objects to destroy (a scope's locals, a full expression's temporaries, and the cleanups on the way out with an
  exception) are a stack the front end keeps while writing ([`CCPP65IRCleanups`]).
- Constant expressions are written as IR by a front end that generates no code, and run by [`CIRInterpreter`]
  ([`CCPPConstants`]).

Each statement sets the source its instructions are stamped with (below), and the IR is verified
([`CIRVerifier`]) after the front end and the optimiser are done with a function and again after inlining.  IR that
doesn't verify is a mistake of the front end or a pass, and the function is an error (or, after inlining, keeps the
code it had).

### A unit's way through

1. Each function is written, optimised ([`CIROptimiser::Optimise`]), verified and given to the back end.  Its code
   waits in the unit's spill store, with a marker where it goes in the unit's assembly.
2. When the generator has written every function, [`CCPP65IRFrontEnd::InlineUnit`] runs the interprocedural passes
   over the unit, then inlines into each function, the last written first (callees are written after their
   callers, so they are inlined into first).  A function that inlined anything is optimised and inlined into again,
   up to [`IR65_INLINE_ROUNDS`] (4) rounds, as optimising can make an indirect call direct.  One that changed is given
   to the back end again; one that no longer verifies keeps the code it had.
3. In the unit's turn, [`CCPP65IRFrontEnd::FinishUnit`] exports its small functions to the other units, lets the back
   end finish each function now the unit's calls are known ([`CIRBackend::FinishFunction`]), and turns the source
   markers into comments or `.line` directives.

## Optimiser

[`CIROptimiser`] runs a pipeline of passes over one function.  The passes are in groups, a class each, with a
[`CIRPassContext`] they share: the function, the target's settings, and the analyses.

| Group | Passes |
|---|---|
| [`CIRBlockPasses`] | Flow graph clean up, trivial phis, tail recursion, dead code, comparisons moved to their branch. |
| [`CIRMemoryPasses`] | Slot types unified, slots split, redundant loads, constant data. |
| [`CIRPromotionPasses`] | Slots to SSA. |
| [`CIRFoldingPasses`] | Constant folding and identities, common subexpressions. |
| [`CIRRangePasses`] | What a known range lets go: null tests, narrow arithmetic, narrow multiplies. |
| [`CIRDivisionPasses`] | Every way of not dividing. |
| [`CIRLoopPasses`] | Rotation, loop tests, invariants, loads and common code moved, unswitching, exit values, dead loops. |
| [`CIRCounterPasses`] | Induction variables: strength reduction of addresses, multiplies and divisions, narrowing, linear test replacement. |
| [`CIRAddressPasses`] | Address shapes: a loop's addresses split, and those for the W65C816's index registers. |
| [`CIRIdiomPasses`] | Loops that are [`memset`], [`memmove`], [`strlen`], [`memcmp`], [`memchr`] or [`strchr`]. |

[`IR_PASSES`] in [`IRPipeline.h`] has a row per pass (name, group, one line of what it does), and
everything that lists passes is made from it: the [`EIRPass`] enum, the names, the optimiser's [`CIRPass`] for
each.  [`CIRPipeline::SetStandard`] is the one place that gives the order:

- The round passes run in order, over and over, until a round changes nothing or [`IR_OPTIMISE_ROUNDS`] (16) have run.
- Then the after passes run once, each followed by its following passes only if it changed something:
  NarrowMultiplies (then FoldConstants and RemoveDeadCode), and BiasSignedIndices (then RemoveCommonSubexpressions,
  HoistInvariants, which moves the biased base out of the loop, and RemoveDeadCode).

A target builds its pipeline ([`CCPPTarget::BuildPipeline`]) and tells the optimiser what its passes need to know
([`CCPPTarget::ConfigureOptimiser`]):

| | W65C816 | 65C64 |
|---|---|---|
| Passes | All of them; preferring size, not RotateLoops or UnswitchLoops (they copy code). | Not DivisibilityTests, ReduceDivisions, MergeAddressPhis, NarrowCounters, BiasSignedIndices: it has a divide, 32 bit registers and indexed addresses.  Preferring size, not ConstantDivisions or NarrowMultiplies either (quicker, but bigger), nor RotateLoops or UnswitchLoops. |
| Indexed addresses ([`CIROptimiser::SetIndexedAddresses`]) | No. | Yes: a load adds a pointer and an index for nothing. |
| Divides that leave a remainder ([`CIROptimiser::SetDivideRemainders`]) | 16, 32 and 64 bit, and signed (at D + 5). | 8, 16 and 32 bit (in B). |
| Division costs ([`CIROptimiser::SetDivisionCosts`]) | Cycles, from the runtime's routines ([`CppCompiler65Lib/IRW65C816Costs.h`]). | None: preferring speed, every exact reciprocal is made. |
| Profile | Yes, when the build has one ([`CCPPTarget::UsesProfile`]). | No. |

The front end also gives the optimiser the target's `int` and [`size_t`] ([`CIROptimiser::SetLibraryInt`],
[`CIROptimiser::SetLibrarySize`]), which the idioms call the library with, and a place for warnings about
comparisons a pass found always true or false.

Every search has a limit ([`IROptimiserInternal.h`]: how far back, how many values, how big a loop), so a large
function stays quick to optimise.  Each pass's runs, changes and time go into the unit's
[`CCPPCompileStatistics`], and `HCP65/Tests/CompilerMeasure.py --compile` tabulates them: a pass that never changes
anything shows.

### Analyses

An analysis is worked out when a pass asks for it and kept until a pass changes the function (the context's fresh
flags; a pass says it changed the function by what it returns).

| Analysis | What it gives |
|---|---|
| [`CIRDominators`] | The dominator tree (Cooper, Harvey and Kennedy), numbered so dominance is constant time; children; dominance frontiers. |
| [`CIRDefinitions`] | Each temporary's defining instruction or phi, its block, and its number of uses: the one use count. |
| [`CIRLoops`] | Natural loops, outer before inner: head, blocks, latches, the entering block and whether it is a preheader, exits, depths; makes preheaders ([`CIRLoops::Preheader`]). |
| [`CIRRanges`] | How big a value can be ([`SIRValueRange`], narrowed by branches or dominators as the question says). |
| [`CIRMostRules`] | The rules each opcode gives, one table shared with the 65C64 back end's [`CIRMost`]: the largest a value can be as unsigned ([`CIRMostRules::InstructionMost`]) and its signed range ([`CIRMostRules::InstructionRange`]). |
| [`CIRAddresses`] | What an address is of: root and offset, aliasing, own frame. |

[`CIRSSAUpdater`] and [`CIRLiveness`], which the back ends use, are on [the IR's page](../ir.md#analyses).

The signed range rules (a sext, x + c, x - c, x + y, x - y, x * c, shifts, divides and remainders by a constant) are
[`CIRMostRules::InstructionRange`], beside the unsigned ones, so each rule is written once.  What drives them stays two:
the back end's [`CIRMost`] fills a table to a fixed point, and [`CIRRanges::SignedRange`] and UpperBound ask on demand,
some definitions back, narrowing operands by the branches to the block.  A cross-check build ran the old and the new
rules side by side over TestCppCompilerLib's and the Lib65 suites' units and found no difference.

A loop's blocks are kept in the function's order: the counter passes walk only the loop's blocks
([`CIRLoops::GetBlockInOrder`]), in the order they had walking the whole function, so new instructions are made in
the same order and the code is the same.

What several passes need is written once: [`SIREdgeCondition`] (what a branch says on one way out, with a chosen value
on the left), [`CIRPasses::MatchCounter`] (a loop counter: a phi of the head, a start from outside, itself plus a
constant from inside), [`CIRPasses::FindCounterByOne`], [`CIRPasses::SimpleLoop`], [`CIRPasses::AddCounterPhi`], [`SIRConstantDivision`] (is this x / c
or x % c), [`CIRBlockCopier`] (the inliner, loop unswitching, loop rotation and [`CIRFunction::CopyBody`] all copy
blocks through it).  The loop counter helpers are matchers asked of a phi, not kept lists of counters: a kept list would
be worked out again after every change, and no pass asks twice between changes.

### Changing the optimiser

A change to the optimiser may change the code if every program of the Lib65 suites still passes on both processors and
no suite's cycles or bytes get worse; a change that only moves code must leave every listing the same.  Each change is
planned first and measured before and after.

### Passes worth knowing about

The rows in [`IR_PASSES`] and the comments above each pass's function say what each does.  Some design behind them:

- **Slots.**  UnifySlotTypes makes a slot that is also copied as an integer (a struct returned through memory) a
  pointer slot, so SplitSlots can make an object's fields a slot each, and PromoteSlots then makes them temporaries.
- **Loads.**  RemoveRedundantLoads knows what is in memory along single predecessors and where all predecessors
  agree; different globals and different slots don't alias, and a call or store that may touch it ends what is
  known.  Restrict pointers ([`CIRModule::HasRestrict`]) let more stay known.  A load from a constant global or
  from known data ([`CIRModule::AddKnownData`]) is its value ([`CIRMemoryPasses::ConstantData`]).
- **Loops.**  RotateLoops copies a short test ([`IR_ROTATE_LIMIT`], 8 instructions) to the preheader and the latch, so
  each time round is one branch.  LessLoopTests turns `a <= b` into `a < b + 1` where that can't wrap, as the 65C64
  branches on less in one instruction.  ReduceStrength turns `p + i * size` into a stepped pointer; it takes a sign
  extended `i16` counter only when its step is `nsw` ([`CIRCounterPasses::StepNoWrap`]: a signed `int`'s, whose overflow
  is undefined, NarrowCounters' proved one, or ReduceMultiplies' product of an `nsw` counter and an `nsw` multiply by a
  constant), and a zero extended one only when [`CIRCounterPasses::CounterUnwrapped`] proves it can't wrap.  Were any
  sign extended counter of the target's `int` taken, an `unsigned short` used as a `short` would step its pointer on
  past 32767 instead of back (`#!case TestCPP816UnsignedCounterAsShort`).
- **A counter only its test reads.**  NarrowCounters (W65C816) counts a 32 bit counter in 16 bits when its start and
  bound fit.  A pass was tried that replaced the test of a loop counter by a test of the pointer stepped beside it,
  where nothing else read the counter.  It was taken out: TestBaseLib65 on the W65C816 was 0.4% slower with the counter
  worked out on the way out and 0.1% without (2026-10-29), as CNumber's loops go round 2 or 3 times.
  ReplaceLoopCounters, which swaps one integer counter for another going up beside it, is a different pass.
- **Unsigned counters.**  The libraries' loop counters are unsigned so the W65C816 compares without `eor $8000`, which
  is why ReduceStrength takes zero extended counters (`#!case TestIROptimiserZeroExtendedCounters`).  Measured on its
  own on 2026-12-04 on the W65C816, against a build without it: TestBaseLib65 60,152,491 cycles faster (0.25%) and
  20,063 bytes bigger, TestStandardLib65 101,294,036 faster (0.45%) and 6,898 bigger, TestSupportLib65 137,909,430
  slower (0.12%) and 8,765 bigger.
- **Divisions.**  BoundDivisions makes a divide of a value known to be below c (or 2c) a compare and subtract.
  ConstantDivisions makes `x / c` a multiply by a reciprocal and a shift, checking every x of the known range (up to
  [`IR_DIVISION_RANGE`] values) so the reciprocal is exact; on the W65C816 only where the target's [`CIRDivisionCosts`]
  say the multiply costs fewer cycles than its divide routine ([`CIRDivisionPasses::CheapestDivision`]); `x / c` and
  `x % c` of one x are priced together.  `x / 255` of an x of at most 65279 has a third way, cheaper than both,
  `(x + (x >> 8) + 1) >> 8` in 16 bits ([`CIRDivisionPasses::IsAddShiftDivision`], every x checked); only where a target
  prices it.  With a profile, a hot byte divide is marked `hot` ([`IRF_Hot`]) and the W65C816 back end reads a table
  instead.  ShareDivisions gives `x / d` and `x % d` one divide where the target's divide leaves the remainder.  The
  quotient of a division by a constant stays `add q, 0`, not `copy`: a back end gives a copy a place of its own, which
  no pass removes.
- **What the division costs bought.**  Full range `i16` reciprocals were slower than the runtime's 16 bit divide, so the
  cost rule decides each one.  Measured on the W65C816 (2026-11-30), a build with no cost rule has every suite bigger
  (9,807 to 28,201 bytes) and TestSupportLib65 about 92 million cycles slower (0.1%), preferring speed or size;
  TestStandardLib65 is 18,086 cycles faster.
- **`x / 255`.**  Above 65279 the sum `x + (x >> 8) + 1` needs a seventeenth bit, and at 65535 the result is wrong.  No
  other divisor was found worth a form of its own.  Only the W65C816 prices it, so the 65C64's code is the same.  With
  it TestSupportLib65 on the W65C816 is 477 bytes smaller and 7,790,731 cycles faster (four units changed); the other
  suites are the same.
- **Addresses (W65C816).**  BiasSignedIndices turns `p + sext(x)` of an `i16` x into `(p - 32768) + zext(x ^ 32768)`, so
  the back end can put the index in Y; MergeAddressPhis turns a phi of one base plus different indices into the base
  plus a phi of the indices.  These came from CNumber's digit indices, which are [`int16`] (2026-10-30): the compiler
  was fixed for what followed, not the source ([`CIRCounterPasses::ExtendedCounter`], BiasSignedIndices and
  MergeAddressPhis), and TestNumber on the W65C816 went from 100.5G to 52.35G cycles over that day's work.
- **Idioms.**  A loop of the right shape is a library call; the loops of the library's own functions, and known
  counts of 16 bytes or fewer ([`IR_IDIOM_MIN_BYTES`]), stay loops.  The idioms are a table ([`EIRIdiom`]) with a
  32 bit count form for a target whose [`size_t`] is 16 bits.

## Tail calls

A call that is the last thing its function does needn't come back to it.  [`CIRTailCalls`] says which calls those
are, for the optimiser and both back ends:

- **The shape.**  The call's result is returned as it is (or the function returns nothing), by its own block or
  through a block of no instructions that returns it, perhaps as a phi's argument; with exceptions the call may be
  tested (`thrown`, then a `brif` whose throwing way goes to a block that only throws).  The callee is named, not
  variadic, and with exceptions a function of the unit: a jump to it returns its carry as the caller's, which only
  a function compiled here is known to leave clear when nothing was thrown.
- **The frame.**  [`CIRTailCalls::FrameEscapes`]: when an address in the function's frame (a slot or an argaddr,
  through adds and copies) is used as anything but the address a load or store uses, a callee could reach the
  frame, which a tail call takes away first.  Then no call of the function is one.
- **A call of itself** becomes a loop in the IR (EliminateTailRecursion, [Optimiser](../optimiser.md)).  The
  function gets a new first block that jumps to the old one, whose phis are the parameters.  It runs in the rounds,
  so a call that inlining or folding leaves last is taken too.
- **A call of another function** stays a call in the IR, and becomes a jump as the back end writes it: the
  back end notes each call in tail position that pushes nothing ([`CIRBackend::NoteTailCall`]); its last pass over
  the code makes such a call the function's exit followed by a jump to the callee, when the code after the call is
  only that exit ([`CIR65Backend::RunTailCalls`], [`CIRW65C816Backend::TailCalls`], see each back end's page).  A
  call that pushed arguments isn't one: the caller removes them after it returns.
- **No IR mark.**  The call has no `tail` flag, as an instruction's flags have no bit to spare; the question is cheap to
  ask again, so the back ends ask the analysis.
- **A call stack** in a Release build skips the frame a tail call took away: the function the jump went to returns
  to its caller.  The stack walkers read a `jmp` or `jml` out of a function as the end of its exit, as a `ret` or
  `rtl` ([`CAsm65C64StackWalker`], [`CAsmW65C816StackWalker`]).
- **What it bought** (2026-12-05, the Lib65 suites, Release, before and after in folders of one path length): the
  65C64's programs 0.195% fewer cycles (112.0M of 57.3G) and 0.114% bigger (each tail call has its own copy of the
  epilogue, where calls shared the return); the W65C816's 0.005% fewer cycles (7.3M of 161.1G) and 0.005% smaller.
  Profiled runs found 6.9% to 10% of the calls the 65C64's programs ran went through a tail jump, and at most 0.1% to
  0.7% of the W65C816's.  The tail recursion made into loops is little of the calls run: its gain is the stack, a
  function calling itself last needing no more of it however deep.
- **The W65C816's are off** by default ([`CCPPCompileOptions::mbW65C816TailCalls`]): for so few calls they cost a frame
  in a Release call stack and the function's aligned frame.  Tail recursion is still a loop on both processors, and the
  65C64's tail calls stay on.  `TEST_PROJECT65_W65C816_TAIL_CALLS` turns the W65C816's on, to measure.
- **Off** with [`CCPPCompileOptions::mbTailCalls`] (`TEST_PROJECT65_NO_TAIL_CALLS`, to compare), and always in code
  for a debugger, which would lose the calls' frames.

## Inlining

[`CIRInliner`] replaces a call by a copy of the callee's blocks: the call's block is split, the arguments become
the parameters, returns jump to the rest and the result is a phi there.  It decides by instruction
count, with limits the target sets ([`CCPPTarget::GetInlineLimits`], [`SIRInlineLimits`]).
[Inlining](../optimiser.md#inlining) has the limits and every rule; these are the reasons for them.

The 65C64's limits were measured on TestBaseLib65 with units inlining each other's functions (2026-11-13): 16.8% fewer
cycles for 18.0% more code.  Limits of 16 instructions, 32 in a loop, 64 for a hot call and 24 calls gave 14.7% for
8.2%, and the W65C816's limits 19.1% for 42.9%; past these each percent of size bought less than a seventh of a percent
of cycles.

- A constant argument whose parameter the callee compares or branches on adds [`IR_INLINE_CONSTANT_BONUS`], as those
  comparisons fold.
- No function grows past [`IR_INLINE_MAX_CALLER`] instructions, as a W65C816 function must fit in a bank.
- A callee whose slots hold more than [`IR_INLINE_RECURSIVE_SLOTS`] bytes is not copied into a function that recurses
  ([`CIRInterprocedural::IsRecursive`]), as every level of the recursion would carry its buffer.
  [`CIndexTreeFile::DiagnosticEvictCallback`]'s 2 KB buffer in `RecurseKill` took the frame from 36 to 2,140 bytes a
  level, and overflowed TestNamedIndexes' stack as soon as the limits were raised by a fifth (2026-12-03).
- On the W65C816 a function that only passes a call on is a jump ([`CIRInliner::SetForwardersJump`]): inlining more than
  a callee of its own size into it would copy the layers' shared work into each.

**Indirect calls become direct.**  The front end describes each vtable it writes as known data
([`CCPP65IRFrontEnd::DescribeVtable`]) and writes implicit default constructors and destructors as IR, so a virtual
call on an object whose vtable store the optimiser sees loads a constant: the call is direct and may be inlined in
the next round.  Calls through function pointers held in objects stay indirect.

**Interprocedural passes** ([`CIRInterprocedural`]) run over the unit before inlining, when optimising and inlining
are on ([Whole-unit passes](../optimiser.md#whole-unit-passes) has what each does).  A copy for a constant argument is
made ahead rather than cloned on demand.  The marks of functions that write no memory and never throw are given
optimistically, and taken back until nothing changes ([`CIRInterprocedural::MarkOptimistically`]).

The passes reach the unit only through [`CIRUnitFunctions`], so they know nothing of C++ or the generated text.

A function whose IR stops verifying once inlined (a pass's mistake) keeps the code written for it before
([`CCPP65IRFrontEnd::InlineUnit`]).  That isn't safe if these passes changed what it calls
([`CIRInterprocedural::IsChanged`]): the code kept would call a static function's register entry that is no longer
written, or pass a parameter the callee no longer takes.  So such a function is refused instead, with the verifier's
reason ([`CCPP65IRFrontEnd::KeptCodeStale`]).  Before that check, a program whose static function lost its unread
parameters, and whose caller stopped verifying, failed to link (`#!case Diff08StaticCallBeforeLoop`).

**Across units** ([`CIRImports`]): each unit exports copies of its small functions (up to [`IR_IMPORT_INSTRUCTIONS`],
32) with external linkage that name nothing local to it, and other units inline them, mapping symbols by name.
Units compiled at once take turns in the order they would be compiled one after another, so the result doesn't
depend on threads: a unit may look before its turn, and in its turn checks that nothing it missed was exported
since ([`CIRImports::Missed`]); if something was, it is compiled again.  A unit that arrives early is parked rather
than holding a thread.  Both targets inline across units ([`CCPPTarget::InlinesAcrossUnits`]).

**Between builds** ([`CCPPStoredUnits`]): a build keeps, in a folder, each unit's object and a record of what
compiling it took from other units and gave them ([`SIRImportsTurn`]).  The next build uses them for the units that
would be compiled to the same code:

- **What must be the same.**  The unit is still preprocessed.  Its tokens, its options and the target must be the same
  as they were.  So must what it takes from the imports, which [`CIRInliner`] writes down as it looks
  ([`CIRImportsUse`]): each function it found, by a hash of its text; each name it looked for and didn't find; and what
  was known of each symbol that came with a function.  Nothing else of another unit reaches its code.
- **Who decides.**  The unit itself, in its turn ([`CIRImports::IsAsFound`]), when the imports are what they would be if
  every unit had been compiled.  It then exports what it did ([`CIRImports::Replay`]), and its object is the one read.
  Otherwise it is compiled.
- **A unit compiled twice** has a record for each time, and the object of the second.  If no function it waited for is
  exported any more, its second compile isn't wanted and it has no object of its first.  The recorded turns are then
  exported again into empty imports, and the unit is compiled in its own ([`CCPPUnitSchedule::CompileReplayed`]).
- **Keeping the processors busy.**  Units found out of date only in their turns would be compiled one after another.  So
  when a compiled unit gives something else than its record says, the units waiting that took it are compiled at once
  ([`CIRImports::ResumeChanged`]), and one that arrives later looks first ([`CIRImports::Arrive`]).  A function that
  isn't exported any more may yet be exported by another unit, so this is a guess: at worst a unit is compiled for
  nothing.
- **Marks learned late.**  A mark on a symbol can be learned from a unit's export after another has read the symbol.  A
  unit in its turn therefore compares the marks it read as well as the names it missed ([`CIRImports::Missed`]), and
  does its work again if there are more.  A complete build and one that reuses units then always agree.
- **When the folder is used at all.**  Its index is read only if it is whole and was made by the same compiler with the
  same profile.  The index has a hash of every object's file and the size and time of every listing, so what an
  interrupted build or anything else left there isn't used.  Only a build that succeeds writes it.
- **When an object is written.**  As soon as its unit is compiled ([`CCPPUnitSchedule::PutObject`]), so that it needn't
  stay in memory: the linker reads what it needs of it from the file
  ([Objects in files](assembler.md#objects-in-files)).  The file takes the place of the last build's, so a build that
  fails can leave units to be compiled again that could have been used, unless their library's folder has them.  A
  unit that may yet be compiled a second time doesn't write its first object over the last build's second, which it
  may still use.

**Between programs** ([`CCPPLibraryUnits`]): a library's units are kept in a folder beside the library too, so the first
build of a program takes them from another program's.

- **Where a unit is looked for.**  First in what the program's own last build kept, then beside its library
  ([`CCPPUnitSchedule::NextStoredCompile`]).  The test is the same for both: compiled in this program, it would give the
  same code.  So a library function still inlines a function of the program's, and a unit that did is compiled again for
  a program whose function is another.
- **Units compiled differently.**  A library compiled with other options or defines is other code.  Each set of them has
  a folder of its own ([`CCPPUnitSchedule::LibraryKey`]).  In one set, the last build to compile a unit replaces it.
- **Several builds at once.**  No index is shared.  Each unit has an object, a listing and a record with the hashes of
  both, the record written last.  Files two builds wrote over each other don't have those hashes, and the unit is
  compiled.
- **What isn't kept there.**  The units of a program built with a profile aren't, as the profile is that program's.  Nor
  is a unit that writes its listing over another's ([Source lines and listings](#source-lines-and-listings)).  A build
  by another compiler empties the folder first.

A function's nowrites mark goes with its copy to other units.  That breaks the rule that no suite gets worse, and is
kept as the loss is only the 65C64's: TestBaseLib65 there is 156 cycles slower and 142 bytes bigger, as a load kept
across a call there is a frame slot, dearer than the reload it saves.  The rest are the same or better; TestSupportLib65
on the W65C816 55,463 cycles faster and 4,249 bytes smaller.  Export leaves out a unit's local symbols: a static
function's symbol is its plain name, so its marks would have reached another unit's external function of that name.

## Source lines and listings

Every instruction and jump carries `uiSource`: the C++ token it was written for plus one, 0 for none.  The front end
sets [`CIRModule::muiSource`] for each statement (restoring it after a nested one), and the function's first token
before its body; it is 0 while the optimiser and inliner run, so most instructions they add have none.  The
exception is [`CIRPasses::InsertInstruction`], which gives a new instruction the source of the one it goes before:
that keeps a profile's line counts meaning the same in the next build.  Inlined instructions carry an inline
location instead ([`IR_INLINE_LOCATION`] set: an index into the function's [`SIRInlineLocation`]s, the inline and
the callee's source), so a debugger and the profile can tell the call from the callee.

What a pass hoists out of a loop is marked with the loop's own source line (its `for` or `while`), as other compilers'
debug information does, so a breakpoint on a line inside the loop stops only in the loop.  This matters in Debug builds
too, as they keep the optimiser.

The back ends write a marker line ([`IR_SOURCE_MARKER`], `;@` then the location) where the source changes, only when the
unit is listed or has a line table ([`CIRBackend::SetSourceMarkers`]).  Their text passes keep the markers as fields of
the code's lines ([`CIRLineMarkers`]): a line taken out gives its markers to the next, so they can't end up on the wrong
line.  [`CCPP65IRFrontEnd::SourceComments`] then makes each change of line a comment with the file, line and text (a
listing), a `.line` directive (the line table), or nothing.  A macro's tokens count as where the outermost macro was
used.  The listing's code is the code without a listing, byte for byte, which is how a change meant to leave the code
the same is proved.  [`CIRPrinter::SetSources`] shows the same lines in IR dumps.

A unit's listing is in a folder with its library's name, at the unit's path in the library
([`CCPPBuild::GetListingPath`]): `StandardLib/Maps.lst`, or `Shared/Sub/Maps.lst` for `Sub/Maps.cpp`.  So units of one
name in two libraries, or in two folders of one, don't share a file.  Units that differ only in their extensions, `X.c`
beside `X.cpp`, still do, and the last compiled has it.  A build that uses units kept before deletes the listings in the
folder that are none of its units' ([`CCPPUnitSchedule::DeleteOtherListings`]), and no other file.

To get one: [`CCPP65Builder::SetListingDirectory`] (a `.lst` per unit with code), `hcp65build -listings`, or
`TEST_PROJECT65_LISTINGS=dir` for the Lib65 suites; see [Listings, Profiling and Testing](../testing.md).

## Profile-guided optimisation

The profile ([`CAsmProfile`]) is taken outside the program: [`CAsm65ProfiledCore::Run`] runs a linked program on an
emulated processor and counts each function's calls and each source line's entries and cycles through the line table
([`CAsmLineTable`]; the `.line` directives).  Nothing is added to the program, so a profiled build is the build.  The
profile is for speed, on the W65C816 only; the filing system's code is what it was developed with.

Each function is fingerprinted: a hash of its IR as written, before optimising ([`CCPP65IRFrontEnd::Fingerprint`]),
written with the compile time as `.fingerprint`.  The profile keeps them, and [`CCPP65IRFrontEnd::CallCount`] only
believes a caller's line counts when the caller's fingerprint is the same; otherwise it uses the line's count over
all functions.  A call the profiled build had inlined left its line no code, so its count is the most entries of
any of the callee's entry block's lines in the caller ([`CCPP65IRFrontEnd::InlinedEntries`]); with that and
[`CIRPasses::InsertInstruction`]'s source, a build from a profile of a profiled build keeps its decisions
(TestNumber on the W65C816 over three generations: 59.00, 59.30 and 58.93G cycles, 2026-10-30).

What uses it, on the W65C816 only ([`CCPPTarget::UsesProfile`]; `TEST_PROJECT65_FRAME_PROFILE` in the suites).  The
figures are of different dates and programs, so compare only the two in one sentence:

- The inliner ([`CIRInliner::SetProfile`]): hottest calls first, and a hot call (its count times
  [`IR_INLINE_HOT_SAVING`], 30 cycles, at least 1/[`IR_INLINE_HOT_SHARE`], 1/2000, of the run) may inline up to the hot
  limit.  TestFatBench on the W65C816 went from 490.0M to 484.4M cycles (-1.15%, 2026-10-30).  Since by-value struct
  callees can be inlined (2026-12-04): TestFatBench on the W65C816 264,421,995 cycles without a profile and 264,121,776
  with one (-0.11%); TestNumber 11,043,630,960 and 10,667,877,997 (-3.4%).  A "very hot" tier above the hot one was
  tried and taken out: it was worse or made no difference (2026-10-30).
- ConstantDivisions' byte divide tables ([`CIRPasses::IsHot`]).  TestNumber on the W65C816 68.04G without a
  profile, 58.72G with (2026-10-30, with the other CNumber work).  A table holds q and r in one word, read once for
  each divide or remainder.  CNumber has since become packed BCD, added a word at a time by [`BCDAdd`] and
  [`BCDSubtract`] (the W65C816's are the runtime's, in decimal mode), so PrivateSubtract has no loop of its own and
  CNumber divides no byte: neither TestNumber's nor TestFatBench's build from a profile has a byte divide table.
- The W65C816 back end's page aligned frames: see [W65C816 back end](w65c816.md).

Not built, by measurement:

- Pointer aliasing from a profile, which would only ever be by guarded versioning, never assumed: every pointer
  parameter taken as restrict saved at most about 0.2% of the W65C816 suites' cycles (2026-10-31, an upper bound).
- Per-call costs, caller to callee edges, argument values and branch outcomes from a profile, for inlining and layout: a
  search for speed (2026-12-04) found inline limits doubled bought 0.94% for 5% more bytes, and no code generator change
  more than about 1%.
- Profile-guided passes on the 65C64, which isn't a real processor.

Interrupts aren't modelled in the profile, and real hardware can't be profiled.

## Not done

Nothing of the optimiser.

Of tail calls: a call that pushes arguments is never a tail call, and won't be.  The callee's arguments would have to be
written over the function's own.
