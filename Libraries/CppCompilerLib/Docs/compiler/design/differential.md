# Differential Testing

Random programs from [Csmith](https://github.com/csmith-project/csmith), and from a generator of our own for the
C++ Csmith doesn't write, are built and run natively by gcc and by this compiler on the W65C816 and the 65C64, and
what each prints is compared.  Each program prints a checksum of all
its variables at the end, so a different checksum is wrong code somewhere in it.  A valid program refused, a crash, a
hang or a store where there is no memory is a finding too.

The conformance cases check a rule at a time, and the [65 suites](test-suites.md) run real code nobody wrote for the
compiler.  Neither throws thousands of odd but valid expressions at the optimiser and the W65C816 back end, where
widths, promotions, register arguments, spills and 64 bit soft arithmetic meet.  Random programs are good at that.

The plan, with every question asked and its answer, is [`CppCompilerLib/DifferentialTestingPlan.txt`]; it is still
open (findings 24 and 25, below, and the nights of our generator).  Each finding, with its programs, cause, fix and checks, is in
[`CppCompilerLib/DifferentialFindings.txt`], which stays the full record while the plan is open: this page is a
summary of both.  The tools are in `HCP65/Tests/TestCppCompiler65Lib/Differential`, whose `README.md` says how to
run them.

## A night's run

A night's run (`night.py`) is started by hand once a day's work is committed.  It builds TestCppCompiler65Lib from a
snapshot of what is committed, so other sessions' unfinished work isn't tested, then:

| Step | Tool | Does |
|---|---|---|
| Generate | `difftest.py` | Csmith writes a program from the next seed, as C and as C++ (`--lang-cpp --cpp11`), in two option sets; then our generator, `cppgen.py`, writes C++ (below). |
| Filter | `difftest.py` | Only programs that gcc or g++ `-pedantic-errors` accepts, and that run natively in 0.1 s, are kept: Csmith's output is mostly not valid as the standards have it, though gcc takes it by default. |
| Run | `difftest.py` | The program is built by gcc `-m32` and by this compiler for each processor, and run natively and on the simulators for up to 20 million steps.  A program that agrees everywhere is deleted at once; its seed makes it again. |
| EMI | `emi.py` | Variants of the night's programs that agreed, with lines their run never reached replaced, must print the same checksum (below). |
| Triage | `triage.py` | Each failure is put in one of four piles (below). |
| Reduce | `reduce.py` | The first failure of each new fault is shrunk by cvise while it still fails the same way. |
| Report | `night.py` | Programs run, failures by pile, the new faults with their reduced programs, fixed findings failing again, and the disk used. |

It runs 12 jobs, half the machine's cores, at normal priority: 4 hours of Csmith's programs, 4 of our generator's,
2 of EMI, then triage and up to 2 hours of reducing.  It won't start with less than 50 GB free.  The snapshot and its build are deleted
at the end; only the failures are kept, in `~/CodaphelaDiff/runs`.

| Run | Commit | Programs | Valid, and agreed everywhere | Failures |
|---|---|---|---|---|
| 2026-12-08, the trial | fae11200b | 11,518 | 1,771 | 5 refusals on both processors: findings 4 and 5 |
| 2026-12-09 | 0329ff71b | 350,484 | 55,094 | 4 faults of the compiler's: findings 6 to 9 |
| 2026-12-10 | ef55be7f1 | 298,061 | 46,758 | None of the compiler's: its 3 W65C816 differences and 4 hangs not explained that night were the width's, found by questions 19 to 21's checks |
| 2026-12-11, with EMI | 2e5aa09a9 | 202,828, and 17,199 EMI variants | 32,046, and every variant | None of the compiler's: 41 W65C816 differences and 1 hang were the width's; 7 programs too big and 2 that run past 20 million steps |
| 2026-12-12, with our generator | c4bf19172 | 199,678, 34,525 of them our generator's, and 18,090 EMI variants | 60,258, and 17,849 variants | One of Csmith's programs, on the 65C64: finding 21; 324 of our generator's in 43 new groups, 100 of the 122 kept with a conversion function to a class: findings 18 to 20 so far |

## Why the W65C816 prints other checksums

The W65C816's `int` is 16 bits; gcc's and the 65C64's are 32.  The integer promotions depend on the width of `int`,
so fixed width types aren't enough: `(uint16_t)0xFFFF + 1` is 65536 where `int` is 32 bits and 0 where it is 16, and
`0xFFFF` is an `int` on one and an `unsigned int` on the other.  A correct W65C816 prints another checksum for many
of Csmith's programs.  The 65C64 has gcc `-m32`'s widths for every integer type, so gcc `-m32` is its reference.

A W65C816 difference is first checked against two programs that also have a 16 bit `int`: the program built by
avr-gcc and run on simavr, and the program built natively with a `<limits.h>` of 16 bit `int` limits
(`int16_limits.h`), which makes Csmith's safe arithmetic take the branches the W65C816 takes.  If either prints the
W65C816's checksum, the width explains the difference.  A W65C816 hang is the width's when the 16 bit limits build
doesn't finish in 10 s either.  Many of Csmith's programs need more than the AVR's 16 KB of RAM, so the AVR can't
always say.

## Our generator

Csmith writes C, and its C++ is C: no classes, overloads or templates.  `cppgen.py` writes C++14 from a seed:
classes with constructors and destructors, single, multiple and virtual inheritance, virtual calls, overloads, user
conversions (converting constructors and conversion functions, to a number or to a class by reference or by value),
references, default arguments, enums and operators; class and function templates, partial ordering,
forwarding and variadic templates, member pointers, lambdas, range-based `for`, `new` and `delete`, and `constexpr`
checked by `static_assert`; and exceptions thrown through frames that destroy their objects.  Each seed chooses its
features at random (swarm testing), so a fault that needs one feature and not another is met too.  C's behaviour,
the promotions at a 16 bit `int` above all, stays Csmith's to test.

Its programs are written so that one checksum is right on every target, so gcc `-m32` is the reference for both
processors and no AVR is needed:

- every operation is on [`uint32_t`] or [`uint64_t`], its operands cast first, so the width of `int` never shows;
- no two operands of one operator or call have side effects, so the order of evaluation never shows;
- copy and move constructors log nothing, and an object that may be a copy elided adds its destructor's value to a
  sum whose order doesn't count, so copy elision never shows;
- each overloaded call's argument matches one candidate exactly, or by a derived-to-base or user conversion no
  promotion takes part in, as the generator's own model of overload resolution decides.

Nothing like Csmith's safe arithmetic keeps its programs defined, so each is also built with UBSan, ASan and
`-fno-elide-constructors` and must run clean and print the same checksum; one that doesn't is the generator's fault.
Triage and the reducer take clang++ as a second reference.  A failure is traced first (`trace.py`): every `Mix` the
program makes is printed, with its line, natively and on the target, and the first that differs names the
statement at fault in a minute, where cvise takes an hour.  The night traces each of these failures that differs,
and groups them by where they first differ: the two functions run when a call chose another overload, else the
statement, its numbers and its names' numbers left out.  44 programs of one trial night fell into nine such groups,
33 of them finding 10's.

## The four piles

| Pile | Whose | How it is told |
|---|---|---|
| a | The program's: undefined or implementation-defined behaviour Csmith let through | The host compilers or the sanitizers disagree, or the program depends on the width of `int` or on signed narrowing. |
| b | gcc's | gcc `-O0` and `-O2`, or gcc and clang, disagree on a defined program. |
| c | Nobody's: the program doesn't fit | It needs more memory, stack or code than a processor has: more than a W65C816 bank of code in one function, or code and data past the 448 KB below Libc65's heap.  The W65C816's maths tables, 256 KB, aren't counted: the runner loads them outside the program, as the HCP65's kernal does (`Libc65/MathTbls/MathTablesLoaded.asm`). |
| d | This compiler's | None of the above.  Triage then rebuilds the program with passes switched off (the optimiser, inlining, tail calls, stack arguments) to say which part of the compiler it is in. |

A failure like one already recorded as a finding (the same processor, outcome, pile and first error, or the same
switches curing it) is counted against that finding, not reduced or reported as new; a refusal can also be matched
by a pattern of its first error (`patterns.txt`, written by `findings.py mark -pattern`).  Only an open finding
counts so, or a fixed one for a build without its fix: wrong code's signature is little more than "differs" (but
for our generator's programs, signed by their trace), so a failure like a fixed finding's, on a build with the fix,
is reported as failing again or new, and reduced.

## EMI

EMI, equivalence modulo inputs (Le, Afshari and Su, PLDI 2014), needs no second compiler: it tests the optimiser on
programs of one meaning, where gcc can't help.  A Csmith program has no input, so code its run never reached can be
changed freely: every variant made so must print the program's checksum.

Each program of the night that agreed on both processors, and has 200 lines or more, is made again from its seed,
built natively by gcc with `--coverage` at `-O0` and run; gcov says which lines never ran.  The coverage is gcc's,
not ours: an optimised build's line table has no lines for code it folded away, so a line that ran could look
unreached.  A variant replaces some of those lines' statements by an empty one, `;`: expression statements, `break`,
`continue`, `goto` and `return`, never a declaration, a label or the head of an `if`, a loop or a `switch`, so the
program keeps its shape.  Each variant has its own chance of taking a line, from 0.1 to 0.9, and is made from a
generator seeded with its name, so it can be made again.  A variant is used only if gcc `-pedantic-errors` accepts it
and it prints the program's checksum natively; then it is built and run on both processors, and one that doesn't
agree is a failure like any other, triaged and reduced.

Shorter programs are left out because every line of them runs: the median program that agrees is about 120 lines,
and of one night's 46,758, 1,749 had 200 lines or more.  In ten of those, 25% to 63% of the lines with code never
ran, and in five, a fifth to a third of those could be replaced.  A trial on that night's programs made 1,989 variants of 1,679 programs in 15 minutes, a median 4.3 s each
to build and run on both processors; all were valid and all agreed.  Every program gets a first variant, then a
second, and so on to 50, until the 2 hours have gone.

A W65C816 run can take another path where `int` is 16 bits, through lines gcc's run didn't; a variant's difference
is then the width's, and the AVR check puts it in pile a.

## Reducing

cvise shrinks a program only while it stays valid and fails the same way.  Reducers make undefined behaviour from
defined programs (reading an uninitialised variable is the usual one), so for wrong code each smaller program must:

- be built by gcc `-m32` at `-O0` and `-O2` and by clang `-m32`, with no warning of the kinds that hide undefined
  behaviour, and print one checksum;
- run clean, to that checksum, under UBSan and ASan;
- on the W65C816, print the same checksum natively with a 16 bit [`INT_MAX`], and, while it fits the AVR, not print
  the W65C816's checksum there.  The 16 bit [`INT_MAX`] build changes only the limits, not C's promotions, and without
  the AVR a reduction drifts to a plain difference of the width, an unsigned 16 bit value compared with a signed one: both of
  the night of 2026-12-10's did.  The AVR's output comes from a file of its own, `avr_stdout.h`, as cvise strips the
  program's, and the AVR's build is at `-Os`, as at `-O0` a program of a few hundred lines overflows its stack;
- still print another checksum on the processor that failed.

A refusal keeps the same first error, and gcc or g++ `-pedantic-errors` must still accept the program.  A slow
compile (over 60 s) needs only that, and that the compile is still slow: whether the program runs, or keeps its
`main`, doesn't matter.  Its tries stop the runner after 90 s instead of the 600 s a night's process has, as a slow
compile can't be reduced at 600 s a try.  Reduction stops after an hour.  Finding 1's program, 1,837 lines with
Csmith's runtime put in, came down to 3 in 291 s; finding 5's, 2,202 lines, to 14; the rest is done by hand.

## Findings

<!-- tests Diff01* Diff02* Diff03* Diff05* Diff06* Diff07* Diff08* Diff09* Diff10* Diff11* Diff12* Diff13* Diff14* Diff15* Diff16* Diff17* Diff18* Diff19* Diff20* Diff21* Diff22* Diff23* Diff25* Diff26* Diff27* Diff28* Diff29* Diff30* Diff31* Diff32* Diff33* Diff34* Diff35* Diff36* Diff37* Diff38* Diff39* Diff40* Diff41* Diff42* Diff43* Diff44* -->

Each fixed finding becomes a conformance case in `Conformance/Clauses/Differential.txt`, its own group, run on both
processors and checked with g++ like every other case.  Its `main` returns a small value folded from the checksum,
the same on both processors.  Nothing is fixed unasked: the list is shown worst first (crashes, wrong code, valid
code refused, hangs) and I pick.

| | Fault | Processors | Cause and fix | Fixed in | Described in | Cases |
|---|---|---|---|---|---|---|
| 1 | A global array of arrays of a class refused | Both | The global's initialiser took an element that is itself an array of a class as a scalar; the class's path is now chosen by the innermost element. | 958151a0b | [Aggregates](../reference/declarators.md#aggregates) | `#!case Diff01ArrayOfArraysOfClass`, `#!case Diff01ArrayOfArraysConstructed`, `#!case Diff01LocalArrayOfArraysOfClass` |
| 2 | A bit-field wider than a 16 bit `int` refused, often for the wrong reason | W65C816 | It failed the class's layout; now one error in C, and in C++ the field holds its type's bits, the rest padding. | 519a7c498, 53cd4dba8 | [Bit-fields](../reference/data.md#bit-fields) | `#!case Diff02WideBitField` |
| 3 | A large object's copy refused: about 6 bytes of code for each byte copied | W65C816 | A copy was written out a word at a time; past 64 bytes it is now a call of a reentrant runtime loop. | b9f07864f, HCP65 0eac1a1 | [Extensions](../reference/extensions.md) | `#!case Diff03ObjectCopies`, `#!case Diff03LargeObjectCopies`, `#!case Diff03ConstantObjectCopy` |
| 4 | C's `void*` passed for a pointer parameter refused | Both | Overload resolution ranked C's conversions as C++'s; in a C source they are now conversions. | 3f7d37d8b | [C sources](../reference/extensions.md#c-sources) | None: C only (`#!case TestCPP816CConversions`) |
| 5 | `(l = x != 0) \|\| l` refused | Both | The optimiser widened a phi that a narrowed comparison still read. | 0e71c5691 | [Optimiser](../optimiser.md) | `#!case Diff05AssignedComparison` |
| 6 | A value compared with a constant of 2<sup>48</sup> or more gave the wrong answer | W65C816 | The peephole dropped a `cmp 0` whose carry was read past an `eor` and a `bpl`; it now follows the carry down every way on. | HCP65 4875b38 | [Peephole Passes](../peephole.md) | `#!case Diff06CompareWithWideConstant` |
| 7 | `while (n ^= 3)` refused | Both | Jump threading went round a loop's test whose phi takes the test's own value back. | f6b4c8b10 | [Optimiser](../optimiser.md) | `#!case Diff07ToggledLoop` |
| 8 | A static function's caller didn't link | Both | Finding 7's fault, after inlining: the caller kept code written before its callee lost its register entry.  Such a function is now refused, not kept. | f6b4c8b10, c6ffeae38 | [IR and Optimiser](ir.md#inlining) | `#!case Diff08StaticCallBeforeLoop` |
| 9 | A shift by a negative constant, in code that never runs, refused by the assembler | 65C64 | The amount was written as it was; one past 64 is now written as 64, which leaves 0 as an amount in a register does. | HCP65 00574a9 | [65C64 Back End](65c64.md#how-a-function-is-written) | `#!case Diff09NegativeShift` |
| 10 | `f<unsigned>(x)` called a function `f(unsigned)` that isn't a template, declared before the template | Both | [`CCPPBinder`]'s path for a name first declared as a function didn't look at the call's template arguments; with them it now chooses among the templates only. | 2a4457ef0 | [Function templates among the candidates](../reference/overloading.md#function-templates-among-the-candidates) | `#!case Diff10ExplicitTemplateArguments` |
| 11 | A derived class's `operator bool` or `operator int` didn't hide its base's: the base's was called | Both | The conversion function of the best rank was taken from the class or any base; [`CCPPOverloads::IsConversionHidden`] now leaves out a base's that a nearer class's to the same type hides. | 2a4457ef0 | [Conversion functions](../reference/special.md#conversion-functions) | `#!case Diff11ConversionHidden` |
| 12 | `f(B())`, `B` derived from `A`, called `f(A&)` over `f(const A&)` | Both | A temporary binds to `T&` as MSVC lets it, but [`CCPPOverloads::CompareParameters`] saw one only of the parameter's own class; it now asks of the argument's, and puts `T&&` first for an rvalue. | 2a4457ef0 | [Ranking within a rank](../reference/overloading.md#ranking-within-a-rank) | `#!case Diff12DerivedTemporaryToConst` |
| 13 | A conversion function to `int` refused as overriding a virtual `operator bool` | Both | Every conversion function has one name; [`CCPPFunction::Overrides`] now needs their types to be the same too. | 2a4457ef0 | [Virtual functions](../reference/derived.md#virtual-functions) | `#!case Diff13ConversionOverrides` |
| 14 | `B(o)` refused in `C`'s copy constructor, when `B` has a virtual base and an implicit copy constructor | Both | Such a base was made only by a constructor it declares; [`CCPP65IRFrontEnd::CopyBase`] now copies it as its implicit copy constructor's base version would. | 2a4457ef0 | [Making, copying and destroying virtual bases](../reference/derived.md#making-copying-and-destroying-virtual-bases) | `#!case Diff14CopyBaseWithVirtualBases` |
| 15 | `ov(5u)` with `ov(K&)` and `ov(const K&)`, `K` converting from `unsigned`, chose `ov(K&)` and was refused | Both | [`CCPPOverloads::CompareParameters`] saw no temporary in `5u`; [`CCPPOverloads::IsConvertedTemporary`] now says a reference binds to one a converting constructor or a conversion function by value makes. | 2839d5b69 | [Ranking within a rank](../reference/overloading.md#ranking-within-a-rank) | `#!case Diff15ConvertedTemporaryToConst` |
| 16 | What a conversion function returns bound to `K&&` the wrong way round: an `operator K()` result refused, an `operator K&()` one taken, and a `K` copied from what `operator K&()` returns refused | Both | Its value category wasn't looked at; now a `K&` returned is an lvalue, binding to `K&` and `const K&`, and a `K` or `K&&` an rvalue, binding to `K&&` and `const K&` ([`CCPPOverloads::ResultBinds`]); a reference binds to what a returned reference refers to ([`CCPPBinder::ConvertsToReferred`]), and an object made from it is copied or moved by its constructor. | 23ed29858 | [Ranking within a rank](../reference/overloading.md#ranking-within-a-rank) | `#!case Diff16ConversionResultCategory` |
| 17 | `K3 o = k`, `k` converting by `operator K4()` to a `K4` derived from `K3`, wrote past `o` | Both | [`CCPP65IRFrontEnd::ConvertToObject`] had the conversion function make the `K4` in `o`'s place, the size of a `K3`; it now makes it in a temporary of its own class and moves its `K3` part to `o`, as [dcl.init] 17.6.3 has it. | 675ab7d71 | [Conversion functions](../reference/special.md#conversion-functions) | `#!case Diff17ConvertedToBaseObject` |
| 18 | With exceptions on, the compiler crashed copying a class whose base has a virtual base and a member to destroy, beside a base whose copy constructor may throw | Both | The cleanup destroying the base already copied looked for its VTT entries in the class whose constructor was being written, which `main` hasn't; [`CCPP65IRFrontEnd::CopyParts`] now gives each part the entries its copy was given. | b4fd40213 | [Making, copying and destroying virtual bases](../reference/derived.md#making-copying-and-destroying-virtual-bases) | `#!case Diff18CopyPartsDestroyedWithVTT` |
| 19 | `const K0& r = o`, `o` converting by `operator K1()` to a `K1` derived from `K0`, wrote past the temporary | Both | The temporary was made as a `K0`; [`CCPP65IRFrontEnd::ValueTemporary`] now makes it a `K1`, and the reference binds to its `K0` part ([dcl.init.ref] 5.2.1.2). | 675ab7d71 | [Conversion functions](../reference/special.md#conversion-functions) | `#!case Diff19ConvertedToBaseReference` |
| 20 | `K1::operator=(o)`, `K1`'s copy assignment the implicit one, called a base's `operator=`, or was refused if there was none | Both | A qualified name was looked up on into the bases, past the implicit one that hides theirs; [`CCPPBinder::QualifiedImplicitAssignment`] now binds it to the compiler's, which assigns the object's `K1` part. | 06f5e0b21 | [Assignment](../reference/special.md#assignment) | `#!case Diff20QualifiedImplicitAssignment` |
| 21 | On the 65C64, `(g_13 >= (g_27 = g_3)) + g_3`, two [`int8_t`] and an [`int32_t`], took -1 >= 0 as true | 65C64 | A narrow compare of two registers narrowed X and Y whichever they were; with one operand in B, B stayed 32 bits wide holding the `i8` zero extended, and `cmp B, Y` works at B's width.  [`CIR65Selector::NarrowableRegister`] now has the compare narrow the two it uses. | HCP65 20888c47 | [The 65C64 back end](65c64.md) | `#!case Diff21NarrowCompareInB` `#!case Diff21NarrowCompareInB16` |
| 22 | `(K4)o`, `static_cast<K4>(o)`, `K4(o)` and `K4 k(o)` refused, where `o`'s class has `operator K4()` | Both | Direct-initialisation looked at `K4`'s declared constructors only; [`CCPPBinder::DirectConversionToClass`] now takes the copy or move constructor with the conversion's result, made in place as `K4 k = o` makes it. | 924de1773 | [Conversion functions](../reference/special.md#conversion-functions) | `#!case Diff22DirectFromConversion` |
| 23 | A class's implicit copy assignment didn't call its base's `operator=(K0)`, which takes the base by value, and was refused if `K0` declared a move constructor | Both | [`CCPPClass::GetCopier`] took only `K0&` and `const K0&` as a copy assignment, where [class.copy] 17 takes `K0` too; it does now, and [`CCPP65IRFrontEnd::AssignByValue`] calls one with a copy of the part made for it. | 636a09b5f | [Copying and moving](../reference/special.md#copying-and-moving) | `#!case Diff23AssignmentTakingObjectByValue` |
| 25 | A `const` object converted by a conversion function that isn't `const` (`K4 k = o`, `int i = o`, `if (o)`, an argument), and with both kinds the one that isn't `const` called | Both | The object, the function's `this`, wasn't looked at: [`CCPPOverloads::FindConversion`] now leaves out the functions that aren't `const` for a `const` object. | a2bfe11ed | [Conversion functions](../reference/special.md#conversion-functions) | `#!case Diff25ConstObjectConvertedByConstFunction` and six refused |
| 26 | The semantic pass (the IDE's check) refused `K4 k = o` by `o`'s `operator K4()`, and took `if (o)` for a class with no conversion to `bool` | Both | [`CCPPBinder::CopyInitialises`] looked only for a `K4` constructor taking `o`; [`CCPPCheck::CheckNode`] typed a statement's condition as a value.  The first now asks [`CCPPBinder::ConversionToClass`], the second [`CCPP65TypeChecker::Condition`]. | 1e03ca96b | [Front End Design](front-end.md) | `#!case Diff26CopyInitialisedByConversionFunction` `#!case Diff26ConditionWithoutConversionRefused` |
| 27 | `k = o`, `o` of a class whose `operator K4()` makes a `K4`, refused | Both | An assignment to a class with no `operator=` of its own took only an object of the class (or derived) or a value a constructor takes.  [`CCPPBinder::AssignedReference`] says which parameter of the compiler's `operator=` the object binds to (`const K4&` for an `operator K4&()`, copied from; else `K4&&`, moved from), checked and bound as an argument. | daaf1b988 | [Front End Design](front-end.md) | `#!case Diff27AssignedByConversionFunction` `#!case Diff27AssignedByExplicitConversionRefused` |
| 28 | A private or protected conversion function used implicitly from where it may not be named (`K4 k = o`, `k = o`, `if (o)`, `switch (o)`, an argument, a reference), by both and the semantic pass (found checking 27) | Both | Only a call by name asked a conversion function's access.  The choice's use asks it ([`CCPPBinder::CheckConversionAccess`]): [`CCPP65TypeChecker::ObjectCall`] and `CanBind`, [`CCPPBinder::ContextualType`], [`CCPP65IRFrontEnd::ConvertObject`]. | fe0672edf | [Front End Design](front-end.md) | `#!case Diff28ConversionFunctionAccessible` `#!case Diff28PrivateConversionInitialiserRefused` `#!case Diff28PrivateConversionArgumentRefused` `#!case Diff28PrivateConversionConditionRefused` `#!case Diff28PrivateConversionSwitchRefused` `#!case Diff28PrivateReferenceConversionRefused` `#!case Diff28ProtectedConversionRefused` |
| 29 | `noexcept(k = j)` true when `K4`'s own `operator=` (or a `= default` one) calls a part's that may throw (found checking 27) | Both | [`CCPPExceptions::MayThrow`] asked only a user `operator=`.  [`CCPPExceptions::ImplicitAssignmentMayThrow`] asks what the compiler's does: the parts' copy or move, the value's conversion, a temporary's constructor. | 13d8eb9b1 | [Front End Design](front-end.md) | `#!case Diff29ImplicitAssignmentMayThrow` |
| 30 | `k = n`, `n` a variable `K4(uint32_t)` takes, copied from the temporary `K4(n)` instead of moving (found checking 27) | Both | [`CCPP65IRFrontEnd::AssignedObject`] moved from the temporary only if `n` was an rvalue; a temporary is going whatever `n` is. | 1cf7318d9 | [Front End Design](front-end.md) | `#!case Diff30AssignedTemporaryMovedFrom` |
| 31 | `noexcept(f(p))` false when `p`'s conversion function is `noexcept`, and true for one that may throw (found checking 27) | Both | [`CCPPExceptions::ArgumentMayThrow`] asked the construction, not the conversion function copy initialisation chooses; it asks it now ([`CCPPBinder::ConversionToClass`]). | cf471bb8c | [Front End Design](front-end.md) | `#!case Diff31ArgumentConversionMayThrow` |
| 32 | `p = std::move(q)` moved from a class that declares a destructor, copy constructor or copy assignment, which has no move assignment; `noexcept` of it likewise (found checking 29) | Both | Nothing asked whether the class has a move assignment, and the class couldn't say for `= default` members.  [`CCPPClass::HasMoveAssignment`] says ([class.copy] 20); [`CCPP65IRFrontEnd::AssignParts`] and [`CCPPExceptions::ClassExceptions`] copy without one. | 71df0e076 | [Front End Design](front-end.md) | `#!case Diff32NoMoveAssignmentCopied` |
| 33 | `P p(std::move(q))` move constructed the parts of a class that declares a destructor, copy constructor or copy assignment, which has no move constructor; `noexcept` of it likewise (found checking 32) | Both | [`CCPP65IRFrontEnd::CopyParts`] moved whatever was an rvalue; [`CCPPClass::HasMoveConstructor`] says whether there is one ([class.copy] 9), and it and [`CCPPExceptions::ClassExceptions`] copy without one. | bdeca273b | [Front End Design](front-end.md) | `#!case Diff33NoMoveConstructorCopied` |
| 34 | `noexcept(K4(o))` true when `o`'s conversion function to `K4` may throw; so `K4{o}`, every cast to a class and every cast to a value by a conversion function (found checking 31) | Both | A construction asked only its constructor and a cast nothing.  [`CCPPExceptions::ConstructionMayThrow`] gives the constructor's parameters their arguments as a call does; [`CCPPExceptions::CastMayThrow`] asks a cast's construction or conversion function. | 7b183a0d6 | [Front End Design](front-end.md) | `#!case Diff34ConstructionConversionMayThrow` |
| 35 | `noexcept(o + 1)` true when `o`'s conversion function to `int` may throw; so for every built-in operator's object operand, `?:` and `[]` (found checking 34) | Both | A built-in operator was asked nothing.  [`CCPPExceptions::OperandMayThrow`], `ConditionMayThrow` and `ConditionalMayThrow` ask each object operand's conversion as the type checker makes it ([`CCPPBinder::ContextualType`]). | 5e386c092 | [Front End Design](front-end.md) | `#!case Diff35BuiltinOperandConversionMayThrow` |
| 36 | `static_cast<K4&>(r)` refused when `r`'s conversion function returns `K4&`, and `(K4&)r` read `r`'s own bytes as a `K4` (found checking 34) | Both | A cast to a reference was only its operand itself ([expr.static.cast] 2, 3), not `T& t(x)` (4).  [`CCPP65TypeChecker::InitialisesReference`] says when it is; [`CCPP65TypeChecker::ReferenceCast`] and [`CCPP65IRFrontEnd::ReferenceCastPlace`] make it so. | 2583294da | [Front End Design](front-end.md) | `#!case Diff36ReferenceCastInitialises` `#!case Diff36ReferenceCastTemporaryRefused` |
| 37 | `K4& k = v` taken when `v`'s conversion function returns a `K4`, and `K4&& j = r` when `r`'s returns a `K4&`, by both and the semantic pass (found checking 36) | Both | The conversion function was chosen without its result's value category, and a `T&&` got a temporary copied from an lvalue it returns (C++14's wording, not CWG 1604's).  [`CCPPOverloads::ResultBinds`] takes only an lvalue for a `T&` that isn't const; [`CCPP65TypeChecker::ConvertedLvalue`] refuses the `T&&`. | c7d54675b | [Front End Design](front-end.md) | `#!case Diff37ConversionBindsReference` `#!case Diff37LvalueReferenceToValueRefused` `#!case Diff37ScalarLvalueReferenceToValueRefused` `#!case Diff37RvalueReferenceToLvalueRefused` `#!case Diff37ScalarRvalueReferenceToLvalueRefused` `#!case Diff37RvalueReferenceArgumentToLvalueRefused` |
| 38 | `noexcept(a[1])` true when `a`'s `operator[]` may throw (found checking 35) | Both | A subscript that is an `operator[]`'s call was asked nothing; [`CCPPExceptions::MayThrow`] binds it and asks the function and its index. | c6dab412a | [Front End Design](front-end.md) | `#!case Diff38SubscriptOperatorMayThrow` |
| 39 | `noexcept(a + o)` true when `o`'s conversion to `operator+`'s parameter may throw; so `a == o` and a free `operator*` (found checking 38) | Both | An operator function was asked, not its operands.  [`CCPPExceptions::OperatorCallMayThrow`] asks them as a call's arguments; [`CCPPExceptions::ArgumentMayThrow`] asks the move for an rvalue passed by value. | 4c14f92b3 | [Front End Design](front-end.md) | `#!case Diff39OperatorArgumentMayThrow` |
| 40 | `f(C(1))` with `f(A)` and `f(const B&)`, `C` derived from `B` from `A`, refused as ambiguous (29 programs of the 2026-12-14 night) | Both | A class by value against a reference to one was never compared by base.  [`CCPPOverloads::CompareParameters`] prefers the nearer base's, as g++, clang++ and MSVC do. | d35068af1 | [Front End Design](front-end.md) | `#!case Diff40NearerBaseByValueOrReference` |
| 41 | `B x = R();`, `R` returning `B&` and `B`'s implicit copy constructor not trivial, refused | Both | The result was copied only by its bytes; a class that isn't trivially copyable now takes its copy or move constructor, as any object does. | 6093c186a | [Copying and moving](../reference/special.md#copying-and-moving) | `#!case Diff41CopyFromReturnedReference` |
| 42 | A conversion function to a class, of a base not at the object's start (or virtual), ran on the wrong object; so `object()` through one to a function pointer (eight groups of the night) | Both | The call was given the function's class as the object's.  [`CCPP65IRFrontEnd::ObjectClass`] gives the object's own, which `ThisObject` moves to the base. | de241269b | [Conversion functions](../reference/special.md#conversion-functions) | `#!case Diff42BaseConversionFunctionObject` |
| 43 | A class rvalue bound to `T&` (the MSVC allowance) chosen over `f(A)`, `f(const A&)` or a user-defined conversion beside it | Both | The allowance's binding ranked with C++'s conversions; [`CPPCR_RvalueToReference`], below ellipsis, makes it the last resort, as MSVC 14.29 has it. | a8bfa9f7f | [Overloading](../reference/overloading.md#where-the-compiler-differs) | `#!case Diff43RvalueToReferenceLast` `#!case TestCPPOverloadsRvalueToReference` |
| 44 | `constexpr` calls on comparisons with a variable, nested deep, took three times as long to compile for each level: two minutes 14 deep; the 2026-12-15 night's one fault, a program that didn't compile in 600 s | Both | A conversion's and a comparison's warning checks asked for their operand's value, which writing it as code checked again, each level's again.  [`CCPPWarnings::BeginCheck`] makes each check once while the outermost lasts. | 7fc219b37 | [Checks of constants nested deep](../reference/diagnostics.md#checks-of-constants-nested-deep) | `#!case Diff44NestedConstantChecks` `#!case TestCPP816NestedConstantChecks` |

Findings 10 to 14 came from our generator's first 360 programs: 56 of them differed on both processors alike, each
from one of the first four, and one was refused.  With their fixes seeds 1 to 600 found finding 15, and checking its
fix finding 16, which the generator has written since, through conversion functions returning a class.  Its first
600 programs with them found one more, and its first night (2026-12-12) three of the four groups it had time to
reduce, and one of Csmith's, and checking finding 17 one more.  The night of 2026-12-14, on 39's fix, found 40
to 43, and that of 2026-12-15, on theirs, 44.  17 to 23 and 25 to 44 are fixed (above), and 24 is kept as C++14
allows it (Decisions, below).  None is open.

Commits are CommonLibraries' unless marked HCP65.  Each fix was checked as every change to the compiler is: the
compiler's tests, the 65 suites and TestLibc65 on both processors, and the HCP65 programs built.  Finding 6's
fix keeps compares it dropped before, 0.02% to 0.06% of the W65C816's bytes in the 65 suites; with findings 7 and
9's fixes the 65C64's code there is the same to the byte.

## Decisions

- Csmith alone, not YARPGen or a generator of our own yet: 95% of its strictly valid programs build on the
  W65C816, and none depended on the width in the first 300 (2026-12-08).
- Both processors are tested; the 65C64's findings rank below the W65C816's, as a fault on both points at the
  front end or the IR (2026-12-08).
- C and C++, in two option sets: a, with integer size 2 so bit-fields fit 16 bits; b, no bit-fields and 64 bit
  arithmetic kept (2026-12-08).
- The AVR isn't run on every program: it found no width difference in 296.  It is used in triage, on a program
  whose checksum differs on the W65C816 only (2026-12-08).
- Csmith's runtime headers aren't in the repository: each run copies them from the installed `libcsmith-dev`.
  Only our `platform_generic.h` is, which prints the checksum the same way under gcc, avr-gcc and Libc65
  (2026-12-08).
- A run keeps the first program of each refusal's first error and counts the rest; every wrong code, crash, hang
  and bad store is kept, until its finding is fixed and has its case (2026-12-08).
- A night's run is started by hand when a day's work is committed, not by cron, which would test other sessions'
  half-done work (2026-12-08).
- One fault seen under several first errors is tied to its finding by a pattern, not by hand each time
  (2026-12-08).
- The fixed findings' cases go in a file and group of their own, `Differential.txt`, so where a case came from
  stays plain (2026-12-08).
- Triage checks a W65C816 difference natively with a 16 bit [`INT_MAX`] as well as on the AVR (2026-12-10).
- `DifferentialFindings.txt` stays the full record while the plan is open, with a summary here; once the plan is
  finished this page takes everything over (2026-12-11).
- The reducer runs the AVR in every test of a W65C816 difference (2026-12-11, question 19).
- A failure counts against a finding by its signature only if the finding is open or its build lacks the fix
  (2026-12-11, question 20).
- Triage tries a W65C816 hang with the 16 bit [`INT_MAX`] build, 10 s (2026-12-11, question 21).
- EMI's coverage is gcc's at `-O0`, not our line table (2026-12-11, question 22).
- EMI runs for 2 hours after the 7 of Csmith's programs, not in place of 2 of them (2026-12-11, question 23).
- A generator of our own for C++ only; C's behaviour stays Csmith's (2026-12-12, question 24).
- Exceptions are a feature of the generator's like the others, in about half its programs, the runner building
  those with exceptions (2026-12-12, question 25).
- The night gives Csmith 4 hours and our generator 4, an hour longer than before (2026-12-12, question 26).
- The generator was built in two parts, the object model first (2026-12-12, question 27).
- Its first findings, 10 to 14, were fixed before its first night, as about one of its programs in six met one
  (2026-12-12, question 28).
- The night traces our generator's failures that differ, and signs them by the trace (2026-12-12, question 29).
- The features' chances stay as they are until a week of nights has been looked at; a run keeps the first five of
  the generator's own faults (2026-12-12, questions 30 and 31).
- Finding 24 is kept, not fixed: `K4 c((K4)t)` and `f(static_cast<K4>(t))` move the cast's temporary where g++
  makes it in place, which C++14 allows ([class.copy] p31), as the compiler moves a temporary in `T x(T(args))`;
  [copy elision](../reference/special.md#copy-elision) has its row (2026-12-13).
- A compile over 60 s is a failure, "slow", even when the program agrees, and a slow compile is reduced and
  triaged 90 s a try.  Two nights' 117,706 compiles took 3.9 s or less but for finding 44's three, 106 to 367 s,
  which a night saw only past 600 s (2026-12-16, question 41).
- The W65C816's maths tables are loaded outside a differential program, as on the HCP65, by the runner alone; the
  suites' programs still link them in (2026-12-16, question 42).
- A reference is bound through a conversion function as CWG 1604 says, the defect report g++ applies to C++14:
  `K4&& j = r` by an `operator K4&()` is refused, where C++14's printed wording made a temporary copied from it
  (2026-12-13, chosen fixing finding 37, not asked).

## Not done

- No finding is open.  The 2026-12-14 night's 13 new groups are all traced: 42 is eight of them, 40, 41 and 43 one
  each, and one, a Csmith program too big for the AVR, reduced only to a difference of `int`'s width, which can't be
  told from a fault.  Nights keep unused globals (question 40), so a reduction no longer drifts to one the link
  drops.  The 2026-12-15 night's one fault of the compiler was 44, a compile that didn't end.
- A slow compile's reduction doesn't get far in its hour: on the build before 44's fix, g-cpp-98328 came down
  from 732 lines to 303, as each step kept waits the whole 90 s (question 43).  44's was finished by hand, with a
  30 s limit, to 27 lines.
- A function with more than a W65C816 bank of code (4 of Csmith's programs on 2026-12-15) is still only counted.
  The 172 refused that night as ending past the limit all fit and agree with the tables outside the program.
- A W65C816 difference in a program too big for the AVR, which the 16 bit [`INT_MAX`] build doesn't explain, can
  still be the width's: the reducer keeps the AVR check off until the program fits.
