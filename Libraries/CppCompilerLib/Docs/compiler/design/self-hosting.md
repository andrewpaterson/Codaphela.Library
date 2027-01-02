# Self-Hosting

The goal is a C++ compiler self-hosted on the W65C816.  The compiler is CppCompilerLib with HCP65's CppCompiler65Lib
(its 65 back ends); AssemblerLib with Assembler65Lib's assembler and linker; and the BaseLib under them.  Self-hosted,
the same program that compiles for the W65C816 on a PC is compiled for the W65C816 and runs there.  How the W65C816
target itself is built is [W65C816 Back End Design](w65c816.md).

The compiler has not run on a W65C816 yet.  It compiles and links for one in a survey ([Measuring](#measuring)).  The
work so far makes it need less memory, which on the host it never had to care about.

## What it has to fit

The machine as planned on 2026-10-31: a 16MB address space with 512KB of ROM and 512KB of RAM, and 128MB of SDRAM
as a block device for what doesn't fit.  The numbers that decide the design, measured on 2026-10-31 on the host (32
bit), summed over the 819 units of the whole compiler:

| | |
|---|---|
| Parser tokens | 29 million |
| Preprocessed tokens | 1,001MB ([`SPreprocessedToken`] is 28 bytes; macro bodies and output share it) |
| C++ tokens | 1,426MB before what is [built](#what-is-built), 531MB after |
| Syntax tree and symbols | 5,182MB before, with every header parsed; 3,003MB after, with lazy headers |
| The biggest unit, `CPP65IRFrontEnd.cpp` | 14MB preprocessed tokens, 7MB C++ tokens, 25MB tree (60MB eager) |
| The compiler linked for the W65C816, unused code removed | 3,368,051 bytes |
| Its biggest parts | [`CIROptimiser`] about 267KB, the W65C816 back end 180KB, [`CCPP65IRFrontEnd`] 171KB, the 65C64 back end about 200KB |

So memory and code size decide self-hosting, not the language: everything the compiler compiles already compiles.

## What is built

<!-- tests TestCPP65SpillMemoryStore TestCPP65SpillNotWhole TestCPP65SpillUnits -->

Each change was checked by the output staying byte for byte the same: the whole compiler built for the W65C816, its
image's hash and its map compared before and after.

- **The assembler reads its source a line at a time** ([`CAsmSource`], [`CAsmTextSource`],
  [`CAsmFileSource`], [`CAsm65KeptTokens`]), and the unit's tree and C++ tokens are freed before it assembles.
- **A spill store** ([`CSpillStore`]): keyed blobs of at most 64KB, in memory ([`CMemorySpillStore`]) or in an index
  tree file ([`CIndexTreeSpillStore`], records padded to 1KB size classes, committed after more than the cache size
  has been put).  A unit's assembly ([`CCPP65Assembly`]) keeps only its skeleton in memory, each function's code in
  pieces in the store ([`CCPP65Assembly::PutCode`]); [`CCPP65Builder::SetSpillDirectory`] gives it a directory.  A Put
  replaces a key's blob and a Remove takes it away (`#!case TestCPP65SpillMemoryStore`); units sharing a store keep
  their functions' code under keys of their own (`#!case TestCPP65SpillUnits`).  Code that can't be read back, or that
  there is no memory for, is an error of the unit's and never left out of its object
  ([`CCPP65Assembly::IsWhole`], `#!case TestCPP65SpillNotWhole`).  The index tree is to go on the SDRAM block device.
- **Objects are linked from their files** ([`CAsm65Object::UseFile`]).  A unit's object is written as soon as it is
  compiled, and the linker reads what it needs of each, a part at a time
  ([Objects in files](assembler.md#objects-in-files)).  Linking ModPlay's 893 objects took at
  most 74MB, where it had taken 309MB, and the kernal's 27MB, where it had taken 127MB (64 bit, 2027-01-02).
- **Assembly files are read a block at a time** ([`CAsmFileSource`]): the `.asm` units and the files they include.
- **A unit is preprocessed just before it is compiled**, and its tokens and file are let go after
  ([`CProject::ProcessUnit`]).
- **Lazy headers** ([`CCPPHeaderIndex`], [`CCPPSyntaxLazyDeclaration`], [`CCPPScope::LoadLazy`]): a header's
  declarations are recorded by where they start, with a variant for each set of macros a header was included under,
  and a later unit skips them and declares their names lazily, parsing a declaration only when a name is used.  A
  member function defined outside its class waits on its class.  A class is never skipped when a symbol of its name
  was already parsed.  Forward and friend declarations stay eager: making the class definition after a forward
  declaration lazy changed the image, so it was put back.  Lazy headers are on by default
  ([`CCPP65Builder::SetLazyHeaders`]).
- **Smaller tokens**: identifiers are numbered by a hash set with a name pool ([`CASCIIIndex`]), where two byte
  tries had cost about 530 bytes an identifier.
- **BaseLib**: a sorted array block makes its insertion indices only when it needs them (an empty scope cost 4KB),
  and an evicting index tree flushes deleted nodes when its strategy can't evict.
- **The header cache** ([`CPPHeaderCache`]): a header preprocessed once with the same macros is replayed for every
  unit that includes it.  The 2026-10-31 survey found all 402 headers expanded the same in every unit, which is why
  it pays.  It is kept in memory, for the builder's threads, not on the spill store.

The 16 bit [`size`] ([W65C816 Back End Design](w65c816.md#widths-int-size-and-lsize)) came out of the same goal:
the natural width keeps counts cheap, and what can pass 64KB says so with [`lsize`].

## What blocks it

The first two stop it running at all; the rest, fitting the machine.

### Natural collections stop at 64KB

[`size`] is 16 bits on the W65C816 and a natural array holds 64KB of bytes
at most.  The preprocessor's [`CArrayPreprocessedTokens`] is a natural [`CArrayTemplate`] of 28 byte tokens, about
2,300 of them, where real units have 30,000 to 380,000; the parser's token pointers ([`CCTArrayTokens`]) stop at
about 16,000, maps at about 16,000 entries, and the units' declaration arrays, symbol tables, the assembler's token
arrays and its segments' bytes are likely past it too.  Of ModPlay's 846 compiled objects 177 are bigger than 64KB, even
without debug records, so nothing may hold a whole object in one natural array.
They need the large arrays ([`CArrayLargeTemplate`] and the others) or collections in chunks.  This is needed
whatever else is decided.

### Code only Windows and Linux have

- [`CCPPPreprocessor::InitPlatformSpecific`]: a W65C816 build of the preprocessor has none.
- [`ReadFileStamp`], a file's size and time.  [`CAsmFileSource`] and [`CAsm65Object::UseFile`] use it to find out
  whether a file changed while it was being read, so neither the assembler's files nor the linker's objects can be read
  on a W65C816 yet.

### Code size

It is 3.37MB linked against 512KB of ROM.  This is the biggest decision left: code loaded on demand
(overlays, or from the SDRAM or the card), or a smaller compiler (without the 65C64 back end and the optimiser's
less essential passes), or both.

### Data per unit

The biggest unit still holds about 46MB when parsed (2026-10-31), then its IR, assembly and
object.  Candidates:

- the header cache's tokens on the spill store, so they aren't all held in memory;
- a smaller [`SPreprocessedToken`] (24 bytes without restructuring the preprocessor);
- each function's IR on the spill store, instead of the whole unit's kept for inlining across its functions;
- the linker's memory: with the objects in files, what is left is mostly the program and its debug info, which are made
  whole before they are written, and the names of the objects linked, for the map;
- the lazy header gaps: class definitions after a forward declaration (about 2.8M tokens; the generator's class
  registry would have to cope with classes loaded late), friend declarations (0.5M), and `Codabase.cpp`, which
  was bigger lazy (51MB) than eager (49MB), unexplained.

### Speed

Speed is unmeasured.  A big unit takes about half a second on the host, so on a W65C816 at a few MHz a unit
may take minutes to hours.

## Separate programs

Today one program compiles, assembles and links ([Files between the stages](../inside.md#files-between-the-stages)).
As three programs each would need only its own stage's memory, and the assembler and the linker could run on the HCP65
before the compiler fits.  None of the three is built.  `ObjectFilesPlan.txt` has them as its step 7, on the PC first,
and running the assembler and then the linker on the HCP65 as its step 8.

### Assembler

Its input is ready: a listing has everything the assembler needs.  All 1,925 listings of ModPlay and DRGView were
assembled from their files, and each gave the object the build had made, byte for byte.  One after another they took at
most 47MB (64 bit, 2027-01-02).  Besides the file, it has to be told:

- the processor, as the two have different assemblers;
- the object's name, which is written in the object;
- for a `.asm` unit, the folder its includes are relative to, and its own path, which makes its lines source lines.

### Linker

It can read its objects from files already.  The rest of what it is given is in memory today, and would need a file:

- **The objects and their order**, and which of them are libraries, so linked only if something needs them.
- **The settings**: the addresses, the limit, late and seldom code, whether floats are allowed, and whether missing names
  are stubbed ([`CCPPProgramLinker`]).
- **The functions C++ calls and tests for an exception**, and which objects were compiled from C++.  The link fails if
  such a function is assembly ([`CCPPProgramLinker::CheckTested`]).  The records kept for the next build have the
  functions tested already.
- **The objects that have no file**: the start up, the runtime, the maths tables and the `.asm` units.  The assembler
  would write these like any other.

What [`CHCP65Build`] does after a link, making the executable, module or image, belongs to this program too.

### Compiler

Units aren't compiled apart from each other: each takes its turn to give the units after it its small functions, which
they inline ([`CIRImports`]).  There are two ways to keep that:

- One compiler program compiles all the units and writes an assembly file for each.  The compiled code stays the same.
- One run a unit needs the least memory, but the small functions then have to go from run to run in files.  A build
  already writes what each unit exported, for the next build to use ([`SIRImportsTurn`]).

### What it costs

On the PC nothing gets faster, and it probably gets slower: assembly and objects would always be written and read back.
So the three would be built beside `hcp65build`, from the same libraries, and not replace it.  They don't make the
compiler fit either: the biggest unit's [46MB](#data-per-unit) and the [code size](#code-size) stay as they are.

## Measuring

The survey compiles and links the whole compiler for the W65C816 ([`CCPPTargetW65C816`]) from inside a private copy of
TestCppCompiler65Lib, with environment variables to pick a library or a file, to turn lazy headers off, and to write
the map and the listings.  Run it from a snapshot of the repositories (`git archive`), never the shared checkout,
whose `Output` other sessions use.  Compare a change by the image's hash and the map, eager against lazy and old
against new.  The process's peak on the host was 212MB before the lazy header work and hasn't been measured since.

## Not done

- The compiler has not been run on a W65C816.  The next step: a smoke test, a compiler driver ([`CCPP65Builder`]
  compiling one small unit) built for the W65C816 and run on the simulator with 16MB or more, so the list above becomes
  a list of failures.
- Every item under [What blocks it](#what-blocks-it), and first the choice on [code size](#code-size).
- The three [separate programs](#separate-programs).  Proposed and not confirmed: the assembler is built first, then the
  linker, then one compiler program for all the units, and `hcp65build` stays as it is.
- The survey program isn't in a repository.
