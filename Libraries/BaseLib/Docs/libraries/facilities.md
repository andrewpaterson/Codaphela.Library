# Existing Facilities

This page is read before something is written that might already exist: an allocator, a pool, a buffer that is
kept, a scan over text, a path joined by hand, a thread or a lock.  It is an index by what a facility does, a line
for each, across the libraries of every repository; the class's own header comment says the rest.  Containers have
their own page, [Choosing a Container](baselib/choosing.md).

It is a start, made from what a survey found written twice (CommonLibraries' `ExistingFacilitiesPlan.txt`,
2026-12-13), and it grows: a facility found written again is added here when it is found.

## Memory kept from use to use

| Need | Use | Library |
|---|---|---|
| Pieces of memory added one after another and all given back together, the chunks kept for the next round | [`CMemoryStackExtended`] ([`CMemoryStackExtended::Recycle`]); one fixed block, [`CMemoryStack`] | BaseLib |
| The same, as scratch memory for one pass | [`CScratchPad`] | BaseLib |
| One buffer emptied and filled over and over (a line read at a time), not allocated again each time | [`CReuseAllocator`], given to the [`CChars`] or array as its [`CMallocator`] | BaseLib |
| Bytes that usually fit on the stack and sometimes don't | [`CStackMemory`] | BaseLib |
| Many objects of one size, made and freed | [`CFreeList`] | BaseLib |
| An object made by malloc, with its virtual function table set | [`NewMalloc`] ([`BaseLib/ConstructorCall.h`]) | BaseLib |
| Allocation from many threads without waiting for one lock | [`CThreadMallocator`] | BaseLib |
| A compiled unit's memory (its tokens, its syntax tree, its scopes) kept for the next unit, one for each thread | [`CCPP65UnitWorkspace`], taken and given back through [`CCPPUnitSchedule::TakeWorkspace`]; the index's threads use it too ([`CWorkspaceIndex::TakeUnitWorkspace`]) | CppCompilerLib |

The allocators themselves (the system's, the TLSF allocator, tracking and counting) are on [Memory](baselib/memory.md).

## Text

What the reading of the long functions found most often written out again is here too, small as each is: an empty
test, a quoted append, a text looked for in an array of texts.

| Need | Use | Library |
|---|---|---|
| Whether a word is one of a fixed list, or which; a list's text that starts or ends a text | [`FindStringInList`], [`FindStringInListIgnoreCase`], [`FindPrefixInList`], [`FindSuffixInList`], [`FindStringInTable`] | BaseLib |
| Comparing text, with or without case; finding text without case | [`StringCompare`], [`StringInsensitiveCompare`], [`MemICmp`], [`StrIStr`] | BaseLib |
| Reading a format: numbers, names, quoted strings, exact text, with comments and white space skipped | [`CTextParser`], with a [`STextParserConfig`] when C++ comments aren't the format's | BaseLib |
| XML, JSON, YAML, CSV, properties files | The parsers on [Parsers and Markup](baselib/parsers-and-markup.md) | BaseLib |
| A whole file as text, read or written | [`CTextFile`] ([`CTextFile::Read`], [`CTextFile::Write`]; [`CTextFile::PassifyNewlines`] for `\r\n`), not [`CFileUtil::ReadAll`] copied into a [`CChars`] and freed | BaseLib |
| Whether a `const char*` is NULL or empty | [`StrEmpty`] | BaseLib |
| A text's lines, or its parts between a character | [`CChars::SplitLines`], [`CChars::Split`] | BaseLib |
| A text appended in quotes | [`CChars::AppendQuoted`] | BaseLib |
| UTF-8 read a code point at a time; a code point written as UTF-8 | [`CUTF8`]; [`CUnicode::GetUTF8Length`], [`CUnicode::AppendCodePoint`] | BaseLib |
| Whether a text is in an array of texts, or where; added only if it isn't | [`CArrayChars::Contains`], [`CArrayChars::GetIndex`], [`CArrayChars::AddIfUnique`] | BaseLib |
| Find as an editor does: case, whole words, a regular expression, a replacement | [`CTextSearch`], [`CRegex`] | BaseLib |
| Names matched against what is typed (camel humps, paths) | [`CNameMatcher`] | BaseLib |
| Whether a character is a space or tab, white space, part of a word, a bracket | [`CTextNavigation::IsSpaceOrTab`], [`CTextNavigation::IsWhitespace`], [`CTextNavigation::IsWordChar`], [`CTextNavigation::IsOpeningBracket`], [`CTextNavigation::IsClosingBracket`] | BaseLib |
| Whether a character can be in a C++ name | [`IsIdentifierCharacter`], [`IsIdentifierStart`] ([`CppCompilerLib/CPPNameCharacters.h`]) | CppCompilerLib |
| The same over source text that isn't tokenised; skipping blanks, comments and strings; where a name starts; a line's `#` directive | [`IsSourceNameChar`], [`FindSourceNameStart`], [`SkipSourceBlanks`], [`SkipSourceNonCode`], [`HasSourceWord`], [`FindSourceDirective`] ([`IndexLib/SourceText.h`]) | IndexLib |
| Whether a word is a C++ keyword | [`IsCPPKeyword`] | CppCompilerLib |
| Text built up; numbers and padding appended | [`CChars`] (its Append functions) | BaseLib |
| A number as hexadecimal digits, with zeros before them to a width (what `%X` and `%06x` give) | [`CChars::AppendHex`], [`CChars::AppendHexLower`] | BaseLib |
| A block of memory's bytes as hexadecimal | [`CChars::AppendHexHiLo`], [`CChars::AppendHexLoHi`] | BaseLib |
| One hexadecimal digit's value, or the digit of a value | [`GetCharHex`], [`GetHexChar`], not three range tests | BaseLib |
| In an inspection's message: a function with its file and line; "and 3 other places"; which of two places comes first | [`CAnalysis::AppendPlace`], [`CAnalysis::AppendOtherPlaces`], [`CAnalysis::ComparePlaces`] | InspectionLib |
| In a symbol's key: where the function's name starts and its `(` is; the name after the last `::` | [`CAnalysis::FindFunctionName`], [`CAnalysis::GetLocalName`] | InspectionLib |

## Paths and files

| Need | Use | Library |
|---|---|---|
| Joining, splitting and collapsing paths; a file's name or extension | [`CFileUtil`] ([`CFileUtil::AppendToPath`], [`CFileUtil::SplitPath`], [`CFileUtil::CollapsePath`], [`CFileUtil::FindExtension`]) | BaseLib |
| A path given as a `const char*` looked into where it is, nothing copied: whether a character separates folders (either slash), the last separator, the file's name, its extension | [`IsPathSeparator`], [`FindLastPathSeparator`], [`FindPathFileName`], [`FindPathExtension`] | BaseLib |
| A path made relative to a folder (`../` for each folder left); a relative path made whole from a folder | [`MakeRelativePath`], [`FullPathFrom`] ([`BuildLib/BuildWorkspace.h`]) | BuildLib |
| Whether a file is there, its size, copying, deleting, making folders | [`CFileUtil`] | BaseLib |
| The files of a folder, by extension or by name | [`CFileUtil::FindFilesWithExtension`], [`CFileUtil::FindFilesWithNameContaining`] | BaseLib |
| Whether a file is a header, a unit, or a header's own unit | [`IsSourceHeaderFile`], [`IsSourceUnitFile`], [`IsSourceOwnHeader`] | IndexLib |

## Threads and jobs

| Need | Use | Library |
|---|---|---|
| Work split into jobs that may run at once | [`CJobs`]: [`CWorkerThreadJobs`] on a pool of threads, [`CSerialJobs`] where there is one thread | BaseLib, ThreadLib |
| A lock | [`CMutex`]; [`CSpinLock`] for a few instructions; [`CSharedMutex`] for many readers; [`CRecursiveLock`] | BaseLib |
| Waiting for something another thread does | [`CConditionVariable`] | BaseLib |
| A thread of its own | [`CNativeThread`]; how many to start, [`NumHardwareThreads`] | BaseLib |
| Saying which thread a function runs on, for the analyser | `THREAD_ROLE`, `THREAD_RUNS`, `THREAD_ON` and the rest ([`BaseLib/ThreadRole.h`]) | BaseLib |

## Sorting, searching and hashing

| Need | Use | Library |
|---|---|---|
| Sorting an array | [`CArrayBlockBase::QuickSort`] on the array; [`QuickSort`], [`TimSort`] (which keeps equal elements in order) on any memory | BaseLib |
| A binary search | [`CArrayBlockBase::FindInSorted`] | BaseLib |
| Whether a value is in an array, or where; added only if it isn't | [`CArrayBlockBase::Contains`], [`CArrayBlockBase::Find`], [`CArrayBlockBase::AddIfUnique`], each a scan of the array: for many, a set ([Choosing a Container](baselib/choosing.md)) | BaseLib |
| An array used as a stack | [`CArrayBlockBase::Push`], [`CArrayBlockBase::Pop`], [`CArrayBlockBase::Tail`], not the last index worked out and removed | BaseLib |
| An array of numbers made a size and filled with one value | [`CArrayTemplatePrimitiveBase::SetArrayValues`] after Resize, not a loop of Add or SetValue | BaseLib |
| An array made a size with every byte the same (zeros, false, or -1 as 0xFF) | [`CArrayBlockBase::GrowToAtLeastNumElements`] with `bClear` and the byte, not a loop of Add | BaseLib |
| An array of plain values emptied to be filled again, its memory kept | [`CArrayBlockBase::FakeSetUsedElements`]`(0)`, not Kill and Init | BaseLib |
| One array's elements copied into another, or added after its end; a run of elements added | [`CArrayBlockBase::Copy`], [`CArrayBlockBase::InsertArrayAfterEnd`], [`CArrayBlockBase::InsertBlockAfterEnd`], not Add in a loop | BaseLib |
| An array's memory moved into another array, nothing copied (the kept elements gathered, then made the member) | [`CArrayBlockBase::TakeFrom`], not Kill and a memcpy of the array object | BaseLib |
| Where a pointer is in an array of pointers | [`CArrayTemplatePtr::Find`] | BaseLib |
| A hash of bytes or of an integer | [`HashBytes`], [`HashMix32`], [`HashMix64`] | BaseLib |
| Counting and finding bits; the lowest set bit of a number (a power of two's shift); whether a 32 bit number is a power of two | [`CountBits`], [`FindNextSetBitLarge`], [`FindFirstSetBit`], [`IsPowerOfTwo`] ([`BaseLib/IntegerHelper.h`]) | BaseLib |
| In the compiler's intermediate code: each use of a value in turn; a use changed; every use of one value made another; how often each temporary is used | [`CIRFunction::FirstUse`], [`CIRFunction::NextUse`], [`CIRFunction::SetUse`], [`CIRFunction::ReplaceUses`], [`CIRFunction::CountUses`], not a walk of every block's phis, instructions and jump | CppCompilerLib |
| Copies that all happen at once (the phis' on a jump) put in an order that loses no value, a value saved where they form a ring | [`CIRBackend::ParallelCopy`] | CppCompilerLib |
| In the intermediate code: the instruction or phi that defines a temporary, its block, its index in the block, how many uses it has | [`CIRDefinitions`] ([`CIRDefinitions::Instruction`], [`CIRDefinitions::Phi`], [`CIRDefinitions::Block`], [`CIRDefinitions::Index`], [`CIRDefinitions::NumUses`], [`CIRDefinitions::DefinedBy`]), not a table of the pass's own or a walk of the block | CppCompilerLib |
| A block's phis when a predecessor goes, is renamed, or is joined by another; a phi's argument from one block | [`CIRBlock::RemovePhiArguments`], [`CIRBlock::RenamePhiArguments`], [`CIRBlock::CopyPhiArguments`], [`CIRBlock::FindPhiArgument`] | CppCompilerLib |
| In an optimiser pass: one value put in place of another everywhere, all at the end of the pass | [`CIRPasses::Replace`], then [`CIRPasses::ApplyReplacements`] | CppCompilerLib |
| An integer operation worked out as the target would (folding); a value cut or sign extended to its type; a width's least and greatest | [`IRFoldInteger`], [`IRTruncate`], [`IRSignExtend`], [`IRSignedMin`], [`IRSignedMax`], [`IRUnsignedMax`] | CppCompilerLib |

## Logging and time

| Need | Use | Library |
|---|---|---|
| Reporting an error or a message | [`gcLogger`] ([`CLogger`]) | BaseLib |
| How long something took | [`CTimer`]; [`GetDebugMicroseconds`] | BaseLib |
