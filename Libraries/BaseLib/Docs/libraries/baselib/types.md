# Types and Objects

This page is about what the rest of BaseLib is written in: the number types and their sizes on each target, types
known by a number and a name, converting and saving a value by its type, and the way an object is made, named,
owned and ended.  A few small things with no other home are at the end: calling through function pointers, the
pointer helpers, dates and GUIDs.

## Number types

[`PrimitiveTypes.h`] names every number type by its width, and the rest of the code uses these names:

- [`int8`], [`int16`], [`int32`] and [`int64`], and [`uint8`] to [`uint64`];
- [`float32`] and [`float64`];
- [`char8`], and [`char16`] for UTF-16 (`#!text wchar_t` is four bytes on Linux, so there it is `#!text char16_t`);
- [`size`] and [`lsize`] for counts, [`ptr`] and [`ptrdiff`] for addresses as numbers (the next section);
- `#!text longint` and `#!text ulongint`, the type twice as wide as an `#!text int`.

Each has its limits beside it ([`MAX_INT16`], [`MIN_INT32`], [`MAX_UINT64`], [`MAX_SIZE`]).  A signed type's lowest
value is written as its bits, not as a negative number: [`MIN_INT8`] is 128 and [`MIN_INT16`] is 32,768.  Cast it to
its type before comparing with it, as `(int8)MIN_INT8`: without the cast, -5 is less than [`MIN_INT8`].
[`MIN_INT`] is the exception: it is the C library's `#!text INT_MIN`, a negative number.

On 64 bit Linux [`int64`], [`uint64`], [`size`] and [`ptr`] are `long long` types, as they are with MSVC, and not
the `long` that `#!text int64_t` and [`size_t`] are there.  So an overload on [`int64`] and one on `long long` are
the same function on both, and overloads resolve the same way.

## Sizes on every target

Counts and sizes are written in two types from [`PrimitiveTypes.h`]:

- [`size`] is the target's natural count: as wide as [`size_t`] on the hosts, and 16 bits on the W65C816, where
  `SIZE_16` is defined.
- [`lsize`] counts what can pass 64KB.  It is [`size`] everywhere but where `SIZE_16` is defined, where it is 32
  bits.  So only on the 16 bit target can a function be overloaded on [`size`] and [`lsize`] (elsewhere
  [`SIZE_IS_LSIZE`] is defined).

Because a count can pass 64KB where [`size`] can't hold it, arrays, strings and hash maps come in two forms: a natural
one counted in [`size`] and a large one counted in [`lsize`] ([Collection Types](collections.md)).

The W65C816's size model is checked on the host by the `BASELIB_SIZE16` build: 32 bit g++ with [`size`] 16 bits and
`-Wconversion`, which warns of every [`lsize`] narrowed to a [`size`].

[`BUILD_64`] is defined when pointers are 8 bytes (`_WIN64` or `__LP64__`); `LINUX_GNU` on Linux.  g++ in 32 bit
aligns 64 bit types to 4 bytes in structs and MSVC to 8, so [`ALIGN_64`] and [`MSVC_ALIGN`] make g++ match MSVC:
structs read and written as raw bytes have one layout on both.

New code stays 64 bit clean: [`size`] for sizes and counts, and explicit casts to fixed width types for file and API
fields.  MSVC x64 treats narrowing a [`size_t`] (C4267) as an error, where Win32 only warns at level 4.

Files are the same in 32 and 64 bit builds.  [`CFileWriter::WriteSize`] writes four bytes, and
[`CFileReader::ReadSize(lsize*)`] sign extends them, so all ones reads back as [`MAX_SIZE`].  Collection headers are
written field by field in the 32 bit layout ([`ARRAY_FILE_POINTER_SIZE`] for an array of pointers' element size,
[`LINKED_LIST_FILE_NODE_SIZE`] and [`LINKED_LIST_BLOCK_FILE_NODE_SIZE`] for linked list nodes); element payloads are
written as their raw bytes.

### C library's functions on the W65C816

On the W65C816 [`size_t`] is 16 bits, so `#!text memcpy`, `#!text malloc` and the others take at most 65,535 bytes,
and Libc65 has a second set for more (`#!text memcpy32`, `#!text malloc32`).  [`PrimitiveTypes.h`] overloads the
usual names there: a call whose count is wider than a [`size_t`] (an [`lsize`], a `long`, a constant made with
[`KB`] or [`MB`]) is a call of the 32 bit function, and one whose count is a [`size`] or a `sizeof` is the C
library's own.  `#!text calloc`, `#!text fread` and `#!text fwrite` choose the same way, going by the wider of their
two counts.

So most calls don't say which they want.  A few name the 32 bit function, where the code means it whatever the count's
type ([`CSystemAllocator`]).  The length of a string that can pass 64KB is always asked for by name, with
`#!text strlen32`: a call has no count to choose by.  [`Memory32.h`] makes these names the plain functions on every
other target, so such a call compiles everywhere.

### What the Linux Release builds turn off

The Release builds on Linux add two options to match what MSVC does.  They are in the `GccOptimised` options of the
projects' property sheet, CommonLibraries' `Common.props`.

- `-U_FORTIFY_SOURCE`: a fortified [`strcpy`] aborts when a class's name is stored past the end of its object.
- `-fno-lifetime-dse`: without it g++ removes what a derived class's destructor stores in the object, which
  [`CObject`]'s destructor then reads.

## Types by number

Code that handles a value without knowing its type at compile time (a channel of an image, a field of a saved
object, a value in a file) names the type with an [`EPrimitiveType`] ([`DataTypes.h`]).

| Group | Types |
|---|---|
| Numbers | [`PT_int8`] to [`PT_int64`], [`PT_uint8`] to [`PT_uint64`], [`PT_float32`], [`PT_float64`], [`PT_bool`] |
| Characters | [`PT_char8`], [`PT_char16`] |
| Vectors and matrices | [`PT_M2float32`] to [`PT_M4float64`], [`PT_M2int32`] to [`PT_M4int32`], [`PT_M4x4float32`], [`PT_M4x4float64`] |
| Less than a byte | [`PT_bit`], [`PT_crumb`] (2 bits), [`PT_tribble`] (3), [`PT_nybble`] (4), [`PT_nickle`] (5), [`PT_sixbits`] |
| Classes of BaseLib | [`PT_String`], [`PT_StringImmutable`], [`PT_Number`], [`PT_Date`], [`PT_DateTime`] |
| The rest | [`PT_void`], [`PT_Pointer`], [`PT_Data`] (bytes of no known type), [`PT_Enum`], [`PT_char8Pointer`], [`PT_char16Pointer`] |

A number of 128 ([`CLASS_TYPES`]) or more is a class's, given out by StandardLib.  The order matters in two places:
the types before [`PRIMTIVE_OPERATOR_END`] are the ones StandardLib's operators take, and the ones before
[`PRIMTIVE_CONVERTER_END`] the ones the converter below has a row for.

[`gcTypeNames`], a [`CTypeNames`], is the table of what each is called and how big it is.  [`TypesInit`] fills it
and [`TypesKill`] empties it.  A type has three names: a short one for people and files (`Int`, `Float3`,
`Widechar`), the C++ type's ([`int32`], [`SFloat32Vec3`]) and the enumeration's own ([`PT_int32`]).
[`CTypeNames::GetTypeFromPrettyName`] and [`CTypeNames::GetTypeFromCPPName`] go from a name back to the type.

[`CTypeNames::GetByteSize`] and [`CTypeNames::GetBitSize`] give a type's size.  A type smaller than a byte has a
size in bits only, and its size in bytes is 0.  The size of a string or a [`CNumber`] is 0
too: it isn't the same for every one.

[`DataTypes.h`] has the sizes themselves as constants: one for each type in bytes ([`INT_BYTE_SIZE`],
[`FLOAT3_BYTE_SIZE`], [`DOUBLE4x4_BYTE_SIZE`]) and one for each smaller than a byte in bits ([`BIT_SIZE`],
[`NYBBLE_SIZE`]).  Those in bits have the flag [`SIZE_IN_BITS`] set, so the two kinds can be told apart.  An
enumeration's, [`ENUM_BYTE_SIZE`], is room for two values: the enumerator and which enumeration it is of.

## Converting a value

[`gcTypeConverter`], a [`CTypeConverter`], turns a value of one type into another's:
[`CTypeConverter::Do`] takes the two types and pointers to the two values.  It was made for colour channels, where
a value is a share of its type's range, so it scales and doesn't cast:

- An integer made wider keeps its share of the range: a [`uint8`] of `0xff` becomes a [`uint16`] of `0xffff`, and
  `0x80` becomes `0x8080`.  A negative one is scaled the same way: an [`int8`] of -128 becomes an [`int16`] of -32768.
  Made narrower it keeps its top bits: `0x8000` becomes `0x80`.
- A float of 0 to 1 is the whole range of an unsigned integer, and -1 to 1 of a signed one.  A float outside that
  is clamped: 0.5 becomes a [`uint8`] of 127 and 2.0 becomes 255.  An integer made a float is the reverse: a
  [`uint8`] of 255 becomes 1, and an [`int16`] of -32768 becomes -1.
- An unsigned integer made signed is halved, so that its whole range is the positive half: a [`uint8`] of 200
  becomes an [`int8`] of 100.  A signed one made unsigned is doubled, and a negative one becomes 0.
- An integer made into one of the types smaller than a byte is divided so that its highest values become the type's
  highest: a [`uint8`] of `0xff` is a bit of 1 and one of `0xfe` is 0.  One of those types made into a smaller one keeps
  its top bits.

The converter is a table of functions, one for each pair of the integer types, the two floats, [`char8`] and the six
types smaller than a byte ([`TypeConverter_Mapping.inl`]).  About a third of those pairs have no conversion, most of
them from a type smaller than a byte; they and any other pair set the user's error ([Errors and
Logging](errors.md#users-error)).  SupportLib's image accessors and StandardLib's channel accessors are what
call it.  [`TypeConverterInit`] fills the table at the start of a program and [`TypeConverterKill`] empties it.

## Saving a value by its type

A type that can be saved has two functions, `Save` to a [`CFileWriter`] and `Load` from a [`CFileReader`]
([Files](files.md)).  [`gcDataTypesIO`], a [`CDatasIO`], keeps a pointer to each type's pair under the type's name,
so code holding only a name can save and load a value: StandardLib saves an object's primitive fields this way.

[`DataIOInit`] fills it, after [`TypesInit`], with the number, character, vector and matrix types and `bool`
under their short names, and [`CChars`] under its class's.  A plain number has no `Save` of its own, so
[`DataTypesIO.h`] makes a struct for each that has ([`SIOInt32`], [`SIOFloat64`] and the rest): one field and the two
functions.

The pointers are kept as pointers to members of a stand-in type, [`SDataTypeIO`], and cast back when called.
[`CDatasIO::Add`] takes any class with a `Save` and a `Load`.  [`DataIOValidate`] logs an error and returns false if
[`DataIOInit`] hasn't been called.  A second [`DataIOInit`], or a [`DataIOKill`] with nothing to kill, logs an error and
changes nothing.

[`CDataIO`] is a different thing with a like name: the interface a collection calls to write and read one of its
elements, which the collection's holder gives it ([Collection Types](collections.md)).

## Objects

BaseLib's classes have no constructors that do work and no destructors.  An object is made in two steps and ended
in two, each one a call the code makes:

- **Init** sets the object up.  Until it is called the object is memory of no meaning.  A class has as many Inits
  as it has ways of being set up.
- **Kill** frees what the object holds.  The object's own memory is its holder's to free.

This is so that an object can live anywhere: in an array's block, in a file's bytes read back, on the stack, in
another object, and be moved by copying its bytes.  It also means that every failure can be returned, where a
constructor can only throw.

### On the heap

[`NewMalloc`] makes an object on the heap: it allocates it with `#!text malloc`, zeroes it and runs the class's
default constructor in place, which does nothing but set the virtual function table if there is one.  It returns
[`NULL`] if there is no memory.  [`SafeKill`] ends one: Kill, `#!text free`, and the pointer set to [`NULL`].
[`SafeFree`] is the same without the Kill.

A collection that makes its own elements does the same for each through a [`CPostMalloc`]:
[`CPostMalloc::PostMalloc`] runs the default constructor on new memory only when the class has something for it to
do ([`IsTriviallyDefaultConstructible`]), so an array of numbers pays nothing.

### Names and sizes

A [`CConstructable`] can say what it is: [`CConstructable::ClassName`] and [`CConstructable::ClassSize`].  A class
writes [`CONSTRUCTABLE`] with its own name in its body, which defines both, and a static form of the name too.
[`NAMED_CLASS`] gives the same three functions to a class that isn't a [`CConstructable`], as [`CChars`] and the
vectors are.

[`DESTRUCTABLE`] gives a class a destructor that calls its Kill, for an object that C++ itself ends (a local, a
global).  It has to be written on every class that needs it: a destructor in a base class would call only the base
class's Kill.

[`CConstructable`] derives from two empty classes with a virtual function each.  That makes every class under it
one of multiple inheritance, so a pointer to a member function is the same size and shape for all of them.

[`CKillable`] is the interface of something that can be killed without knowing its class.  It has Print as well,
because a second interface for printing would change the size of a pointer to a member of the classes that had
both.

### Making an object from its name

[`gcConstructors`], a [`CConstructors`], makes an object of a class named only by a string, as reading a file needs.
[`MemoryInit`] sets it up ([Memory](memory.md)).

[`CConstructors::Add`] constructs one object of the class and keeps its bytes under the class's name.
[`CConstructors::Construct`] allocates the class's size and copies those bytes in: the copy has the class's virtual
function table and whatever the constructor set, and no constructor ran for it.  The memory is from `#!text malloc`,
or from the [`CMallocator`] the caller gives.  An unknown name is a logged error and [`NULL`].

StandardLib adds each of its classes as the class is registered, and [`CMallocators::Read`] makes the mallocator a
file names.

### Who ends an object

When one object is given another to use (an index tree its mallocator, a cache its eviction strategy) it has to know
whether the other is its to end.  The giver says so with a [`CLifeInit`], which carries the pointer and two flags:
must it be killed, and must it be freed.

| Made by | The object | Killed | Freed |
|---|---|---|---|
| [`LifeAlloc`] | made here with [`NewMalloc`] and its Init called with the arguments given | yes | yes |
| [`LifeLocal`] | the caller's, which outlives the one it is given to | no | no |
| [`LifeNull`] | none | no | no |
| [`CMallocators::Read`], a local mallocator | made here, of the class and with the settings the file has | yes | yes |
| [`CMallocators::Read`], a global mallocator | the program's | no | no |

The receiver keeps a [`CLife`] beside its own pointer: [`CLifeInit::ConfigureLife`] fills both.  When the receiver
is killed it calls [`CLife::Kill`], which kills and frees the object as the flags say and sets the receiver's
pointer to [`NULL`].  The object must be a [`CKillable`].

### Counting references

A [`CRefered`] counts who holds it: [`CRefered::ReferenceAdded`] and [`CRefered::ReferenceFreed`], with a logged
error if the count goes below zero.  [`TryKill`] kills and frees an object only when its count is zero
([`CRefered::CanKill`]).  MicroprocessorLib's bus cycle parameters and interrupt vectors, which many instructions
share, are counted this way.  StandardLib's objects aren't: they have their own scheme.

## Calling through function pointers

[`FunctionCaller.h`] is for code that keeps a function to call later without knowing its type.  An
[`SFunctionPointer`] holds one of three kinds in the same bytes: a C function, a member function of a class of
single inheritance, and one of a class of multiple inheritance, which is a wider pointer.

To call it the code needs a pointer type with the right parameters.  Three generated files have them all, 4,686
each ([`ThisCall_Void_IntInt`], [`CCall_Int_Pointer`] and so on).  A parameter is one of five types: `#!text int`,
[`int16`], `char`, `float` and a pointer.  A function returns one of those or `void`, and takes none to four parameters.

[`FunctionCast`] turns one member function pointer type into another by copying its bytes, which a cast isn't
allowed to do.  [`GetThisCall`], [`GetThisMultiCall`] and [`GetCCall`] make an [`SFunctionPointer`] from a function,
and [`GetNULLCall`] makes an empty one.  They are macros that cast the function and pass it to
[`GetThisCallFunction`], [`GetThisMultiCallFunction`], [`GetCCallFunction`] and [`GetNULLCallFunction`].

## Small helpers

- **Pointers.**  [`RemapSinglePointer`] adds a number of bytes to a pointer of any type.  [`ComparePtr`] and
  [`ComparePtrPtr`] order pointers for a sort.  [`SafeAssign`] writes through a pointer only if it isn't [`NULL`].
- **A header before its data.**  Many blocks are a struct followed at once by the bytes it describes.
  [`HeaderGetData`] goes from the struct to the bytes and [`DataGetHeader`] back.
- **Callbacks.**  [`DataCompare`] is the type of a function that orders two elements, and [`DataCompareContext`]
  one that is also given something of the caller's.  A [`CDataFree`] is what a collection calls on an element's
  data as the element is freed.
- **A pointer with a type.**  An [`SIntAndPointer`] is a pointer and a number saying what it points at, and an
  [`SNameIntAndPointer`] adds a name.
- **A size after `...`.**  [`VA_ARG_SIZE`] takes a [`size`] from a function's variable arguments.  In a
  host build that makes [`size`] 16 bits it is passed as an `#!text int`, which the macro allows for.
- **The platform.**  [`Define.h`] has what differs between compilers: [`FILE_SEPARATOR`] (or [`_FS_`]), [`MAX_PATH`],
  [`FORCE_INLINE`] and [`NO_INLINE`], and the name of the function being compiled
  ([`__ENGINE_PRETTY_FUNCTION__`]).  The build defines one of `LINUX_GNU`, `WIN_GNU_32` (MinGW) and `_MSC_VER`'s
  own; a program for the HCP65 has `__LIBC65__`.

## Dates and GUIDs

A [`CDate`] is a year, a month and a day in four bytes, and a [`CDateTime`] a date and the nanoseconds since its
midnight.  [`CDate::Today`] sets a date to the machine's local date.  [`CDateTime::Init`] sets the date and the time
to the machine's local time, to the second: the time now, or a time of the C library's given to it.  Both save and
load themselves.  Reading, printing and comparing them aren't done.

A [`CGuidClass`] is a GUID in the layout Windows uses: a 32 bit number, two of 16 bits and eight bytes.
[`CGuidClass::Init(char8*)`] reads one from text in three forms, with or without braces or parentheses round it:

- `3F2504E0-4F89-11D3-9A0C-0305E82C3301`;
- `3F2504E04F8911D39A0C0305E82C3301`, 32 digits;
- `{0x3F2504E0,0x4F89,0x11D3,{0x9A,0x0C,0x03,0x05,0xE8,0x2C,0x33,0x01}}`, as C code writes one.

It returns an [`ETristate`]: false for an empty text and an error for text that is none of these.  WinInputLib
names input devices with them.

## Tests

TestBaseLib's TestPrimitiveTypes checks the sizes and alignment of the types that differ by target.  TestTypeConverter
checks the ends of the range for every pair of integers and every integer made from a float, and values between for
some; most pairs with a type smaller than a byte have no test.

TestConstructorCall, TestConstructors, TestDataTypesIO, TestGlobalDataTypesIO, TestFunctionCaller and TestDate check
what their names say.  TestLifeCycle checks [`CLife`], and the index trees that use it do.  TestTypeParser writes a
GUID and reads it back.

## Not done

- [`int128`] and [`uint128`] are the 64 bit types under another name, and [`float128`] is a `long double`, whose
  size is the compiler's.
- [`PT_float96`], [`PT_int`], [`PT_uint`] and [`PT_size`] have no names and no sizes in [`gcTypeNames`].
- The converter has no row for [`PT_bool`], the vectors or the matrices.
- [`CDate::Equals`], [`CDate::After`] and [`CDate::Before`] are declared and have no bodies, so a call of one doesn't
  link.  There is no function that adds days, gives the time between two dates or prints one, and none that gives a
  [`CDateTime`]'s time as hours, minutes and seconds.
- [`CLife::Kill`] frees with `#!text free`, so an object to be freed must have come from `#!text malloc`.
- A [`CLifeInit`] that says kill and free must be given to one receiver only: given to two, its object is killed and
  freed twice.
- Only tests use the function caller.
- [`CConstructors::Construct`] copies an object's bytes.  A class whose constructor allocates, or keeps a pointer
  to itself, would be wrong made this way; no class registered does.
