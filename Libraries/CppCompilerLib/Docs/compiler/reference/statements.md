# Statements

The statements of C++14's clause 6: labels; expression statements; blocks; `if` and `switch`; the
loops; `break`, `continue`, `return` and `goto`; declarations in a block; and how a statement that
could be read two ways is read.  Each rule is given in this page's own words with its N4140
section; then what N4140 leaves to the implementation and the compiler's answer; where the compiler
differs from C++14; and what it doesn't support.  What a name declared in a statement
can see and hide is on [Basic Concepts](basic.md#block-scope); how an exception leaves a block,
and `try`, are on [Exception Handling](exceptions.md); the conversions a condition makes are on
[Standard Conversions](conversions.md#conversion-sequences).

The two processors differ in only one thing here: a `switch` compares its value at the width of
its promoted type, so a `switch` on an `int` compares 16 bits on the W65C816 and 32 on the 65C64.
Every case on this page returns the same value on both.

## Kinds of statement

<!-- tests TestCppParserStatements TestCPP65GeneratorStatements TestCPP816Statements Loops -->

The compiler takes every statement of C++14: labelled, expression, compound, selection (`if`,
`switch`), iteration (`while`, `do`, `for` and the range-based `for`), jump (`break`, `continue`,
`return`, `goto`) and declaration statements, and `try` blocks
(`#!case TestCppParserStatements`, `#!case TestCPP65GeneratorStatements`, `#!case Loops`).  An
`asm("text");` statement is an extension, on [Extensions](extensions.md#asm).

An attribute before a statement is taken and does nothing: `[[fallthrough]];` between two cases and
`[[likely]] if (...)` compile to the statements without them (`#!case TestCPP816Statements`,
[Extensions](extensions.md#attributes)).  The same test also checks some layouts with `alignas`,
which [Data Layout](data.md) gives.

## Labelled statements

<!-- tests StmtLabelOwnNames StmtCaseOutsideSwitchRefused StmtDefaultOutsideSwitchRefused
StmtLabelAtBlockEndRefused StmtJumpRulesKept -->

A statement may have labels before it: a name followed by `:`, which a `goto` names, or a `case` or
`default` label ([stmt.label] p1).  A label's name is apart from every other kind of name, so a
variable and a label may share one (`#!case StmtLabelOwnNames`), and a label is known in the whole
function it is in ([Basic Concepts](basic.md#function-scope)).

A label belongs to a statement, so one can't end a block: `{ L: }` is refused
(`#!case StmtLabelAtBlockEndRefused`), and `{ L: ; }`, with a null statement, is taken
(`#!case StmtJumpRulesKept`).  A declaration is a statement, so a label may come before one.  A
`case` or `default` label may only be in a `switch`'s statement ([stmt.label] p2,
`#!case StmtCaseOutsideSwitchRefused`, `#!case StmtDefaultOutsideSwitchRefused`).

## Expression statements

<!-- tests StmtExpressionStatement -->

An expression followed by `;` is worked out for what it does, and its value is thrown away
([stmt.expr] p1; what that means for a `volatile` object is under
[Discarded values](expressions.md#discarded-values)).  The expression is a full expression: the
temporaries it makes are destroyed at its `;`.  A `;` alone is a null statement, which does nothing:
an empty body of `if`, `else` or `for(;;)` (`#!case StmtExpressionStatement`).

## Compound statements

<!-- tests StmtCompoundScope -->

Statements in braces are one statement, a block ([stmt.block] p1).  A name declared in a block is
known to the end of the block and hides the same name outside it; a block nested inside may declare
it again; and after the block the outer name is seen again (`#!case StmtCompoundScope`).  What
happens to a block's objects when it is left is under [Leaving a block](#leaving-a-block).

## Conditions and substatements

<!-- tests StmtSubstatementIsBlock StmtSubstatementNameEndsRefused StmtIfConditionScope
StmtConditionContextual StmtConditionArrayRefused StmtWhileConditionNameEndsRefused
StmtConditionObjectLifetimes StmtDoConditionDeclarationRefused -->

The statement an `if`, `else`, `switch`, `while`, `do` or `for` controls is a block of its own even
without braces ([stmt.select] p1, [stmt.iter] p2): `if (x) int x = 2;` declares an `x` that ends
with the statement, so the `x` outside is seen after it (`#!case StmtSubstatementIsBlock`), and a
name so declared can't be used after the statement (`#!case StmtSubstatementNameEndsRefused`).

The condition of an `if`, `switch`, `while` or `for` is an expression, or a declaration of one
variable with an initialiser written after `=` or in braces ([stmt.select] p1, p2).  The variable
isn't an array or a function (`#!case StmtConditionArrayRefused`).  The condition of a `do` is an
expression only: `while (int x = 0)` after a `do` is refused ([stmt.iter] p1,
`#!case StmtDoConditionDeclarationRefused`).

A variable declared in a condition is known from its declaration to the end of the statement, both
of an `if`'s branches included ([stmt.select] p3, `#!case StmtIfConditionScope`), and not after it
(`#!case StmtWhileConditionNameEndsRefused`).  It can't be declared again in the outermost block of
the statement it controls ([Basic Concepts](basic.md#block-scope)).

An `if`'s, `while`'s or `for`'s condition is converted to `bool` as `bool t(e);` would be: a class's
`explicit operator bool` is used ([stmt.select] p4).  A declared variable is converted so, and the
result is its value (`#!case StmtConditionContextual`).  A `switch`'s condition is converted to an
integer instead ([below](#condition)).

How long a condition's object lives depends on the statement ([stmt.select] p3, [stmt.while] p2,
[stmt.for] p1, `#!case StmtConditionObjectLifetimes`):

| Statement | The condition's object |
|---|---|
| `if`, `switch` | Made once, and destroyed when the whole statement ends, after the `else`. |
| `while` | Made each time round before the test, and destroyed at the end of each time round: after the body, by a `continue` or a `break`, and when the condition is false. |
| `for` | As a `while`'s, but it lives through the step: a `continue` goes to the step with it living, and it is destroyed after the step. |

## if

An `if` runs its first statement when its condition is true, and its `else` statement, if it has
one, when it is false ([stmt.if] p1).  An `else` belongs to the nearest `if` before it that has no
`else` of its own: `if (a) if (b) s1; else s2;` runs `s2` when `a` is true and `b` false.

## switch

<!-- tests StmtSwitchPromotion StmtSwitchDuplicateCaseRefused StmtSwitchDuplicateConvertedRefused
StmtSwitchTwoDefaultsRefused StmtSwitchNonConstantCaseRefused StmtSwitchDeclaredObjectCondition
StmtSwitchNestedCases StmtSwitchConditionOnce StmtSwitchScopedEnum StmtSwitchClassCondition
BasicSwitchFloatConditionRefused SwitchLongLong StmtSwitchCaseNegativeUnsignedRefused
StmtSwitchCaseWiderThanCondition StmtCaseRangeRefused -->

### Condition

A `switch`'s condition is of an integer or enumeration type, or an object of a class with exactly
one conversion function to one that isn't `explicit`, which converts it ([stmt.switch] p2, [conv]
p5).  The compiler takes only a conversion to an integer or an unscoped enumeration.  A class's
object may be named in the condition or declared there; a declared variable is known in the body
(`#!case StmtSwitchClassCondition`, `#!case StmtSwitchDeclaredObjectCondition`).  A floating point
or pointer condition is refused, a declared one too (`#!case BasicSwitchFloatConditionRefused`), and
so is a class with two conversion functions to integers or only an explicit one
([Standard Conversions](conversions.md#conversion-sequences)).

The condition is then promoted: a `bool`, `char` or `unsigned char` becomes an `int`
(`#!case StmtSwitchPromotion`), an unscoped enumeration the type it promotes to, and a scoped
enumeration stays itself (`#!case StmtSwitchScopedEnum`).  A `long long` condition is compared as 64
bits on both processors (`#!case SwitchLongLong`).  The condition is worked out once, and its
temporaries are destroyed before it is compared with the cases (`#!case StmtSwitchConditionOnce`).

### Case values

Each `case` value is a constant expression, converted to the promoted type of the condition
([stmt.switch] p2).  A value that isn't a constant is refused
(`#!case StmtSwitchNonConstantCaseRefused`), and so is one that the conversion would change:
`case -1:` in a `switch` on an `unsigned int` (`#!case StmtSwitchCaseNegativeUnsignedRefused`).  A
value the promoted type holds is taken though the condition's own type can't: `case 300:` in a
`switch` on a `char` is compared with the `char` promoted to `int`, so it never matches
(`#!case StmtSwitchCaseWiderThanCondition`).  In a `switch` on a scoped enumeration an `int` is
taken too, where C++14 refuses it: `case 1:` matches the enumerator whose value is 1.  A `case` has
one value: g++'s case ranges, `case 1 ... 3:`, are refused ([stmt.label] p1,
`#!case StmtCaseRangeRefused`).

No two case values of one `switch` may be equal once converted, so `case 1:` and `case 1u:` in a
`switch` on a `long` clash (`#!case StmtSwitchDuplicateCaseRefused`,
`#!case StmtSwitchDuplicateConvertedRefused`), and a `switch` has at most one `default` label
(`#!case StmtSwitchTwoDefaultsRefused`).

### Where the labels may be

A `case` or `default` label may be anywhere in the `switch`'s statement, in blocks and loops inside
it: Duff's device, with its labels inside a `do`, works ([stmt.switch] p5, p6,
`#!case StmtSwitchNestedCases`).  The labels inside a `switch` nested in another belong to the
inner one ([stmt.switch] p4), as do those in a lambda's body.  The statement need not be a block:
`switch (x) case 1: return 4;` is taken.

Control goes to the label whose value equals the condition, or to `default` when none does; with
neither, the whole statement is skipped (`#!case StmtSwitchConditionOnce`).  The labels don't change
what runs after them: control falls through from one case into the next until a `break`
(`#!case StmtSwitchNestedCases`).  A label may not be placed so that the jump to it passes the
initialisation of a local ([below](#jumping-past-a-declaration)).

### How a switch is compiled

The compiler doesn't build a jump table.  On both processors a `switch` is a chain of tests: the
value is compared with each case value in turn, in the order they are written, and the first equal
one is jumped to; `default` is jumped to after the last test fails, wherever it is written.  So a
case written later takes longer to reach, by about one compare and branch for each case before it,
and a `switch` takes as long to reach its `default` as to test every value.  Write the most common
case first where timing matters.

## Iteration statements

<!-- tests StmtWhileDoFor StmtWhileConditionRemade -->

A `while` tests its condition before each time round and runs its statement while the condition is
true; a `do` runs its statement and then tests ([stmt.while] p1, [stmt.do] p2,
`#!case StmtWhileDoFor`).  A `while` whose condition declares a variable makes the variable each
time round, from its initialiser, and destroys it at the end of that time round
([stmt.while] p2, `#!case StmtWhileConditionRemade`): `while (C c{n--})` that runs three times
makes and destroys four objects.

### for

<!-- tests StmtForInitScope StmtForInitNameEndsRefused StmtForConditionObject
StmtForConditionObjectBreak StmtForConditionObjectStepTemporary -->

`for (init; condition; step) statement` runs `init` once, then, while the condition is true, the
statement and then the step ([stmt.for] p1).  Either the condition or the step may be left out, and
a missing condition is true ([stmt.for] p2): `for (;;)` runs until a jump leaves it
(`#!case StmtWhileDoFor`).  A `continue` goes to the step.

The names `init` declares, one or more, belong to the `for`: they hide the same names outside it,
are known in the condition, the step and the statement, and end with the `for` ([stmt.for] p1,
p3, `#!case StmtForInitScope`, `#!case StmtForInitNameEndsRefused`).  An object `init` makes is
destroyed when the `for` ends.

A condition that declares a variable makes it each time round and destroys it after the step
(`#!case StmtForConditionObject`).  The compiler follows N4140's account of a `for` as a `while`
whose body is the statement followed by the step: so the object lives through the step, and a
temporary the step makes is destroyed at the end of the step, before the condition's object
(`#!case StmtForConditionObjectStepTemporary`).  g++ 13 destroys the condition's object before the
step.  A `break` leaves without the step, destroying the statement's objects and then the
condition's (`#!case StmtForConditionObjectBreak`).

A `for` whose counter is compared with a wider variable can be warned of
([Diagnostics](diagnostics.md#loop-counters)).

### Range-based for

<!-- tests StmtRangeForArray StmtRangeForMembers StmtRangeForFreeFunctions
StmtRangeForInitializerList StmtRangeForTemporary StmtRangeForCallTemporaryDestroyed
StmtRangeForNoBeginRefused RangeForArray
RangeForClass RangeForFreeBegin RangeForIterator RangeForBreakContinue RangeForObjects
RangeForTemporary TestCppParserRangeForNewAndDelete StmtRangeForUnknownBoundRefused
StmtRangeForOneMemberRefused -->

`for (declaration : range) statement` runs the statement once for each element of the range
([stmt.ranged] p1).  It is the loop below, where `__range`, `__begin` and `__end` are variables no
program can name, and `begin-expr` and `end-expr` are chosen by the range's type:

```text
{
    auto&& __range = range;
    for (auto __begin = begin-expr, __end = end-expr; __begin != __end; ++__begin)
    {
        declaration = *__begin;
        statement
    }
}
```

- An array: `__range` and `__range + N`, N its number of elements (`#!case StmtRangeForArray`,
  `#!case RangeForArray`).  An array whose length isn't known where the loop is (`extern int a[];`)
  is refused (`#!case StmtRangeForUnknownBoundRefused`).  An array of arrays gives its rows, which a
  nested loop can walk (`#!case RangeForObjects`).
- A class with a member named `begin` or one named `end`: `__range.begin()` and `__range.end()`,
  each overloaded on `const` as any call is (`#!case StmtRangeForMembers`, `#!case RangeForClass`).
  A class with only one of the two members is refused, even when the other is a free function
  (`#!case StmtRangeForOneMemberRefused`).
- Any other class: `begin(__range)` and `end(__range)`, found in the namespaces of the range's type,
  and by the compiler by ordinary lookup too, which C++14 doesn't make
  (`#!case StmtRangeForFreeFunctions`, `#!case RangeForFreeBegin`).
- A list in braces: a `std::initializer_list` of its elements, which needs `<initializer_list>`
  included (`#!case StmtRangeForInitializerList`).

A class with neither member and no such functions is refused (`#!case StmtRangeForNoBeginRefused`).
`begin` may give a pointer or an object: an iterator class needs `!=`, prefix `++` and `*`
(`#!case RangeForIterator`).  `begin` and `end` may give different types, an iterator and an end
marker, which C++17 allows.  The declaration may be a copy, a reference or `auto&&`; one by
reference changes the elements, and one by copy doesn't (`#!case StmtRangeForArray`).  It may be
used in a template, for the template's argument's range (`#!case RangeForObjects`).  The parser
takes the range-based `for` beside `new` and `delete` of arrays
(`#!case TestCppParserRangeForNewAndDelete`).

The declaration's variable is made each time round and destroyed at its end; `continue` goes to
`++__begin` and `break` leaves the loop, both destroying it on the way
(`#!case RangeForBreakContinue`, `#!case RangeForObjects`).  `__begin` and `__end`, when they are
objects, are destroyed when the loop ends, by a `break` too (`#!case RangeForObjects`).

A range that is a temporary is bound to `__range`, so it lives until the loop ends and is destroyed
once, after the last time round.  When the range is an array member of a temporary,
`for (int x : Make().a)`, the whole temporary lives as long (`#!case StmtRangeForTemporary`,
`#!case RangeForTemporary`, [class.temporary] p5).  A temporary made for a call that gives the range
by reference, `for (int x : Make().Get())`, is no part of the range: it is destroyed at the end of
the range's full-expression, before the loop runs (`#!case StmtRangeForCallTemporaryDestroyed`).

## Jump statements

### Leaving a block

<!-- tests StmtReturnBeforeDestruction -->

However a block is left, by its end, `break`, `continue`, `return` or `goto`, the objects with
automatic storage made in it are destroyed, the last made first ([stmt.jump] p2).  A jump out of
several blocks destroys the objects of each, the innermost first.  A `return`'s value is worked out
before any of them is destroyed, so it may use them (`#!case StmtReturnBeforeDestruction`), and a
`break` destroys the objects of the loop's statement each time it is used.  A `goto` back to before
a declaration destroys the object and makes it again when the declaration is reached
([Basic Concepts](basic.md#automatic)).  An exception leaving a block destroys its objects too
([Exception Handling](exceptions.md)).

### break and continue

<!-- tests StmtBreakInnermost StmtBreakOutsideRefused StmtContinue StmtContinueInSwitchRefused -->

A `break` leaves the innermost loop or `switch` it is in ([stmt.break] p1): one in a `switch` in a
loop leaves the `switch`, and the loop goes on (`#!case StmtBreakInnermost`).  A `break` anywhere
else is refused (`#!case StmtBreakOutsideRefused`).

A `continue` goes to the end of the innermost loop's statement ([stmt.cont] p1): a `for` runs its
step, and a `while` or `do` tests its condition (`#!case StmtContinue`).  A `continue` in a `switch`
in a loop is the loop's.  One that is in no loop, in a `switch` only, is refused
(`#!case StmtContinueInSwitchRefused`).

### return

<!-- tests StmtReturnConversion StmtReturnExplicitRefused StmtReturnVoidExpression
StmtReturnValueInVoidRefused StmtReturnNoValueRefused StmtReturnConversionsKept
StmtReturnPointerAsNumberRefused StmtReturnScopedEnumRefused StmtReturnListExplicitRefused
TestCPPFallingOffTheEnd -->

A `return` ends the function and goes back to its caller ([stmt.return] p1).  In a function that
returns a value it has an expression or a list in braces, which initialises the result as a copy
initialisation would initialise a variable of the function's type ([stmt.return] p2):

- An expression is converted as an initialiser is: `return 1;` from a function returning `double`
  and `return 5;` making an object by a converting constructor (`#!case StmtReturnConversion`); and
  `0`, `nullptr`, an enumerator, a pointer to `bool`, a `double` to `int`, a derived object to its
  base (through virtual bases too) and a reference to a base (`#!case StmtReturnConversionsKept`).
  A conversion an initialiser can't make is refused: a pointer to `long`
  (`#!case StmtReturnPointerAsNumberRefused`), a scoped enumeration's value to `int`
  (`#!case StmtReturnScopedEnumRefused`).
- A copy initialisation uses no `explicit` constructor, so `return 5;` from a function returning a
  class whose constructor from `int` is explicit is refused (`#!case StmtReturnExplicitRefused`),
  while `return Q(8);` is taken (`#!case StmtJumpRulesKept`).  The same holds for a list:
  `return { 4 };` uses the class's constructor (`#!case StmtJumpRulesKept`), and is refused when
  that constructor is explicit (`#!case StmtReturnListExplicitRefused`).
- A list in braces initialises the result as `T t = { ... };` would: an aggregate's members
  (`#!case StmtReturnConversion`), a class through its constructor, and a number or pointer from one
  value, or `{}` for zero.  A narrowing conversion in the list is taken here, `return { d };` with a
  `double d` from a function returning `int`, though C++14 refuses it and the compiler refuses
  `int x{d};`.

A function returning `void`, a constructor and a destructor return with no value; the compiler takes
`return 1;` in a constructor or a destructor, and throws the value away.  `return;` in a function
that returns a value is refused (`#!case StmtReturnNoValueRefused`), and `return 1;` in a `void`
function is refused (`#!case StmtReturnValueInVoidRefused`).  A `void` function may return an
expression of type `void`, such as a call of another `void` function, which is worked out just
before the function returns ([stmt.return] p3, `#!case StmtReturnVoidExpression`,
`#!case StmtJumpRulesKept`).  `return;` in a constructor ends its body with the object made, and in
a destructor ends its body, after which the members and bases are destroyed as usual.  A handler of
a constructor's function-try-block can't return (`#!case ConstructorFunctionTryReturnRefused`,
[Exception Handling](exceptions.md)).

A function whose end is reached without a `return` returns as `return;` does.  N4140 leaves what a
function returning a value then gives undefined; the compiler returns 0 for a number and a null
pointer for a pointer, makes no object for a class, and says nothing: on both processors an `int`, a
`long`, a `long long` and a pointer so returned are 0 though the function left other values about
(`#!case TestCPPFallingOffTheEnd`).  `main` returns 0 so, as C++14 says
([Start-up and Exit](startup.md#returning-from-main)).  How a result is returned, an object by value
included, is on [Calling Conventions](calling.md#results).

### goto

<!-- tests BasicGotoPastDeclarationRefused BasicGotoIntoBlockRefused StmtGotoForwardAndBack
StmtGotoOutOfLoops StmtGotoIntoBlock StmtGotoInLambda StmtGotoNoLabelRefused
StmtGotoNoLabelNotReachedRefused StmtGotoNoLabelInlineRefused StmtGotoNoLabelMemberRefused
StmtGotoNoLabelTemplateRefused StmtGotoOtherFunctionRefused StmtGotoOutOfLambdaRefused
StmtGotoIntoLambdaRefused StmtGotoIntoLocalClassRefused -->

A `goto` goes to the label it names, in the same function ([stmt.goto] p1), forwards or back
(`#!case StmtGotoForwardAndBack`), into a block (`#!case StmtGotoIntoBlock`) or out of several
(`#!case StmtGotoOutOfLoops`).  A label the function hasn't is refused as its body ends
([`CCPPParser::EndLabels`]), whether or not the `goto` is reached (`#!case StmtGotoNoLabelRefused`,
`#!case StmtGotoNoLabelNotReachedRefused`) or the function called: in an inline function
(`#!case StmtGotoNoLabelInlineRefused`), a member (`#!case StmtGotoNoLabelMemberRefused`) and a
template (`#!case StmtGotoNoLabelTemplateRefused`).  Another function's label is none of its own
(`#!case StmtGotoOtherFunctionRefused`): a lambda has its own (`#!case StmtGotoInLambda`), and can't
go to those of the function around it (`#!case StmtGotoOutOfLambdaRefused`), nor that function to
the lambda's (`#!case StmtGotoIntoLambdaRefused`) or a local class's
(`#!case StmtGotoIntoLocalClassRefused`).

Leaving blocks destroys their objects
([above](#leaving-a-block)).  Going into the scope of an object with a destructor, past its
declaration or into its block, is refused (`#!case BasicGotoPastDeclarationRefused`,
`#!case BasicGotoIntoBlockRefused`); the rest of that rule, which the compiler doesn't keep for
`goto`, is under [Jumping past a declaration](#jumping-past-a-declaration).  What a `goto` into or
out of a `try` block or a handler may do is on [Exception Handling](exceptions.md).

## Declaration statements

### Automatic variables

<!-- tests StmtDeclarationEachTime -->

A declaration in a block is a statement ([stmt.dcl] p1).  A variable with automatic storage is
initialised each time its declaration is reached, in a loop each time round and after a `goto`
back to before it ([stmt.dcl] p2, `#!case StmtDeclarationEachTime`), and destroyed when its
block is left ([above](#leaving-a-block)).  Where each one is in the frame is on
[Calling Conventions](calling.md#frames).

### Jumping past a declaration

<!-- tests StmtSwitchJumpPastInitRefused StmtSwitchJumpPastScalar -->

A jump may go into a block, but not into the scope of an automatic variable past the point where
it is made ([stmt.dcl] p3).  The only variables that may be jumped past are those declared without
an initialiser whose type needs no code to make or destroy: a scalar, a class with a trivial
default constructor and a trivial destructor, or an array of either.  A variable jumped past is
in scope but not initialised.  Static and `extern` locals may always be jumped past.

A jump from a `switch`'s condition to one of its labels counts as a jump here, and the compiler
keeps the whole rule for it.  `case 2:` after `int y = 5;` in the same block is refused
(`#!case StmtSwitchJumpPastInitRefused`), and so is one after `T t;` whose class has a constructor
or destructor of its own; after `int y;` it is taken, and `y` may be assigned and used there
(`#!case StmtSwitchJumpPastScalar`).  A local in a block of its own, `case 1: { int y = 16; }`, is
out of the later labels' way (`#!case StmtJumpRulesKept`).

A `goto` keeps only part of it: one into the scope of an object with a destructor is refused
([goto](#goto)), while one past an initialised scalar, `goto L; int x = 5; L:`, or past an object
whose class has a constructor and no destructor, is taken, and the variable isn't initialised.
C++14 refuses both.  The IDE's checker marks them as errors.

### Static locals

<!-- tests StmtStaticLocalOnce StmtStaticLocalObjectOnce StmtStaticLocalFromField
StaticLocalInitialisedOnce StaticLocalNotReached StaticLocalObject -->

A local declared `static` is one object for every call of the function, and lives until the
program ends ([stmt.dcl] p4).  A `thread_local` one is one object for every call in its thread,
and lives until its thread ends.  Either is zero before anything else happens to it.

A static local of a scalar type whose initialiser is a constant is initialised before its block is
first entered: the compiler puts it in initialised data.  Any other is initialised the first time
control passes its declaration, and only then
([Objects at Run Time](objects.md#static-local-guards)).  A later call skips the initialiser, and a
call that never reaches the declaration never makes it (`#!case StmtStaticLocalOnce`,
`#!case StaticLocalInitialisedOnce`, `#!case StmtStaticLocalObjectOnce`,
`#!case StaticLocalNotReached`, `#!case StaticLocalObject`).

A class object is made so even when its initialiser is a constant expression (`static P p(3);` with
a `constexpr` constructor), where C++14 initialises it before the block is entered.  The two can be
told apart only by a jump past the declaration: `goto L; static P p(3); L: return p.v;` gives 0, and
C++14 gives 3.

So a member function's static local initialised from a field takes it from the object of the first
call that reaches it (`#!case StmtStaticLocalFromField`).  A static local without an initialiser is
zero (`#!case StmtStaticLocalOnce`).

If its initialiser throws, the variable isn't initialised, and the next time its declaration is
reached it is tried again.  Reaching the declaration again while it is being initialised is
undefined in C++14; the compiler stops the program.  How the compiler keeps track of these, and
what it does with threads, is under
[Objects at Run Time](objects.md#static-local-guards).  A static local's destructor runs at the end
of the program only if the variable was made ([stmt.dcl] p5); the order is under
[Start-up and Exit](startup.md#order-of-destruction).

## Expression or declaration

<!-- tests StmtAmbiguityDeclaration StmtAmbiguityExpression TestCppParserAmbiguities
TestCppParserDeclarationStatements -->

A statement that starts with a type's name followed by `(` may read as an expression statement
starting with a function-style cast, or as a declaration whose declarator is in brackets.  Where
it can be a declaration, it is one ([stmt.ambig] p1):

| Statement | Is |
|---|---|
| `T(a);` | A declaration of `a`, a `T` made by its default constructor. |
| `T(b)[3];` | A declaration of an array of three `T`. |
| `T(c) = 9;` | A declaration of `c`, initialised from 9. |
| `T u(int);` | A declaration of a function. |
| `T * p;` | A declaration of a pointer, as `T` is a type. |
| `a * b;` | A multiplication, as `a` is a variable. |
| `T(a)->v = 7;`, `T(a)++;` | Expressions: no declaration can go on with `->` or `++`. |
| `(T)a;`, `(a)*b;`, `T(a) * T(b);` | Expressions. |

(`#!case StmtAmbiguityDeclaration`, `#!case StmtAmbiguityExpression`,
`#!case TestCppParserAmbiguities`.)  Whether a name is a type decides it, so the same statement
may read differently in two scopes ([stmt.ambig] p3).  The same rule for a declarator's parameters
is on [Declarators](declarators.md).

The parser decides from the start of the statement: when it reads type specifiers and a declarator
with a name, and the next token is `;`, `,`, `=`, `{`, `(` or `[`, the statement is a declaration.
In a condition only `=` and `{` follow a declaration, and a condition that can be a declaration is
one ([stmt.select] p5); in a `for`'s first part a `:` follows one too.  A statement starting with a
keyword that begins a declaration is always one: a type, a storage class, `typedef`, `using`,
`static_assert`, an attribute, and the keywords of other compilers kept with them (`__unaligned`,
`__w64`, `__inline`) (`#!case TestCppParserDeclarationStatements`).

A statement the parser takes for a declaration stays one: `T(a), g++;` is read as a declaration
of `a` and then `g++`, which is refused.  C++14 looks at the whole statement, and as `g++` can't
be a declarator, reads it as an expression ([stmt.ambig] p2).

## Left to the implementation

Clause 6 leaves little to the implementation.  These are the compiler's answers to what it leaves
open or undefined:

| What | The compiler's answer |
|---|---|
| A function returning a value whose end is reached ([stmt.return] p2, undefined) | It returns 0 or a null pointer, or makes no object; no warning. |
| Early initialisation of static locals whose initialiser isn't a constant ([stmt.dcl] p4, allowed) | Not done. |
| A static local's declaration reached again while it is initialised ([stmt.dcl] p4, undefined) | The program stops at `#!text R_RecursiveInit`, or in `#!text R_GuardAcquire` for a W65C816 static local that threads share ([Objects at Run Time](objects.md#static-local-guards)). |
| Two threads initialising a static local at once ([stmt.dcl] p4: the second waits) | On the W65C816 the second thread sleeps until the first has made the object; a 65C64 program has one thread. |
| How a `switch` is compiled | A chain of tests in the order the cases are written ([above](#how-a-switch-is-compiled)). |

## Where the compiler differs

The compiler accepts these, which C++14 refuses:

- A `goto` past an initialised scalar, or past an object whose class has a constructor and no
  destructor ([above](#jumping-past-a-declaration)).
- `return 1;` in a constructor or a destructor ([above](#return)).
- A narrowing conversion in a `return` of a list in braces ([above](#return)).
- An `int` `case` value in a `switch` on a scoped enumeration ([above](#case-values)).
- `begin` and `end` of a range found by ordinary lookup, or giving different types
  ([above](#range-based-for)).

It refuses these, which C++14 takes:

- `T(a), g++;`, which the parser reads as a declaration ([above](#expression-or-declaration)).
- A `switch` on an object whose class converts to a scoped enumeration ([above](#condition)).

And it differs in what this does: a static local of a class type with a constant initialiser is made
when its declaration is first reached, not before its block is entered
([static locals](#static-locals)).

It differs from g++ where g++ differs from N4140: a `for`'s condition object lives through the step
([for](#for)).

## Not supported

- g++'s case ranges (`case 1 ... 3:`, [above](#case-values)) and computed `goto`.
