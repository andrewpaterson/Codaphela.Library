## [`CFunctionCaller`]

The stand-in class that pointers to single inheritance members are kept as.  It is empty.  Code that keeps a member
function to call later, without knowing its class, keeps it as a pointer to a member of this class, and calls it by
casting the object to a CFunctionCaller too.

The header includes three generated files of pointer types, 4,686 in each: each of six return types (`void`,
`#!text int`, [`int16`], `char`, `float` and a pointer) with every list of up to four parameters of the five that
aren't `void`.  [`FunctionCaller_ThisCall.inl`] has them as members of this class ([`ThisCall_Void_Void`],
[`ThisCall_Int_PointerInt`]), [`FunctionCaller_ThisMultiCall.inl`] as members of
[`CFunctionCallerMultipleInheritance`], and [`FunctionCaller_C_Call.inl`] as C functions ([`CCall_Void_Void`]).

[`FunctionCast`] turns one pointer to member type into another by copying its bytes, which a cast isn't allowed to
do; it fails to compile if the two aren't the same size.  A function is kept by [`GetThisCall`] as an
[`SFunctionPointer`] and called by casting it back to the type with its real parameters.  TestFunctionCaller's call:

`#!text (((CFunctionCaller*)&mcTest)->*FunctionCast<ThisCall_Int_PointerInt>(func.thisCall))((char*)pv, i)`

Nothing but the tests uses any of this.

## [`CFunctionCallerSuper1`]

The first of the two empty bases of the multiple inheritance stand-in.  It has no members: it is one of the two
classes [`CFunctionCallerMultipleInheritance`] derives from.

## [`CFunctionCallerSuper2`]

The second of the two empty bases of the multiple inheritance stand-in.  It has no members: it is one of the two
classes [`CFunctionCallerMultipleInheritance`] derives from.

## [`CFunctionCallerMultipleInheritance`]

The stand-in class that pointers to multiple inheritance members are kept as.  It is empty, and derives from two empty
classes so that it is a class of multiple inheritance.  A pointer to a member of such a class can be wider than one of
a class of single inheritance, so a member function of a class with two bases (anything under [`CConstructable`]) is
kept as a pointer to a member of this class, not of [`CFunctionCaller`], and called through an object cast to this
class, as TestStandardLib's TestParameters does.

## [`SFunctionPointer`]

A pointer to a C function or a member function, kept without its type.  It is a union of the three kinds, each as
the type that takes nothing and returns nothing, so its size is the widest of them.  It doesn't say which kind it
holds: the code that keeps one knows, and casts the right field back to the function's real type to call it.

The header's functions make one: [`GetThisCall`], [`GetThisMultiCall`] and [`GetCCall`] from a function of each
kind, and [`GetNULLCall`] an empty one.

### [`SFunctionPointer::thisMultiCall`]

The pointer as a member function of a class of multiple inheritance.

### [`SFunctionPointer::thisCall`]

The pointer as a member function of a class of single inheritance.

### [`SFunctionPointer::cCall`]

The pointer as a C function.

### [`SFunctionPointer::IsNull`]

Whether the C function pointer is NULL.  It reads only cCall, the first bytes of the union, whichever kind was
stored.  Nothing calls it.

### [`SFunctionPointer::SetNull`]

Sets the C function pointer to NULL, which makes IsNull true.  The bytes of a wider member function pointer past it
are left as they were.  Nothing calls it.
