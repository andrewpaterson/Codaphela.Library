# BaseLib

BaseLib is the library every other Codaphela library is built on: collections, strings, memory allocators, files and
file systems, text parsers, numbers, the line geometry ported from Logicim, logging, threads and the Codabase
database.  It depends on nothing but the C runtime and the platform's headers.  The same sources build for Windows
(MSVC, Win32 and x64), Linux (g++, 32 and 64 bit) and the HCP65's two processors, the 65C64 and the W65C816, through
the project's own C++ compiler; the W65C816's 16 bit counts shape much of its design.

Its house style is the one every library follows: classes with Init and Kill instead of constructors and
destructors, the library's own primitive types ([`PrimitiveTypes.h`]), memory through a [`CMallocator`], and
a template written once and compiled once where it can be.

## Pages

| Page | Covers |
|---|---|
| [Collection Choice](choosing.md) | which collection for which need and what each costs, a row for every collection class: read it before writing or picking one |
| [Collection Types](collections.md) | the array templates and their size policies; strings; hash maps and sets; the queue, heap, union-find and red-black tree |
| [Memory](memory.md) | mallocators; the general and data memories; free lists and slabs; the TLSF allocator; what profiling found |
| [Numbers and Lines](numbers-and-lines.md) | [`CNumber`] in packed BCD, and the line geometry from Logicim |
| [Parsers and Markup](parsers-and-markup.md) | the text parser; the XML, JSON and YAML parsers; the markup tree |
| [The Codabase](codabase.md) | the object database |
| [Classes](classes/index.md) | BaseLib's described classes, each with a page of its members and what each does |

## The parts

BaseLib's files fall into these parts.  The project's filter tree ([`BaseLib.vcxproj.filters`]) groups them more
finely, under names of its own (Data, File, Memory, Text, Thread and the rest).

| Part | What is in it |
|---|---|
| Primitive types | [`PrimitiveTypes.h`], strings ([`CChars`], immutable and external strings), dates, GUIDs, type names and conversion, pointer remapping. |
| Collections | Arrays ([`CArrayTemplate`], primitive, embedded, bit, sorted, sparse and dense); lists and linked lists; the index trees; sorted maps ([`CMapBlock`]) and sets; hash maps and sets ([`CHashMapTemplate`]); a queue ([`CQueueTemplate`]); a binary heap ([`BinaryHeapPush`]); a union-find ([`CUnionFind`]); a red-black tree ([`CRedBlackTree`]); searching and sorting.  See [Collection Types](collections.md). |
| Geometry | Vectors in each primitive width, 4x4 matrices, quaternions; lines on an integer grid ([`CLine`]).  See [Numbers and Lines](numbers-and-lines.md). |
| Memory | Mallocators; the general and data memories; free lists; slabs; the TLSF allocator ([`CTrueMallocator`]) and the allocators built on it; memory caches; leak tracking.  See [Memory](memory.md). |
| Object life cycle | Constructors, [`CKillable`], life cycles. |
| Files | File chains (disk, memory, buffered, hashing); readers and writers; chunked and packed files; CSV, text, Intel hex, properties and XML files; durable files; log files; the indexed data files under the Codabase. |
| File systems | FAT16 and FAT32 (its reading also written by hand as W65C816 assembly, [`FatVolumeW65C816.asm`] and its neighbours), over a file or memory drive; [`CFatImage`] puts host files and folders on a card image in one pass, over a [`CImageFileDrive`]: the image file read a sector at a time and the sectors written kept until saved, never the whole image in memory (a 32-bit process often hasn't 512 MB in one piece; until 2026-12-17 it was read whole).  A volume's free clusters are FAT32's file system info sector's (laid out backwards until 2026-12-12, so no other formatter's was read and BaseLib's own was written over the sector's ends) and kept as clusters are taken and given back; [`CFatVolume::CountFreeClusters`] counts the FAT instead, as that count may be stale and FAT16 has none, and [`FatGetSpaceFromImage`] counts a card image's.  [`FatFormat`] clears the whole FAT32 root cluster (until 2026-12-12 its first sector only, so a reformatted card's old root entries came back once the root grew past that sector). |
| Database | The Codabase and sequences: see [The Codabase](codabase.md). |
| Text | [`CTextParser`] and its configurations; the XML, JSON and YAML parsers and the markup tree they make; Unicode encodings; a plain text editor.  See [Parsers and Markup](parsers-and-markup.md). |
| Math | Integer, float, character and fixed point helpers; arbitrary precision numbers ([`CNumber`]); random numbers; a calculator. |
| Errors and logging | [`CLogger`], error handling, debug output. |
| Platform | Threads, mutexes, condition variables, jobs, how far some work has got ([`CWorkProgress`]), sockets, timers. |
| Function calling | The function callers made from generated `*_Call.inl` files. |
