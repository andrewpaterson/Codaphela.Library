# BaseLib

BaseLib is the library every other Codaphela library is built on: collections, strings, memory allocators, files and
file systems, text parsers, numbers, geometry, logging, threads and the Codabase database.  It depends on nothing but
the C runtime, the platform's headers, and `<new>` and `<atomic>` of the C++ library.  The same sources build for
Windows (MSVC, Win32 and x64), Linux (g++, 32 and 64 bit) and the HCP65's two processors, the 65C64 and the W65C816,
through the project's own C++ compiler; the W65C816's 16 bit counts shape much of its design.

Its house style is the one every library follows: classes with Init and Kill instead of constructors and
destructors, the library's own primitive types ([`PrimitiveTypes.h`]), memory through a [`CMallocator`], and
a template written once and compiled once where it can be.

## Pages

| Page | Covers |
|---|---|
| [Types and Objects](types.md) | the number types on each target; types by number and name; converting and saving a value by its type; how an object is made, named, owned and ended; calling through function pointers; dates and GUIDs |
| [Strings and Text](strings.md) | the string classes; UTF-8, UTF-16 and Latin-1; regular expressions; the text search and the name matcher |
| [Collection Choice](choosing.md) | which collection for which need and what each costs, a row for every collection class: read it before writing or picking one |
| [Collection Types](collections.md) | how the collections are built: the arrays and their size policies; lists and linked lists; sorted maps, hash maps and sets; the index tree, the queue, heap and trees; collections for several threads; sorting and searching; iterating and saving |
| [Memory](memory.md) | mallocators; the general and data memories; free lists, slabs and stacks; the TLSF allocator; finding leaks |
| [Text Editing and Undo](text-editing.md) | a text editor's parts that draw nothing: the document, navigation, the caret and selection, edits and their history |
| [Parsers and Markup](parsers-and-markup.md) | the text parser; the XML, JSON and YAML parsers; the markup tree |
| [Numbers and Maths](numbers.md) | [`CNumber`], a decimal number in packed BCD; integer and float helpers; fixed point; random numbers; noise; sparse matrices; the calculator |
| [Geometry](geometry.md) | which way round everything is; vectors, matrices, quaternions, shapes and rays; lines on a whole number grid |
| [Errors and Logging](errors.md) | the logger; strings for a message; catching the log in a test; results with three values; stopping on an error |
| [Files](files.md) | the file chain on disk and in memory; typed reads and writes; whole file readers; CSV, properties and Intel HEX files; paths and folders; watching folders |
| [Chunk and Pack Files](pack-files.md) | many named things in one file: a program's own records, and an archive of files |
| [FAT File System](fat.md) | FAT16 and FAT32 volumes, their caches and names, and the helpers for SD card images |
| [Codabase](codabase.md) | the object database: records, names, transactions, layers, and the durable files under it |
| [Threads, Timers and Sockets](threads.md) | threads, jobs, locks and atomics; the clock; sockets; shared libraries |
| [Classes](classes/index.md) | BaseLib's described classes, each with a page of its members and what each does |

What every library shares and is most often written twice by mistake is listed on [Existing
Facilities](../facilities.md).

## Where the code is

The project's filter tree ([`BaseLib.vcxproj.filters`]) groups the files by kind.  The pages group them by subject,
so a page can cover several filters.  The filters in the table are under Source, which is left off their names; the
tree also has Docs (these pages) and Plans.

| Page | Filters | Start with |
|---|---|---|
| [Types and Objects](types.md) | Constructor; Data (its own files), Data\Guid, Primitive, Time and Types; Define; Function; Pointer | [`PrimitiveTypes.h`], [`CTypeNames`], [`CKillable`], [`CLife`] |
| [Strings and Text](strings.md) | Data\String; Text; Text\Encoding | [`CChars`], [`CRegex`], [`CTextSearch`] |
| [Collection Types](collections.md) | Data\Array, Index, LinkedList, List, Map, Set and Tree; Search; Sort | [`CArrayTemplate`], [`CHashMapTemplate`], [`CQueueTemplate`] |
| [Memory](memory.md) | Memory | [`CMallocator`], [`CGeneralMemory`], [`CTrueMallocator`] |
| [Text Editing and Undo](text-editing.md) | Text\Editor; Undo | [`CTextDocument`], [`CTextEditing`], [`CUndoStack`] |
| [Parsers and Markup](parsers-and-markup.md) | Data\Markup; Data\Types\Parser; File\XML and YAML; Text\Parser, JSON, XML and YAML | [`CTextParser`], [`CMarkup`], [`CXMLFile`] |
| [Numbers and Maths](numbers.md) | Calculator; Math | [`CNumber`], [`IntegerHelper.h`], [`FloatHelper.h`], [`CCalculator`] |
| [Geometry](geometry.md) | Data\Geometric | [`SFloat32Vec3`], [`SFloat4x4`], [`SQuaternion`], [`CLine`] |
| [Errors and Logging](errors.md) | Error; Validation | [`CLogger`], [`CUserError`] |
| [Files](files.md) | File\Basic, Chains, Compare, Copy, CSV, Header, IO, MD5, Naive, Properties, Text, Utils and Watcher | [`CAbstractFile`], [`CFileBasic`], [`CFileUtil`] |
| [Chunk and Pack Files](pack-files.md) | File\Chunk, Files, Names, Pack and System | [`CChunkFile`], [`CPackFiles`], [`CFileSystem`] |
| [FAT File System](fat.md) | FileSystem | [`CFatVolume`], [`CFatFile`], [`CFatImage`] |
| [Codabase](codabase.md) | Database; File\Durable, Indexed and Log; Sequence | [`CCodabase`], [`CNamedIndexedData`], [`CDurableFileController`] |
| [Threads, Timers and Sockets](threads.md) | SharedLibrary; Socket; Thread; Timer | [`CNativeThread`], [`CJobs`], [`CMutex`], [`CTimer`] |
