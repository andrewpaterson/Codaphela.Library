# Exception Handling

The exception handling of C++14's clause 15: `try` blocks and function-try-blocks; `throw` and the
exception object; what is destroyed as an exception leaves blocks and half-made objects; how a
handler is chosen; exception specifications; and [`std::terminate`], [`std::unexpected`] and
[`std::uncaught_exception`].  Each rule is given in this page's own words with its N4140 section;
then what N4140 leaves to the implementation and the compiler's answer; where the compiler differs
from C++14; and what it doesn't support.

Exceptions are an option: a program is built with them (the `Exceptions` option,
[Compile Options](options.md#exceptions)) or without them, and every unit and library of a program
is built the same way.  Everything on this page but
[Built without exceptions](#built-without-exceptions) is about a program built with them.  How a
throw finds its handler at run time (the carry flag a function returns with, the runtime's
routines, the exception object's header) is on [Exception Unwinding](unwinding.md); this page says
only what a program sees.

Exceptions work alike on both processors: every case on this page returns the same value on the
65C64 and the W65C816.

## try blocks

<!-- tests ThrowInt NoThrowSkipsHandler CodeAfterHandler TryWithoutHandlerRefused
TestCppParserExceptions TryInLoop LocalsSeenInHandler LocalsAfterLoopThrow ManyLocalsAcrossThrow
TryInConstructorBody TryInDestructor ThrowInGlobalConstructorCaught HandlerParameterShadows -->

A `try` block is a statement: `try`, a block, then one or more handlers, each `catch` with a
parameter or `...` in brackets, then a block ([except] p1, p2).  A `try` with no handler is refused
(`#!case TryWithoutHandlerRefused`).  A handler is entered only by an exception thrown while its
`try`'s block runs, in the block itself or in a function called from it; when the block ends without
one, no handler runs and the statement after the `try` is next (`#!case NoThrowSkipsHandler`).  When
a handler ends, the statement after the whole `try` is next, as it is after the block
(`#!case ThrowInt`, `#!case CodeAfterHandler`).  The parser takes every form: handlers by reference
and by value, `catch (...)`, `throw;`, and a function-try-block with a constructor's member
initialisers after `try` (`#!case TestCppParserExceptions`).

An exception leaves the block where it is thrown, so the statements after the throw don't run, and
the variables of the function that a handler sees hold what they held then: a variable set before
the call that threw, a loop's count where the loop stopped (`#!case LocalsSeenInHandler`,
`#!case LocalsAfterLoopThrow`, `#!case ManyLocalsAcrossThrow`).  A `try` may be anywhere a statement
may be: in a loop, entered again each time round (`#!case TryInLoop`), in a constructor's or a
destructor's body (`#!case TryInConstructorBody`, `#!case TryInDestructor`), and in a constructor
run for a global before `main` (`#!case ThrowInGlobalConstructorCaught`).

A handler's parameter is a variable of the handler's block, and may hide a variable of the same
name outside: in `#!case HandlerParameterShadows` the handler's `e` is the exception, and the outer
`e` is untouched.  It can't be declared again in the handler's outermost block
([basic.scope.block] p3).

### Jumping into and out of a try block

<!-- tests GotoIntoTryRefused GotoIntoHandlerRefused SwitchIntoTryRefused GotoOutOfTry
GotoWithinTryAndOutOfHandler SwitchInsideTry SwitchCaseHoldsWholeTry HandlerBreakContinue
ReturnFromTryDestroys -->

Neither a `goto` nor a `switch` may jump into a `try` block or into a handler from outside it
([except] p3): `goto L` to a label in a `try` block or in a handler, and a `case` label inside a
`try` that is inside its `switch`, are refused (`#!case GotoIntoTryRefused`,
`#!case GotoIntoHandlerRefused`, `#!case SwitchIntoTryRefused`).  Jumps within one `try` block or
handler are allowed, and so is a `switch` wholly inside a `try`, or a `case` label before a whole
`try` statement (`#!case GotoWithinTryAndOutOfHandler`, `#!case SwitchInsideTry`,
`#!case SwitchCaseHoldsWholeTry`).

A `goto`, `break`, `continue` or `return` may leave a `try` block or a handler.  The objects made in
the blocks it leaves are destroyed, as for any block ([except] p3,
[Statements](statements.md#leaving-a-block)): a `return` or a `goto` out of a `try` block destroys
its locals and runs no handler (`#!case ReturnFromTryDestroys`, `#!case GotoOutOfTry`).  Leaving a
handler so ends its handling of the exception, as reaching its end does
(`#!case HandlerBreakContinue`).

## Function-try-blocks

<!-- tests FunctionTryBody FunctionTryParameters FunctionTryFallsOff MainFunctionTry
FunctionTryBlock ConstructorFunctionTryRethrows ConstructorFunctionTryCatchesBase
ConstructorFunctionTryThrowsOther ConstructorFunctionTryBodyThrows
ConstructorFunctionTryReturnRefused FunctionTryMembersDestroyedFirst DestructorFunctionTryRethrows
ConstructorHandlerLambdaReturns TestCPPExceptionsFunctionTryHandlerEnds -->

A function's body may be a function-try-block: `try`, a constructor's member initialisers if it
has them, the body, then the handlers ([except] p4).  Its handlers take an exception from the body,
and for a constructor from making its bases and members, and for a destructor from destroying
them.  Any function may have one, `main` too (`#!case FunctionTryBody`, `#!case MainFunctionTry`,
`#!case FunctionTryBlock`):

```{.cpp .no-check}
int Parse(int iDigit) try
{
	if (iDigit > 9)
	{
		throw iDigit;
	}
	return iDigit;
}
catch (int iBad)
{
	return -iBad;
}
```

The parameters are still alive in the handlers, and are destroyed after them ([except.handle] p12,
`#!case FunctionTryParameters`).  When a handler of a function other than a constructor or a
destructor reaches its end, the function returns, as at the end of its body: a function returning
`void` simply returns (`#!case FunctionTryFallsOff`), and one returning a value gives what any
function whose end is reached gives here, 0 for an `int` ([except.handle] p15,
[Statements](statements.md#return)); `main` returns 0 so
(`#!case TestCPPExceptionsFunctionTryHandlerEnds`, on both processors).  In C++14 that is undefined
behaviour for a function other than `main`.

A constructor's handler is entered only after the bases and members made so far are destroyed, and a
destructor's after all of its members and bases are ([except.handle] p11,
`#!case FunctionTryMembersDestroyedFirst`, `#!case ConstructorFunctionTryBodyThrows`).  A base whose
constructor throws is caught there too (`#!case ConstructorFunctionTryCatchesBase`).

The object can't be made whole, so when such a handler reaches its end the exception is thrown again
to whoever made the object ([except.handle] p15, `#!case ConstructorFunctionTryRethrows`,
`#!case DestructorFunctionTryRethrows`).  A handler may throw another exception instead
(`#!case ConstructorFunctionTryThrowsOther`).

A `return` in a handler of a constructor's function-try-block is refused ([except.handle] p14,
`#!case ConstructorFunctionTryReturnRefused`).  A `return` in a lambda written in such a handler is
the lambda's, and is allowed (`#!case ConstructorHandlerLambdaReturns`).  A destructor's handler may
return, which ends the exception: nothing catches it after, and the members destroyed before the
handler ran aren't destroyed a second time (`#!case TestCPPExceptionsFunctionTryHandlerEnds`).

Reading a member or base of the object in a constructor's or destructor's handler is undefined in
C++14 ([except.handle] p10): those parts are already destroyed.  `main`'s function-try-block
doesn't catch an exception from a global's constructor or destructor ([except.handle] p13): they
run outside `main` ([Start-up and Exit](startup.md#exceptions-at-start-up)).

## Throwing an exception

### Exception object

<!-- tests ThrowThroughCalls ThrowInHandler ThrowStaticType ThrownConstDropped StringLiteralDecays
ArrayDecays FunctionDecays ThrowDouble ThrowLongLong ThrowLargeObject ThrowInConditional
ExceptionObjectIsACopy ThrowClassWithCopyConstructor ThrowIncompleteRefused ThrowAbstractRefused
ThrowMemberPointersEnumsAndBool -->

`throw e` makes a temporary, the exception object, initialised from `e` as a variable is copy
initialised, and passes control to the nearest handler that matches its type: the handler of the
`try` most recently entered and not yet left ([except.throw] p1 to p3, `#!case ThrowThroughCalls`).
A throw in a handler throws a new exception, which that `try`'s own handlers don't see
(`#!case ThrowInHandler`).  A `throw` is an expression of type `void` ([except] p2), and may be an
operand of `?:`, whose type is then the other operand's ([expr.cond] p2,
`#!case ThrowInConditional`).

The exception object's type is `e`'s static type with its reference and top-level `const` and
`volatile` taken off, and with an array made a pointer to its first element and a function a
pointer to the function ([except.throw] p3):

| `e` | The exception object's type |
|---|---|
| `c`, a `const int` | `int` (`#!case ThrownConstDropped`) |
| `"ab"` | `const char*` (`#!case StringLiteralDecays`) |
| `a`, an `int[3]` | `int*` (`#!case ArrayDecays`) |
| `f`, an `int(int)` | `int (*)(int)` (`#!case FunctionDecays`) |
| `b`, a `B&` bound to a `D` | `B`: the static type, so a handler of `D&` doesn't take it (`#!case ThrowStaticType`) |

Any type may be thrown: a `double`, a `long long`, an object of 20 `int`s (`#!case ThrowDouble`,
`#!case ThrowLongLong`, `#!case ThrowLargeObject`), and pointers to members, enumerations and `bool`
(`#!case ThrowMemberPointersEnumsAndBool`).  The exception object is a copy: changing it in a
handler leaves `e` as it was (`#!case ExceptionObjectIsACopy`), and a class's copy constructor makes
it (`#!case ThrowClassWithCopyConstructor`).  An object of an incomplete class or of an abstract
class can't be thrown, nor can `void` (`#!case ThrowIncompleteRefused`,
`#!case ThrowAbstractRefused`).  C++14 refuses a pointer to an incomplete class as well; the
compiler takes it ([Where the compiler differs](#where-the-compiler-differs)).

The object's memory is the runtime's, taken with [`malloc`] and given back when the object is
destroyed ([Exception Unwinding](unwinding.md#exception-object)).

### Copying and moving the thrown object

<!-- tests ThrowAccessibleCopies ThrowLocalOutsideTryCopiedRefused
ThrowHandlerParameterCopiedRefused ThrowTemporaryMoveAssignmentOnlyRefused
ThrowTemporaryPrivateCopyRefused ThrowTemporaryDeletedCopyRefused ThrowTemporaryMovedAccessible
ThrowPrivateCopyRefused ThrownCopyThrows -->

When `e` is a class object, the constructor that copy initialisation chooses must be usable, public
and not deleted, even where the copy is left out ([except.throw] p5):

- A temporary, `throw N(7)`, is made in the exception object's place, with no copy.  It needs the
  move constructor, or the copy constructor if the class has no move constructor: a class whose copy
  constructor is private or deleted and has no move constructor, or that has only a move assignment
  (so its copy constructor is deleted), can't be thrown so
  (`#!case ThrowTemporaryPrivateCopyRefused`, `#!case ThrowTemporaryDeletedCopyRefused`,
  `#!case ThrowTemporaryMoveAssignmentOnlyRefused`).  A move constructor that is public is enough,
  whatever the copy constructor is (`#!case ThrowTemporaryMovedAccessible`).
- A local variable declared inside the innermost `try` around the `throw`, or with no `try`
  around it in the function, is moved from: its move constructor is used if it has one, else its
  copy constructor ([class.copy] p32, `#!case ThrowAccessibleCopies`).
- Anything else is copied: a local declared outside that `try`, and a handler's parameter, need the
  copy constructor (`#!case ThrowLocalOutsideTryCopiedRefused`,
  `#!case ThrowHandlerParameterCopiedRefused`, `#!case ThrowPrivateCopyRefused`).

If making the exception object throws, that exception goes on instead, and the first is never thrown
(`#!case ThrownCopyThrows`).  C++14 also needs the class's destructor to be usable; the compiler
doesn't check it ([Where the compiler differs](#where-the-compiler-differs)).

### Where an exception may come from

<!-- tests DefaultArgumentThrows MemberInitialiserThrows LambdaThrows VirtualCallThrows
FunctionPointerThrows TemplateThrows RegisterArgumentsThrow VariadicThrows MemberFunctionThrows
BigFrameThrows LongLongFunctionThrows ForwarderThrows ThunkThrows VirtualBaseThunkThrows
FloatFunctionThrows RecursionCatchAndThrow -->

An exception leaves every kind of function the same way, however it is called and whatever it
returns ([except.throw] p1).  The cases each throw from one kind, and catch in the caller:

| Thrown from | Case |
|---|---|
| a default argument, a member initialiser | `#!case DefaultArgumentThrows`, `#!case MemberInitialiserThrows` |
| a lambda, a member function, an instance of a template | `#!case LambdaThrows`, `#!case MemberFunctionThrows`, `#!case TemplateThrows` |
| a virtual call, a call through a pointer | `#!case VirtualCallThrows`, `#!case FunctionPointerThrows` |
| an override reached through a thunk, through a virtual base's thunk | `#!case ThunkThrows`, `#!case VirtualBaseThunkThrows` |
| a function whose arguments are in registers, a variadic function | `#!case RegisterArgumentsThrow`, `#!case VariadicThrows` |
| a function returning `long long` or `float` | `#!case LongLongFunctionThrows`, `#!case FloatFunctionThrows` |
| a function with a frame of 600 bytes, a chain of functions that only call on | `#!case BigFrameThrows`, `#!case ForwarderThrows` |
| each level of a recursion that catches and throws again | `#!case RecursionCatchAndThrow` |

The language and the library throw too: `new`, `dynamic_cast` and `typeid`
([What the language and the library throw](#what-the-language-and-the-library-throw)).

### Exception object's lifetime

<!-- tests ExceptionObjectLifetime ExceptionLivesThroughRethrow ExceptionDestroyedOnReturn
ExceptionDestroyedWhenHandlerThrows NestedHandledExceptions -->

The exception object lives until the last handler handling it is left by any way but `throw;`, and
until no [`std::exception_ptr`] refers to it ([except.throw] p4).  It is destroyed when its handler
ends, after the handler's parameter (`#!case ExceptionObjectLifetime`), when the handler is left by
a `return` (`#!case ExceptionDestroyedOnReturn`), and when a new exception leaves the handler
(`#!case ExceptionDestroyedWhenHandlerThrows`).  An exception thrown and caught inside a handler is
a second exception, handled and destroyed on its own, and the first is still the one being handled
after it (`#!case NestedHandledExceptions`).

### Rethrowing

<!-- tests RethrowKeepsDynamicType RethrowInCalledFunction RethrowNothingTerminates -->

`throw;` throws again the exception being handled: the newest whose handler has been entered and not
left ([except.throw] p8, [except.handle] p8).  No new object is made: the exception object goes on
with its own type, so a `D` caught as `B&` is caught again as `D&`
(`#!case RethrowKeepsDynamicType`), and it lives on through the second handler
(`#!case ExceptionLivesThroughRethrow`).  `throw;` may be in a function the handler calls
(`#!case RethrowInCalledFunction`).  With no exception being handled, `throw;` calls
[`std::terminate`] ([except.throw] p9, `#!case RethrowNothingTerminates`).

## Constructors, destructors and unwinding

### Stack unwinding

<!-- tests UnwindLocalsInReverse UnwindOnlyConstructed UnwindNestedScopes UnwindThroughFrames
UnwindTemporaries DeepUnwind ParameterDestroyed ConditionalTemporaryDestroyed
ExtendedTemporaryDestroyed RangeForUnwinds ForConditionObjectStepUnwinds OperatorThrows
HiddenResultThrows InitializerListObjectsDestroyed LambdaCapturesDestroyed StaticLocalRetried -->

As an exception goes from the `throw` to its handler, every automatic object made since that
handler's `try` block was entered, and not yet destroyed, is destroyed, the last made first
([except.ctor] p1, p3).  This is stack unwinding:

- Locals of each block and each function on the way, the innermost first, before the handler runs
  (`#!case UnwindLocalsInReverse`, `#!case UnwindNestedScopes`, `#!case UnwindThroughFrames`,
  `#!case DeepUnwind`); a local whose declaration wasn't reached isn't destroyed
  (`#!case UnwindOnlyConstructed`).
- Parameters passed by value (`#!case ParameterDestroyed`).
- Temporaries of the full expression that threw: only those made, so one in the arm of a `?:` not
  taken isn't destroyed (`#!case UnwindTemporaries`, `#!case ConditionalTemporaryDestroyed`,
  `#!case OperatorThrows`); a temporary a reference keeps alive is destroyed with the reference
  (`#!case ExtendedTemporaryDestroyed`).
- A range-based `for`'s range, and a `for`'s condition object (`#!case RangeForUnwinds`,
  `#!case ForConditionObjectStepUnwinds`).
- The array of a `std::initializer_list`, and a lambda's captures made so far
  (`#!case InitializerListObjectsDestroyed`, `#!case LambdaCapturesDestroyed`).

A function that throws before making the object it returns makes nothing for its caller to destroy
(`#!case HiddenResultThrows`).  When a local's destructor throws after a `return` has made the
function's result, the result isn't destroyed: C++14 doesn't say it is (a later resolution of the
standard does), and the compiler follows C++14.  A static local whose initialiser throws isn't made,
and is tried again the next time its declaration is reached ([stmt.dcl] p4,
`#!case StaticLocalRetried`, [Statements](statements.md#static-locals)).

### Objects half made

<!-- tests ConstructorBodyThrows MemberConstructorThrows BaseDestroyedWhenMemberThrows
ArrayPartlyConstructed ArrayOfArraysPartlyConstructed ImplicitCopyPartsDestroyed
DelegatingBodyThrows DelegatedConstructorThrows VirtualBaseDestroyed
MembersDestroyedWhenDestructorThrows -->

When an exception ends the making or the destroying of an object, of any storage duration, the
parts of it that were fully made and not yet destroyed are destroyed, the last made first
([except.ctor] p2).  The object's own destructor doesn't run:

| What threw | What is destroyed |
|---|---|
| the constructor's body | every member and base (`#!case ConstructorBodyThrows`) |
| a member's or base's constructor | the members and bases made before it (`#!case MemberConstructorThrows`, `#!case BaseDestroyedWhenMemberThrows`, `#!case VirtualBaseDestroyed`) |
| an element's constructor | the elements made before it, of an array of arrays too (`#!case ArrayPartlyConstructed`, `#!case ArrayOfArraysPartlyConstructed`) |
| a member's copy, in a copy constructor the compiler made | the members copied before it (`#!case ImplicitCopyPartsDestroyed`) |
| the constructor a constructor delegates to | what that constructor made (`#!case DelegatedConstructorThrows`) |
| a delegating constructor's body, after the constructor it delegates to returned | the whole object: its destructor runs (`#!case DelegatingBodyThrows`) |
| a destructor's body | the members and bases, as when it ends (`#!case MembersDestroyedWhenDestructorThrows`) |

The members of a union aren't destroyed, as they never are.

### new and a constructor that throws

<!-- tests NewConstructorThrowsFrees NewArrayConstructorThrows PlacementDeleteCalled
NoPlacementDeleteNoCall PlacementDeleteReference PlacementDeleteConstReference
PlacementDeleteReferenceTemporary PlacementDeleteClassReference PlacementDeleteReferenceOnce
PlacementDeleteBaseReference PlacementDeleteArrayReference PlacementDeleteNothrow -->

When the constructor that `new` calls throws, the memory is given back by the deallocation function
that matches the allocation function, and the exception goes on ([except.ctor] p2, [expr.new] p20):

- a class's own `operator delete` for its `operator new` (`#!case NewConstructorThrowsFrees`);
- its `operator delete[]`, after the elements made are destroyed
  (`#!case NewArrayConstructorThrows`);
- for a placement `new`, the `operator delete` whose other parameters are the same, given the same
  arguments (`#!case PlacementDeleteCalled`).

When a placement `new` has no matching `operator delete`, none is called, not even the usual one
([expr.new] p22, `#!case NoPlacementDeleteNoCall`).

An extra parameter that is a reference refers to the same object for both functions
([`CCPP65IRFrontEnd::PlacementArgument`]):

- a plain one (`#!case PlacementDeleteReference`) and one to `const`
  (`#!case PlacementDeleteConstReference`);
- a class's own function's (`#!case PlacementDeleteClassReference`) and an array's
  (`#!case PlacementDeleteArrayReference`);
- one to a base of the argument (`#!case PlacementDeleteBaseReference`).

The argument is worked out once (`#!case PlacementDeleteReferenceOnce`), and a temporary is still
there when `operator delete` is called (`#!case PlacementDeleteReferenceTemporary`).  So
`new (std::nothrow) S` whose constructor throws gives its memory back
(`#!case PlacementDeleteNothrow`).

### Destructors that throw

<!-- tests DestructorThrows DestructorCatchesWhileUnwinding ThrowWhileUnwindingTerminates
ImplicitNoexceptDestructorTerminates -->

A destructor declared without an exception specification is `noexcept` unless a member's or base's
destructor allows exceptions ([class.dtor] p3), and an exception that would leave it calls
[`std::terminate`] (`#!case ImplicitNoexceptDestructorTerminates`).  One declared `noexcept(false)`
may throw, and its exception is caught as any other (`#!case DestructorThrows`).

If a destructor called while the stack is unwound lets an exception out, [`std::terminate`] is
called ([except.ctor] p3, `#!case ThrowWhileUnwindingTerminates`).  A destructor may still throw and
catch inside itself while it runs for an unwinding (`#!case DestructorCatchesWhileUnwinding`).

## Handling an exception

### What a handler may take

<!-- tests CatchIncompleteRefused CatchRvalueReferenceRefused CatchAbstractRefused
EllipsisNotLastRefused CatchReferenceToIncompleteRefused -->

A handler's parameter can't be an incomplete class, an abstract class or an rvalue reference, nor a
reference to an incomplete class (`#!case CatchReferenceToIncompleteRefused`,
`#!case CatchIncompleteRefused`, `#!case CatchAbstractRefused`,
`#!case CatchRvalueReferenceRefused`).  C++14 also refuses a pointer to an incomplete class other
than `void` ([except.handle] p1); the compiler takes it.  A handler of an array or a function, which
C++14 takes as a pointer ([except.handle] p2), isn't supported.

`catch (...)` takes any exception, and must be the last handler of its `try`
([except.handle] p5, `#!case EllipsisNotLastRefused`).

### Which handler is chosen

<!-- tests HandlersInOrder NoMatchPropagates CatchEllipsis CatchDerivedAsBaseReference
CatchSecondBase CatchPointerToBase CatchPointerToSecondBase CatchVoidPointer CatchConstPointer
PointerKeepsConst NoArithmeticConversion CatchNullPointer HandlerConstIgnored EnumIsNotInt
PrivateBaseNotCaught AmbiguousBaseNotCaught VirtualBaseCaught CatchReferenceToPointer
PointerIsNotReferenceToClass TestCPPExceptionsNullAndZeroHandlers PointerReferenceHandlerExact
CatchNullMemberFunction CatchNullMemberFunctionReference -->

A `try`'s handlers are tried in the order they are written, and the first that matches is entered,
even when a later one matches better: a handler of `B&` before one of `D&` takes a `D`
([except.handle] p4, `#!case HandlersInOrder`).  When none matches, the search goes on to the `try`
around it, in the same function or a caller ([except.handle] p6, `#!case NoMatchPropagates`).
`catch (...)` matches anything (`#!case CatchEllipsis`).

A handler of type `T`, `T&` or `const T&` (any `const` and `volatile` on `T` itself ignored)
matches an exception object of type `E` when ([except.handle] p3):

- `T` is `E` (`#!case HandlerConstIgnored`, `#!case CatchReferenceToPointer`);
- `T` is a class that is a public base of `E`, and not ambiguous: a first or second base, or a
  virtual one (`#!case CatchDerivedAsBaseReference`, `#!case CatchSecondBase`,
  `#!case VirtualBaseCaught`); a private base or one `E` has twice doesn't match
  (`#!case PrivateBaseNotCaught`, `#!case AmbiguousBaseNotCaught`);
- the handler is `T` or `const T&`, `T` is a pointer and `E` a pointer that converts to it by a
  pointer conversion to a public, unambiguous base, to `void*`, or by adding `const` and `volatile`
  (`#!case CatchPointerToBase`, `#!case CatchPointerToSecondBase`, `#!case CatchVoidPointer`,
  `#!case CatchConstPointer`); a conversion that would drop `const` doesn't match
  (`#!case PointerKeepsConst`);
- the handler is `T` or `const T&`, `T` is a pointer or a pointer to a member and `E` is
  `std::nullptr_t`: `throw nullptr` is caught as a null `int*` (`#!case CatchNullPointer`), and as a
  null `int S::*` (`#!case TestCPPExceptionsNullAndZeroHandlers`), a null pointer to a member
  function (`#!case CatchNullMemberFunction`) or a `const` reference to one
  (`#!case CatchNullMemberFunctionReference`).

So a handler of a reference to a pointer that isn't `const`, `catch (B*& r)` or
`catch (const int*& r)`, takes only a `B*` or a `const int*`: not a `D*`, an `int*` or `nullptr`,
which `catch (B* const& r)` and `catch (const int* p)` take (`#!case PointerReferenceHandlerExact`).
g++ lets `catch (B*& r)` take a `D*` too, through the pointer conversion.

Nothing else matches: no arithmetic conversion (`int` isn't caught by `long`, `unsigned` or `char`),
no conversion of an enumeration to its underlying type, no user-defined conversion, and a pointer to
a class doesn't match a reference to its base (`#!case NoArithmeticConversion`,
`#!case EnumIsNotInt`, `#!case PointerIsNotReferenceToClass`).  `throw 0` is an `int`, and isn't
caught by a handler of `int*`, `void*` or a pointer to a member
(`#!case TestCPPExceptionsNullAndZeroHandlers`).  How the runtime matches is on
[Exception Unwinding](unwinding.md#matching-a-handlers-type).

### Handler's parameter

<!-- tests CatchByReferenceChanges CatchByValueIsACopy CatchDerivedAsBaseValue CatchByValueCopies
CatchCopyThrowsTerminates -->

The handler's parameter is initialised from the exception object, or from its base part when `T` is
a base of `E` ([except.handle] p16).  A reference refers to the exception object itself, so a change
through it is seen by a handler that catches it after `throw;` (`#!case CatchByReferenceChanges`).
A parameter that is an object is a copy, made with its class's copy constructor: changing it changes
nothing a rethrow passes on, and a `D` caught as a `B` is a `B`, its virtual functions `B`'s
([except.handle] p17, `#!case CatchByValueIsACopy`, `#!case CatchDerivedAsBaseValue`).  The copy is
never left out: the exception object and the parameter are two objects while the handler runs
(`#!case CatchByValueCopies`).  The parameter is destroyed when the handler is left, before the
exception object.

A handler is active once its parameter is made ([except.handle] p7).  If that copy throws, the
exception has no handler yet, and [`std::terminate`] is called ([except.throw] p7,
`#!case CatchCopyThrowsTerminates`).

### When nothing handles it

<!-- tests UncaughtTerminates GlobalConstructorThrowsTerminates
TestCPPExceptionsUnwoundBeforeTerminate -->

An exception no handler matches calls [`std::terminate`] ([except.handle] p9): one that leaves
`main` (`#!case UncaughtTerminates`), and one that leaves a global's constructor, which runs before
`main` (`#!case GlobalConstructorThrowsTerminates`).  N4140 leaves whether the stack is unwound
first to the implementation; the compiler unwinds it: every function the exception left has
destroyed its locals, `main`'s too, before [`std::terminate`] is called, innermost first
(`#!case TestCPPExceptionsUnwoundBeforeTerminate`).  g++ unwinds nothing then.  An exception that
leaves a function registered with [`atexit`] calls [`std::terminate`] too ([except.terminate] p1,
[Start-up and Exit](startup.md#atexit)).

## Exception specifications

### Their forms

<!-- tests NoexceptSpecification NoexceptForms NoexceptFalseThrows NoexceptDependent
NoexceptSpecificationUndeclaredRefused NoexceptFunctionPointer NoexceptLambda
PointerToPointerSpecification
DynamicSpecPack DynamicSpecPackPattern DynamicSpecPackAndType DynamicSpecPackUnexpected
DynamicSpecPackEmpty -->

A function's declarator may end with an exception specification, which says what may leave the
function ([except.spec] p1, p8, p12):

| Specification | What may leave the function |
|---|---|
| none | anything (but see [the implicit ones](#implicit-specifications)) |
| `noexcept`, `noexcept(true)` | nothing |
| `noexcept(false)` | anything (`#!case NoexceptFalseThrows`) |
| `throw()` | nothing |
| `throw(A, B)` | an exception a handler of `A` or of `B` would match (`#!case DynamicSpecAllows`) |

`noexcept`, `noexcept(true)` and `throw()` are non-throwing (`#!case NoexceptSpecification`,
`#!case NoexceptForms`).  `noexcept(e)`'s `e` is a constant expression converted to `bool`, and may
name the function's parameters: `noexcept(noexcept(t.f()))` gives each instance of a template the
answer for its own `T` (`#!case NoexceptDependent`).  Its names must be declared
(`#!case NoexceptSpecificationUndeclaredRefused`).  `throw(A, B)` is deprecated in C++14
([except.spec] p18) and is taken.

In a template `throw(T...)` allows each type of the pack ([except.spec] p17,
[`CCPPExceptions::WrittenExceptions`], `#!case DynamicSpecPack`), `throw(T*...)` a pointer to each
(`#!case DynamicSpecPackPattern`), beside others as in `throw(T..., char)`
(`#!case DynamicSpecPackAndType`), and nothing else (`#!case DynamicSpecPackUnexpected`).  With an
empty pack it is `throw()` (`#!case DynamicSpecPackEmpty`).

A specification may be on a pointer to a function, and a call through it is then as noexcept as
the pointer says (`#!case NoexceptFunctionPointer`, `#!case PointerToPointerSpecification`); and on
a lambda, whose function call operator it is (`#!case NoexceptLambda`).  It isn't part of the
function's type ([except.spec] p13): two functions that differ only in it can't be overloaded.

### What may throw

<!-- tests NoexceptOperatorThrow NoexceptTemporaries -->

The `noexcept` operator asks of an expression whether it may throw, by what the functions it calls
are declared to allow ([Operators](operators.md#noexcept), [expr.unary.noexcept] p3).  A `throw` may
(`#!case NoexceptOperatorThrow`), and so may a call whose argument makes a temporary with a
constructor that may: `take(1)` with a `noexcept` `take(const X&)` may throw when `X(int)` isn't
`noexcept` (`#!case NoexceptTemporaries`).  The compiler leaves out its test for an exception after
a call of a function that can't throw, but not after a call through a pointer, which is always
tested ([Exception Unwinding](unwinding.md#carry-flag)).

### Declarations must agree

<!-- tests RedeclaredDifferentRefused OverrideLooserRefused PointerLooserRefused
PointerAssignedLooserRefused ImplicitDestructorLooserRefused
TestCPPExceptionsSpecificationsAgree PointerLocalLooserRefused
PointerLocalBracedLooserRefused PointerLocalFromPointerLooserRefused ReferenceLocalLooserRefused
MemberPointerLooserRefused MemberPointerLocalLooserRefused MemberPointerAssignedLooserRefused
PointerArgumentLooserRefused PointerConstructorArgumentLooserRefused
MemberPointerArgumentLooserRefused PointerDefaultArgumentLooserRefused
PointerReturnedLooserRefused ReferenceReturnedLooserRefused PointerTrailingReturnLooserRefused
PointerMemberInitialiserLooserRefused PointerDefaultMemberInitialiserLooserRefused
PointerDynamicLooserRefused PointerSpecificationGiven PointerDynamicSpecificationGiven
TemplateExceptionsAgree TemplateExceptionsAgreeDependent TemplateExceptionsAgreeNames
TemplateExceptionsAgreeExpressions TemplateExceptionsAgreeForms TemplateExceptionsAgreeMembers
TemplateExceptionsAgreeOverloads TemplateExceptionsAgreeInstantiation
TemplateExceptionsAgreeSpecialised TemplateExceptionsAgreeSpecialisedMember
TemplateExceptionsAgreeDynamic TemplateExceptionsDifferRefused TemplateExceptionsAddedRefused
TemplateExceptionsDifferDependentRefused TemplateExceptionsMemberTemplateRefused
TemplateExceptionsInstanceTemplateRefused TemplateExceptionsMemberRefused
TemplateExceptionsConstructorRefused TemplateExceptionsSpecialisationRefused
TemplateExceptionsSpecialisationAddedRefused TemplateExceptionsSpecialisationDeclaredRefused
TemplateExceptionsSpecialisationMemberRefused TemplateExceptionsSpecialisationTemplateRefused -->

When one declaration of a function has a specification that doesn't allow everything, every
declaration of it, the definition too, must have one that agrees ([except.spec] p3, p4):

- `void f() noexcept;` then `void f();` is refused, in either order
  (`#!case RedeclaredDifferentRefused`), and so is `void f() throw(int);` then
  `void f() throw(int, double) {}`.
- `throw()` and `noexcept` agree, as both allow nothing.
- `noexcept(false)` agrees with a declaration that has none.
- `throw(int, double)` agrees with `throw(double, int)`.
- A destructor declared in its class without a specification has its implicit one.  So `~S();` in
  the class and `S::~S() noexcept(false) {}` outside it are refused when the implicit one is
  `noexcept`.

`#!case TestCPPExceptionsSpecificationsAgree` has the last four.

A function template's declarations must agree in the same way
([`CCPPTemplateDefinitions::CheckExceptions`]):

- One declared `noexcept` and defined without it is refused
  (`#!case TemplateExceptionsDifferRefused`), and so is the other way round
  (`#!case TemplateExceptionsAddedRefused`); declared `noexcept` twice it is taken
  (`#!case TemplateExceptionsAgree`).
- A specification that depends on the parameters agrees with the same one written again,
  `noexcept(sizeof(T) == 1)` (`#!case TemplateExceptionsAgreeDependent`), whatever the parameters
  are called (`#!case TemplateExceptionsAgreeNames`, `#!case TemplateExceptionsAgreeExpressions`),
  and not with another expression (`#!case TemplateExceptionsDifferDependentRefused`).
- `throw()` agrees with `noexcept`, and `noexcept(false)` with a declaration that has none
  (`#!case TemplateExceptionsAgreeForms`).
- Overloads are compared each with its own declaration (`#!case TemplateExceptionsAgreeOverloads`).

The rule holds for what is defined outside a class or a class template:

- a member (`#!case TemplateExceptionsAgreeMembers`, `#!case TemplateExceptionsMemberRefused`);
- a constructor (`#!case TemplateExceptionsConstructorRefused`);
- a member template (`#!case TemplateExceptionsMemberTemplateRefused`,
  `#!case TemplateExceptionsInstanceTemplateRefused`).

A class template's destructor is compared in each instance, as one written without a specification
has its implicit one there ([class.dtor] p3).

An explicit specialisation must agree with what its template's specification is for its arguments
([`CCPPTemplateDefinitions::CheckSpecialisedExceptions`]):

- Of a template with `noexcept(sizeof(T) == 1)`, the one for `char` is `noexcept` and the one for
  `int` isn't (`#!case TemplateExceptionsAgreeSpecialised`).
- Of one with `throw(T)`, the one for `int` is `throw(int)`
  (`#!case TemplateExceptionsAgreeDynamic`).
- A class template's member is compared so too (`#!case TemplateExceptionsAgreeSpecialisedMember`).

One that leaves out its template's `noexcept` (`#!case TemplateExceptionsSpecialisationRefused`) or
adds one (`#!case TemplateExceptionsSpecialisationAddedRefused`) is refused.  So it is where it is
only declared (`#!case TemplateExceptionsSpecialisationDeclaredRefused`), and for a class template's
member (`#!case TemplateExceptionsSpecialisationMemberRefused`) or a member template's
(`#!case TemplateExceptionsSpecialisationTemplateRefused`).  An explicit instantiation may leave it
out (`#!case TemplateExceptionsAgreeInstantiation`).

A function that overrides a virtual function may allow no more than it ([except.spec] p5).  An
override without `noexcept` of a `noexcept` function, or with `throw(int, double)` of a `throw(int)`
one, is refused (`#!case OverrideLooserRefused`, `#!case TestCPPExceptionsSpecificationsAgree`).  A
tighter override, `throw(int)` of a `throw(int, double)` one, is allowed.  A destructor the compiler
makes is caught by the same rule, when a member lets it throw and the base's virtual destructor is
`noexcept` (`#!case ImplicitDestructorLooserRefused`).

A pointer or a reference to a function, or a pointer to a member function, declared with a
specification may be given only a function, or a pointer, that allows no more
(`#!case PointerLooserRefused`, `#!case PointerAssignedLooserRefused`).  The other way round is
allowed ([their forms](#their-forms)).  The rule holds wherever one is given its value
([except.spec] p5), and [`CCPPExceptions::CheckGivenExceptions`] refuses each:

- a variable's initialiser, at namespace scope or in a function, written `= f`, `(f)` or `{f}`
  (`#!case PointerLocalLooserRefused`, `#!case PointerLocalBracedLooserRefused`,
  `#!case ReferenceLocalLooserRefused`), and one given a looser pointer
  (`#!case PointerLocalFromPointerLooserRefused`);
- a pointer to a member function, initialised or assigned (`#!case MemberPointerLooserRefused`,
  `#!case MemberPointerLocalLooserRefused`, `#!case MemberPointerAssignedLooserRefused`);
- an argument for a parameter, a constructor's too, and a default argument where a call uses it
  (`#!case PointerArgumentLooserRefused`, `#!case PointerConstructorArgumentLooserRefused`,
  `#!case MemberPointerArgumentLooserRefused`, `#!case PointerDefaultArgumentLooserRefused`);
- a returned value, the return type written about the function's declarator or trailing it
  (`#!case PointerReturnedLooserRefused`, `#!case ReferenceReturnedLooserRefused`,
  `#!case PointerTrailingReturnLooserRefused`);
- a member's value, from a constructor's member initialiser or the member's own default one
  (`#!case PointerMemberInitialiserLooserRefused`,
  `#!case PointerDefaultMemberInitialiserLooserRefused`).

A `throw(...)` list is compared the same way (`#!case PointerDynamicLooserRefused`).  Each form
given a function that allows no more is taken (`#!case PointerSpecificationGiven`,
`#!case PointerDynamicSpecificationGiven`).  An overloaded name is the overload of the pointer's
type, so its specification is the one compared.

The specification is read where the pointer is declared, as it isn't part of the type.  So a default
argument is looked at where a call uses it, and a call through a pointer to a function isn't, as the
pointer's type doesn't say what its parameters allow.  g++ 13 with `-std=c++14` takes every form;
clang 18 refuses every one.

### Implicit specifications

<!-- tests NoexceptImplicitDestructor NoexceptImplicitConstructors DeallocationNoexcept
NoexceptDefaultedAndInheritedConstructors -->

A special member function the compiler declares, a destructor declared without a specification, and
an inherited constructor, have a specification of their own: they allow what the functions they call
for the class's bases and members allow, and nothing when those allow nothing ([except.spec] p14,
[class.dtor] p3).  So a destructor is `noexcept` unless a member's or base's isn't
(`#!case NoexceptImplicitDestructor`), and an implicit default or copy constructor is `noexcept`
when those of the members are, and when there are none (`#!case NoexceptImplicitConstructors`).  A
defaulted constructor and an inherited one follow the same rule
(`#!case NoexceptDefaultedAndInheritedConstructors`).  A default member initialiser that may throw
makes the default constructor allow anything.

An `operator delete` or `operator delete[]` declared without a specification is `noexcept`
([except.spec] p15, `#!case DeallocationNoexcept`).

### When an exception breaks a specification

<!-- tests NoexceptTerminates NoexceptThroughCallTerminates DynamicSpecAllows
DynamicSpecAllowsDerived ThrowNothingSpecUnexpected UnexpectedCalled UnexpectedThrowsAllowed
UnexpectedBadException UnexpectedTerminates -->

A function may throw or call what throws whatever it is declared to allow: a `noexcept` function
with a `throw` in it compiles ([except.spec] p11).  What happens is at run time, when an exception
reaches the function's outermost block and the specification doesn't allow it ([except.spec] p9):

- With `noexcept`, [`std::terminate`] is called (`#!case NoexceptTerminates`,
  `#!case NoexceptThroughCallTerminates`).  A `try` inside the function handles exceptions as
  anywhere.
- With `throw(A, B)`, an exception that matches `A` or `B` leaves as usual
  (`#!case DynamicSpecAllows`, `#!case DynamicSpecAllowsDerived`).  Any other calls
  [`std::unexpected`] once the function's locals are destroyed ([except.unexpected] p1,
  `#!case UnexpectedCalled`), and `throw()` allows none (`#!case ThrowNothingSpecUnexpected`).

[`std::unexpected`] calls the handler [`std::set_unexpected`] gave, which must not return, but may
throw ([except.unexpected] p3).  An exception the specification allows goes on from the call of the
function (`#!case UnexpectedThrowsAllowed`).  One it doesn't allow becomes a [`std::bad_exception`]
if [`std::bad_exception`] is listed (`#!case UnexpectedBadException`), and else calls
[`std::terminate`] (`#!case UnexpectedTerminates`).  With no handler set, or one that returns,
[`std::unexpected`] calls [`std::terminate`].  How the check is written is on
[Exception Unwinding](unwinding.md#exception-specifications).

## Exceptions in constant expressions

<!-- tests ConstexprThrowTakenRefused ConstexprTryRefused ConstexprThrowNotTaken -->

A `throw` that is reached makes an expression no constant ([expr.const] p2.20): a `constexpr`
variable initialised by a call that reaches one is refused (`#!case ConstexprThrowTakenRefused`).
One not reached is allowed, so a `constexpr` function may throw for an argument it can't take and
still give constants for the others, and throws at run time (`#!case ConstexprThrowNotTaken`).  A
`constexpr` function can't have a `try` block, nor a function-try-block ([dcl.constexpr] p3, p4,
`#!case ConstexprTryRefused`).  More on what a constant may do is on
[Constant Expressions](constants.md#casts-this-new-and-comparisons).

## Special functions

<!-- tests TerminateCallsHandler SetTerminateReturnsPrevious UncaughtException
UncaughtExceptionInTerminate UncaughtExceptionLeavesNoexcept UncaughtExceptionTerminateCalled
TerminateHandlerRethrows TerminateHandlerCurrentException -->

[`std::terminate`] ends the program when exception handling can't go on ([except.terminate] p1), in
the cases above: an exception nobody handles, one that leaves a `noexcept` function or a destructor
run for unwinding, `throw;` with nothing handled, a handler's parameter whose copy throws, and one
[`std::unexpected`] can't turn into an allowed exception.  A program may call it too.  It calls the
handler [`std::set_terminate`] gave (`#!case TerminateCallsHandler`); [`std::set_terminate`] returns
the handler it replaces, and [`std::get_terminate`] gives the one set
(`#!case SetTerminateReturnsPrevious`).  With no handler, or one that returns, it calls [`abort`]
([terminate.handler] p3), and the program's status is 1.  The other places it is called are on
[Exception Unwinding](unwinding.md#stdterminate-and-stdunexpected).

[`std::uncaught_exception`] is true from the moment an exception object is made until a handler for
it is entered, and again from a `throw;` until the exception is caught again ([except.uncaught] p1):
a destructor run by unwinding sees true, and the handler false (`#!case UncaughtException`).

An exception that calls [`std::terminate`] is being handled while the terminate handler runs
([except.handle] p7, p8), whether nobody handled it (`#!case UncaughtExceptionInTerminate`) or it
would have left a `noexcept` function (`#!case UncaughtExceptionLeavesNoexcept`):
[`std::uncaught_exception`] is false, `throw;` throws it again (`#!case TerminateHandlerRethrows`),
and [`std::current_exception`] gives it (`#!case TerminateHandlerCurrentException`).  A program that
calls [`std::terminate`] itself handles nothing by that, so in a destructor run by unwinding it is
still true (`#!case UncaughtExceptionTerminateCalled`).

## What the language and the library throw

<!-- tests BadAllocFromReplacedNew BadArrayNewLength BadCast BadTypeid NothrowNewNull
ClassNewNoexceptNull SetNewHandlerReturnsPrevious StandardExceptionsDerive UserExceptionWhat
ExceptionCopies ExceptionPtr ExceptionPtrNull ExceptionPtrKeepsObject MakeExceptionPtr
NestedException -->

Besides `throw`, these throw ([except.throw] p1):

| What | Throws | Case |
|---|---|---|
| `new`, when the allocation function has no memory | [`std::bad_alloc`] | `#!case BadAllocFromReplacedNew` |
| `new T[n]` with `n` negative or too big | [`std::bad_array_new_length`] | `#!case BadArrayNewLength` |
| `dynamic_cast<T&>` of an object that isn't a `T` | [`std::bad_cast`] | `#!case BadCast` |
| `typeid(*p)` of a null `p` to a polymorphic class | [`std::bad_typeid`] | `#!case BadTypeid` |

An allocation function declared `noexcept` reports no memory by returning null instead: `new` then
makes nothing and gives null, as `new (std::nothrow)` and a class's `noexcept` `operator new` show
(`#!case NothrowNewNull`, `#!case ClassNewNoexceptNull`).  [`std::set_new_handler`] returns the
handler it replaces (`#!case SetNewHandlerReturnsPrevious`).  The rest of `new` is on
[Casts, typeid, new and delete](casts-and-memory.md#new).

The library's exceptions all derive from [`std::exception`], and each `what()` gives a string
(`#!case StandardExceptionsDerive`); a program's own class may derive from it and override `what()`
(`#!case UserExceptionWhat`), and its objects copy (`#!case ExceptionCopies`).

Libc65's `<exception>` has [`std::exception_ptr`]: [`std::current_exception`] gives one that refers
to the exception being handled, or a null one with none (`#!case ExceptionPtr`,
`#!case ExceptionPtrNull`); the exception object lives as long as one refers to it, after its
handler is left (`#!case ExceptionPtrKeepsObject`).  [`std::rethrow_exception`] throws it again, and
`std::make_exception_ptr` makes one from a value (`#!case MakeExceptionPtr`).
`std::throw_with_nested` throws an object that holds the exception being handled, and
`std::rethrow_if_nested` throws that one again (`#!case NestedException`).  How these count their
exception is on [Exception Unwinding](unwinding.md#rethrowing-and-stdexception_ptr).

## Threads

In a W65C816 program built with the HCP65 kernal's threads, each thread has exceptions of its own:
the exceptions in flight and those being handled are the thread's, so `throw;`,
[`std::uncaught_exception`] and [`std::current_exception`] answer for the thread that calls them.
The terminate and unexpected handlers are the program's, shared by its threads.  The blocks kept for
when [`malloc`] has no memory are too, and are taken under a lock.  An [`std::exception_ptr`] may be
handed to another thread; the exception object it holds is destroyed by whichever thread first finds
that nothing holds it any more.  Libc65's `exception.cpp` and `libc65lock.h` say how.

## Built without exceptions

A program built without the `Exceptions` option can't throw or catch:

- `throw`, `try` and a function-try-block are refused (`throw can't be used: the program is built
  without exceptions (the Exceptions option)`, [Compile Options](options.md#exceptions)), even a
  `throw` in the operand of `noexcept`, which isn't worked out.
- Exception specifications are taken and checked as above, and `noexcept(e)` gives the same values,
  but nothing is done at run time: no exception can reach a function.
- Libc65's `operator new` returns null when it has no memory, and `new T` tests what any allocation
  function gives: null makes nothing and is the result
  ([Casts, typeid, new and delete](casts-and-memory.md#when-there-is-no-memory)).  A
  `dynamic_cast` to a reference that fails, and `typeid(*p)` of a null `p`, stop the program
  ([Objects at Run Time](objects.md#dynamic_cast)).
- Libc65's `exception.cpp` compiles without the option too, all but what throws, and is linked
  whatever the option, so [`std::terminate`], [`std::set_terminate`], [`std::uncaught_exception`]
  and [`std::exception`]'s members are there
  ([Language Support Library](library.md#exception-handling-exception)).

What the option changes in the code and the ABI is on
[Exception Unwinding](unwinding.md#without-exceptions).

## Left to the implementation

| N4140 | Left open | The compiler |
|---|---|---|
| [except.throw] p4 | How the exception object's memory is allocated | From [`malloc`], with a header; four blocks of 64 bytes are kept for when it has none ([Exception Unwinding](unwinding.md#exception-object)) |
| [except.handle] p9, [except.terminate] p2 | Whether the stack is unwound before [`std::terminate`] when no handler matches | It is, wholly: `main`'s locals are destroyed too |
| [except.terminate] p2 | How far the stack is unwound before [`std::terminate`] when an exception reaches a `noexcept` function | The functions the exception left are unwound; the `noexcept` function's own locals aren't destroyed |
| [except.unexpected] p3 | The [`std::bad_exception`] that replaces an exception a specification doesn't allow | A default-made one; its `what()` is `"std::bad_exception"` |
| [class.copy] p31 | Whether the copy from the exception object to a handler's parameter is left out | Never |
| [except.spec] p4 | Diagnosing specifications that differ between units | Only within a unit |
| [exception] p7 and the like | What `what()` gives | The class's name: `"std::exception"`, `"std::bad_alloc"`, `"std::bad_cast"` and so on |
| [propagation] p8 | Whether [`std::current_exception`] refers to the exception object or a copy | The object itself |

## Where the compiler differs

The compiler accepts these, which C++14 refuses:

- Throwing a pointer to an incomplete class, and a handler of one ([except.throw] p3,
  [except.handle] p1).
- Throwing an object whose class's destructor is private or deleted ([except.throw] p5).
- `noexcept(e)` whose `e` isn't a constant expression, such as a call of a function that isn't
  `constexpr`, even when the function is called ([except.spec] p1).
- An exception specification in a `typedef` ([except.spec] p2; C++17 allows it), and an incomplete
  class in a `throw(...)` list.
- Microsoft's `throw(...)`, which allows anything, as `noexcept(false)` does.

It differs in what these do:

- [`std::uncaught_exception`] is false while a handler's parameter is copied from the exception
  object, where C++14 has it true until the parameter is made ([except.handle] p7, [except.uncaught]
  p1).
- `noexcept` of a call that is itself a constant expression is false, as in g++
  ([Operators](operators.md#noexcept)).
- Built without exceptions, Libc65's `operator new` returns null when it has no memory, where
  C++14 has it throw ([Built without exceptions](#built-without-exceptions)).

## Not supported

- A handler of an array or of a function: `catch (int a[3])` is refused as not supported, where
  C++14 makes it a handler of `int*`.
