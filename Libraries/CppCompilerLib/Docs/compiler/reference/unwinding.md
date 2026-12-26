# Exception Unwinding

How a program built with exceptions (the `Exceptions` option, [Compile Options](options.md)) throws,
finds a handler and unwinds, on each processor: what a `throw` compiles to; what a caller does after
a call; what a `try` and its handlers call; how a handler's type is matched; and what
[`std::terminate`] and [`std::unexpected`] do.  This is enough for hand-written assembly to call
compiled code that may throw, to be called by it, and to throw or catch, and for a debugger to
follow an exception.  The rules of the language (what may be thrown and caught, what is destroyed
and in what order) are on [Exception Handling](exceptions.md); this page is the machinery under
them.

The scheme is the same on both processors.  A function that throws returns to its caller as any
function does, with the carry flag set; its caller tests the flag after the call and, if it is
set, goes to code of its own that destroys what it made and then either enters one of its
handlers or returns with the carry set in turn.  Nothing walks the stack: there are no unwind
tables, no records in a frame, nothing registered when a `try` is entered, and no frame pointer
chain to follow.  Each function's way out for an exception is ordinary code in that function.
What only an exception can reach is the runtime's: Libc65's [`Libc65/exception.cpp`], a few C
functions the compiler calls by name, which keep the thrown objects and match handlers against
them.

## Carry flag

<!-- tests TestCPPCallsExceptionCarry -->

Every function in a program built with exceptions returns with the carry flag clear, unless an
exception is leaving it, when the carry is set.  That is true of every function the compiler
writes, whether or not it can throw: one declared `noexcept`, a constructor, a destructor, a
thunk, a function written for a lambda and the routines the compiler writes for itself, since any
of them may be called through a pointer, and such a call is tested.  A function that returns
with the carry set has no result: A, X and a returned object's memory hold nothing meaningful
(`#!case HiddenResultThrows`, `#!case LongLongFunctionThrows`, `#!case FloatFunctionThrows`).
Assembly that calls a function that throws sees the carry set straight after the call
(`#!case TestCPPCallsExceptionCarry`).

| | 65C64 | W65C816 |
|---|---|---|
| Normal exit | the frame removed by `add S, n`, which leaves the carry clear; with no frame, `add S, 0` before `ret` | `tdc`, `clc`, `adc n`, `tcs`, then only loads, transfers and `pld` before `rtl`; any other `rtl` has a `clc` before it |
| Exit with an exception | `cmp S, S` (no borrow: the carry is set) before `ret` | `sec` before `rtl` |
| The test after a call | `bras c, label` straight after the `jsr`, before the arguments are removed | `bcs label` after the `jsl` when the arguments are pulled with `ply` (up to 8 bytes), which keeps the carry; else the carry is made a word before the arguments are removed (`ldy 0`, `bcc`, `iny`, `sty`) |

On the 65C64 removing the arguments (`add S, n`) clears the carry, so the branch comes first and the
code it goes to, written after the function's `ret`, removes them itself.  On the W65C816 removing
them (`tsc`, `clc`, `adc n`, `tcs`) clears it too, so a call with more than 8 bytes of arguments
keeps the flag in a word of the frame ([`IR816ClearExitCarries`] writes the `clc` before an exit
that needs one; [`CIR65Backend::ReturnCode`] writes the 65C64's exits).

A call is tested when it may throw: a call of a function not declared with a non-throwing
exception specification, by name or as a virtual call, and every call through a pointer to a
function, even one whose type is `noexcept` (`#!case VirtualCallThrows`,
`#!case FunctionPointerThrows`, `#!case NoexceptFunctionPointer`).  So assembly that throws and
returns with the carry set, reached through a `noexcept` pointer, has its exception caught by the
caller's handler (`#!case TestCPPCallsExceptionCarry`).  A call of a function declared
`noexcept` (or `throw()`) isn't tested: what the carry holds after it is ignored.  A call in tail
position may become a jump when the way an exception goes from it is the same exit with the carry
set: the callee's carry is then the function's ([Compile Options](options.md#tail-calls)).

`main` returns in the same way.  The start-up code tests the carry after calling `main` and, when
it is set in a program built with exceptions, calls [`std::terminate`] (Libc65's [`__Terminate`]).
It knows the program was built with exceptions by `R_Exceptions`, a byte every unit compiled with
exceptions defines (in a COMDAT section, so the program has one) and the start-up refers to
weakly: without it the carry after `main` is ignored (`#!case UncaughtTerminates`).

## A throw

`throw e` compiles to two calls of the runtime, the object made between them, and a jump
([`CCPP65IRFrontEnd::ThrowExpression`]):

1. `__AllocateException(size)` gives memory for the exception object; its argument is the
   thrown type's `sizeof`.
2. The exception object is made there from the operand, as a variable of the thrown type is made
   from its initialiser: a temporary operand is made in place, and an lvalue is copied or moved
   into it.  If that construction throws, the memory is given back with `__FreeException(object)`
   and the new exception goes on instead (`#!case ThrownCopyThrows`).  A value that isn't a class
   is stored.
3. `__Throw(object, type info, destroyer)` hands it to the runtime: its address, the address of the
   thrown type's type info, and the function that destroys it (its destroyer, described below), or 0
   for a type with no destructor.
4. A jump to where an exception goes from that place in the function: the code that undoes what
   the function made, then the handlers of the `try` the throw is in, else the function's exit
   with the carry set ([Unwinding a frame](#unwinding-a-frame)).

The thrown type is the operand's type without a reference and without top-level `const` and
`volatile`; an array becomes a pointer to its first element and a function a pointer to the
function ([except.throw] p3, `#!case ThrownConstDropped`, `#!case ArrayDecays`,
`#!case FunctionDecays`, `#!case StringLiteralDecays`).  It is the operand's static type, not the
dynamic type of an object a reference refers to (`#!case ThrowStaticType`).

The type info is the one `typeid` gives (`_E__3` for a class `E`, `_3i` for `int`); the destroyer
is `R_DestroyThrown` followed by the type's mangled name (`R_DestroyThrownC1E`), written once for
each class thrown, in a COMDAT section, and it calls the class's destructor on the object it is
given ([Names](names.md), [Objects at Run Time](objects.md)).

With this program:

```{.cpp .no-check}
struct E { int v; E(int i) : v(i) {} ~E() { v = 0; } };
struct L { int* p; L(int* q) : p(q) {} ~L() { (*p)++; } };
int giCount;
__attribute__((noinline)) void Thrower(int i)
{
	if (i > 2) throw E(i);
}
__attribute__((noinline)) int Middle(int i)
{
	L l(&giCount);
	Thrower(i);
	return i;
}
int main()
{
	try
	{
		Middle(5);
	}
	catch (const E& e)
	{
		return e.v + giCount * 10;
	}
	return 0;
}
```

`Thrower` is, on the 65C64 (its argument in A):

```text
_Thrower__Fi.a:
		psh V
		cpy V, A
		cmp V, 3
		braso (n, v), L43
		psh 4:32
		jsr ___AllocateException
		add S, 4
		cpy X, A
		cpy [X], V
		cpy A, R_DestroyThrownC1E
		psh A
		cpy A, _E__3
		psh A
		psh X
		jsr ___Throw
		add S, 12
		pul V
		cmp S, S
		ret
L43:
		pul V
		add S, 0
		ret
```

and on the W65C816 the same calls, with each pointer pushed as two words, its high word first,
and the result of [`__AllocateException`] in A (low word) and X (high word):

```text
		pea 2
		jsl ___AllocateException
		ply
		sta [D + 23]
		stx [D + 25]
		lda [D + 27]
		sta [[D + 23]:24]
		pea R_DestroyThrownC1E >> 16
		pea R_DestroyThrownC1E & 0xFFFF
		pea _E__3 >> 16
		pea _E__3 & 0xFFFF
		pei [D + 25]
		pei [D + 23]
		jsl ___Throw
		tsc
		clc
		adc 12
		tcs
		tdc
		clc
		adc 28
		tcs
		pld
		sec
		rtl
```

`throw;` compiles to a call of [`__Rethrow`] and the same jump
([Rethrowing and std::exception_ptr](#rethrowing-and-stdexception_ptr)).  What the language
throws is thrown by routines in Libc65 that the code calls as it would call any function that may
throw: [`__ThrowBadCast`] for a `dynamic_cast` to a reference that fails, [`__ThrowBadTypeid`] for
`typeid` of `*p` with `p` null, and [`__ThrowBadArrayNewLength`] (in `new.cpp`) for a `new T[n]`
whose count is too big; `operator new` throws [`std::bad_alloc`] itself (`#!case BadCast`,
`#!case BadTypeid`, `#!case BadArrayNewLength`, `#!case BadAllocFromReplacedNew`).

## Exception object

<!-- tests TestLibc65ExceptionStacks -->

[`__AllocateException`] takes the object's memory from [`malloc`], with a header of the runtime's in
front of it, and gives the address after the header, where the object is made.  When [`malloc`]
has nothing it takes one of four blocks kept for that, each with room for an object of up to 64
bytes, so that [`std::bad_alloc`] can still be thrown; with neither, it calls [`std::terminate`]
(`#!case TestLibc65ExceptionStacks`).  N4140 leaves how the memory is allocated open
([except.throw] p4).

The header (Libc65's `SException`) is Libc65's own, not part of the ABI: compiled code never
reads it, and assembly reaches an exception only through the routines below.  Its size and
fields may change with Libc65.  Laid out by the rules of [Data Layout](data.md#alignment), it is
28 bytes on the W65C816 and 32 on the 65C64, so the object is that far from the start of the
block, and a debugger can read it at the object's address less 28 or 32:

| Field | W65C816 offset | 65C64 offset | What it is |
|---|---|---|---|
| `psType` | 0 | 0 | The thrown type's type info. |
| `pfDestroy` | 4 | 4 | The destroyer given to [`__Throw`], or 0. |
| `psNextInFlight` | 8 | 8 | The next older exception in flight. |
| `psNextHandled` | 12 | 12 | The next older exception being handled. |
| `pvCaught` | 16 | 16 | A pointer the match worked out, for a handler of a pointer type. |
| `uiHandlers` | 20 (2 bytes) | 20 (4 bytes) | How many handlers are in it now. |
| `uiHeld` | 22 (2 bytes) | 24 (4 bytes) | How many [`std::exception_ptr`]s hold it. |
| `bInFlight` | 24 | 28 | 1 while it is in flight. |
| `bPooled` | 25 | 29 | 1 if its memory is one of the four blocks. |
| `bDestroyed` | 26 | 30 | 1 once it has been destroyed, so that two threads finding it finished destroy it once. |

The runtime keeps two stacks of exceptions, each thread its own in a program with threads: those in
flight (thrown and not yet caught), the newest first, and those being handled (caught, with a
handler not yet left), the newest first.  [`__Throw`] puts an exception on the first; a handler's
[`__BeginCatch`] moves the newest in flight to the second; [`__EndCatch`], when the handler is left,
takes it off.  An exception thrown and caught while another is being handled is pushed above it and
taken off first, and the same exception can be in both, when a handler rethrows it
(`#!case NestedHandledExceptions`, `#!case ExceptionLivesThroughRethrow`).

An exception object is destroyed, by its destroyer, and its memory given back when no handler is
in it, it isn't in flight and no [`std::exception_ptr`] holds it: when its last handler is left by
any way out (its end, a `return`, a `break`, an exception), and not before
(`#!case ExceptionObjectLifetime`, `#!case ExceptionDestroyedOnReturn`,
`#!case ExceptionDestroyedWhenHandlerThrows`, `#!case ExceptionPtrKeepsObject`).

## Finding a handler

There is no search at run time.  A `try` block is written so that an exception from anywhere in
it goes, once what the block made since it began is undone, to its handlers' code, which asks
the runtime about each handler in the order they are written ([`CCPP65IRFrontEnd::TryHandlers`]):

1. `__Match(type info)` with the handler's type info: not 0 means the handler takes the
   exception, and the result is where its parameter is made from.  `catch (...)` asks nothing and
   takes any exception.
2. The first handler that takes it is entered; with none, the exception goes on from the `try` as
   from any place outside it: what the enclosing code made is undone, then the next `try` out,
   else the function's exit with the carry set (`#!case HandlersInOrder`,
   `#!case NoMatchPropagates`, `#!case CatchEllipsis`).

A handler that is entered calls [`__BeginCatch`], which moves the exception from in flight to
being handled (and returns the object's address), then makes its parameter from what [`__Match`]
gave: a reference is bound to it, a class object is copied from it with its copy constructor and
is a local of the handler, and any other type is loaded from it (`#!case CatchByReferenceChanges`,
`#!case CatchByValueIsACopy`).  The handler isn't active until its parameter is made, so an
exception from that copy is [`std::terminate`] (`#!case CatchCopyThrowsTerminates`).  Every way out
of the handler (its end, a jump, a `return` or an exception) calls [`__EndCatch`].

`main` of the program above is, on the 65C64:

```text
_main:
		psh V
		cpy A, 5
		jsr _Middle__Fi.a
		bras c, L19
		cpy A, 0
		pul V
		add S, 0
		ret
L19:
		cpy A, _E__3
		psh A
		jsr ___Match
		add S, 4
		cpy V, A
		cmp A, 0
		bras z, L21
		jsr ___BeginCatch
		cpy X, [_giCount]
		cpy A, X
		shl A, 2
		add A, X
		shl A, 1
		cpy X, A
		cpy A, [V]
		add A, X
		cpy V, A
		jsr ___EndCatch
		cpy A, V
		pul V
		add S, 0
		ret
L21:
		pul V
		cmp S, S
		ret
```

and on the W65C816 the test after the call is `bcs` (the `tax` between keeps the carry), and
[`__Match`] returns its pointer in A and X:

```text
		lda 5
		jsl _Middle__Fi.a
		tax
		bcs L15
		...
L15:
		pea _E__3 >> 16
		pea _E__3 & 0xFFFF
		jsl ___Match
		ply
		ply
		sta [D + 23]
		stx [D + 25]
		lda [D + 25]
		bne L18
		lda [D + 23]
L18:
		beq L17
		jsl ___BeginCatch
		...
		jsl ___EndCatch
```

A function-try-block's handlers are found the same way; the `try` begins before a constructor's
bases and members are made, and what the `try` made is undone before its handlers are entered.  A
constructor's or destructor's handler that reaches its end rethrows (`#!case FunctionTryBlock`,
`#!case ConstructorFunctionTryRethrows`, `#!case FunctionTryMembersDestroyedFirst`).

## Matching a handler's type

<!-- tests TestLibc65ExceptionMatch -->

[`__Match`] compares the type info of the newest exception in flight with the handler's.  The
handler's type is taken as a thrown type is: without a reference, without top-level `const` and
`volatile`, an array or a function as a pointer.  So `catch (const E&)`, `catch (E)` and
`catch (E&)` all give `_E__3` (`#!case HandlerConstIgnored`).  Type infos are compared by address:
each type has one type info in a program (a COMDAT section), or one local to its unit if the type is
the unit's own, as a class in an unnamed namespace is
([Objects at Run Time](objects.md#labels-and-equality-across-units)).

What a type info holds is on [Objects at Run Time](objects.md).  The match reads these parts of it:

- its kind, the low byte of its kind word (the 4 bytes after its name's pointer);
- a pointer's pointee, and the `const` and `volatile` of what it points to (bits 8 and 9 of the kind
  word);
- a class's list of subobjects, each with its offset in a complete object, whether it is reached
  through public bases only, and which virtual base it is in.

A handler of type `H` takes an exception object of type `T` when ([except.handle] p3,
`#!case TestLibc65ExceptionMatch`):

| `T` | `H` | [`__Match`] gives |
|---|---|---|
| any | the same type | the object |
| a class | a class that is a base of `T`, once, and public on every step | the base subobject: the object plus its offset (`#!case CatchDerivedAsBaseReference`, `#!case CatchSecondBase`, `#!case VirtualBaseCaught`) |
| `std::nullptr_t` | any pointer or pointer to a member | a null pointer (`#!case CatchNullPointer`) |
| a pointer | a pointer to the same type with `const` and `volatile` added at any level, as a qualification conversion allows ([conv.qual]) | the object (`#!case CatchConstPointer`, `#!case PointerKeepsConst`) |
| a pointer to an object | a pointer to `void` with at least the pointee's `const` and `volatile` | the object (`#!case CatchVoidPointer`) |
| a pointer to a class | a pointer to a base of it, once and public, with at least the pointee's `const` and `volatile` | a pointer moved to the base, as the conversion in the program would move it; a null pointer stays null (`#!case CatchPointerToBase`, `#!case CatchPointerToSecondBase`) |
| a pointer to a member | a pointer to a member of the same class, qualified as above | the object |

Nothing else matches: no arithmetic conversion (`int` doesn't match `long`, `unsigned int` or
`char`), an enumeration doesn't match its underlying type, a private or ambiguous base doesn't
match, a pointer to a class doesn't match a reference to its base, `B**` doesn't match `A**`, and no
user-defined conversion is tried (`#!case NoArithmeticConversion`, `#!case EnumIsNotInt`,
`#!case PrivateBaseNotCaught`, `#!case AmbiguousBaseNotCaught`,
`#!case PointerIsNotReferenceToClass`).

A handler of a reference to a pointer or a pointer to a member that isn't a reference to `const`,
`catch (B*& r)`, asks [`__MatchExact`] instead: it gives the object for the same type only, as
[except.handle] p3 allows the pointer conversions and `nullptr` only to a handler of `T` or
`const T&` (`#!case PointerReferenceHandlerExact`).

When [`__Match`] moves a pointer, it keeps the moved pointer in the exception's header
(`pvCaught`) and returns that word's address, so a handler always reads its parameter from what
[`__Match`] returned.  A thrown pointer to a class whose base is virtual is moved through the
object's vtable, as the program's own conversion is, since the object pointed to may itself be a
base of a bigger one.

## Unwinding a frame

A frame records nothing for exceptions.  Each function undoes what it made itself: for every
place a call may throw from, the code knows what is alive there, and the exception goes to a
chain of blocks, one for each thing to undo, the newest first, that ends at the handlers of the
`try` it is in or at the function's exit ([`CCPP65IRFrontEnd::Landing`]).  A block is shared by
every place that has the same things alive under it, so a function has one for each thing it
must undo however many calls can throw past it.  What is undone ([except.ctor]):

| What was made | What the exception does |
|---|---|
| A local or a temporary with a destructor | The destructor runs; a temporary made in only one arm of a conditional only if that arm ran (`#!case UnwindLocalsInReverse`, `#!case UnwindTemporaries`, `#!case ConditionalTemporaryDestroyed`) |
| The elements of an array made so far | Destroyed, the last made first (`#!case ArrayPartlyConstructed`, `#!case ArrayOfArraysPartlyConstructed`) |
| A constructor's bases and members made so far | Destroyed, the last made first (`#!case MemberConstructorThrows`, `#!case BaseDestroyedWhenMemberThrows`, `#!case VirtualBaseDestroyed`) |
| A destructor's members and bases not yet destroyed | Destroyed, when the destructor's body or one of them throws (`#!case MembersDestroyedWhenDestructorThrows`) |
| `new`'s memory, its object not made | Given to the `operator delete` that matches the allocation function (`#!case NewConstructorThrowsFrees`, `#!case PlacementDeleteCalled`) |
| A handler being run | [`__EndCatch`] |
| A static local being made | Its guard put back to 0, so it is made again next time (`#!case StaticLocalRetried`) |
| An exception object being made | `__FreeException(object)` |

On the way, the function's frame stays as it is; once the chain reaches the function's exit,
the frame is removed as at a normal return and the function returns with the carry set.  The
65C64 code of `Middle` above shows it: the call's test goes to a copy of `L`'s destructor (made
inline) and then to the exit:

```text
_Middle__Fi.a:
		psh V
		cpy V, A
		cpy A, V
		jsr _Thrower__Fi.a
		bras c, L38
		add [_giCount], 1
		cpy A, V
		pul V
		add S, 0
		ret
L38:
		add [_giCount], 1
		pul V
		cmp S, S
		ret
```

While one of these blocks is running, an exception from a call it makes (a destructor that
throws) is [`std::terminate`]: such a call is tested, and its test goes to [`__Terminate`]
([except.terminate] p1, `#!case ThrowWhileUnwindingTerminates`).  A destructor called on a normal
way out that throws (one declared `noexcept(false)`) sends the exception to the things made
before the destructor's object, not to it again (`#!case DestructorThrows`).

## Rethrowing and std::exception_ptr

`throw;` calls [`__Rethrow`], which puts the newest exception being handled in flight again
(it is still being handled until its handler is left), then jumps as a throw does; the handler's
[`__EndCatch`] on the way out doesn't destroy it, since it is in flight.  With no exception being
handled, or the newest one already in flight, it calls [`std::terminate`] ([except.throw] p9,
`#!case RethrowKeepsDynamicType`, `#!case RethrowInCalledFunction`,
`#!case RethrowNothingTerminates`, `#!case TestLibc65ExceptionTerminate`).

[`std::exception_ptr`] is one pointer, 4 bytes: the address of the exception object it holds, or
0.  The runtime counts its holders in the object's header, so an exception lives as long as one
holds it, after its handlers are left.  [`std::current_exception`] gives the newest exception
being handled, counted ([`__CurrentException`]), or a null one with none; a copy counts
one more ([`__ExceptionPtrCopy`]), and a destructor or an assignment one fewer
([`__ExceptionPtrRelease`]), destroying the exception when nothing else is in it.
`std::rethrow_exception(p)` marks `p`'s exception as the one the next [`__Rethrow`] is to throw
and does `throw;`; a null `p` is [`std::terminate`] (`#!case ExceptionPtr`,
`#!case ExceptionPtrNull`, `#!case MakeExceptionPtr`).  [`std::nested_exception`] holds
[`std::current_exception`] from when it was made (`#!case NestedException`).  All of these are
Libc65's, in `<exception>`.

## Exception specifications

<!-- tests TestCPPCallsUnwoundBeforeTerminate -->

A function no exception may leave has no exit with the carry set.  Such are a function declared
`noexcept`, a destructor not declared `noexcept(false)`, and the routines the compiler writes for
itself (a global's initialiser run at start-up, a finaliser, a thrown object's destroyer).  Where an
exception would go out of such a function, outside any `try` in it, the code calls [`__Terminate`]
instead ([except.spec] p9, `#!case NoexceptTerminates`, `#!case NoexceptThroughCallTerminates`,
`#!case ImplicitNoexceptDestructorTerminates`, `#!case GlobalConstructorThrowsTerminates`).  A `try`
inside it is handled as anywhere else.  A `throw()` function has no such exit either, but goes to
[`std::unexpected`] first (below).

N4140 leaves it to the implementation whether the stack is unwound before [`std::terminate`] is
called ([except.terminate] p2).  Here, an exception that leaves `main`, with no handler for it,
has unwound everything: each function on the way has destroyed its locals, `main`'s too, before
the start-up calls [`std::terminate`].  An exception stopped by a function no exception may leave
has unwound the functions it came through, but not the stopping function's own locals, which
aren't destroyed, nor those of the functions that called it
(`#!case TestCPPCallsUnwoundBeforeTerminate`).

A dynamic exception specification `throw(A, B)` gives the function an exit that checks the
exception before it leaves ([`CCPP65IRFrontEnd::UnexpectedBlock`], [except.unexpected]):

1. [`__Match`] with each listed type's type info: one that takes the exception (a listed type, or a
   class publicly derived from one) lets it leave, with the carry set.
2. Else [`__BeginCatch`], so the exception is being handled, and [`__Unexpected`], which calls
   the handler [`std::set_unexpected`] set.  If it returns, or there is none, it calls
   [`std::terminate`].
3. If it throws, [`__EndCatch`] ends the first exception and the new one is checked against the
   list as in 1.
4. One the list doesn't allow is replaced by [`std::bad_exception`] ([`__ThrowBadException`]) if the
   list has [`std::bad_exception`], and is [`std::terminate`] if not.

`throw()` allows nothing: the exit goes straight to 2 (`#!case DynamicSpecAllows`,
`#!case DynamicSpecAllowsDerived`, `#!case UnexpectedCalled`, `#!case UnexpectedThrowsAllowed`,
`#!case UnexpectedBadException`, `#!case UnexpectedTerminates`,
`#!case ThrowNothingSpecUnexpected`).  On the 65C64, `void Listed(int i) throw(int,
std::bad_exception)` that calls a function that may throw has this exit:

```text
L9:
		cpy A, _3i
		psh A
		jsr ___Match
		add S, 4
		cmp A, 0
		brac z, L15
		cpy A, _std__bad_exception__3
		psh A
		jsr ___Match
		add S, 4
		cmp A, 0
		brac z, L15
		jsr ___BeginCatch
		jsr ___Unexpected
		brac c, L16
		jsr ___EndCatch
		...                             the two matches again
		jsr ___ThrowBadException
		brac c, L16
L15:
		cmp S, S
		ret
L16:
		jsr ___Terminate
		stp
```

## std::terminate and std::unexpected

<!-- tests TestLibc65ExceptionTerminate -->

[`std::terminate`] is called:

- when an exception leaves `main`, by the start-up code;
- when an exception would leave a function no exception may leave (above);
- when a destructor or other call made while unwinding throws;
- when a handler's parameter can't be copied without an exception;
- by `throw;` with no exception being handled, and by [`std::rethrow_exception`] of a null pointer;
- when a `throw(...)` list's check doesn't allow an exception and [`std::bad_exception`] isn't
  listed, or the unexpected handler returns;
- when [`__AllocateException`] has no memory;
- by a call of a pure virtual function, in a program with exceptions.

[`std::terminate`] calls the handler [`std::set_terminate`] set, once: the handler is forgotten
before it is called, so a handler that calls [`std::terminate`] again stops.  Compiled code and the
start-up call Libc65's [`__Terminate`], which makes the newest exception in flight the one being
handled, then does the same.  If the handler returns, or there is none, it calls [`abort`], which
ends the program with `_Exit(EXIT_FAILURE)` (`#!case TestLibc65ExceptionTerminate`,
`#!case TerminateCallsHandler`, `#!case SetTerminateReturnsPrevious`).  [`std::get_terminate`] gives
the handler set.

[`std::unexpected`] ([`__Unexpected`]) calls the handler [`std::set_unexpected`] set, and calls
[`std::terminate`] if it returns or there is none.  [`std::uncaught_exception`] is true while any
exception is in flight: from [`__Throw`] to the [`__BeginCatch`] of the handler that takes it, and
again from a rethrow (`#!case UncaughtException`).  In a terminate handler called for an exception
(one nobody caught, or one stopped by a `noexcept` function) it is false: [`__Terminate`] makes the
exception the one being handled before it calls the handler, as [except.handle] p7 counts
[`std::terminate`] entered for a throw as a handler (`#!case UncaughtExceptionInTerminate`,
`#!case UncaughtExceptionLeavesNoexcept`).

## Runtime's routines

<!-- tests TestCPPCallsRuntimeFromAssembly -->

The routines are C functions in Libc65's `exception.cpp` (and `new.cpp`), declared in `<exception>`
and `<new>`.  A program doesn't call them; assembly that throws or catches does.  Each label is the
name with an underscore in front (`___Throw` for [`__Throw`]).

They are called as compiled C functions are on each processor ([Calling Conventions](calling.md)).
From assembly, a routine is called by its label, the entry that takes every argument on the stack.
Each argument is pushed at its size, the last first, and the caller removes them.  A pointer is 4
bytes, and [`size_t`] is 2 bytes on the W65C816 and 4 on the 65C64.  A pointer is returned in A on
the 65C64, and in A (low word) and X (high word) on the W65C816.

`#!case TestCPPCallsRuntimeFromAssembly` throws an `int` and catches it in assembly this way:
[`__AllocateException`], [`__Throw`], [`__Match`] with `_3i`, [`__BeginCatch`] and
[`__EndCatch`].

| Routine | Arguments | Returns | What it does |
|---|---|---|---|
| [`__AllocateException`] | [`size_t`] the object's size | the object's address | Memory for an exception object; [`std::terminate`] if there is none. |
| [`__FreeException`] | the object | | Gives back the memory of an object never thrown (its construction threw). |
| [`__Throw`] | the object, its type's type info, its destroyer or 0 | | The object is the newest exception in flight. |
| [`__Match`] | the handler type's type info | where the parameter is made from, or 0 | Whether a handler of that type takes the newest exception in flight. |
| [`__MatchExact`] | the handler type's type info | the object, or 0 | Whether the newest exception in flight is of exactly that type: for a handler of a reference to a pointer that isn't a reference to `const`. |
| [`__BeginCatch`] | | the object | The newest exception in flight is being handled. |
| [`__EndCatch`] | | | The newest handler is left; its exception is destroyed if nothing else is in it. |
| [`__Rethrow`] | | | The exception being handled is in flight again (`throw;`). |
| [`__Terminate`] | | doesn't return | The newest exception in flight is the one being handled; then as [`std::terminate`]. |
| [`__Unexpected`] | | doesn't return | [`std::unexpected`]: throws, or calls [`std::terminate`]. |
| [`__ThrowBadException`] | | doesn't return | Ends the exception in flight and throws [`std::bad_exception`]. |
| [`__ThrowBadCast`], [`__ThrowBadTypeid`], [`__ThrowBadArrayNewLength`] | | doesn't return | Throw [`std::bad_cast`], [`std::bad_typeid`], [`std::bad_array_new_length`]. |
| [`__CurrentException`], [`__ExceptionPtrCopy`], [`__ExceptionPtrRelease`] | the object, for the last two | the object, for the first | [`std::exception_ptr`]'s counting. |

All are `noexcept`, and their calls aren't tested, except [`__Unexpected`] and the four that throw,
whose calls are.  None of those five returns without throwing.

## Assembly and exceptions

<!-- tests TestCPP65IRTestedAssemblies -->

Hand-written assembly takes part as compiled code does, through the carry flag.  The rules below
are the design, not only advice: the carry is the one way an exception crosses between compiled
code and assembly, and the build refuses the one mistake it can see, a tested call by name of
assembly:

- **Assembly called by name from C++** must be declared `noexcept` (or `throw()`) in its C++
  declaration: assembly leaves the carry as it falls, and a tested call would take it for an
  exception.  The build refuses a program in which C++ makes a tested call by name of a function
  that no compiled unit defines (*"f is assembly and is called by C++ that tests for an exception:
  declare it noexcept"*, [`CCPPProgramLinker::CheckTested`],
  `#!case TestCPP65IRTestedAssemblies`).  Such a routine must never return with an exception in
  flight: its caller doesn't look.  Libc65's, BaseLib's and the kernal's assembly are declared so.
- **Assembly reached through a pointer** (a callback, an entry of a vtable written by hand) is
  always tested.  It returns with the carry clear (`add S, 0` before its `ret` on the 65C64, which
  has no `clc`; a `clc` before its `rtl` on the W65C816), or with it set to pass on an exception
  that a call it made left.
- **Assembly that calls C++ that may throw** tests the carry straight after the call, before an
  instruction that changes it (on the 65C64, before removing the arguments).  Set, an exception
  is in flight, and the assembly undoes what it made and then either passes it on (returns with
  the carry set, if its own caller tests) or ends it: [`__Match`] to choose, then
  [`__BeginCatch`] and [`__EndCatch`] to handle it, or [`__Terminate`].
- **Assembly that throws** calls [`__AllocateException`], writes the object, calls [`__Throw`] and
  returns with the carry set, which only a caller that tests sees, so only through a pointer
  (`#!case TestCPPCallsExceptionCarry`).  Assembly called by name returns an error to a C++
  function instead, which throws.
- **Interrupt handlers and kernal calls**: nothing catches an exception there.  Assembly that
  calls C++ from an interrupt must call only `noexcept` functions, or end any exception itself.

The runtime's state is in Libc65's `exception.cpp`.  Its stacks of exceptions are `gsExceptions`,
which in a program with threads ([Libc65](../libc65.md#threads)) is each thread's own, so an
exception belongs to the thread that threw it.  The terminate and unexpected handlers are the whole
program's.  The four blocks and an [`std::exception_ptr`]'s count are too, and are changed under a
lock.

## Following an exception in the debugger

A throw is a call of [`__Throw`]: a breakpoint on it in `exception.cpp` (and on [`__Rethrow`])
stops at every exception thrown, and its caller is the `throw`.  From there the exception is
ordinary code: stepping goes through the throwing function's landing code (its lines are the
source lines of the destructors and handlers it runs, as in the listing), out of it with the
carry set, and into the caller's.  A step out of a function that throws returns to its caller as
from any return.  The thrown object is at the address [`__Throw`] was given; its header is just
before it ([Exception object](#exception-object)); `gsExceptions.psInFlight` is the
newest exception in flight and `gsExceptions.psHandled` the newest being handled, each the address
of a header.

## Without exceptions

A program built without the `Exceptions` option has none of this: `throw` and `try` are refused,
no call is tested, a function returns with the carry as it falls, no unit defines
`R_Exceptions`, the start-up ignores the carry after `main`, and the parts of Libc65 that throw
aren't compiled.  `operator new` returns null when there is no memory, and a `dynamic_cast` to a
reference that fails stops the program.  The option is the whole program's: every unit and
every library must be built the same way.  The rules are on [Exception Handling](exceptions.md).
