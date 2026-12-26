# Names

How a C++ name becomes an assembly label: the label of every function, variable, vtable, type info
and thunk the compiler writes, and the labels it makes for itself.  Every unit that names the same
thing makes the same label for it, so units link, and hand written assembly can call C++ (or be
called by it) by writing the label down.  The labels are made by [`CCPPMangler`] and, for template
arguments, [`CCPPArgumentBinder::BindArguments`].

The scheme is the compiler's own.  Its type codes are the Itanium C++ ABI's (`i` for `int`, `PKc`
for `const char*`), but the rest is simpler and easier to read in a listing: parts are joined by
two underscores, `_Shape__Area`, and a function's parameters follow `__F`, `_Add__Fii`.  N4140
leaves names in the object code wholly to the implementation; what it asks is that names with
linkage are the same thing in every unit ([basic.link] p9) and that different entities stay apart.

Both processors make the same labels.  Where a label holds a number that is an offset in an
object (a thunk's adjustment, a construction vtable's place) the number is the processor's own, as
the layouts differ ([Data Layout](data.md)).  A function also has a second label on each
processor for its register arguments: its label and a suffix, `_Add__Fii.ab` on the 65C64 and
`_Add__Fii.ax` on the W65C816 ([Register entries](#register-entries)).

The labels below were read from the compiler's listings: each worked example is what the 65C64
and the W65C816 listings both hold for the program shown, unless it says otherwise.  A label can
also be read from inside a function: `__FUNCDNAME__` is its function's label as a string
([Extensions](extensions.md)).

## At a glance

| C++ | Label | Example |
|---|---|---|
| `main` | `_main` | `_main`, with or without parameters |
| A global variable | `_` and its name | `int gTable[4];` is `_gTable` |
| A function | `_`, its name, `__F` and its parameters' types | `int Add(int, int)` is `_Add__Fii` |
| A function without parameters | `_` and its name; at global scope `__Fv` too | `void Reset()` is `_Reset__Fv`; `N::Reset()` is `_N__Reset` |
| A member | `_`, the class, `__` and its name | `Shape::Area` is `_Shape__Area` |
| An overloaded member | the same, then `__F` and its parameters | `P::P(int)` is `_P__0__Fi` |
| A constructor | the class and `__0` | `_P__0` |
| A destructor | the class and `__1` | `_P__1` |
| A vtable | the class and `__2` | `_C__2` |
| A type info | the class and `__3` | `_C__3` |
| Something in a namespace | the namespace and `__` first | `N::F(int)` is `_N__F__Fi` |
| An `extern "C"` function or variable | `_` and its name | `extern "C" int Exported(int)` is `_Exported` |
| A template's instance | `__T` and its arguments after its name | `Add<int>` is `_Add__T_i__Fii` |
| The runtime's routines | `R_` or `R816_` and a name, no underscore first | `R_DynamicCast` |

The sections below give the whole grammar, a production at a time, each with a worked label.

## Characters and length

<!-- tests TestCPPNamesLength -->

A label is made of letters, digits, `_` and `.`, and the bytes of characters past ASCII; it never
starts with a digit.  The assembler takes any of those in a label, at any length: no label is cut
short and none is refused for its length ([Assembler](../assembler-w65c816.md)).  A function whose
name is 2004 characters long is compiled, assembled, linked and called on both processors
(`#!case TestCPPNamesLength`).  A long name
makes a long label: a function of a class template's instance taking two instances of it has
each instance's name written out in full in its parameters.

A C++ name is copied into its label as it is spelled, so its case is kept.  A name with
characters past ASCII has them in UTF-8, whether the source wrote them as UTF-8 or as universal
character names: `int café(int)` is `_café__Fi`, the same label as `int caf\u00e9(int)`
([lex.name] p1).

The parts of a label are joined by `__`, and the compiler's own parts (`__0`, `__F`, `__T`) start
with it.  C++ reserves names that hold `__` to the implementation ([global.names] p1), so a
program that keeps to that rule can't make a name that looks like one of these parts.  Some
labels can still meet: see [What keeps labels apart](#what-keeps-labels-apart).

## Grammar

The productions use `::=`, `|` for a choice, `[ ]` for something that may be left out, `{ }`
for something written any number of times, and quotes for the characters written as they are.
`identifier` is a C++ name as above, `number` a decimal number, and `length` the number of
characters of what follows it.

```text
label           ::= function | variable | static-local | class-part | type-info
                  | thunk | compiler-label

function        ::= "_" owner function-name [template-args] [overload] ["__B"]
owner           ::= scopes | class "__"
scopes          ::= { scope "__" }
scope           ::= identifier | "_Unnamed" number
function-name   ::= identifier | "0" | "1" | "op" operator | "opConvert_" type
                  | "opLiteral" identifier | "opDeleting"
overload        ::= ["__K"] ["__V"] ["__R" | "__O"] [parameters]
parameters      ::= "__F" type { type } ["z"] | "__Fz" | "__Fv"

class           ::= closure | "_Unnamed" number
                  | [class "__" | local-scope | scopes] identifier [template-args]
local-scope     ::= function "__" ["D" number "__"]
closure         ::= function "__L" number

variable        ::= "_" owner identifier [template-args]
static-local    ::= [function "__"] ("S" | "G") number "_" identifier
class-part      ::= "_" class "__" ("2" | "3" ["__Name"] | "4") | "_" class "__5_" number "_" class

type            ::= ["V"] ["K"] unqualified
unqualified     ::= builtin | "P" type | "R" type | "O" type | "A" number "_" type
                  | ["V"] ["K"] "F" type { type } ["z"] "E"
                  | "C" length class | "N" length enum | "M" "C" length class type
enum            ::= (class "__" | local-scope | scopes) (identifier | "_Unnamed_" identifier)

template-args   ::= "__T" template-arg { template-arg }
template-arg    ::= "_" type | "_L" value | "_J" { type } "E" | "_J" { "L" value "E" } "E"
                  | "_X" entity "E" | "_XA" variable "E" | "_XM" "C" length class identifier "E"
                  | "_XNE" | "_J" { packed-entity } "E" | "_Y" scopes identifier "E"
packed-entity   ::= "X" length entity "E" | "XA" length variable "E"
                  | "XM" "C" length class length identifier "E" | "XNE"
entity          ::= variable | function
value           ::= number | "n" number

type-info       ::= "_3" type | type-info "__Name"
thunk           ::= function "__t" number | function "__u" number | function "__CV" number
                  | thunk "__t" number | "__vcall_" number "_" number
```

`builtin` and `operator` are the codes in the tables under [Types](#types) and
[Operators](#operators); `compiler-label` is under
[Labels the compiler adds](#labels-the-compiler-adds).

## Functions

<!-- tests TestCPP65IRMangledNames DclLinkageCBesideCppOverload -->

A function's label is `_`, what it is in (its namespaces, or its class), its name, and then,
when the function can be overloaded in a way the name alone can't tell apart, its parameters:

| Production | C++ | Label |
|---|---|---|
| `"_" identifier "__Fv"` | `void Reset() {}` | `_Reset__Fv` |
| `... parameters` | `int Add(int a, int b)` | `_Add__Fii` |
| `... "z"` | `int F(int a, ...)` | `_F__Fiz` |
| `"__Fz"` | `void Any(...)` | `_Any__Fz` |
| `class "__" identifier` | `int Shape::Area()` | `_Shape__Area` |

When the parameters are written:

- **A function that isn't a member** has `__F` and its parameters' types, as units may declare
  different sets of overloads and each must still name it the same.  A function without
  parameters is just its name in a namespace, `_N__Reset`, as only one such function of a name
  can be in a scope; at global scope it is `__Fv` too, `_Reset__Fv`, so that it can't be a
  function with C linkage of the same name, `_Reset`, which C++14 lets it overload ([dcl.link]
  p6): `extern "C" int F(int)` and `int F()` are `_F` and `_F__Fv`
  (`#!case DclLinkageCBesideCppOverload`).  A C name has no `__`, so a label with one can't meet
  it.  `int F(int)` and `int F(int, ...)` are different overloads, `_F__Fi` and `_F__Fiz`
  (`#!case TestCPP65IRMangledNames`).
- **A member** has its parameters only when its class has another member function of the same
  name and kind that isn't a template: then `__F` and its parameters follow, after the
  qualifiers of `this` below.  A member that isn't overloaded is `_Shape__Area` whatever its
  parameters, so hand written assembly can call it by a label that doesn't change with its
  type.  Constructors are overloads of each other, as are conversion functions.
- **An instance of a function template** always has its parameters (and qualifiers), after its
  template arguments: `Add<long>` is `_Add__T_l__Fll`.  Two templates of a name can make
  instances with the same arguments, `Over<int>(int)` and `Over<int>(int*)`, which differ only
  in their parameters: `_Over__T_i__Fi` and `_Over__T_i__FPi`.
- **Not at all**, whatever the function: `main` (`_main`, also as `int main(int, char**)`),
  a function with C linkage ([extern "C"](#extern-c)), and the global `operator new`,
  `operator new[]`, `operator delete` and `operator delete[]` that take one parameter, which
  the generated code calls by name: `_opNew`, `_opNewArray`, `_opDelete`, `_opDeleteArray`.
  A placement `operator new(size_t, void*)` has its parameters, `_opNew__FjPv`.

A function's return type is never in its label: `int F(int)` and `long F(int)` can't both be
declared.  The one exception is a conversion function, whose name is the type it converts to.

The parameters are the types of the function's type, after [dcl.fct] p5 adjusts them: an
array parameter is a pointer, a function parameter a pointer to a function, and a `const` or
`volatile` on the parameter itself is dropped.  `int G(const int a, int b[], int c(int))` is
`_G__FiPiPFiiE`.

### Qualifiers of this

A member function's `this` qualifiers and ref-qualifier are written before its parameters, each
its own part, in this order, when its parameters would be written (an overloaded member or a
template's instance):

| Part | Means | C++ | Label |
|---|---|---|---|
| `__K` | `const` | `int P::Get() const` beside `int P::Get()` | `_P__Get__K` (and `_P__Get`) |
| `__V` | `volatile` | `int P::V() volatile` beside `int P::V() const volatile` | `_P__V__V`, `_P__V__K__V` |
| `__R` | `&` | `int P::R() &` | `_P__R__R` |
| `__O` | `&&` | `int P::R() &&` | `_P__R__O` |

A member that isn't overloaded has none of these: `int S::V() volatile` alone is `_S__V`.

## Types

<!-- tests TestCPPNamesTypeCodes -->

A type in a label (a parameter, a template argument, a type info's) is written by
[`CCPPMangler::AppendType`].  A `volatile` type starts with `V` and a `const` one with `K`, `V`
first when it is both; then the type.

### Fundamental types

| Type | Code | Example |
|---|---|---|
| `void` | `v` | `void (*)(...)` is `PFvzE` |
| `bool` | `b` | `int Fb(bool)` is `_Fb__Fb` |
| `char` | `c` | `_Fc__Fc` |
| `signed char` | `a` | `_Fa__Fa` |
| `unsigned char` | `h` | `_Fh__Fh` |
| `wchar_t` | `w` | `_Fw__Fw` |
| `char16_t` | `Ds` | `_Fs16__FDs` |
| `char32_t` | `Di` | `_Fs32__FDi` |
| `short` | `s` | `_Fs__Fs` |
| `unsigned short` | `t` | `_Ft__Ft` |
| `int` | `i` | `_Fi__Fi` |
| `unsigned int` | `j` | `_Fj__Fj` |
| `long` | `l` | `_Fl__Fl` |
| `unsigned long` | `m` | `_Fm__Fm` |
| `long long` | `x` | `_Fx__Fx` |
| `unsigned long long` | `y` | `_Fy__Fy` |
| `float` | `f` | `_Ff__Ff` |
| `double` | `d` | `_Fd__Fd` |
| `long double` | `e` | `_Fe__Fe` |
| `std::nullptr_t` | `Dn` | `int Fn(decltype(nullptr))` is `_Fn__FDn` |

Each type has its own code however wide it is on the processor, so the codes are the same on
both: `int` is `i` though it is 16 bits on the W65C816 and 32 on the 65C64, and `long double` is
`e` though it is a `double` in its bits ([Data Layout](data.md)).  `std::size_t` is
`unsigned int` on both processors, so it is `j`: `operator"" _len(const char*, size_t)` is
`_opLiteral_len__FPKcj` (`#!case TestCPPNamesTypeCodes`).

### Compound types

| Production | Type | Example |
|---|---|---|
| `"P" type` | pointer | `const char*` is `PKc`; `int Fp(const char*, volatile int*, const volatile int*, int* const)` is `_Fp__FPKcPViPVKiPi` |
| `"R" type` | lvalue reference | `int&` is `Ri`, `const int&` is `RKi` |
| `"O" type` | rvalue reference | `int&&` is `Oi`; `int Fr(int&, const int&, int&&)` is `_Fr__FRiRKiOi` |
| `"A" number "_" type` | array of number | `int (*)[4]` is `PA4_i`; `int (*)[2][3]` is `PA2_A3_i` |
| `"F" type {type} ["z"] "E"` | function: its return type, then its parameters | `int (*)(int, char)` is `PFiicE`; `int (&)(long, ...)` is `RFilzE` |
| `"KF"`, `"VF"`, `"VKF"` | a member function's type with `const`, `volatile` or both | `int (S::*)() const` is `MC1SKFiE`; `int (S::*)() const volatile` is `MC1SVKFiE` |
| `"C" length class` | class | `struct P` is `C1P`; `N::S` is `C4N__S` |
| `"N" length enum` | enumeration, scoped or not | `enum Colour` is `N6Colour`; `enum class Size` is `N4Size` |
| `"M" class-type type` | pointer to a member of the class | `int S::*` is `MC1Si`; `int (S::*)(int)` is `MC1SFiiE` |

A class or an enumeration is written with its full label-name, the scopes it is in first, and the
length of that name in front, so a name can't run into the code after it:
`int UseP(P, const P&, P*, P::In::E)` is `_UseP__FC1PRKC1PPC1PN8P__In__E`, and `Box<Box<int> >*` is
`PC17Box__T_C8Box__T_i`.  An enumeration in a class template's instance has the instance's name,
`Box<long>::K` is `N11Box__T_l__K`, and one local to a function has the function's
([Nested and local classes](#nested-and-local-classes)).  Two enumerations of the same name in
different classes are different types and have different labels: `int G(CX::EKind)` and
`int G(CY::EKind)` are `_G__FN9CX__EKind` and `_G__FN9CY__EKind` (`#!case TestCPP65IRMangledNames`).

## Members

<!-- tests TestCPPNamesMembers -->

A member's label is `_`, its class's name, `__` and the member's name.  The class's name is its
own name after the classes and namespaces it is in, each followed by `__`
([Namespaces](#namespaces), [Nested and local classes](#nested-and-local-classes),
`#!case TestCPPNamesMembers`).

| Member | Label | Example |
|---|---|---|
| A member function | `_P__Get` | `int P::Get()` |
| A static member function | `_P__Make` | `static int P::Make(int)`: as a member function |
| A static data member | `_P__sCount` | `int P::sCount = 7;` |
| A constructor | `_P__0` | `P::P()`; overloaded: `P(int)` is `_P__0__Fi`, `P(const P&)` is `_P__0__FRKC1P`, `P(P&&)` is `_P__0__FOC1P` |
| A destructor | `_P__1` | `P::~P()` |
| The deleting destructor | `_P__opDeleting` | the virtual destructor that `delete` calls: it destroys the object and frees it |

### Base versions

A class with virtual bases has a second constructor and destructor for when it is a base of
another class, which build or destroy everything but its virtual bases: their labels end in
`__B`.  `struct D1 : virtual V` has `_D1__0` and `_D1__0__B`; with a destructor, `_D1__1` and
`_D1__1__B`.  How they are called is in [Objects at Run Time](objects.md).

## Operators

<!-- tests TestCPP65IROperatorLabels TestCPPNamesConversionAndLiteralOperators -->

An operator function's name is `op` and the operator's code.  A member is `_O__opIndex`; one
that isn't a member has its parameters as any function does: `int operator+(O, O)` is
`_opAdd__FC1OC1O` and `int operator-(O)` is `_opSubtract__FC1O`.

| Operator | Code | | Operator | Code |
|---|---|---|---|---|
| `[]` | `Index` | | `=` | `Assign` |
| `()` | `Call` | | `+=` | `AddAssign` |
| `+` | `Add` | | `-=` | `SubtractAssign` |
| `-` | `Subtract` | | `*=` | `MultiplyAssign` |
| `*` | `Multiply` | | `/=` | `DivideAssign` |
| `/` | `Divide` | | `%=` | `ModulusAssign` |
| `%` | `Modulus` | | `&=` | `AndAssign` |
| `&` | `And` | | `\|=` | `OrAssign` |
| `\|` | `Or` | | `^=` | `XorAssign` |
| `^` | `Xor` | | `<<=` | `ShiftLeftAssign` |
| `~` | `Not` | | `>>=` | `ShiftRightAssign` |
| `!` | `LogicalNot` | | `==` | `Equal` |
| `&&` | `LogicalAnd` | | `!=` | `NotEqual` |
| `\|\|` | `LogicalOr` | | `<` | `Less` |
| `<<` | `ShiftLeft` | | `<=` | `LessEqual` |
| `>>` | `ShiftRight` | | `>` | `Greater` |
| `++` | `Increment` | | `>=` | `GreaterEqual` |
| `--` | `Decrement` | | `,` | `Comma` |
| `->` | `Arrow` | | `new` | `#!text New` |
| `->*` | `ArrowMember` | | `new[]` | `NewArray` |
| | | | `delete` | `Delete` |
| | | | `delete[]` | `DeleteArray` |

A prefix and a postfix `++` (or `--`) are overloads of one name, told apart by their parameters
when a class has both: `int O::operator++()` is `_O__opIncrement` and `int O::operator++(int)` is
`_O__opIncrement__Fi`.  `->*` has a code of its own, so it can't meet another operator's label
(`#!case TestCPP65IROperatorLabels`): `struct S { int operator->*(int); }` is `_S__opArrowMember`.
A class's own `operator new` is `_O__opNew`, and a static local in it is its own
([Static locals](#static-locals)).  The global allocation functions are in
[Functions](#functions).

### Conversion functions

A conversion function is `opConvert_` and the type it converts to: `operator const char*()` is
`_P__opConvert_PKc`.  It has no parameters, so a class's conversion functions are told apart by
their types, and as they are overloads of each other a `const` one has `__K`:
`operator int() const` is `_P__opConvert_i__K` and `explicit operator bool() const` is
`_P__opConvert_b__K` beside `_P__opConvert_PKc` ([class.conv.fct] p1,
`#!case TestCPPNamesConversionAndLiteralOperators`).

### Literal operators

A literal operator is `opLiteral` and its suffix, and has its parameters as any function that
isn't a member ([over.literal] p2):

| C++ | Label |
|---|---|
| `unsigned long long operator"" _k(unsigned long long)` | `_opLiteral_k__Fy` |
| `long double operator"" _ld(long double)` | `_opLiteral_ld__Fe` |
| `size_t operator"" _len(const char*, size_t)` | `_opLiteral_len__FPKcj` |
| `int operator"" _raw(const char*)` | `_opLiteral_raw__FPKc` |

## Namespaces

<!-- tests TestCPP65IRNamespaceLabels TestCPP816Namespaces DclUnnamedNamespaceBesideUnnamed0 -->

What a namespace declares has the namespace's name and `__` in front of its own name, outermost
namespace first, and so does a class in a namespace wherever its name is written
(`#!case TestCPP65IRNamespaceLabels`):

| C++ | Label |
|---|---|
| `namespace N { int x; }` | `_N__x` |
| `namespace N { int F(int); }` | `_N__F__Fi` |
| `namespace N { namespace M { int G(int); } }` | `_N__M__G__Fi` |
| `namespace N { struct S { int Get(); }; }` | `_N__S__Get` |
| `namespace N { int Take(S); }` | `_N__Take__FC4N__S` |
| `namespace N { inline namespace Inline { int I(int); } }` | `_N__Inline__I__Fi` |
| `namespace N { int main(); }` | `_N__main` |

An inline namespace is in the label as any other is, though its names are found without it
([namespace.def] p8).  A friend function first declared in a class is a member of the class's
namespace ([namespace.memdef] p3): `namespace N { struct S { friend int Peek(S); }; }` is
`_N__Peek__FC4N__S`.  Namespaces work the same on the W65C816, across units, with templates,
operators and friends in them (`#!case TestCPP816Namespaces`).

### Unnamed namespaces

A namespace without a name is the unit's own ([namespace.unnamed] p1).  The label of what it
declares is `_Unnamed`, the namespace's number in the unit, and `__` in front of its name.  Its
labels are local to the unit's object, so another unit's are different things; a class's vtable
and type info are the exception ([What keeps labels apart](#what-keeps-labels-apart)).

The unit's unnamed namespace is one namespace however many times it is opened, so it is
`_Unnamed0`.  `namespace { int x = 2; int F(int); }` is `__Unnamed0__x` and `__Unnamed0__F__Fi`,
and `x` outside it is still `_x` (`#!case TestCPP65IRNamespaceLabels`).  A class in it is too:
`namespace { struct Q { int Get(); }; }` is `__Unnamed0__Q__Get`.

A name that starts with `_` and a capital letter is the implementation's ([global.names] p1), so no
program's namespace or class is `_Unnamed0`.  `namespace Unnamed0 { int x; }` beside
`namespace { int x; }` is `_Unnamed0__x`, another variable
(`#!case DclUnnamedNamespaceBesideUnnamed0`).

### extern "C"

A function or variable with C linkage is `_` and its name, without its namespace or its
parameters, as C names it ([dcl.link] p6): `extern "C" int Exported(int)` in namespace `N` is
`_Exported`, and `extern "C" { int y; }` in it is `_y` (`#!case TestCPP65IRNamespaceLabels`).
The global `main` is `_main`, but a function named `main` in a namespace is an ordinary function,
`_N__main`.

## Nested and local classes

<!-- tests TestCPPNamesLocalClasses TestCPPNamesUnnamedEnums TestCPPBasicTypedefNameAcrossUnits
ClassNestedInUnnamedClasses ClassNestedInLocalClasses ClassNestedInUnnamedClassOfTemplate -->

A class's name in a label is its own name after its enclosing classes, each followed by `__`:
`struct CA { struct CIn { int Get(); }; }` has `_CA__CIn__Get`, apart from `CB::CIn`'s
`_CB__CIn__Get` (`#!case TestCPP65IRMangledNames`).  A class in a class template's instance has
the instance's name: `Box<short>::Plain::Get` is `_Box__T_s__Plain__Get`, and
`N::Q<char>::R::Get` is `_N__Q__T_c__R__Get`.

A class or enumeration local to a function is named for the function, as two functions may each
have one of the same name ([class.local] p1): its name is the function's label, `__`, and its own
name.  The function's label starts with `_`, so a local class's member has two:

| C++ | Label |
|---|---|
| `int Local(int a) { struct L { int Get(); }; ... }` | `__Local__Fi__L__Get` |
| `int F() { struct L { ... }; }`, `L::Get` | `__F__Fv__L__Get` |
| `int F() { enum K { A }; ... }`, `K` as a type | `N9_F__Fv__K` |

A second local class or enumeration of the same name in one function, in another block, has `D`, a
number and `__` before its name: 2 for the second of the name in the function, 4 for the third, and
so on in twos.  The first has none.  So the classes `L` in three blocks of `int F()` are
`__F__Fv__L__Get`, `__F__Fv__D2__L__Get` and `__F__Fv__D4__L__Get`, and a second `enum K` is
`N13_F__Fv__D2__K` (`#!case TestCPPNamesLocalClasses`).  The numbering is the same in every unit, so
a local class of an inline function is one class in all of them.

A class without a name that a `typedef` names has the typedef's name in its labels ([dcl.typedef]
p9): `typedef struct { int Get(); } Anon;` has `_Anon__Get`, and a function that takes one in one
unit is joined to its definition in another (`#!case TestCPPBasicTypedefNameAcrossUnits`).  Any
other class without a name, such as that of `struct { int v; } a;`, is `_Unnamed` and its place
among the unit's classes, `__Unnamed5`, and its labels are local to the unit's object.

An enumeration without a name has the typedef's name too, `N1T` for `typedef enum { A } T;`.  Any
other is `_Unnamed_` and its first enumerator after the class or function it is in, so
`struct S { enum { B }; };` has `N13S___Unnamed_B` (`#!case TestCPPNamesUnnamedEnums`).

A named class inside a class without a name is named after it as after any other class: the two
classes `Inner` of `struct { struct Inner { ... } i; } a;` and
`struct { struct Inner { ... } i; } b;` have labels, functions and tables of their own, however deep
they are nested (`#!case ClassNestedInUnnamedClasses`).  So has one inside a local class
(`#!case ClassNestedInLocalClasses`), and one inside an unnamed class of a class template's instance
(`#!case ClassNestedInUnnamedClassOfTemplate`).

## Templates

<!-- tests TestCPPNamesTemplates TempArgFunctionByLabel TempArgFunctionOverloadByLabel TempArgFunctionAndAddressSame -->

A template's instance has `__T` and its arguments after its name: a class template's instance
in its class name, so in every member's label, and a function template's instance before its
parameters.  Every argument is written, defaults included: `Box<int>` of
`template<class T, class U = char> struct Box` is `Box__T_i_c` (`#!case TestCPPNamesTemplates`).

| Production | Argument | Example |
|---|---|---|
| `"_" type` | a type | `Box<int>::Get` is `_Box__T_i_c__Get`; `Box<const int>` is `Box__T_Ki_c` |
| `"_L" value` | a value | `Num<7>()` is `_Num__T_L7`; `Arr<3>::Get` is `_Arr__T_L3__Get` |
| `"_L" "n" number` | a negative value | `Num<-7>()` is `_Num__T_Ln7`; `Arr<-5>` is `Arr__T_Ln5` |
| `"_J" {type} "E"` | a type pack | `Count(1, 'c', 2L)` is `_Count__T_JiclE__Ficl`; `Count()` is `_Count__T_JE` |
| `"_J" {"L" value "E"} "E"` | a value pack | `Sum<1, -2, 3>()` is `_Sum__T_JL1ELn2EL3EE` |
| `"_X" variable "E"` | a reference to a global | `Ref<g>()` is `_Ref__T_X_gE` |
| `"_XA" variable "E"` | a pointer to a global | `Ptr<&g>()` is `_Ptr__T_XA_gE` |
| `"_X" function "E"` | a function or its address | `Call<Fn>()` and `Call<&Fn>()` of `int Fn()` are `_Call__T_X_Fn__FvE`; `Call<S::Sf>()` is `_Call__T_X_S__SfE` |
| `"_XM" class identifier "E"` | a pointer to a data member | `Mem<&S::m>(S)` is `_Mem__T_XMC1SmE__FC1S` |
| `"_XNE"` | `nullptr` for a pointer | `Null<nullptr>()` is `_Null__T_XNE` |
| `"_J" {packed-entity} "E"` | a pack of any of these, each name with its length before it | `Ptrs<&g, nullptr>()` is `_Ptrs__T_JXA2_gEXNEE`; `Calls<Fn, S::Sf>()` is `_Calls__T_JX7_Fn__FvEX6_S__SfEE` |
| `"_Y" scopes identifier "E"` | a template | `TTf<Box>()` is `_TTf__T_YBoxE` |

A value is the argument's value in decimal, whatever its type: `true` is `L1` and `'a'` is
`L97`, so `BC<true, 'a'>()` is `_BC__T_L1_L97`.  A pack that is a class template's last
parameter follows the arguments before it: `Tup<int, char, long>::Get` is
`_Tup__T_i_JclE__Get` and `Tup<int>::Get` is `_Tup__T_i_JE__Get`.

The other templates:

| C++ | Label |
|---|---|
| A member function template's instance, `H::Tm<int>(int)` | `_H__Tm__T_i__Fi` |
| A member class template's instance, `Box<char>::In<long>::Get` | `_Box__T_c_c__In__T_l__Get` |
| A variable template's instance, `gVar<int>` | `_gVar__T_i` |
| A class template's static data member, `Cnt<char>::sCount` | `_Cnt__T_c__sCount` |
| An explicit specialisation, `template<> int Add<int>(int, int)` | `_Add__T_i__Fii`, the instance's own label |

A function given as an argument is written by its whole label, so functions of one name in
two namespaces or a class are different arguments.  `Call<N::Fn>` and `Call<M::Fn>` of
`template<int (*F)(int)> int Call(int)` are `_Call__T_X_N__Fn__FiE` and `_Call__T_X_M__Fn__FiE`,
and each calls its own function (`#!case TempArgFunctionByLabel`).  An overloaded name is the
overload of the parameter's type, which may use the parameters before it: with
`template<class T, int (*F)(T)>`, `Call<int, G>` calls `G(int)` and `Call<long, G>` calls
`G(long)` (`#!case TempArgFunctionOverloadByLabel`).

A function and its address are one argument, as C++14 says ([temp.type] p1).  `K<Fn>` and
`K<&Fn>` are one type, and `Counter<Fn>` and `Counter<&Fn>` one function with one static local
(`#!case TempArgFunctionAndAddressSame`).  A global and its address are not one argument: `&g`
stays `_XA`, as a reference to `g` and a pointer to it are arguments of two kinds of parameter.

## Closures

<!-- tests TestCPPNamesClosures LambdaClosureBesideClassesNamedUnnamed -->

A lambda's closure is a class without a name ([expr.prim.lambda] p3).  Its function call
operator is the closure's `opCall` member, and a lambda that captures nothing has a conversion
function to a pointer to a function and the static function that pointer calls, `__invoke`.  A
generic lambda's `operator()` is made once for each set of argument types, and always has its
qualifiers and parameters:

| C++ in `int Lam2(int x)` | Label |
|---|---|
| `[x](int a) { return a + x; }` | `__Unnamed0__opCall` |
| `[](auto a) { return a + 1; }` called with `int` and `long` | `__Unnamed1__opCall__K__Fi`, `__Unnamed1__opCall__K__Fl` |
| `int (*pf)(int) = [](int a) { return a; };` | `__Unnamed2__opConvert_PFiiE`, `__Unnamed2____invoke` |

In a function that only this unit writes, a closure is `_Unnamed` and its place among the unit's
classes, and its labels are local to the unit's object; a class named `Unnamed2` is another class
(`#!case LambdaClosureBesideClassesNamedUnnamed`).  In a function that every unit may write
(an inline function, a template's instance) a closure is named for the function, so that it is
one type in every unit ([basic.def.odr] p6): the function's label, `__L` and the lambda's number
among the lambdas in the function's definition, from 0, in the order they are written (see
[`CCPPClosures::NameLambda`]).  The two lambdas of `inline int Lam()` are
`__Lam__Fv__L0__opCall` and `__Lam__Fv__L1__opCall` (`#!case TestCPPNamesClosures`).

## Variables

| Variable | Label | Example |
|---|---|---|
| A global | `_` and its name | `T gT(4);` is `_gT` |
| A `static` global | the same, local to the object | `static int sHidden;` is `_sHidden` |
| A global in a namespace | the namespace first | `_N__x` |
| A static data member | as a member | `_P__sCount` |
| A member of a global anonymous union | `_` and the member's name | `static union { int ua; char uc; };` has `_ua` |
| A `const` global | the same, local to the object unless `extern` or in a C build | `const int kSize = 3;` is `_kSize` (`#!case TestCPPCallsConstPerUnit`) |

A global reference bound to a temporary has the temporary at its label and `__Bound`:
`const T& gRef = T(5);` is `_gRef` and `_gRef__Bound`.  A global with a destructor has an exit
list node, its label and `__ExitNode` (`_gT__ExitNode`, `_gRef__Bound__ExitNode`), which puts it
on the list of what is destroyed at exit ([Start-up and Exit](startup.md)).

### Static locals

<!-- tests TestCPPNamesStaticLocals -->

A static local variable is `S`, a number, `_` and its name, and the flag that says it has been
made (its guard) is `G`, the same number, `_` and the name ([stmt.dcl] p4):

- In a function that only this unit writes, the number counts the unit's static locals, and
  the labels are local to the unit's object: in `int Counter() { static int s = 0; static int
  t = 5; ... }` they are `S0_s` and `S1_t`, and in a later `int Guarded(int a) { static W w(a);
  ... }` the variable is `S2_w` and its guard `G2_w`.
- In a function that every unit may write (an inline function, a template's instance) the
  labels are the function's label, `__` and the same, numbered within the function, so every
  unit names them the same: `inline int SharedGuard(int a) { static W w(a); ... }` has
  `_SharedGuard__Fi__S0_w` and `_SharedGuard__Fi__G0_w`.  A static local of a class's
  `operator new` is `_O__opNew__S0_b`.

A static local with a destructor has an exit node as a global does, `S2_w__ExitNode` or
`_SharedGuard__Fi__S0_w__ExitNode`, and the routine that destroys it is `R_Finalise` and its label,
`R_FinaliseS2_w` or `R_Finalise_SharedGuard__Fi__S0_w` (`#!case TestCPPNamesStaticLocals`).

### Strings and constants

A string literal is `Str` and a number, local to the unit's object, in the order the unit's
strings are written; two that are the same bytes are one string.  `const char* gStr = "abc";` and
`gStr2 = "abc"` both point at `Str0`, and `L"wide"` is the next, `Str1`.  One in a function that
units share (an inline function, a template's instance) is shared as the function is: its label is
`Str_` and 32 hexadecimal digits, a hash of its bytes, the same in every unit
([`CCPPUnitData::StringLabel`]).  Enumerators, `constexpr`
values folded into the code and types have no labels.

## Vtables, type info and thunks

<!-- tests TestCPPNamesTablesAndThunks -->

| Label | What | Example |
|---|---|---|
| `_C__2` | the class's vtable (the place its objects' vtable pointers point at) | `struct C : A, B` has `_C__2` |
| `_C__3` | the class's type info | `_C__3`; [`std::bad_cast`]'s is `_std__bad_cast__3` |
| `_3` and the type | a type info of a type that isn't a class | `typeid(int)` is `_3i`; `typeid(int*)` is `_3Pi`; `typeid(E)` is `_3N1E` |
| `__Name` after a type info | its `name()` string | `_3i__Name`, `_C__3__Name` |
| `_E__4` | the VTT of a class with virtual bases | `struct E : D1, D2`, both with a virtual base, has `_E__4` |
| `_E__5_`, offset, `_`, class | a construction vtable: the base's vtable while it is built in the class | `_E__5_0_D1`; `_E__5_8_D2` on the 65C64 and `_E__5_6_D2` on the W65C816 |

A type info's `name()` is the type as C++ writes it, not its label: `"int"`, `"int*"`,
`"const volatile char*"`, `"N::S"`, `"N::Box<const char*>"`, `"int (*)(long, ...)"`,
`"int M::*"`, `"std::nullptr_t"`.  The same on both processors
(`#!case TestCPPNamesTablesAndThunks`).  What a vtable and a type info
hold is in [Objects at Run Time](objects.md).

### Thunks

A vtable entry that has to move `this` before calling its function is a thunk, labelled for the
function and the move:

| Label | What | Example |
|---|---|---|
| function `__t` number | `this` moved back by number bytes | `struct C : A, B { int H(); }`, `B::H`'s entry in `C`: `_C__H__t8` on the 65C64, `_C__H__t6` on the W65C816 |
| function `__u` number | `this` moved on by number bytes, to an overrider in a virtual base after the part | `struct V : virtual I { int f(); }` in `struct D : virtual I, virtual V`, `I::f`'s entry: `_V__f__u8` on the 65C64, `_V__f__u6` on the W65C816 |
| function `__CV` number | a covariant overrider whose result is moved by number bytes | `Derived* Derived::Clone()` overriding `Base* Base::Clone()`, `Base` at 8: `_Derived__Clone__CV8` (`__CV6` on the W65C816) |
| covariant thunk `__t` number | both | `_Derived__Clone__CV8__t8` |
| `__vcall_` offset `_` slot | calls the virtual function in a vtable slot, through a pointer to a member function; the offset is the vtable pointer's place in the object | `int (M::*pm)() = &M::G;`, of `struct M { virtual int F(); virtual int G(); }`, calls through `__vcall_0_1` |
| `R_Pure` | the entry of a pure virtual function | |

A destructor's thunks are the destructor's label with these parts: `_C__1__t8`, `_C__opDeleting__t8`
(`t6` on the W65C816).  The numbers are offsets in the object, so they differ between the processors
where the layouts do.

## Labels the compiler adds

### Register entries

A function that takes arguments in registers has a second label: its own, a dot, and a letter
for each argument word, which is where the code that takes them in registers starts.  The letters
are the processor's: on the 65C64 `a`, `b` and `y` (`_Add__Fii.ab`, `_Fp__FPKcPViPVKiPi.aby`), on
the W65C816 `a`, `x` and `y` (`_Add__Fii.ax`, `_P__0__Fi.axy`), and `s` for a pushed one before
a register one.  The two processors' suffixes differ for the same function, as `int` and pointers
take different registers.  [Calling Conventions](calling.md) has the rules.  The plain label is
the entry that takes every argument on the stack.

### Others

| Label | What |
|---|---|
| `Str` and a number, `Str_` and a hash | a string literal ([Strings and constants](#strings-and-constants)) |
| a variable's label and `__Bound` or `__ExitNode` | the temporary a reference is bound to, and an exit list node ([Variables](#variables)) |
| `L` and a number | a place in a function's code, local to the object |
| `__dbg` and a number | a debug marker, in a build with debug records ([Debug Records](debug.md)) |
| `__asm` and a number | the routine an `asm` statement's text is put in, local to the object: `__asm0` |
| `R_Initialise` and a number, `R_Finalise` and a number | the unit's routines that construct and destroy its globals, local to the object: `R_Initialise0`, `R_Finalise1` |
| `R_Finalise` and a label | the routine that destroys a static local: `R_FinaliseS2_w` |
| `R_DestroyThrown` and a type | the routine that destroys a thrown object of the type: `throw X(a)` uses `R_DestroyThrownC1X` |
| `R_Exceptions` | defined by a program built with exceptions |
| `R_` and a name, `R816_` and a name | the runtime's routines: `R_DynamicCast`, `R_RunExitLists`, `R_Pure`, `R816_Bits16` ([Runtime Routines](runtime.md)) |
| `___` and a name | Libc65's exception routines, which are `extern "C"` functions whose names start `__`: `___Throw`, `___ThrowBadCast` ([Exception Unwinding](unwinding.md)) |

The runtime's labels have no `_` in front, so no C++ name can make one.  Which labels are public
and which are local to the object, and how a label shared by units (an inline function's, a
template instance's, a vtable's) is merged, is in [Assembly Output](output.md).

## Reading a label back

<!-- tests TestCPPNamesRead -->

[`CCPPMangler::ReadFunctionLabel`] reads a function's label back into its parts
([`SCPPFunctionLabel`]), each a range of the label's text: its scopes, its name, a function
template instance's arguments, its [qualifiers of this](#qualifiers-of-this), its parameters
and whether it is a [base version](#base-versions).  [`CCPPMangler::SkipTypeCode`] passes over one
[type](#types), and [`CCPPMangler::SkipTemplateArguments`] over a template instance's arguments.
The IDE's Rename Assembly and profiler read labels with them, so a change to the writer is a change
to these, beside it.

A part ends at the next `__`, but template arguments and parameters end where their codes do, as a
class's name in them can have `__` in it: `_Make__T_C12NGear__CGear__FC12NGear__CGearA4_iMC4CBoxi`
is `Make`, its argument `NGear::CGear` and its parameters.  Where the writer writes two things the
same, the reader takes parameters over a name: `_CFoo__Fi` is a function `CFoo(int)`, not a member
`Fi` of `CFoo`, which has the same label, and `_CBox__T_i__Fill` is a function template's
`CBox<int>(int, long, long)`, not `CBox<int>::Fill`.  Only a last part that is `F` and type codes
alone is read so; a caller that knows the name it looks for reads the label as ending at it.  Every
label defined by the units the compiler's tests compile is read back and written again from its
parts, which must give the label (`#!case TestCPPNamesRead`).

## What keeps labels apart

A program that keeps to the reserved names ([global.names] p1: none with `__`, none starting with
`_` and a capital letter) has a label of its own for each thing with linkage, and one label for
it however many units name it:

- A C name (`extern "C"`) has no `__`, and every C++ function's label has one: its parameters'
  `__F`, `__Fv` at global scope without parameters, or its namespace's or class's.
  `extern "C" int F(int)` and `int F()` are `_F` and `_F__Fv`
  (`#!case DclLinkageCBesideCppOverload`).
- The unit's own scopes (an unnamed namespace, an unnamed class and a closure) are `_Unnamed` and
  a number, a name no program can declare ([Unnamed namespaces](#unnamed-namespaces),
  [Closures](#closures)).
- A function given as a template argument is its whole label, so two functions of one name in
  different namespaces, or two overloads, make two instances; a function and its address make one,
  as C++14 has them ([Templates](#templates)).
- What has internal linkage is local to its unit's object, so two units' are two things: a
  `static` global, a namespace-scope `const` ([Variables](#variables)), what an unnamed
  namespace declares, and the tables, members and template instances of a class declared there
  ([Objects at Run Time](objects.md#labels-and-equality-across-units)).

A name that breaks the rule can meet a label: `extern "C" int F__Fv(int)` is `_F__Fv`, which
`int F()` is too.
