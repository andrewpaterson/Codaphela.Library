# Basic Concepts

Clause 3 of C++14, the basic concepts, as the compiler takes them: what declares and what defines;
the one definition rule; scopes and name lookup; linkage, and what the compiler and the linker do
with each kind of it; start-up and termination; storage duration; the lifetime of objects; the
types and their properties; value categories; alignment; and what a `volatile` access is on each
processor.  Each rule is said in the page's own words, with its N4140 section,
and beside it the cases that show it.

Most of the clause is the same on both processors.  What differs is in the types: `int` and
[`size_t`] are 16 bits on the W65C816 and 32 on the 65C64, and the W65C816 aligns nothing past a
byte unless `alignas` asks.  Thread storage differs too: on the W65C816 each thread the kernal
starts has its own copy of the `thread_local` variables, and the 65C64 runs one thread.  The
sizes, ranges, representations and alignments of the types are on [Data Layout](data.md), and the
machinery of start-up and exit on [Start-up and Exit](startup.md); this page gives the rules and
links there for the numbers.

What C++14 leaves to the implementation in this clause, and the compiler's answers, are gathered
at the end in [Left to the implementation](#left-to-the-implementation), and where the compiler
differs from C++14 in [Where the compiler differs](#where-the-compiler-differs).

## Declarations and definitions

<!-- tests BasicDeclarationsAndDefinitions BasicExternCBlockDefinesRefused BasicImplicitMembers
TestCPP65GeneratorExtern -->

A declaration brings a name into a unit; a definition is a declaration that also makes the thing
it names ([basic.def] p2).  These only declare:

- a variable declared `extern` without an initialiser, and a declaration with `extern "C"` (or
  any language linkage) written directly before it, without braces;
- a function declared without its body;
- a class's name on its own (`struct S;`), and an opaque enumeration (`enum class E : int;`);
- a static data member declared in its class;
- `typedef`, an alias declaration (`using Long = long;`), a `using` declaration and a `using`
  directive.

Everything else defines: a variable without `extern`, a variable declared `extern` with an
initialiser, a function with its body, a class with its members, an enumeration with its
enumerators, and a static data member defined outside its class (`int T::k = 5;`)
(`#!case BasicDeclarationsAndDefinitions`).  A declaration inside the braces of
`extern "C" { }` is a definition as it would be outside them, so `extern "C" { int gz; }` defines
`gz` and a second `int gz;` defines it twice (`#!case BasicExternCBlockDefinesRefused`).

The compiler writes nothing for a variable it only declares: a unit that uses it names its label,
and another unit, a library or assembly defines it.  `extern "C" char gStart;` with `&gStart` read
in a function puts `_gStart` in the code and writes no `_gStart:` of its own, which is how a
program reaches a label the linker or an assembly file defines (`#!case TestCPP65GeneratorExtern`).
[Assembly Output](output.md#extern-and-unused-objects) has the rest.

A class gets the special member functions it needs and doesn't declare (a default constructor,
copy and move constructors, copy and move assignments and a destructor), and each does to every
base and member what that one's own does ([basic.def] p3).  In `#!case BasicImplicitMembers` a
class holding an `A` copies it with `A`'s copy constructor, assigns it with `A`'s assignment, and,
since `A` declares no move members, moves it with those too.  When each is made, deleted or
trivial is on [Special Member Functions](special.md).

## One definition rule

<!-- tests BasicVariableDefinedTwiceRefused BasicFunctionDefinedTwiceRefused
BasicClassDefinedTwiceRefused BasicOdrConstantNotOdrUsed BasicOdrLocalClassUsesAutomaticRefused
BasicOdrLocalClassConstantAddressRefused -->

A unit may define a variable, a function, a class, an enumeration or a template at most once
([basic.def.odr] p1): a second definition in the same unit is refused
(`#!case BasicVariableDefinedTwiceRefused`, `#!case BasicFunctionDefinedTwiceRefused`,
`#!case BasicClassDefinedTwiceRefused`).

A variable is *odr-used* where its object is needed, not only its value ([basic.def.odr] p3).
A constant whose value is read at once, a `const int` with a constant initialiser or an
enumerator, isn't odr-used.  So a local class may read its enclosing function's constants, and use
them in an array's bound, though it may not use that function's automatic variables.  A static
local is no automatic variable, and the local class may use it
(`#!case BasicOdrConstantNotOdrUsed`).

The compiler refuses a local class's member function that reads an automatic variable of its
function (`#!case BasicOdrLocalClassUsesAutomaticRefused`), or takes the address of the function's
constant, which needs its object (`#!case BasicOdrLocalClassConstantAddressRefused`).  The same
rule decides what a lambda must capture ([Expressions](expressions.md)).

### Across units

C++14 asks for exactly one definition in the whole program of each function and variable that is
odr-used and isn't inline ([basic.def.odr] p4), and lets each unit that needs them define a class,
an inline function, a template's instance and the like, as long as every definition is the same
([basic.def.odr] p6).  Neither needs a diagnostic.  What the build does:

| The program | What happens |
|---|---|
| A function or variable used and defined nowhere | The link fails: no object defines the label ([missing names](../linker.md#missing-names)). |
| A function or variable that isn't inline, defined in two units | The link fails, "Symbol is also defined in" the other object: both units made the label public. |
| An inline function, a template's instance, a vtable or type info written by several units | Each unit writes its copy in a COMDAT section; the linker keeps the first object's and drops the others ([what units share](output.md#what-units-share)). |
| Two units that define a class, an inline function or a template differently | Not seen: the program has the first unit's copy of what was merged, and each unit's code uses its own class layout. |

A class has no label, so two units may define the same class name differently without the link
noticing; that breaks [basic.def.odr] p6, and each unit then works with its own layout.

## Scopes

A name can be used only in its *scope*: the part of the program from where it is declared to the
end of the region it is declared in, less the places where a declaration of the same name in a
region nested inside hides it ([basic.scope.declarative] p1).  The regions are a block, a
function's parameters, a function (for its labels), a namespace, a class, a scoped enumeration and
a template's parameters, below.

### Declarative regions

<!-- tests BasicEnumeratorRedeclaredRefused BasicFunctionAndVariableSameNameRefused
BasicClassHiddenByVariable BasicRedeclarationsAllowed -->

In one region the declarations of one name must all declare the same thing, or all be functions
(overloads), or be one class or enumeration name and the declarations of one other thing, a
variable, a data member, an enumerator or functions, which then hide the class's name
([basic.scope.declarative] p4).  So the compiler refuses two enumerators of one name in one scope,
though in different enumerations (`#!case BasicEnumeratorRedeclaredRefused`), and a variable and a
function of one name (`#!case BasicFunctionAndVariableSameNameRefused`), and takes a class and a
variable, or a class and a function, of one name, the class then named only by `struct S` or
`class S` (`#!case BasicClassHiddenByVariable`).

These are allowed, each being a different region or a declaration that may be repeated
(`#!case BasicRedeclarationsAllowed`): a name declared again in a nested block, overloads, a block
scope `extern` declared twice, labels of one name in two functions and in a lambda, the same name
for template parameters of two templates, and enumerators of one name in two namespaces.

### Point of declaration

<!-- tests BasicPointOfDeclaration BasicEnumeratorPointOfDeclaration BasicPointOfDeclarationClass
BasicElaboratedDeclaredInNamespace BasicElaboratedDeclaredInBlock
BasicElaboratedMemberTypeNotNestedRefused -->

A name is declared once its declarator is complete, before its initialiser ([basic.scope.pdecl]
p1), so until then the name outside it is still the one found ([basic.scope.pdecl] p2).  In
`const int i = 2; { int i[i]; }` the bound is the outer `i`, and the array has two elements; in
`int y = sizeof(y) ...` the `y` in the initialiser is the new variable
(`#!case BasicPointOfDeclaration`).  An enumerator is declared after its whole definition, its
initialiser included ([basic.scope.pdecl] p5): in `const int x = 12; { enum { x = x }; }` the
enumerator is 12 (`#!case BasicEnumeratorPointOfDeclaration`), and an enumerator's value may use
the ones before it (`B = A + 1`).  A variable's initialiser reading the variable itself, as in
`int x = x + 1;` in a nested block, reads the new, uninitialised variable, as C++14 has it.

A class is declared as soon as its name is read in its head, so its members can point to it
(`struct Node { Node* next; };`), and a class first named in an elaborated type specifier in a
function's parameters (`struct Q* Make(struct Q* p)`) is declared in the namespace that holds
the declaration ([basic.scope.pdecl] p3, p7, `#!case BasicPointOfDeclarationClass`).

Wherever `struct E` first names a class in a type, the class is declared in the smallest namespace
or block the declaration is in ([basic.scope.pdecl] p7): not among a function's parameters, and not
in the class whose member's type it is.  So `int FD(struct E& e);`, a friend function's parameter, a
member `struct M* p;` and a member function's parameter each name the class the namespace defines
later (`#!case BasicElaboratedDeclaredInNamespace`), and in a function a local class's member, a
lambda's parameter and a local pointer name the class the block defines
(`#!case BasicElaboratedDeclaredInBlock`).  A class nested in `S` and defined after `S`'s member
`struct E* p;` is then another class than the member points to
(`#!case BasicElaboratedMemberTypeNotNestedRefused`).  `struct E;` alone declares `E` where it is
written, a class's member too.  [`CCPPParser::ElaboratedScope`] finds the scope.

### Block scope

<!-- tests BasicBlockScopes BasicSwitchDeclarationCondition BasicForBodyRedeclaresRefused
BasicConditionRedeclaredRefused BasicParameterRedeclaredRefused TestCPP65IRBlockFunctions -->

A name declared in a block is in scope from its declaration to the end of the block
([basic.scope.block] p1).  A name declared in a `for`'s first part or in the condition of an `if`,
`while`, `for` or `switch` belongs to that statement, its body included, and is gone after it
([basic.scope.block] p4, `#!case BasicBlockScopes`).  A `switch`'s condition may declare a variable
of an integer or enumeration type, used in its body (`#!case BasicSwitchDeclarationCondition`).

Such a name can't be declared again in the outermost block of the statement's body, or in an
`if`'s `else` (`#!case BasicForBodyRedeclaresRefused`, `#!case BasicConditionRedeclaredRefused`),
and a parameter's name can't be declared again in the outermost block of its function
([basic.scope.block] p2, `#!case BasicParameterRedeclaredRefused`).  A block nested one deeper may
declare any of them again.

A function declared in a block is its namespace's function: a definition after the block is the
same function, however the block is reached (`#!case TestCPP65IRBlockFunctions`).

### Function parameter scope

<!-- tests BasicFunctionPrototypeScope -->

A parameter's name in a declaration that isn't a definition is in scope only to the end of its
declarator ([basic.scope.proto] p1).  So the declarations of a function may name its parameters
differently, or in another order, and a parameter of a parameter's function type may reuse a
name (`int G(int a, int (*)(int a))`) (`#!case BasicFunctionPrototypeScope`).

### Function scope

<!-- tests BasicFunctionScopeLabels BasicLabelDeclaredTwiceRefused -->

A label is in scope in the whole function it is in, before it and in every block of the
function, and only labels share its region, so a variable of the label's name is no clash
([basic.funscope] p1, `#!case BasicFunctionScopeLabels`).  A label can't be declared twice in one
function, even in two blocks (`#!case BasicLabelDeclaredTwiceRefused`).  A lambda's body is a
function of its own, with its own labels.

### Namespace scope

A name declared in a namespace is in scope from its declaration to the end of the namespace, and
in every later part of the same namespace, however often it is opened again, and in the definitions
of the namespace's members written outside it after their declarator (`int N::x = y;` finds
`N::y`) ([basic.scope.namespace] p1, `#!case BasicLookupNamespaceMemberDefinition`).  The global
namespace is a namespace too, the unit's outermost, its names reached from anywhere by `::`.  A
`using` directive makes another namespace's names visible ([namespace.udir], on
[Declarations](declarations.md)).

### Class scope

<!-- tests BasicClassScope BasicClassScopeDefaultArguments BasicClassScopeOutOfClassDefinition -->

A member is in scope in the whole class from its declaration on, and also in every member
function's body, default argument, exception specification and member initialiser in the class,
even those written before the member ([basic.scope.class] p1).  A member function's body may call
a member function declared after it, a default argument may name a constant declared later, and a
nested class's function may read the outer class's member (`#!case BasicClassScope`).  That holds
for a class template and a constructor's default argument too, and for a function defined outside
the class whose default argument names a nested class's member
(`#!case BasicClassScopeDefaultArguments`).

After the declarator's name of a member defined outside its class (`S::T S::Twice(T t)`), the
class's names are in scope: the parameter's `T`, the body and the initialiser of a static data
member find the class's members without `S::` ([basic.lookup.unqual] p8,
`#!case BasicClassScopeOutOfClassDefinition`).  The return type before the name isn't in the class
yet, so it is written `S::T`.

A name used in a class and then declared in it, changing what the first use meant, makes the program
ill-formed with no diagnostic required ([basic.scope.class] p1, its second rule).  The compiler
doesn't look for it, on purpose: it takes `typedef int T; struct S { T a; typedef char T; };`
without a message, and the member `a` is an `int`, the `T` it was declared with.  g++ refuses the
class.

### Enumeration scope

<!-- tests BasicEnumerationScope BasicScopedEnumeratorUnqualifiedRefused -->

A scoped enumeration's (`enum class`) enumerators are in its scope only, named `Colour::Green`;
an unscoped one's are also in the scope the enumeration is in, and may be named either way,
`Circle` or `Shape::Square`, in a class too (`H::X` and `H::In::X`) ([basic.scope.enum] p1,
`#!case BasicEnumerationScope`).  A scoped enumerator named without its enumeration isn't found
(`#!case BasicScopedEnumeratorUnqualifiedRefused`), so a variable `Red` beside
`enum class Colour { Red }` is a different name.

### Template parameter scope

<!-- tests BasicTemplateParameterScope BasicTemplateParameterInLaterDefault
BasicTemplateParameterRedeclaredRefused -->

A template parameter's name is in scope from its declaration to the end of its template, in the
parameters after it too, and hides a name of the same spelling outside
([basic.scope.temp] p1, `#!case BasicTemplateParameterScope`).  A later parameter's default can
use it, `int N = sizeof(T) + 1`, in a class template and a function template
(`#!case BasicTemplateParameterInLaterDefault`).  A template parameter's name can't be declared
again in its template, as a member either ([temp.local] p6,
`#!case BasicTemplateParameterRedeclaredRefused`).

### Name hiding

<!-- tests BasicNameHiddenInBlock BasicDerivedHidesBase BasicDerivedHidesBaseRefused
BasicClassHiddenInQualifiedLookup InnerHidesOuter InnerHidesOuterRefused -->

A name declared in a nested region hides the same name of an outer one, whatever each declares
([basic.scope.hiding] p1): a block's variable hides the outer block's and the namespace's, and
`::v` still reaches the global one (`#!case BasicNameHiddenInBlock`).  A function in a nested
namespace hides every function of its name in the namespaces around it, so a call that only the
outer function would take is refused, though it would match (`#!case InnerHidesOuter`,
`#!case InnerHidesOuterRefused`).

In a class the same holds for bases: a member of a derived class hides every member of its name in
the bases, all of a base's overloads included, and a base's member is then reached by qualifying it
(`d.B::F(4)`) or through the base (`#!case BasicDerivedHidesBase`).  A call that only a hidden
overload would take is refused (`#!case BasicDerivedHidesBaseRefused`).  A `using` declaration
brings the base's overloads into the derived class beside its own ([namespace.udecl] p15).

A class or enumeration name hidden by a variable, data member, function or enumerator of the
same scope is still found by an elaborated type specifier and before `::` ([basic.scope.hiding]
p2).  A qualified name finds the member that hides it, and `struct N::S` and `N::S::k` the class
(`#!case BasicClassHiddenInQualifiedLookup`).

## Name lookup

<!-- tests UndeclaredName -->

Name lookup finds the declaration a use of a name means ([basic.lookup] p1).  A name that lookup
doesn't find is refused (`#!case UndeclaredName`).  For a function's name, lookup finds the set, and
overload resolution then picks one ([Overloading](overloading.md)); access is checked after lookup
and resolution ([Member Access Control](access.md)).

### Unqualified names

<!-- tests BasicLookupDeclaredAfterRefused BasicLookupInMemberFunction BasicLookupLocalClass
BasicLookupFriendDefinedInClass BasicLookupFriendMemberDeclaration BasicLookupStaticMemberDefinition
BasicLookupNamespaceMemberDefinition BasicLookupMemberInitialiser LookupLaterFunctionNotFound
LookupLaterOperatorNotFound LookupLaterOperatorDefaultArgument LookupLaterTemplateNotFound
LookupLaterOperatorTemplateNotFound LookupLaterQualified LookupLaterDefinition
LookupLaterTemplateDefinition LookupLaterLambda LookupLaterAddress LookupLaterOnlyRefused
LookupFriendsLaterInClass LookupFriendsLaterInTemplate LookupFriendOperatorLaterInClass -->

A name with no `::` before it is looked up in the scopes around its use, innermost first, until a
declaration of it is found ([basic.lookup.unqual] p1).  Outside a class, in a function or at
namespace scope, the declaration must come before the use: a function can't read a global
declared after it (`#!case BasicLookupDeclaredAfterRefused`, [basic.lookup.unqual] p4, p6).

In a member function's body the order is: the blocks of the body, the class and its bases, the
classes it is nested in and their bases, then the namespaces around them, innermost first
([basic.lookup.unqual] p8).  In `#!case BasicLookupInMemberFunction` a parameter `a` hides the
global, `b` comes from a base, `c` from the enclosing class, `d` from the enclosing namespace, and
a member declared after the function is found.  A local class's member function looks in its own
class, then in the function it is in, finding that function's types, static locals and
enumerators, then in the namespaces (`#!case BasicLookupLocalClass`).

The same order is used:

- by a friend function defined in its class, which looks names up as a member function would,
  finding the class's constants and types first (`#!case BasicLookupFriendDefinedInClass`,
  [basic.lookup.unqual] p9);
- in a friend declaration of another class's member function, where a parameter's type is looked
  up in the member's class before the befriending class
  (`#!case BasicLookupFriendMemberDeclaration`, [basic.lookup.unqual] p10);
- by a static data member's initialiser outside its class, which finds the class's members first
  (`int S::a = k + 1;` reads `S::k`), and by a namespace member's initialiser outside its namespace
  (`int N::x = y;` reads `N::y`) (`#!case BasicLookupStaticMemberDefinition`,
  `#!case BasicLookupNamespaceMemberDefinition`, [basic.lookup.unqual] p13, p14);
- by a member initialiser's expression, which is in the constructor's scope: in `S(int v) : v(v)`
  the member is named by the initialiser's name and the parameter by the expression, which hides
  the member (`#!case BasicLookupMemberInitialiser`, [class.base.init] p15).

A member function's body, a constructor's initialisers, a member's initialiser and a default
argument are compiled after the class or the function is complete, but find only the functions
declared before them, however much better a later one would take the arguments
([basic.lookup.unqual] p1, p8, `#!case LookupLaterFunctionNotFound`):

- An operator's function is looked for in the same way (`#!case LookupLaterOperatorNotFound`,
  `#!case LookupLaterOperatorDefaultArgument`), and so are a function template
  (`#!case LookupLaterTemplateNotFound`), an operator template
  (`#!case LookupLaterOperatorTemplateNotFound`), a qualified name (`#!case LookupLaterQualified`),
  what a lambda calls (`#!case LookupLaterLambda`) and a function whose address is taken
  (`#!case LookupLaterAddress`).
- A function's first declaration counts, wherever it is defined (`#!case LookupLaterDefinition`,
  `#!case LookupLaterTemplateDefinition`).  A call that finds only functions declared after it is
  refused (`#!case LookupLaterOnlyRefused`).
- The class is complete in these places ([class.mem] p2), so a friend further on in it, or in the
  class it is nested in, is found by its arguments (`#!case LookupFriendsLaterInClass`,
  `#!case LookupFriendOperatorLaterInClass`), in a class template too
  (`#!case LookupFriendsLaterInTemplate`).

[`CCPPOverloads::LimitToUse`] leaves the later ones out.

### Argument-dependent lookup

<!-- tests ADLOperator ADLTemplateArgument ADLBaseClass ADLSuppressedByParentheses ADLEnum
ADLPointer ADLBlockDeclarationStops ADLMemberFunctionStops ADLFunctionArgument FriendFoundByADL
TestCPP65IRNamespaceArguments BasicADLStoppedByVariableRefused BasicADLStoppedByCallableVariable
LookupLaterArgumentDependent
BasicArgumentLookupDirective -->

A call of a function by an unqualified name also looks for the function in the namespaces of its
arguments' types, beside what ordinary lookup finds ([basic.lookup.argdep] p1).  An operator in an
expression does the same with its operands (`#!case ADLOperator`).  The namespaces an argument
brings are ([basic.lookup.argdep] p2):

| The argument's type | Its namespaces |
|---|---|
| A class | the class's namespace, its bases' namespaces, and those of its template arguments that are types (`#!case ADLBaseClass`, `#!case ADLTemplateArgument`) |
| A class nested in a class | the innermost namespace around them |
| An enumeration | its namespace (`#!case ADLEnum`) |
| A pointer, reference or array | those of what it points to, refers to or holds (`#!case ADLPointer`) |
| A function type, a pointer to one | those of its parameters and its result |
| A pointer to a member | those of its class and of the member's type |
| The name of a function or of a set of overloads | those of each overload's parameters and result (`#!case ADLFunctionArgument`) |
| A fundamental type | none |

A namespace found this way brings its inline namespaces, and an inline namespace the namespace it
is in.  Bases and template arguments are followed 16 deep, which is past any real program.  C++14 adds
the namespace of a template that is an argument, `f(L<N::A>())`, which the compiler doesn't search
([basic.lookup.argdep] p2; tried).

In the namespaces found this way, `using` directives aren't followed
(`#!case BasicArgumentLookupDirective`), and a friend function first
declared in a class of the namespace is found, though ordinary lookup never finds it
([basic.lookup.argdep] p4, `#!case FriendFoundByADL`).  A friend declared only in its class is
found by no other lookup: `N::fr2()` is refused (`#!case FriendNotFoundByQualifiedLookup`).

Outside a template's instance, the arguments' namespaces too give only the functions declared before
the call (`#!case LookupLaterArgumentDependent`); an instance finds later ones there
([Template Instantiation](templates-instantiation.md#two-phase-lookup)).

The arguments' namespaces aren't searched ([basic.lookup.argdep] p1 for the first two, p3 for the
rest):

- for a qualified name (`::Get(s)`, `N::F(s)`);
- for a name in parentheses, `(p)(s)` (`#!case ADLSuppressedByParentheses`);
- when ordinary lookup finds a function declared in a block (not a `using` declaration in one),
  which hides the rest (`#!case ADLBlockDeclarationStops`);
- when ordinary lookup finds a member function of a class, as in a member function's body
  (`#!case ADLMemberFunctionStops`);
- when ordinary lookup finds something that is no function or function template, a variable
  say: a variable of the function's name that isn't callable is refused, `int F = 0; F(s);`
  (`#!case BasicADLStoppedByVariableRefused`), and an object with an `operator()` is called, though
  `N::F(N::S)` would take the argument as well (`#!case BasicADLStoppedByCallableVariable`).

`#!case TestCPP65IRNamespaceArguments` goes through each kind: classes, bases, templates'
arguments and enumerations, through pointers and references; a function template found in an
argument's namespace; a call in a template's instance, which looks in its arguments' namespaces
when it is instantiated; a friend defined in its class, beside a global function of its name; an
operator found in each of two namespaces by its operands, in a template too; an operator in a
namespace brought in by a `using` directive; and a global one called from inside a namespace.  A
qualified call finds no function in the arguments' namespaces, and a block scope `using`
declaration doesn't stop the search, so `using B::Get; Get(s, 1);` sees `A::Get` too and is
ambiguous.  Whether the search is made is decided by [`CCPPOverloads::UsesArgumentLookup`].

### Qualified names

<!-- tests BasicQualifiedLookupIgnoresVariables BasicQualifiedDestructorName
BasicLookupConstructorNameRefused BasicConstructorNameQualifierAllowed BasicLookupInjectedClassName
FriendNotFoundByQualifiedLookup FriendThenDeclared TestCPP65GeneratorNestedQualifiers
BasicNamespaceQualifiedNotMember BasicNamespaceQualifiedNotBaseMember
BasicQualifiedNamespaceDirective BasicConstructorThroughTypedef* -->

A name after `::` is looked up in the class or namespace before it ([basic.lookup.qual] p1).  The
name before `::` is looked up among namespaces, types and templates only, so a variable of the
same name doesn't hide it: with a local `int N`, `N::v + N` is the namespace's `v` plus the local
(`#!case BasicQualifiedLookupIgnoresVariables`).  A name after `::` in a namespace is looked up in
the namespace, and only if it declares none of the name in the namespaces its `using` directives
name ([namespace.qual] p2, `#!case BasicQualifiedNamespaceDirective`); in a class, in the class and
its bases ([class.qual] p1).  So in a member function `N::g(1)` calls the
namespace's `g`, whatever the class (`#!case BasicNamespaceQualifiedNotMember`) or a base of it
(`#!case BasicNamespaceQualifiedNotBaseMember`) has of the name.

In a class `A`, `A::A` names `A`'s constructor where a function's name could be written, so
`A::A a;` declares nothing (`#!case BasicLookupConstructorNameRefused`).  Followed by `::`, and
after `struct`, it names the class: `struct A::A b;` and `A::A::k` are the class and its member
([class.qual] p2, `#!case BasicConstructorNameQualifierAllowed`).  That is the *injected class
name*, the class's own name declared inside it; in a class template it names the instance it is
in, so `W*` in `W<T>` is `W<T>*` (`#!case BasicLookupInjectedClassName`).

A typedef of the class before the `::` names it too: with `typedef X T;` in `X`, `X::T::X(int)` is
`X`'s constructor and `X::T::~X()` its destructor, defined by those names
(`#!case BasicConstructorThroughTypedef`).  The typedef's name after the `::` names no constructor,
`X::T::T(int)` (`#!case BasicConstructorThroughTypedefNameRefused`, [class.ctor] p1).

A qualified destructor's name, `x.X::~X()`, has its second name looked up as the first was, so a
typedef works on both sides: `x.XT::~XT()` (`#!case BasicQualifiedDestructorName`,
[basic.lookup.qual] p6).

A friend function declared only in its class isn't found by qualified lookup
(`#!case FriendNotFoundByQualifiedLookup`); once the namespace declares it as well, `N::fr3` is
found and may be defined outside (`#!case FriendThenDeclared`, [namespace.memdef] p3).

In a template, a qualified name whose qualifier depends on a template parameter is looked up when
the template is instantiated, in the class the argument gives: `TEMPLATE::SizePolicy::NotFound`,
where `SizePolicy` is a typedef of the argument's base, is a value, an array bound, a type with
`typename`, and the class of a static function called (`#!case TestCPP65GeneratorNestedQualifiers`).
[Template Instantiation](templates-instantiation.md#name-resolution) has the rules of dependent
names.

### Elaborated type specifiers

<!-- tests BasicLookupElaborated -->

`struct S`, `class S`, `union S` and `enum E` look the name up among types only, so they find a
class or enumeration that a variable of the same name hides; a `struct`, `class` or `union` one
that finds nothing declares the class, in the namespace for a function's parameter and in the
block for a block scope use ([basic.lookup.elab] p2, `#!case BasicLookupElaborated`).

Two programs that C++14 refuses are accepted: `struct TA` where `TA` is a typedef of a class
names the class ([dcl.type.elab] p2 refuses a typedef's name there), and `enum Undeclared* p;`
before any such enumeration is declared is taken as a pointer to an enumeration nothing defines
([basic.lookup.elab] p2 refuses an `enum` that finds nothing).

### Names after . and ->

<!-- tests BasicLookupMemberAccess BasicLookupConversionFunctionId
BasicConversionFunctionCalledByName -->

A name after `.` or `->` is looked up in the class of the object ([basic.lookup.classref] p2).  A
qualified one, `d.B::v` or `p->Base::v`, has its qualifier looked up in the object's class and
then where the expression is, so `Base`, a member typedef of the object's class, works; a member
template after a dependent object is written `t.template Size<char>()`; and a pseudo destructor's
type name (`i.~I()` for a typedef `I` of `int`) is looked up where the expression is, and the call
does nothing (`#!case BasicLookupMemberAccess`, [basic.lookup.classref] p3, p4).

The type in a conversion function's name, `s.operator I()`, is looked up in the object's class
first, then where the expression is ([basic.lookup.classref] p7,
`#!case BasicLookupConversionFunctionId`).  A conversion function called by its name is the one to
that type, a base's too, through a pointer and with a qualifier (`d.B::operator int()`)
(`#!case BasicConversionFunctionCalledByName`).

### Namespace names

<!-- tests BasicNamespaceNameLookup -->

The name in a `using` directive or after `=` in a namespace alias is looked up among namespaces
only: with a local `int A`, `namespace B = A;` and `using namespace A;` still find namespace `A`
([basic.lookup.udir] p1, `#!case BasicNamespaceNameLookup`).

## Program and linkage

<!-- tests BasicLinkageInternal BasicLinkageBlockScopeDeclarations
BasicLinkageConflictingTypesRefused BasicLinkageConflictingReturnRefused
BasicLinkageTypedefNameForUnnamedClass ExternLocal -->

A program is one or more units linked together ([basic.link] p1).  A name has *linkage* when
another declaration of it, in another scope or another unit, can mean the same thing
([basic.link] p2):

- **Internal linkage**: the same thing anywhere in its unit, and only there.  A variable,
  function or function template declared `static` at namespace scope; a `const` variable at
  namespace scope that isn't `volatile`, `extern` or declared `extern` before; everything in an
  unnamed namespace ([basic.link] p3, p4, `#!case BasicLinkageInternal`).
- **External linkage**: the same thing in every unit.  Any other function, variable, class,
  enumeration or template in a namespace; a class's members, when the class has external linkage; an
  unnamed class or enumeration given a name by `typedef` (`typedef struct { ... } T;`), which has
  the typedef's name for linkage ([basic.link] p4, p5, [dcl.typedef] p9,
  `#!case BasicLinkageTypedefNameForUnnamedClass`).
- **No linkage**: names in blocks (locals, local classes, local types), and anything else.

A function declared in a block, or a variable declared `extern` in a block, names the thing of the
innermost namespace around the block with that name, defined before or after
([basic.link] p6, p7, `#!case BasicLinkageBlockScopeDeclarations`, `#!case ExternLocal`), and if
the namespace's is `static`, the block's declaration names that one (`#!case BasicLinkageInternal`).
Every declaration of one variable or function must give it the same type, in a block too
([basic.link] p10): `int gx;` and `extern long gx;`, or `int F();` and `long F();`, are refused
(`#!case BasicLinkageConflictingTypesRefused`, `#!case BasicLinkageConflictingReturnRefused`).

### Linkage across units

<!-- tests TestCPPBasicLinkageAcrossUnits TestCPPBasicUnnamedNamespaceAcrossUnits
TestCPPCallsConstPerUnit -->

The compiler turns linkage into labels, and the linker joins units by the labels that are public
([Names](names.md), [Assembly Output](output.md#labels-public-and-local)):

| Linkage | What the compiler writes | What the linker does |
|---|---|---|
| External | a public (`.global`) label: `_` and the name, with its namespaces, class and, for a function, its parameters' types | joins every unit's use of the label to the one definition; two definitions don't link, unless each is in a COMDAT section (inline functions, templates' instances, vtables), when the first is kept |
| Internal | the same label, local to the unit's object; an unnamed namespace's names are `_Unnamed0__` and the name | never joins it to another object's |
| None | no label for a local or a parameter, which are in the frame; a static local gets a label local to the unit unless its function is shared ([names](names.md#static-locals)) | as internal |
| `extern "C"` | `_` and the name only | as external |

[basic.link] p10's rule across units needs no diagnostic, and the build gives none
(`#!case TestCPPBasicLinkageAcrossUnits`, on both processors):

- A variable's label is its name only, so a unit that declares `extern long gx;` links with one
  that defines `int gx;`, and reads four bytes where there are two (on the W65C816).
- A function's label holds its parameters' types but not its result.  So a unit that declares
  `long F();` for another's `int F()` links, and on the W65C816, where `long` is wider than `int`,
  reads the result wrongly.
- A unit that declares `int F(long)` for another's `int F(int)` fails to link, as the labels differ
  (`_F__Fl` is defined by no unit).
- Two units that each define `int gd` don't link: `Symbol is also defined in` the other unit.

Two units that each define `const int kSize` each read their own, and a `const` defined `extern` in
one is read from another (`#!case TestCPPCallsConstPerUnit`).  In a C build (C conversions) a file
scope `const` is public, as C gives it external linkage: a C unit's `const int kShared = 7;` is read
from another C unit's `extern const int kShared;`.

Two units may each declare a class of the same name in their unnamed namespace, and the classes are
two types.  Everything labelled by such a class is local to the unit: its member functions, its
vtable and type info ([Objects at Run Time](objects.md#labels-and-equality-across-units)), a
template's instance with it as an argument, with the instance's functions and static members, and
an `inline` function that takes it as a parameter
(`#!case TestCPPBasicUnnamedNamespaceAcrossUnits`, on both processors).

The compiler differs from C++14 here: a name declared `extern` (or plainly, for a function) and then
`static` is accepted, which C++14 refuses ([dcl.stc] p7).  `extern int b; static int b = 2;` makes
`b` internal, but `int F(); static int F() { ... }` leaves `F`'s label public.

## Start and termination

<!-- tests BasicStaticBeforeDynamicInitialisation BasicConstantInitialisationOfObjects
BasicConstantInitialisationTables BasicConstantInitialisationAfterExtern
BasicConstantInitialisedIsNoConstantRefused
BasicDynamicInitialisationOrder GlobalObjects -->

The rules are here; how the start-up code does them is on [Start-up and Exit](startup.md).

A program starts by calling the global `main` ([basic.start.main] p1).  `main` returns `int`, takes
no parameters or `(int argc, char* argv[])`, isn't called or named by the program, and isn't
`static`, `inline`, `constexpr` or deleted ([basic.start.main] p2, p3).  Its label is `_main`,
public, on both processors.  Returning from `main` leaves it as any function is left, then does
what [`exit`] does with the value; falling off its end returns 0 ([basic.start.main] p5).  Calling
[`exit`] destroys no automatic object ([basic.start.main] p4).  A program the HCP65 kernal runs is
given its command line as `main`'s arguments; the compiler's own start-ups give none
([`main`'s arguments](startup.md#mains-arguments)).  The compiler takes some forms of `main` C++14
refuses ([the forms refused and accepted](startup.md#forms-refused-and-accepted)).

Variables with static storage are first zero, then initialised ([basic.start.init] p2):

- **Constant initialisation** comes first, before any code runs: a constant expression's value, an
  address of an object with static storage (a pointer to one, a reference bound to one, a table of
  them), and an object made by a `constexpr` constructor from constants, with a destructor or not
  (`#!case BasicConstantInitialisationOfObjects`, `#!case BasicConstantInitialisationTables`).  A
  variable declared `extern` before its definition, or a static member defined after its class, is
  initialised so too (`#!case BasicConstantInitialisationAfterExtern`).  So a dynamic
  initialiser that reads a variable defined later in its unit reads its constant value
  (`#!case BasicStaticBeforeDynamicInitialisation`).
- **Dynamic initialisation** is everything else, a class object's constructor call
  (`#!case GlobalObjects`) or an initialiser that calls a function.  A unit's are done in the
  order of their definitions (`#!case BasicDynamicInitialisationOrder`), except a template's
  instance's static data members, which C++14 leaves unordered and the compiler makes after the
  unit's own.  Across units the order is unspecified; the compiler's is link order
  ([order within a unit and across units](startup.md#order-within-a-unit-and-across-units)).

An object that is constant initialised but isn't `constexpr` is still no constant: a constant
expression can't read it, so `constexpr int k = p.v;` is refused
(`#!case BasicConstantInitialisedIsNoConstantRefused`, [expr.const] p2).

Every dynamic initialisation is done before `main`'s first statement, which [basic.start.init] p4
allows.  Objects with static storage are destroyed after `main` returns or [`exit`] is called, in
the reverse of the order they were made, and the [`atexit`] functions are called in that order with
them ([basic.start.term] p1, p3, [the order of destruction](startup.md#order-of-destruction)).
[`abort`] and [`_Exit`] destroy nothing ([basic.start.term] p5).

C++14 keeps a variable with static storage whose initialisation or destructor has an effect even
if nothing uses it ([basic.stc.static] p2).  The compiler leaves out a global nothing refers to,
and with it its constructor and destructor, unless it is marked `used` or the program is built to
keep them ([unused objects](startup.md#unused-objects)).

## Storage duration

An object's storage lasts for one of four durations ([basic.stc] p1):

| Duration | What has it | The storage |
|---|---|---|
| Static | globals, namespace members, static data members, static locals | the program's data, for the whole run |
| Thread | `thread_local` variables | each thread's own copy on the W65C816 ([Start-up and Exit](startup.md#each-threads-own)); the program's data on the 65C64, which has one thread |
| Automatic | locals and parameters not `static`, `thread_local` or `extern` | the function's frame, from the block's entry to its exit |
| Dynamic | objects made by `new` | what the allocation function gives, until it is deallocated |

A subobject, a base or a member, has its complete object's duration ([basic.stc.inherit] p1).

### Static and thread

<!-- tests ThreadLocal -->

A variable with static storage lives for the whole run, and is made as [Start and
termination](#start-and-termination) says; a static local is made the first time control passes its
declaration ([stmt.dcl] p4, [Objects at Run Time](objects.md#static-local-guards)).

A `thread_local` variable has thread storage ([basic.stc.thread] p1): a `thread_local` global is
made as its thread starts, a `static thread_local` local the first time its thread passes its
declaration, and each keeps its value from call to call (`#!case ThreadLocal`).  On the W65C816
each thread the kernal starts has its own copy of them all
([Start-up and Exit](startup.md#each-threads-own)); on the 65C64, which runs one thread, a
`thread_local` variable is a global with one copy.  The first thread's destructors run at exit,
before the other objects' ([the order of destruction](startup.md#order-of-destruction)), and
another thread's as it ends.

### Automatic

<!-- tests BasicAutomaticStorage BasicGotoDestroysWhatItLeaves -->

A local lasts from its declaration to the end of its block, however the block is left: by its
end, `return`, `break`, `continue`, `goto` or an exception ([basic.stc.auto] p1).  Each call has
its own, so a recursive function's locals are apart at each depth, and an object whose making or
destroying has an effect is made and destroyed though nothing else uses it
([basic.stc.auto] p3, `#!case BasicAutomaticStorage`).  A `goto` out of blocks destroys their
objects, last made first, forwards and backwards; a `goto` back to before a declaration destroys
the object and makes it again (`#!case BasicGotoDestroysWhatItLeaves`, [stmt.jump] p2).  Where a
local is in the frame is on [Calling Conventions](calling.md).

### Dynamic: allocation and deallocation functions

<!-- tests BasicAllocationFunctions BasicAllocationFirstParameterRefused
BasicAllocationReturnRefused BasicDeallocationFirstParameterRefused
BasicAllocationInNamespaceRefused BasicAllocationStaticRefused BasicDeallocationInNamespaceRefused
BasicNewZeroBytes BasicAllocationAligned BasicClassDeleteOneParameterUsual
TestCPPBasicInvalidPointerValues -->

`new` gets its storage from an *allocation function*, `operator new` or `operator new[]`, and
`delete` gives it back with a *deallocation function*, `operator delete` or `operator delete[]`
([basic.stc.dynamic] p1).  A program may define its own, global or as a class's static members,
and `new` and `delete` then call them (`#!case BasicAllocationFunctions`):

- An allocation function returns `void*` and takes a [`size_t`] first, the bytes wanted, with no
  default argument; more parameters make a placement form, called by `new (args) T`
  ([basic.stc.dynamic.allocation] p1).  One returning anything else, or taking another type first,
  is refused (`#!case BasicAllocationReturnRefused`, `#!case BasicAllocationFirstParameterRefused`).
- A deallocation function returns `void` and takes a `void*` first
  ([basic.stc.dynamic.deallocation] p2); one taking another type is refused
  (`#!case BasicDeallocationFirstParameterRefused`).
- Either is a class's member or the global namespace's, and a global one isn't `static`: one
  declared in another namespace, or `static`, is refused
  (`#!case BasicAllocationInNamespaceRefused`, `#!case BasicDeallocationInNamespaceRefused`,
  `#!case BasicAllocationStaticRefused`).  [`CCPPFunctionDeclarer::CheckSignature`] checks these.

The *usual* deallocation function, the one `delete` calls, is the one with one parameter.  For a
class that declares no one parameter form it is its two parameter `operator delete(void*, size_t)`,
which is given the object's size.  A class with both has the one parameter form called
([basic.stc.dynamic.deallocation] p2, `#!case BasicClassDeleteOneParameterUsual`).

An allocation of zero bytes that succeeds gives a pointer that isn't null and differs from every
other one still allocated, from `::operator new(0)` and from `new int[0]`
([basic.stc.dynamic.allocation] p2, `#!case BasicNewZeroBytes`).  What an allocation function gives
is aligned for any object of fundamental alignment: Libc65's are aligned to 8 on both processors
(`#!case BasicAllocationAligned`, [alignment](#alignment)).  When there is no memory Libc65's
`operator new` calls the new handler and tries again, and without one throws [`std::bad_alloc`], or
returns null in a program built without exceptions ([Language Support Library](library.md)).
Libc65's global functions are weak, so a program's own replace them.

C++14 declares the global functions in every unit without a header ([basic.stc.dynamic] p2).
The compiler knows them for `new` and `delete` expressions, so `new int` needs no header, but not
as names: a call by name, `::operator new(4)` or `::operator delete(p)`, is refused unless `<new>`
is included or the program declares them, as `#!case BasicNewZeroBytes` does.

A pointer whose storage was deallocated has an *invalid pointer value*.  Reading through one, or
deallocating it again, is undefined; any other use is implementation-defined
([basic.stc.dynamic.deallocation] p4).  Here the pointer keeps its bits: it can be copied,
compared and printed as before, and nothing traps.  After `delete q`, `(unsigned long)q` is what it
was, and a copy of `q` compares equal to it (`#!case TestCPPBasicInvalidPointerValues`, on both
processors).

### Safely-derived pointers

C++14 lets an implementation have *strict pointer safety*, where only a pointer that was derived
safely from what `new` gave, and not hidden in an integer or in pieces, keeps its object reachable
([basic.stc.dynamic.safety] p4).  The compiler's is *relaxed pointer safety*: nothing collects
memory, so a pointer converted to an integer, changed and changed back, and used, reaches its object
as before: an `int*` XORed with `0x5A5A5A5A` as an `unsigned long`, the pointer set to 0, and the
integer XORed back, reads the 7 it pointed to (`#!case TestCPPBasicInvalidPointerValues`).  Libc65
has no `<memory>`, so `std::declare_reachable`, `std::undeclare_reachable`,
`std::declare_no_pointers`, `std::undeclare_no_pointers` and `std::get_pointer_safety` aren't there.

## Object lifetime

<!-- tests BasicLifetimeReuse -->

An object's lifetime starts when its storage is there and its initialisation is done, and ends
when its destructor's call starts or its storage is reused or given back ([basic.life] p1).  A
program may end an object's life by calling its destructor, `c.~C()`, and may make a new object
in its storage with a placement `new`; if the new object has the old one's type, isn't `const`
and isn't a base, the old object's name, pointers and references then reach the new one
([basic.life] p4, p7).  In `#!case BasicLifetimeReuse` a class object, an `int` and a local
class object are each made again in place and read through their own names.

Using an object outside its lifetime is undefined, and the compiler neither checks nor relies on
it: a destroyed object's bytes are as its destructor left them.  A local whose destructor was
called by hand is destroyed again at the end of its block, so a new object must be made in its
storage first, as the case does.

## Types

The types are the fundamental types, the compound types made from them, and their `const` and
`volatile` versions ([basic.types]).  Their sizes, ranges, representations and alignments on each
processor are on [Data Layout](data.md); this section gives the rules a program sees.

### Object and value representation

<!-- tests BasicTriviallyCopyable BasicObjectRepresentation -->

An object of type `T` is `sizeof(T)` bytes, which, read as `unsigned char`, are its *object
representation*; the bits that hold its value are its *value representation* ([basic.types] p4).
Every bit of an integer is a value bit, so an `int` of 1 has one byte of 1 and the rest zero, and
`~0u` is all bytes 255 (`#!case BasicObjectRepresentation`).  A class may have padding bytes, which
hold no value ([Data Layout](data.md#class-layout)).

The bytes of a *trivially copyable* object copied into a `char` array and back, or into another
object of its type, give it the same value ([basic.types] p2, p3, `#!case BasicTriviallyCopyable`).

### Incomplete types

<!-- tests BasicIncompleteTypes BasicIncompleteClassObjectRefused BasicIncompleteArraySizeofRefused
BasicIncompleteClassMemberRefused BasicClassCompleteWhereDefined -->

A class declared and not yet defined, an array of unknown bound, an array of an incomplete type and
`void` are *incomplete* ([basic.types] p5, p6).  A pointer to an incomplete class can be made,
compared and passed, and an `extern` array of unknown bound declared, and both are completed by a
later definition (`#!case BasicIncompleteTypes`).  Where a type must be complete, an object of it,
`sizeof` of it, or a member reached through it, the compiler refuses the incomplete type
(`#!case BasicIncompleteClassObjectRefused`, `#!case BasicIncompleteArraySizeofRefused`,
`#!case BasicIncompleteClassMemberRefused`).  A class is complete after its closing brace, and
already in its member functions' bodies, which may use a nested class defined after them
([class.mem] p2, `#!case BasicClassCompleteWhereDefined`).

### Literal types

<!-- tests BasicLiteralTypes BasicNonLiteralConstexprRefused -->

A *literal type* is one a `constexpr` function may take or return, and a `constexpr` variable have:
`void` (for a function's result only), a scalar, a reference, an array of literal types, and a class
with a trivial destructor whose bases and non-static members are of literal types and that is an
aggregate or has a `constexpr` constructor that isn't a copy or move constructor ([basic.types] p10,
`#!case BasicLiteralTypes`).  A `constexpr` variable of a class with a destructor of its own is
refused (`#!case BasicNonLiteralConstexprRefused`).  What a constant expression may do is on
[Constant Expressions](constants.md).

### Fundamental types

<!-- tests BasicFundamentalTypes BasicVoid BasicVoidObjectRefused BasicSizeofVoidRefused
DistinctChars DistinctIntLong DistinctShortInt DistinctWideChars DistinctSpecialisation IntegerTypes
LongLongArithmetic LiteralTypes NullPointerType NullPointerOwnType SizeTypes EnumUnderlyingKinds -->

The fundamental types are ([basic.fundamental]):

- the narrow characters, `char`, `signed char` and `unsigned char`: one byte each, aligned alike,
  and three different types; `char` holds negative values here, as `signed char` does
  ([basic.fundamental] p1, `#!case DistinctChars`);
- the signed integers `signed char`, `short`, `int`, `long` and `long long`, each at least as wide
  as the one before, and an unsigned type of the same size for each, whose arithmetic is modulo
  2<sup>n</sup> ([basic.fundamental] p2 to p4, `#!case BasicFundamentalTypes`).  There are no
  extended integer types.  `long long` is 64 bits on both processors (`#!case IntegerTypes`,
  `#!case LongLongArithmetic`);
- `wchar_t`, `char16_t` and `char32_t`, three distinct types, each with the size, signedness and
  alignment of an integer type, its *underlying type* ([basic.fundamental] p5,
  `#!case DistinctWideChars`): `unsigned short` for `wchar_t` and `char16_t` on both processors,
  and for `char32_t` `unsigned int` on the 65C64 and `unsigned long` on the W65C816;
- `bool`, which holds `true` or `false`, 1 or 0 when it takes part in arithmetic
  ([basic.fundamental] p6);
- `float`, `double` and `long double` ([basic.fundamental] p8): IEEE 754 single and double, with
  `long double` a `double` but a type of its own;
- `void`, an incomplete type no object has: `void v;` and `sizeof(void)` are refused
  (`#!case BasicVoidObjectRefused`, `#!case BasicSizeofVoidRefused`).  An expression of type `void`
  (a call of a `void` function, a cast to `void`) may be used only as a statement, an operand of
  `,`, the second or third operand of `?:`, or in a `void` function's `return` ([basic.fundamental]
  p9, `#!case BasicVoid`);
- `std::nullptr_t`, the type of `nullptr`, a type of its own and not `void*`: it converts to any
  pointer or pointer to a member, and has a pointer's size ([basic.fundamental] p10,
  `#!case NullPointerType`, `#!case NullPointerOwnType`).

Each is a type of its own however wide it is: `int` and `long` are different types on the 65C64,
where both are 32 bits, as are `short` and `int` on the W65C816, where both are 16.  They overload
(`#!case DistinctIntLong`, `#!case DistinctShortInt`) and select different specialisations of a
template (`#!case DistinctSpecialisation`).

A literal's type is fixed by its form: `'a'` is a `char`, `L'a'` a `wchar_t`, `u'a'` a `char16_t`,
`U'a'` a `char32_t`, `1L` a `long`, `1UL` an `unsigned long`, and `u"ab"`, `U"ab"` and `L"ab"`
arrays of the three wide types (`#!case LiteralTypes`, [Lexical Conventions](lexical.md)).
`sizeof` and [`offsetof`] give a [`size_t`] and the difference of two pointers a [`ptrdiff_t`]
(`#!case SizeTypes`): `unsigned int` and `long` on the W65C816, `unsigned int` and `int` on the
65C64.  An enumeration with a fixed underlying type has that type, whichever integer type is named
(`#!case EnumUnderlyingKinds`, [dcl.enum] p5); the type of one without is on
[Data Layout](data.md#enumerations).

The sizes and ranges of each type on each processor are in the table at
[Data Layout](data.md#fundamental-types).

### Compound types

<!-- tests BasicCompoundTypes -->

The compound types are arrays, functions, pointers, references, classes, unions, enumerations and
pointers to members ([basic.compound] p1).  A `void*` holds any object pointer and gives it back
unchanged, and has a `char*`'s size and alignment; a pointer to a `const` or `volatile` type has a
pointer's size; and a pointer to a standard layout class's object and a pointer to its first member
are the same address ([basic.compound] p3, p4, [class.mem] p19, `#!case BasicCompoundTypes`).  Every
pointer, to an object or a function, is 4 bytes on both processors, as
[Data Layout](data.md#pointers-and-references) says with their representations.

### cv-qualifiers

<!-- tests BasicCvQualifiers BasicConstArrayElementRefused TempPartialConstArray -->

Each type has a `const`, a `volatile` and a `const volatile` version: different types, with the
same size and alignment as it ([basic.type.qualifier] p1).  The order the qualifiers are written in
doesn't matter, and they may be added at every level of a pointer
(`const int* const* cpp = &p;`).  A `const` object's members are `const`, but for `mutable` ones,
which may be changed (`#!case BasicCvQualifiers`).

A qualifier on an array type is its elements': `const A a` for `typedef int A[2]` is an array of
`const int`, and assigning to an element is refused ([basic.type.qualifier] p2,
`#!case BasicConstArrayElementRefused`).  The array is then a `const` type itself (CWG 1059,
[basic.type.qualifier] p5), so `const T` in a partial specialisation matches `const int[2]` with
`T` as `int[2]`, and `const T[3]` matches `const int[3]` more closely
(`#!case TempPartialConstArray`).  What a `volatile` access does is under [volatile](#volatile).

### Integer conversion rank

<!-- tests ArithmeticTypes DistinctPromotionRank -->

Each integer type has a *rank*, which decides the promotions and the usual arithmetic conversions
([conv.rank] p1):

1. `bool`, lowest;
2. `char`, `signed char` and `unsigned char`;
3. `short` and `unsigned short`;
4. `int` and `unsigned int`;
5. `long` and `unsigned long`;
6. `long long` and `unsigned long long`, highest.

`wchar_t`, `char16_t` and `char32_t` have their underlying types' ranks.  C++14 gives an enumeration
none; an unscoped one is promoted to an integer type before a rank is needed ([conv.prom] p3, p4).
The ranks go by the type, not its size: `int` outranks `short` on the W65C816, where they are both
16 bits, and `long` outranks `int` on the 65C64.  An operand of a type ranked below `int` is
promoted to `int` if `int` holds all its values, else to `unsigned int`; a short `+s`, a `char` sum
and an unscoped enumeration with a fixed type below `int` are `int`, and `l + s` is `long`
(`#!case ArithmeticTypes`, `#!case DistinctPromotionRank`, [conv.prom] p1).

Since `int` is 16 bits on the W65C816, the same program's types differ:

| Expression | W65C816 | 65C64 |
|---|---|---|
| `+us` (`unsigned short`), `+c` (`char16_t`), `+w` (`wchar_t`) | `unsigned int` | `int` |
| `s + us` (`short` and `unsigned short`) | `unsigned int` | `int` |
| `+c32` (`char32_t`) | `unsigned long` | `unsigned int` |
| `l + u` (`long` and `unsigned int`) | `long` | `unsigned long` |

The conversions themselves are on [Standard Conversions](conversions.md).

## Value categories

<!-- tests BasicValueCategories BasicAssignToPrvalueRefused BasicAddressOfPrvalueRefused -->

Each expression is an *lvalue*, an *xvalue* or a *prvalue* ([basic.lval] p1):

- an lvalue names an object or function: a variable, a call of a function returning an lvalue
  reference, `++a`, a string literal;
- an xvalue is an object near the end of its life: a call returning an rvalue reference,
  `static_cast<int&&>(a)`, a member of a class prvalue (`MakeS().m`);
- a prvalue is a value that isn't an object's: a literal, `a + 1`, `a++`, a call returning a
  value.

`decltype` of the expression in parentheses shows which: `T&` for an lvalue, `T&&` for an xvalue
and `T` for a prvalue (`#!case BasicValueCategories`).  A prvalue of a scalar type can't be
assigned to or have its address taken (`#!case BasicAssignToPrvalueRefused`,
`#!case BasicAddressOfPrvalueRefused`), but a class prvalue's member functions may change it, and
`MakeS() = MakeS()` calls its assignment ([basic.lval] p5).

### Reaching an object through another type

<!-- tests BasicAliasing -->

A program may read and write an object only through a glvalue of the object's type, its signed or
unsigned counterpart, a `const` or `volatile` version of those, an aggregate or union holding one,
a base class, or `char` and `unsigned char`; access through anything else is undefined
([basic.lval] p10).  So `int` through `unsigned*`, and any object's bytes through
`unsigned char*`, work (`#!case BasicAliasing`).

## Alignment

<!-- tests BasicAlignment BasicAlignasObjects BasicAlignasAfterExtern BasicAlignmentLocals
BasicAlignmentNotPowerOfTwoRefused BasicAlignmentLocalNotPowerOfTwoRefused -->

Each object type has an *alignment*: the addresses an object of it may have are multiples of it
([basic.align] p1).  `alignof` gives it; an array's is its element's, and a class's is its
strictest member's or base's, and its size a multiple of it, so its array's elements are each
aligned (`#!case BasicAlignment`).  A *fundamental alignment* is at most `alignof(std::max_align_t)`
([basic.align] p2): Libc65's [`max_align_t`] is `long long`, so it is 1 on the W65C816 and 4 on the
65C64.  Larger ones are *extended alignments* ([basic.align] p3).

Every alignment is a power of two; `alignas` of any other value is refused, on a class and on a
local (`#!case BasicAlignmentNotPowerOfTwoRefused`,
`#!case BasicAlignmentLocalNotPowerOfTwoRefused`, [basic.align] p4).

`alignas` gives an extended alignment, of any power of two, to a class, a member or a variable
(global, static or local), and the object is placed at it.  `#!case BasicAlignasObjects` shows
`alignas(16)` on a global, `alignas(8)` on a local and on a static local, and alignment through a
class's or a member's `alignas`.  One on a variable's definition counts where an earlier `extern`
declaration has none (`#!case BasicAlignasAfterExtern`).  Locals are aligned at every depth of call,
after any number of bytes of other locals (`#!case BasicAlignmentLocals`).

Libc65's allocation functions give 8, so a `new` of a type aligned more strictly than 8 is refused
where it is written ([Casts and Memory](casts-and-memory.md#alignment)).

The two processors' alignments differ: on the W65C816 every type's `alignof` is 1, and on the 65C64
the type's size up to 4, with members aligned as MSVC aligns them.  The table and the placement of
globals, locals and members are on [Data Layout](data.md#alignment).

## volatile

<!-- tests VolatileObjects TestCPP816VolatileByteAtAddress TestCPP65VolatilePoll
TestCPP65VolatileAccesses TestCPPVolatileWidths -->

A program's observable behaviour includes its accesses to `volatile` objects: each is done as the
abstract machine does it ([intro.execution] p8), and reading or writing one is a side effect
([intro.execution] p12).  What an access is, is the implementation's to say ([dcl.type.cv] p6).
The compiler's promise is the same on both processors:

- Every read and write of a `volatile` object, or through a pointer or reference to a `volatile`
  type, is done, as many times as written and in the order written.  Two reads of one object
  aren't merged, a read whose value is unused isn't removed, and two writes aren't merged into the
  last (`#!case VolatileObjects`, `#!case TestCPP816VolatileAccesses`,
  `#!case TestCPP65VolatileAccesses`).
- A read in a loop is done each time round: it is never taken out of the loop as an invariant, so
  a loop polling a register sees it change (`#!case TestCPP816VolatilePoll`,
  `#!case TestCPP65VolatilePoll`), through a local pointer, a pointer in a structure, or a
  `volatile` global pointer.
- A member of a `volatile` object is `volatile` (registers laid out as a structure), and a
  compound assignment or `++` of a `volatile` object is one read and one write
  (`#!case TestCPP816VolatileStructAndCompound`).
- An object is accessed at its type's width.  A `volatile` byte read through a constant address
  cast to `volatile unsigned char*`, a device's register, reads one byte
  (`#!case TestCPP816VolatileByteAtAddress`).

How wide one access is depends on the processor (`#!case TestCPPVolatileWidths` counts the
instructions that touch a 16, a 32 and a 64 bit object, written and read, on each):

| Object | W65C816 | 65C64 |
|---|---|---|
| 8 bits | one 8 bit access | one 8 bit access |
| 16 bits | one 16 bit instruction: two byte accesses, the low byte first | one instruction |
| 32 bits | two 16 bit instructions, the low word first | one instruction |
| 64 bits | four 16 bit instructions, the lowest word first | one instruction |
| A bit-field | its whole unit read, and written back when it is assigned | the same |

An interrupt is taken between two instructions, so on the W65C816 an interrupt handler can see a
32 or 64 bit `volatile` object half written.  An object shared with one should be 8 or 16 bits, or
the main program should mask interrupts while it writes the object.

The tests run each processor against a simulated device that counts each access: on the W65C816
(`#!case TestCPP816VolatilePoll`) and the two after it, which [the W65C816](../w65c816.md) page
holds, and on the 65C64 (`#!case TestCPP65VolatilePoll`, `#!case TestCPP65VolatileAccesses`), the
same programs, which find the same counts.

`volatile` orders only the `volatile` accesses: ordinary objects' reads and writes around them may
still be moved, merged or left out.  An object an interrupt handler shares with the program, in
either direction, should be `volatile` itself.

## Left to the implementation

What C++14 leaves to the implementation in this clause, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [basic.start.main] p1 | Whether a freestanding program needs `main`, and how it starts and ends | It needs `main`: the start-up calls `_main` ([Start-up and Exit](startup.md)) |
| [basic.start.main] p2 | Other forms of `main` | None by design; some forms C++14 refuses aren't refused ([forms refused and accepted](startup.md#forms-refused-and-accepted)).  Under the kernal `main` is given the command line, and the compiler's own start-ups give it no arguments ([`main`'s arguments](startup.md#mains-arguments)) |
| [basic.start.main] p3 | `main`'s linkage | External: the public label `_main`, not mangled |
| [basic.start.init] p2 | The order of dynamic initialisation across units, and of templates' static data members | Link order; a unit's instances after its own globals |
| [basic.start.init] p4, p5 | Whether dynamic initialisation is done before `main` | All of it, the first thread's `thread_local` variables too; another thread's are made as it starts |
| [basic.stc.dynamic.deallocation] p4 | A use of an invalid pointer value other than reading through it or deallocating it | It keeps its bits and behaves as any pointer; nothing traps |
| [basic.stc.dynamic.safety] p4 | Relaxed or strict pointer safety | Relaxed |
| [basic.types] p4 | The value representation of a trivially copyable type | Every bit of an integer is a value bit ([object and value representation](#object-and-value-representation)) |
| [basic.align] p1 | Each type's alignment | [Data Layout](data.md#alignment) |
| [basic.fundamental] p1 | Whether `char` holds negative values | It does: signed, -128 to 127 |
| [basic.fundamental] p2 | The integer types' sizes; extended integer types | [Data Layout](data.md#fundamental-types); no extended types |
| [basic.fundamental] p5 | The underlying types of `wchar_t`, `char16_t`, `char32_t` | `unsigned short`, `unsigned short`, and `unsigned int` on the 65C64 or `unsigned long` on the W65C816 |
| [basic.fundamental] p8 | The floating types' representations | IEEE 754 single and double; `long double` is a double ([floating point](data.md#floating-point)) |
| [basic.compound] p3 | A pointer's representation | 4 bytes; on the W65C816 a 24 bit address with a zero top byte |
| [basic.align] p3 | Whether extended alignments are supported, and where | Any power of two, on classes, members and variables of every storage duration but dynamic |
| [basic.align] p4 | The valid alignments past the fundamental types' | Every power of two |
| [dcl.type.cv] p6 | What an access to a `volatile` object is | Each read and write as written, at the type's width ([volatile](#volatile)) |

## Where the compiler differs

The compiler differs from C++14 in this clause in these places, each said in its section:

- It accepts what C++14 refuses: an elaborated type specifier naming a typedef, or an `enum` that
  finds no enumeration ([elaborated type specifiers](#elaborated-type-specifiers)), and a name
  declared without `static` and then with it ([linkage across units](#linkage-across-units)).
- It refuses what C++14 takes: `::operator new` and `::operator delete` called by name in a unit
  that doesn't include `<new>` or declare them
  ([allocation functions](#dynamic-allocation-and-deallocation-functions)).
- A global nothing refers to is left out with its constructor and destructor, where C++14 keeps a
  variable whose initialisation has an effect ([start and termination](#start-and-termination)).
- Some forms of `main` are accepted that C++14 refuses
  ([Start-up and Exit](startup.md#forms-refused-and-accepted)), and outside the kernal a `main`
  with parameters isn't given its arguments ([`main`'s arguments](startup.md#mains-arguments)).

## Not supported

- More than one thread on the 65C64: a `thread_local` variable is a global with one copy.
- On the W65C816, a `thread_local` reference bound to a temporary, which is refused, so thread
  storage is not complete there ([Start-up and Exit](startup.md#each-threads-own)).
- The pointer safety functions, which Libc65 doesn't have.
- Extended alignments in dynamic storage.
