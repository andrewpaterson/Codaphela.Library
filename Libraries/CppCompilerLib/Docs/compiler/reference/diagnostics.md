# Diagnostics

The compiler says two kinds of thing about a program: errors and warnings.  An error refuses the
program; a warning only points at code that is likely to be wrong.  The pages of this
[reference](index.md) say which programs are refused; the words of the compiler's messages are
quoted as examples, and may change.

## Errors and warnings

<!-- tests TestCppParserErrors TestCppParserDeclarationErrors TestCppParserUnsupported -->

An error is something wrong with the program that stops it being built.  A unit with an error
gives no object, the build fails, and nothing is linked: `hcp65build` exits with 1 (see
[Building Programs](../building.md)).  Each part of the compiler can give one: the preprocessor
(`#error`, a header that isn't found), the parser (`Expected ';'.`), the checks of what the program
means (a name that isn't declared, a type that doesn't fit), the code generator (C++ it can't write
yet), and the linker (a function used and defined nowhere).

A warning is said and the build goes on: the program built is the same as without it.  No option
makes a warning an error, and none stops a build.

A unit's errors are all said, not only the first.  Compiling goes on after one, so a unit with three
mistakes in three functions gives three errors, each where its mistake is.  The parser goes on after
a statement or declaration it can't read, keeping the bad one as its tokens; what follows is still
read, declared and checked (`#!case TestCppParserErrors`).  An error is said once for its place
(`#!case TestCppParserDeclarationErrors`), though the code it is in is looked at more than once.  A
statement the parser couldn't read can give a second error where the function is written, naming it
as C++ the compiler doesn't support (below): the first error is the one to mend.

A warning is said at most once for a token: an expression looked at twice (as an argument, and again
for the overload chosen) is warned of once (`#!case TestCPP816Warnings`), and a token with one
warning gets no other.

## Form of a message

<!-- tests TestCPP65GeneratorErrors TestCPP65IRLineErrors -->

Each error is a line:

```text
File (line, column): message [token]
```

`File` is the name of the file the error is in, without its directory: the unit's own, or a header's
(`WrongOverride.h (16, 6): ...`).  Lines and columns count from 1.  The place is the first token of
what is wrong, and `[token]` is that token as it is written (`#!case TestCPP65GeneratorErrors`):

```text
Generated.cpp (1, 27): The operands must be integers [f]
Generated.cpp (1, 16): break outside a loop or switch [break]
Generated.cpp (1, 32): No function matches the arguments (): it takes (int) [f]
```

The form is the same for every part of the compiler.  Most of the parser's messages end with a
full stop (`Parsed.cpp (1, 11): Expected ';'. [2]`); the rest mostly don't.  The preprocessor's
have no token:

```text
Test.cpp (1, 7): #error stop here
Test.cpp (1, 10): Could not include file "NoSuch.h"
```

`#line` changes the file and line an error is given at, as it changes `__FILE__` and `__LINE__`:
after `#line 50 "Mine.cpp"`, an error on the next line is at `Mine.cpp (50, ...)`, from the parser
and from the checks alike (`#!case TestCPP65IRLineErrors`).

A token a macro made is placed where its characters are written, which is usually the macro's
`#define`.  Where the outermost macro was used is added after the message, in brackets:

```text
Test.cpp (1, 11): The name has not been declared (in M at Test.cpp (2, 21)) [giNotDeclared]
```

for `#define M giNotDeclared` on line 1 and `return M;` on line 2.  An error the compiler can't
place (one about code it made itself, such as a static local's destruction) is the message alone.

A warning has the same form, with `Warning: ` before its message:

```text
Test.cpp (2, 22): Warning: The variable is deprecated: gone soon [g]
```

for `[[deprecated("gone soon")]] int g = 1;` on line 1 and `int H(void) { return g; }` on line 2.

`#warning`'s text is a warning as it is written (`Test.cpp (3, 1): #warning ...`).  The linker's
messages, and what `hcp65build` adds itself, start with `error: ` or `warning: ` and name a label,
not a place (`error: _Missing is used by Test.cpp but no unit defines it: the program stops if it
gets there.`).

`hcp65build` writes each unit's warnings, then its errors, under the unit's name; the IDE shows
the same lines in its Build tab and lists them, by file, in its Problems window (see
[Building and Running](../../ide/building.md)).

## Which programs are refused

A program that C++14 makes ill-formed, where its rules require a diagnostic, is refused; the
exceptions known are listed below.  The language pages give each rule, with the cases that
show the program refused (a case whose result is REFUSED).  They fall into these classes:

- **A token or a directive is wrong**: a literal no type holds
  (`#!case LexIntegerLiteralTooLargeRefused`), a macro defined again differently
  (`#!case CppMacroRedefinedDifferentlyRefused`), an `#if` with no `#endif`
  (`#!case CppConditionalUnterminatedRefused`), `#error`.  See
  [Lexical Conventions and the Preprocessor](lexical.md).
- **It can't be read as C++**: `int x = 1 2;`, a compound literal
  (`#!case TestCppParserUnsupported`).  See [Declarations](declarations.md),
  [Statements](statements.md) and [Expressions](expressions.md).
- **A name isn't found, or is found twice**: `sizeof` of an undeclared name
  (`#!case ExprSizeofUndeclaredRefused`), a type two bases each have
  (`#!case DerivedLookupAmbiguousTypeRefused`), a dependent base's member named alone
  (`#!case TempResDependentBaseNotFoundRefused`).  See [Basic Concepts](basic.md),
  [Derived Classes](derived.md) and
  [Template Instantiation](templates-instantiation.md#name-resolution).
- **Something is defined twice in a unit**: a function (`#!case BasicFunctionDefinedTwiceRefused`),
  a class (`#!case BasicClassDefinedTwiceRefused`).  See [Basic Concepts](basic.md).
- **A value doesn't convert to the type wanted**: `const` lost
  (`#!case ConvQualificationDropConstRefused`), a narrowing in braces
  (`#!case DclListNarrowingDoubleRefused`).  See [Standard Conversions](conversions.md) and
  [Declarators](declarators.md).
- **An operator is given operands it doesn't take**: two pointers added
  (`#!case AdditiveTwoPointersRefused`), `delete` of what isn't a pointer
  (`#!case DeleteNotPointerRefused`).  See [Expressions](expressions.md), [Operators](operators.md)
  and [Casts, typeid, new and delete](casts-and-memory.md).
- **A constant is needed and the value isn't one**: a shift too far
  (`#!case ConstantShiftTooFarRefused`), a `volatile` read (`#!case ConstantVolatileRefused`).  See
  [Constant Expressions](constants.md).
- **A statement breaks its rules**: two equal `case` values
  (`#!case StmtSwitchDuplicateCaseRefused`), a jump past an initialisation
  (`#!case StmtSwitchJumpPastInitRefused`), a missing return value
  (`#!case StmtReturnNoValueRefused`).  See [Statements](statements.md).
- **A declaration breaks its rules**: two storage classes (`#!case DclTwoStorageClassesRefused`), a
  named bit-field of width 0 (`#!case ClassBitFieldZeroNamedRefused`).  See
  [Declarations](declarations.md), [Declarators](declarators.md) and [Classes](classes.md).
- **A class, its members or their access break their rules**: a private member used
  (`#!case AccessPrivateStaticRefused`), a destructor with a parameter
  (`#!case SpecialDestructorParameterRefused`), an `override` that overrides nothing
  (`#!case ClassOverrideUnusedRefused`).  See [Classes](classes.md), [Derived Classes](derived.md),
  [Member Access Control](access.md) and [Special Member Functions](special.md).
- **No function, or more than one, is best for a call**: two conversions of one rank
  (`#!case OverRankConversionsAmbiguousRefused`).  See [Overloading](overloading.md).
- **A template's arguments or its use are wrong**: packs of different lengths
  (`#!case TempVariadicLengthMismatchRefused`), two templates neither more specialised than the
  other (`#!case TempFunctionOrderingAmbiguousRefused`).  See [Templates](templates.md).
- **A handler or a jump breaks the rules of exceptions**: a handler of an abstract class
  (`#!case CatchAbstractRefused`), a `goto` into a `try` (`#!case GotoIntoTryRefused`).  See
  [Exception Handling](exceptions.md).
- **What the language needs of the library isn't declared**: `typeid` before `<typeinfo>`
  (`#!case TypeidWithoutHeaderRefused`).  See [Language Support Library](library.md).
- **A function is used and defined nowhere**: refused when the program is linked, unless the build
  stubs it ([below](#functions-defined-nowhere)).

### Where a program is refused

What a declaration alone shows to be wrong is refused wherever it is written.  A class defined in
the unit's own file is laid out and checked where it is defined, whether or not anything uses it
(`#!case ClassOverrideUnusedRefused`), and so are the functions defined there that nothing calls.  A
class in a header is checked by the first unit that needs it whole (one that makes an object of it,
calls a member or defines one), and its error is given in the header, at the place it is wrong; a
unit that only names the class doesn't check it (`#!case TestCPP65DeclarationsHeaderClass`).  So a
header's mistake is found by the units that use what it is in, not by every unit that includes the
header.

A template's member function that is never used isn't instantiated, so what would be wrong in it for
the arguments given isn't an error (`#!case TempInstUncalledMemberNotChecked`).  An error in a
template that no template argument could mend is refused though the template is never instantiated
(`#!case TempResNonDependentErrorRefused`): C++14 makes such a template ill-formed with no
diagnostic required, and the compiler gives one.

### Refused where C++14 doesn't require it

These programs are refused though C++14 doesn't require a diagnostic, or doesn't make them
ill-formed:

- A template with an error no argument could mend, above.
- A constant expression that takes more than the compiler will work out: more than 1,048,576
  full-expressions evaluated, or `constexpr` calls more than 512 deep.  The error says which
  (`It takes too long to work out, in Count(int)`,
  `Its calls go too deep to be worked out, in deep(int), called from itself 511 times`)
  (`#!case TestCPP65GeneratorErrors`).  The limits are [options](options.md#constant-expressions).
- What only one processor can do.  `__builtin_bcd_add` and `__builtin_bcd_subtract` are the
  W65C816's decimal mode, and are errors on the 65C64 (`#!case TestCPP65GeneratorErrors`,
  [Extensions](extensions.md)).
- What the build's [options](options.md) leave out: `throw` and `try` in a program built without
  exceptions (`#!case TestCPP65GeneratorErrors`), floating point in a build with none
  (`#!case TestCPP816NoFloats`).
- `__builtin_alloca`, on both processors: a frame's size is fixed when the function is compiled
  (`#!case TestCPP65GeneratorErrors`).

### Accepted though C++14 refuses it

- A string literal converted to a `char*`.  C++14 has no such conversion; the compiler makes it,
  and warns only when asked ([below](#string-literals-as-char-pointers)).
- Reading a union's member that isn't the one last given a value, in a constant expression, where
  every byte read was written by the member that was given a value.  The read is refused only where
  it reaches bytes never written.  So (`#!case ConstantInactiveUnionMemberRefused`), an `int` and a
  `long`, is refused on the W65C816, where they differ, and accepted on the 65C64, where both are 32
  bits.
- `unsigned int(3)`, and C's conversions of `void*` and of numbers to enums, in a build whose
  options ask for them (`MultiWordCasts` and `CConversions`, see [Extensions](extensions.md)).
  Without the options they are refused, as C++14 has it.
- An enumerator whose value isn't a constant, in an enumeration none of whose enumerators is used:
  `int g; enum { E = g };`, `enum { E = 1 / 0 };` and `enum { E = 1 << 40 };` are accepted when
  nothing names `E`, on both processors.  An enumerator is worked out when it is first used, and
  one that never is isn't checked; C++14 requires each enumerator's value to be a constant
  ([dcl.enum] p5).  [Constant Expressions](constants.md#where-a-constant-is-needed) has the detail.

## Ill-formed or not supported

<!-- tests TestCPP65GeneratorSemanticErrors TestCPP65IRUnsupportedReason -->

A program is refused for one of three reasons, and its errors say which:

- **It is ill-formed**: it breaks a rule of C++, and the error says which rule, in the compiler's
  words (`The variable is captured twice`, `A bit-field can't be static`).
- **It is refused as not supported**: it may be good C++, but it uses something the compiler can't
  do yet.  The message says so, with "not supported by the compiler yet" or "doesn't support yet" in
  it (`This virtual function's declaration is not supported by the compiler yet`)
  (`#!case TestCPP65GeneratorSemanticErrors`).  The program isn't known to be wrong: built by
  another C++14 compiler it may be right.
- **It doesn't fit the processor**: it is good C++, but past a limit of the target's, and the error
  names the limit (`The frame is too big for the W65C816's stack`,
  [Calling Conventions](calling.md#w65c816s-frames)) (`#!case TestCPPDclLargestArray`).

The code generator writes a function's body last, once everything in it is known to be good C++.
When it meets something it can't write it refuses the whole function, at its definition, naming the
processor and the place in the compiler's sources that stopped it, a file and a line, which moves as
the sources change (`#!case TestCPP65IRUnsupportedReason`).  At `Test.cpp (2, 1)`, the function's
first token `[int]`:

```text
This function uses C++ the W65C816 compiler doesn't support yet (CPP65IRFrontEndStatements.cpp line 1222)
```

That one is a range-based `for` over a class whose `begin` returns a reference to a pointer, which
C++14 allows.  Where the generator knows what is wrong, the reason follows the place after a
colon, and the program is ill-formed: `... doesn't support yet (CPP65IRFrontEnd.cpp line 944): A
bit-field has no address: it can't be pointed to or bound to a reference that isn't const`.

An ill-formed program can give both kinds: an error that says what is wrong, then one that says what
of it the compiler couldn't go on with (`A variable template is named with its template arguments`,
then `Only variables are supported by the compiler here yet`)
(`#!case TestCPP65GeneratorSemanticErrors`).  The first error is the one that says why.

The compiler's own tests hold it to this: a case that must be refused passes only when the first
error says what is wrong.  One refused only as not supported counts as not done.  What isn't
supported yet is listed in [Supported C++](../language.md#what-isnt-supported-yet).

## Warnings

<!-- tests TestCPPDiagnosticsPragmas -->

Every warning, what it is given for, and what turns it on or off.  The ones with no option are
always on.  No `#pragma` turns a warning on or off: `#pragma warning(...)` and `#pragma GCC
diagnostic` are ignored, without a warning, as other pragmas the compiler doesn't know are
([Lexical Conventions and the Preprocessor](lexical.md)).  `#!case TestCPPDiagnosticsPragmas` has
both, and a pragma no compiler knows, before a deprecated function whose use is still warned of.

| Warning | Its message starts | Default | Switch |
|---|---|---|---|
| [Constants](#constants-that-dont-fit) | `Integer overflow`, `Integer conversion overflow` | On | None |
| [Widened arithmetic](#widened-arithmetic-and-shifts) | `Integer arithmetic widened` | On | None |
| [Shifts](#widened-arithmetic-and-shifts) | `Shift count` | On | None |
| [Comparisons](#comparisons) | `Comparison is always true` (or `false`) | On | None |
| [Comparisons](#comparisons), optimised | `In this function, once the values are followed` | On | `Unoptimised` |
| [Narrowing](#narrowing) | `Integer conversion narrows` | Off | `WarnNarrowing` |
| [Loop counters](#loop-counters) | `Loop counter narrower than its bound` | On | None |
| [Missing override](#missing-override) | `The function overrides a virtual function` | On | `WarnMissingOverride` |
| [Deprecated names](#deprecated-names) | `The function is deprecated` (or variable ...) | On | None |
| [String literals](#string-literals-as-char-pointers) | `A string literal is const` | Off | `WarnStringToPointer` |
| [A template's name](#a-templates-instance-that-has-a-name) | `... has the name ...` | On | None |
| `#warning` | `#warning` | On | None |
| [Missing functions](#functions-defined-nowhere) | `... is used by ... but no unit defines it` | Off | `StubMissing` |

`WarnMissingOverride`, `WarnStringToPointer`, `WarnNarrowing` and `StubMissing` are settings of a
project's `HCP65Compile`, or options of `hcp65build` (`-no-override-warning`,
`-warn-string-to-pointer`, `-warn-narrowing`, `-stub-missing`).  The first three are each
project's own: a library can turn a warning on or off for its own code alone.  See [Compile
Options](options.md#warnings).

The integer warnings are for code written for a 32 bit `int` that a 16 bit one makes wrong without
a word: on the W65C816 `int` is 16 bits ([Basic Concepts](basic.md)).  They look at the types'
widths, so the 65C64 gives them too where its types differ in width, but less often.

### Constants that don't fit

<!-- tests TestCPP816Warnings -->

A constant expression whose value doesn't fit its type is warned of: `12000 * 6`, `30000 + 30000`
and `1 << 15` are `int`s too big for 16 bits on the W65C816, and `40000u * 2` an `unsigned int`.
None of them is on the 65C64, where `int` is 32 bits (`#!case TestCPP816Warnings`).  What the code
asks for isn't: `(long)12000 * 6`, `12000L * 6`, and `(int)70000L`, a cast that says the value is
cut on purpose.  An unsigned subtraction or negation is taken as meant to wrap, `0u - 1`, where an
unsigned sum, product or shift that loses bits is taken as a mistake.

A constant an implicit conversion cuts short is warned of, as an argument, an initialiser, an
assignment, a `return` and a global's initialiser: `int i = 70000;` and `G(89037124)` with an `int`
parameter on the W65C816, `char F() { return 300; }` on both.  A constant that fits the type's width
as signed or as unsigned is a bit pattern and isn't: `-1` to an `unsigned`, `0xFFFF` to a 16 bit
`int`, `255` or `-128` to a `char`, `0xFFFFFFFF` to an `unsigned long`.  An enumerator's value is
the enum's own type, which is as wide as its values need, so `TRI_ERROR = 0xffffffff` and its uses
aren't warned of.

### A template's instance that has a name

<!-- tests TestCPPDiagnosticsSystemHeaderNames -->

A class whose only base is a template's instance, and which has nothing but constructors of its own,
is that instance's name (`class CTank : public CTankTemplate<CGauge>`).  The instance written out
after the class, outside a template and outside a system header, is warned of at each place it is
written: `CTankTemplate<CGauge> has the name CTank: use the name, which is a type of its own`.
Written before the class, in a template, or for a class that adds a member or has another base, it
isn't.  A system header is one found in a system include directory:
`#!case TestCPPDiagnosticsSystemHeaderNames` includes one header with the class and a function that
writes the instance, from a system directory (one warning, the unit's own) and from a plain one
(two).

### Widened arithmetic and shifts

<!-- tests TestCPP816SizeLsizeBugs -->

A multiply or a left shift done in a type narrower than the type its result is then converted to is
warned of: the result may have wrapped before it was widened (`#!case TestCPP816SizeLsizeBugs`).
`long long gl = ui * 0x39e7;` with a 16 bit `ui` multiplies in 16 bits.  So does
`(long long)(ui * 0x39e7)`: a cast of the result doesn't make the multiply wider.  Converting an
operand first, `(long long)ui * 0x39e7`, does the arithmetic in the wider type and isn't warned of.
The warning looks through brackets, and through `+`, `-`, `|`, `^` and `&` done in the same type, to
the multiply or shift.  It isn't given for a constant (the constant warnings above are) or for `+`
alone.

A shift by a constant count not less than the width of the value shifted (after promotion) is
warned of: its result is undefined.  On the W65C816 an `unsigned char` promoted to a 16 bit `int`
and shifted by 16 or 24 is that, and so is `255 << 24`.  `(unsigned long)b << 16`, and a count
that isn't constant, aren't.

The same test shows two errors that are said as what they are, not as C++ the compiler doesn't
support: a pointer to a 16 bit value passed for a pointer to a 32 bit one (`No function matches
the arguments (unsigned short*): it takes (unsigned long*)`), and a call that an overload taking
`unsigned short` and one taking `unsigned long` match equally (`The call is ambiguous`).

### Comparisons

<!-- tests TestCPP816RangeWarnings -->

A comparison of an integer with a constant outside the range of the other side's type is always true
or always false, and is warned of (`#!case TestCPP816RangeWarnings`): a 16 bit `unsigned` compared
with `0xFFFFFFFFUL`, an `int` with `40000L`, an `unsigned char` with `256`, the constant on either
side.  The constant is converted first: `u == -1` with a 16 bit `unsigned u` compares with `0xFFFF`
and isn't warned of on the W65C816, but with an `unsigned short` on the 65C64 (where `-1` stays an
`int`) it is.

So is a `<=` or `>=` whose constant is the largest or smallest value of the other side's type:
`c >= -128` for a `signed char`, and `i <= 32767` for a 16 bit `int`, which makes
`for (i = -32768; i <= 32767; i++)` go round for ever.  `u >= 0` for an unsigned value and
`i < 32767` aren't.

The optimiser finds more once it follows the values: a 32 bit variable given a 16 bit function's
result and compared with `0xFFFFFFFFUL` can't be equal to it.  That is warned of at the function's
definition,
`In this function, once the values are followed: Comparison is always true: a 16 bit value, zero extended, is compared with 4294967295`
(`#!case TestCPP816SizeLsizeBugs`), unless the function has a warning of a comparison already.  A
project built `Unoptimised` doesn't get it, on purpose: the warning is the optimiser's, and such a
build has no optimiser, so the same source warns in one build and not in the other.

### Narrowing

`Integer conversion narrows` is the warning for a value that isn't constant converted implicitly
to a narrower integer type: a `long` stored in, passed as or returned as an `int` on the W65C816.
It is off, as code written for a 32 bit `int` has many that are right, and a project's
`WarnNarrowing` setting turns it on for its own code ([`CCPPCompileOptions::mbWarnNarrowing`]).  A
cast, a widening, a change of sign alone and a constant (which has its own warning) aren't warned
of.

### Checks of constants nested deep

<!-- tests TestCPP816NestedConstantChecks -->

A conversion's check and a comparison's work out whether their operand is a constant by writing it
as code and running it ([`CCPPConstants`]), and writing it makes the checks of what the operand
holds again.  Each check is made once while the outermost one lasts ([`CCPPWarnings::BeginCheck`]),
so `constexpr` calls on comparisons with a variable nested 16 deep compile in a moment, and a
warning deepest in is still given once (`#!case TestCPP816NestedConstantChecks`).

### Loop counters

<!-- tests TestCPP816LoopCounterWarnings -->

A `for` loop whose counter (a variable or member its third part steps with `++`, `--` or `+=`,
through commas) is compared in its condition with a wider value that isn't constant is warned of
(`#!case TestCPP816LoopCounterWarnings`): the counter wraps before it can pass a bound that doesn't
fit it, so a 16 bit `i` against a 32 bit count goes round for ever once the count passes
65535.  The comparison may be on either side, and inside `&&`.  A bound of the same width, a wider
counter, a constant bound, a bound converted to the counter's width, and a compared variable the
loop doesn't step aren't warned of.  On the 65C64 a 32 bit counter against a `long long` bound is.

### Missing override

<!-- tests TestCPP816OverrideWarnings -->

A function that overrides a base class's virtual function and isn't declared `override` or `final`
is warned of, as G++'s `-Wsuggest-override` warns (`#!case TestCPP816OverrideWarnings`).  A
destructor isn't, nor a function that hides one that isn't virtual, nor one that only overloads the
virtual one.  The override is found through any base, the second too, and a class template's
override is warned of once, not once for each instance.  The warning is on; a project's
`WarnMissingOverride` `false` (or `hcp65build -no-override-warning`) turns it off for that project's
code.  `override` and `final` that are wrong are errors, not warnings
([Derived Classes](derived.md)).

### Deprecated names

<!-- tests TestCPP816DeprecatedWarnings -->

Each use of what `[[deprecated]]` marks, outside its own declaration, is warned of, with what the
attribute says after a colon: `The function is deprecated: use G`
(`#!case TestCPP816DeprecatedWarnings`, [dcl.attr.deprecated] p1).  A function marked where it is
declared and defined later is warned of at each call; so are a member function's calls and each
instance of a marked function template.  The warning names what was marked: a function, a variable,
a member (a static member too), a class, an enumeration, an enumerator or a type (a `typedef`).  It
is always on.

### String literals as char pointers

<!-- tests TestCPP816StringLiteralWarnings -->

A string literal is an array of `const char`, and C++14 has no conversion of it to `char*`.  The
compiler still makes the conversion, as much code written before C++11 needs it, and says nothing
unless asked: `WarnStringToPointer` `true` (or `hcp65build -warn-string-to-pointer`) warns of each
one, a variable's initialiser, an argument and an assignment alike, with
`A string literal is const: this conversion to a pointer its characters can be written through is not C++14's`
(`#!case TestCPP816StringLiteralWarnings`).  A literal that stays `const`, and an array of
characters initialised from one, aren't warned of.

### Functions defined nowhere

A function a program calls and no unit defines is an error when the program is linked, naming its
label.  With `StubMissing` the build goes on: the label is given a stub that stops the processor
(`stp`), each one is a warning, and the program stops if it gets there
(`#!case TestCPP816SizeLsizeBugs`).  A program driving the compiler through [`CCPP65Builder`] has
stubs unless it asks otherwise ([Compile Options](options.md#missing-functions)).

### In the IDE and the Analyse command

<!-- tests TestCPP816CheckedWarnings -->

The IDE checks a file as you type, and the Analyse command runs the same check, the semantic pass.
It gives the integer warnings (constants that don't fit, widened arithmetic and shifts, comparisons
and loop counters) as a build does, once each (`#!case TestCPP816CheckedWarnings`):

- an argument's, an assignment's, a shift's and a cast's come from the type checker
  ([`CCPP65TypeChecker`]), which a build runs too;
- an initialiser's, a return's and a loop's come from the check's walk of the function
  ([`CCPPCheck::WarnInitialiser`]), where a build's IR front end gives them.

It gives them only for a 65 target ([`CCPPWarnings::IsChecked`]): the host's `int` is 32
bits, and its code is checked as G++ would.  The comparison warning that starts
`In this function, once the values are followed` needs the optimiser's value ranges, so only a build
gives it.
