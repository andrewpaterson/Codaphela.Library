# Calling Convention

The processor has no calling convention of its own: [`jsr`](instructions/jump.md) pushes a
return address and [`ret`](instructions/return.md) pulls it.  The C++ compiler's 65C64 code, the
runtime library (Libc65) and hand-written assembly called from C++ share one convention.  In
short: a call by name passes its first arguments of 32 bits or less in A, B and Y, one each, and
pushes the rest last first at their own sizes, which the caller removes; `this` is in X, and the
result is in A.  V (the frame pointer), S and the pseudo registers `[$80]` to `[$FF]` are kept by
a call; A, B, X, Y, W and `[$00]` to `[$7F]` may change.

[Calling Conventions](../compiler/reference/calling.md) has the whole of it, for the 65C64 and the
W65C816 side by side: the registers and pseudo registers, register and stack arguments and a
function's two entries, variadic calls, objects passed and returned by value, results, calls
through pointers and frames.  How C++ names become labels is on
[Names](../compiler/reference/names.md).
