# Existing Facilities

This page is read before something is written that might already exist: an allocator, a pool, a buffer that is
kept, a scan over text, a path joined by hand, a thread or a lock.  It is an index by what a facility does, a line
for each, across the libraries of every repository; the class's own header comment says the rest.  Collections have
their own page, [Collection Choice](baselib/choosing.md).

The page is not complete: a facility found written again is added when it is found.

What a page of rows misses, the classes say of themselves: `hcp65index -classes pool,chunk,reuse <solution.sln>`
lists the classes whose names, header comments or fields have one of the words, and `-holds pointer,count,self` those
shaped like an array or a list written by hand, each with its header comment (HCP65-IDE's [Analysing a
Solution](../ide/analysis.md#finding-a-class-that-already-exists)).

A class written for other code to use says so in its header, on a line of the comment above it, with the section
of this page it belongs in: `#!cpp //Facility: Memory kept from use to use`.  The site's build fails until the class
has its row in that section (`HCP65/Website/tools/check_facilities.py`).

## Memory kept from use to use

| Need | Use | Library |
|---|---|---|
| Pieces of memory added one after another and all given back together, the chunks kept for the next round | [`CMemoryStackExtended`] ([`CMemoryStackExtended::Recycle`]); one fixed block, [`CMemoryStack`] | BaseLib |
| The same, as scratch memory for one pass | [`CScratchPad`] | BaseLib |
| One buffer emptied and filled over and over (a line read at a time), not allocated again each time | [`CReuseAllocator`], given to the [`CChars`] or array as its [`CMallocator`] | BaseLib |
| Bytes that usually fit on the stack and sometimes don't | [`CStackMemory`] | BaseLib |
| Many objects of one size, made and freed | [`CFreeList`] | BaseLib |
| An object made by malloc, with its virtual function table set | [`NewMalloc`] ([`ConstructorCall.h`]) | BaseLib |
| Allocation from many threads without waiting for one lock | [`CThreadMallocator`] | BaseLib |
| A compiled unit's memory (its tokens, its syntax tree, its scopes) kept for the next unit, one for each thread | [`CCPP65UnitWorkspace`], taken and given back by the schedule itself ([`CCPPUnitSchedule`]); the index's threads use it too ([`CWorkspaceIndex::TakeUnitWorkspace`]) | CppCompilerLib, IndexLib |

The allocators themselves (the system's, the TLSF allocator, tracking and counting) are on [Memory](baselib/memory.md).

## Text

Small helpers are here too, however small each is: they are the ones most often written out again (an empty test, a
quoted append, a text looked for in an array of texts).

| Need | Use | Library |
|---|---|---|
| Whether a word is one of a fixed list, or which; a list's text that starts or ends a text | [`IsStringInList`], [`FindStringInList`], [`FindStringInListIgnoreCase`], [`FindPrefixInList`], [`FindSuffixInList`], [`FindStringInTable`] | BaseLib |
| Comparing text, with or without case; finding text without case | [`StringCompare`], [`StringInsensitiveCompare`], [`MemICmp`], [`StrIStr`] | BaseLib |
| Reading a format: numbers, names, quoted strings, exact text, with comments and white space skipped | [`CTextParser`], with a [`STextParserConfig`] when C++ comments aren't the format's | BaseLib |
| XML, JSON, YAML, CSV, properties files | The parsers on [Parsers and Markup](baselib/parsers-and-markup.md) | BaseLib |
| A whole file as text, read or written | [`CTextFile`] ([`CTextFile::Read`], [`CTextFile::Write`]; [`CTextFile::PassifyNewlines`] for `\r\n`), not [`CFileUtil::ReadAll`] copied into a [`CChars`] and freed | BaseLib |
| Whether a `const char*` is NULL or empty | [`StrEmpty`] | BaseLib |
| A text's lines, or its parts between a character | [`CChars::SplitLines`] (after [`CChars::PassifyNewlines`] if the text may have `\r\n`), [`CChars::Split`] | BaseLib |
| A text appended in quotes | [`CChars::AppendQuoted`] | BaseLib |
| UTF-8 read a code point at a time; a code point written as UTF-8 | [`CUTF8`]; [`CUnicode::GetUTF8Length`], [`CUnicode::AppendCodePoint`] | BaseLib |
| Whether a text is in an array of texts, or where, with or without case (files' names); added only if it isn't | [`CArrayChars::Contains`], [`CArrayChars::GetIndex`], [`CArrayChars::ContainsIgnoreCase`], [`CArrayChars::GetIndexIgnoreCase`] (from a start too), [`CArrayChars::AddIfUnique`], not a loop of [`StringInsensitiveCompare`] | BaseLib |
| An array's texts joined with a separator, or written "a, b and c"; a list's items made as they are appended, with what goes before each | [`CArrayChars::Join`] (`#!cpp Join(&sz, ", ", " and ")`); [`GetListSeparator`], not `(i + 1 == n) ? " and " : ", "` | BaseLib |
| Find as an editor does: case, whole words, a regular expression, a replacement | [`CTextSearch`], [`CRegex`] | BaseLib |
| Names matched against what is typed (camel humps, paths) | [`CNameMatcher`] | BaseLib |
| Whether a character is white space, or white space that doesn't end a line (space, tab, `\r`) | [`IsWhitespace`], [`IsLineWhitespace`] ([`CharHelper.h`]), not the tests written out | BaseLib |
| Whether a character is a space or tab, part of a word, a bracket | [`CTextNavigation::IsSpaceOrTab`], [`CTextNavigation::IsWordChar`], [`CTextNavigation::IsOpeningBracket`], [`CTextNavigation::IsClosingBracket`] | BaseLib |
| Whether a character is a letter or `_`, or a letter, a digit or `_` (ASCII only) | [`IsAsciiNameStart`], [`IsAsciiNameCharacter`] ([`StringHelper.h`]) | BaseLib |
| Whether a character is white space as `#!text isspace` and `\s` have it (`\f` and `\v` too) | [`IsAsciiSpace`], not the six tests written out | BaseLib |
| Whether a text has a word as a whole word, or starts with one (`const`, `override`) | [`ContainsWholeWord`], [`StartsWithWholeWord`], not strstr or strncmp, which find `const` in `constant` | BaseLib |
| Whether a character can be in a C++ name | [`IsCPPNameCharacter`], [`IsCPPNameStart`] (UTF-8's bytes past ASCII count as letters); with `$` too, as the preprocessor's identifiers have it, [`IsIdentifierCharacter`], [`IsIdentifierStart`] ([`CppCompilerLib/CPPNameCharacters.h`]) | CppCompilerLib |
| In source text that isn't tokenised: where the name that ends at a place starts; blanks, comments and strings stepped over; a line's `#` directive | [`FindSourceNameStart`], [`SkipSourceBlanks`], [`SkipSourceNonCode`], [`FindSourceDirective`] ([`IndexLib/SourceText.h`]) | IndexLib |
| Whether a word is a C++ keyword | [`IsCPPKeyword`] | CppCompilerLib |
| Text built up; numbers and padding appended | [`CChars`] (its Append functions) | BaseLib |
| A number as hexadecimal digits, with zeros before them to a width (what `%X` and `%06x` give) | [`CChars::AppendHex`], [`CChars::AppendHexLower`] | BaseLib |
| A block of memory's bytes as hexadecimal | [`CChars::AppendHexHiLo`], [`CChars::AppendHexLoHi`] | BaseLib |
| One hexadecimal digit's value, or the digit of a value | [`GetCharHex`], [`GetHexChar`], not three range tests | BaseLib |
| In an inspection's message: a function with its file and line; "and 3 other places"; which of two places comes first | [`CAnalysis::AppendPlace`], [`CAnalysis::AppendOtherPlaces`], [`CAnalysis::ComparePlaces`] | InspectionLib |
| In a symbol's key: where the function's name starts and its `(` is; a local's or a parameter's name, after its key's last colon (`@A.cpp:3:9:iCount`) | [`CAnalysis::FindFunctionName`], [`CAnalysis::GetLocalName`] | InspectionLib |

## Paths and files

| Need | Use | Library |
|---|---|---|
| Joining, splitting and collapsing paths; a file's name or extension | [`CFileUtil`] ([`CFileUtil::AppendToPath`], [`CFileUtil::SplitPath`], [`CFileUtil::CollapsePath`], [`CFileUtil::FindExtension`]) | BaseLib |
| A path given as a `const char*` looked into where it is, nothing copied: whether a character separates folders (either slash), the last separator, the file's name, its extension, where its name ends without the extension | [`IsPathSeparator`], [`FindLastPathSeparator`], [`FindPathFileName`], [`FindPathExtension`], [`FindPathStemEnd`] (the stem is from FindPathFileName to it) | BaseLib |
| A path made relative to a folder (`../` for each folder left) | [`CFileUtil::RelativePath`] ([`FileUtil.h`]) | BaseLib |
| The same into another text, names compared without case on every platform; and a relative path made whole from a folder | [`MakeRelativePath`], [`FullPathFrom`] ([`BuildLib/BuildWorkspace.h`]) | BuildLib |
| Whether a file is there, its size, copying, deleting, renaming over another ([`CFileUtil::Rename`]), making folders | [`CFileUtil`] | BaseLib |
| The files of a folder, by extension or by name | [`CFileUtil::FindFilesWithExtension`], [`CFileUtil::FindFilesWithNameContaining`] | BaseLib |
| Files changing in folders, told as they change (written, made, deleted, renamed) by a thread of its own; many files' stamps kept and compared off the caller's thread | [`CDirectoryWatcher`] ([`CDirectoryWatcher::TakeChanges`], [`CDirectoryWatcher::Track`], [`CDirectoryWatcher::CompareTracked`]); a set of files' stamps brought up to date ([`UpdateFileStamps`]) | BaseLib |
| Whether a file changed since it was last looked at: its size and when it was written, as finely as the platform keeps it (not `stat`'s whole seconds) | [`ReadFileStamp`] ([`SFileStamp`]) | BaseLib |
| Whether a file is a header, a unit, or a header's own unit | [`IsSourceHeaderFile`], [`IsSourceUnitFile`], [`IsSourceOwnHeader`] | IndexLib |
| A header's include guard (its `#ifndef`, the name and the `#define` after it); where a file's code starts, past its byte order mark and opening comments | [`FindSourceIncludeGuard`], [`SkipSourceOpening`] ([`IndexLib/SourceText.h`]) | IndexLib |

## Threads and jobs

| Need | Use | Library |
|---|---|---|
| Work split into jobs that may run at once | [`CJobs`]: [`CWorkerThreadJobs`] on a pool of threads, [`CSerialJobs`] where there is one thread | BaseLib, ThreadLib |
| Several threads sharing one pool, each waiting for its own jobs | a [`CJobsGroup`] each; how many jobs are unfinished, [`CJobsUnfinished`] | BaseLib |
| A lock | [`CMutex`]; [`CSpinLock`] for a few instructions; [`CSharedMutex`] for many readers; [`CRecursiveLock`] | BaseLib |
| Waiting for something another thread does | [`CConditionVariable`] | BaseLib |
| A thread of its own | [`CNativeThread`]; how many to start, [`NumHardwareThreads`] | BaseLib |
| Another program run: its output read as it comes, or waited for; this program started again; a file opened in the program the system has for it | [`CProcess`]; [`ForkProcess`]; [`OpenFileWithSystemProgram`], not ShellExecute or a fork and exec of its own ([`ThreadLib/ProcessFork.h`]) | ThreadLib |
| How far some work has got, told by its thread and shown by another; parts of work each telling their share | [`CWorkProgress`]; [`CScene::ReadFile`] takes one | BaseLib, SupportLib |
| Saying which thread a function runs on, for the analyser | [`THREAD_ROLE`], [`THREAD_RUNS`], [`THREAD_ON`] and the rest ([`ThreadRole.h`]) | BaseLib |

## Sorting, searching and hashing

| Need | Use | Library |
|---|---|---|
| Sorting an array | [`CArrayBlockBase::QuickSort`] on the array; [`QuickSort`], [`TimSort`] (which keeps equal elements in order) on any memory | BaseLib |
| Sorting by something the compare can't see from the two elements alone (an array of indices by another array's values, nodes by a table's labels) | [`CArrayBlockBase::QuickSort`] and [`CArrayBlockBase::TimSort`] given a [`DataCompareContext`] and its pointer, not a hand insertion sort or parallel arrays swapped in step | BaseLib |
| A binary search | [`CArrayBlockBase::FindInSorted`] | BaseLib |
| A value put in its place in a sorted array; an array kept sorted as it is filled | [`CArrayBlockBase::InsertIntoSorted`], not a search for the place and InsertAt; many at once, Add each and sort once | BaseLib |
| Elements taken out of the middle of an array, or another array's put in | [`CArrayBlockBase::RemoveRange`], [`CArrayBlockBase::InsertArrayAt`], not the array made again through a second one | BaseLib |
| Whether a value is in an array, or where; added only if it isn't | [`CArrayBlockBase::Contains`], [`CArrayBlockBase::Find`], [`CArrayBlockBase::AddIfUnique`], each a scan of the array: for many, a set ([Collection Choice](baselib/choosing.md)) | BaseLib |
| An array used as a stack | [`CArrayBlockBase::Push`], [`CArrayBlockBase::Pop`], [`CArrayBlockBase::Tail`], not the last index worked out and removed | BaseLib |
| An array of numbers made a size and filled with one value | [`CArrayTemplatePrimitiveBase::SetArrayValues`] after Resize, not a loop of Add or SetValue | BaseLib |
| An array made a size with every byte the same (zeros, false, or -1 as 0xFF) | [`CArrayBlockBase::GrowToAtLeastNumElements`] with `bClear` and the byte, not a loop of Add | BaseLib |
| An array of plain values emptied to be filled again, its memory kept | [`CArrayBlockBase::FakeSetUsedElements`]`(0)`, not Kill and Init | BaseLib |
| One array's elements copied into another, or added after its end; a run of elements added | [`CArrayBlockBase::Copy`], [`CArrayBlockBase::InsertArrayAfterEnd`], [`CArrayBlockBase::InsertBlockAfterEnd`], not Add in a loop | BaseLib |
| An array's memory moved into another array, nothing copied (the kept elements gathered, then made the member) | [`CArrayBlockBase::TakeFrom`], not Kill and a memcpy of the array object | BaseLib |
| Where a pointer is in an array of pointers | [`CArrayTemplatePtr::Find`] | BaseLib |
| A hash of bytes or of an integer | [`HashBytes`], [`HashMix32`], [`HashMix64`] | BaseLib |
| Counting and finding bits; the lowest set bit of a number (a power of two's shift); whether a 32 bit number is a power of two | [`CountBits`], [`FindNextSetBitLarge`], [`FindFirstSetBit`], [`IsPowerOfTwo`] (true for 0 too: test for 0 first) ([`IntegerHelper.h`]) | BaseLib |
| In the compiler's intermediate code: each use of a value in turn; a use changed; every use of one value made another; how often each temporary is used | [`CIRFunction::FirstUse`], [`CIRFunction::NextUse`], [`CIRFunction::SetUse`], [`CIRFunction::ReplaceUses`], [`CIRFunction::CountUses`], not a walk of every block's phis, instructions and jump | CppCompilerLib |
| Copies that all happen at once (the phis' on a jump) put in an order that loses no value, a value saved where they form a ring | [`CIRBackend::ParallelCopy`] | CppCompilerLib |
| In the intermediate code: the instruction or phi that defines a temporary, its block, its index in the block, how many uses it has | [`CIRDefinitions`] ([`CIRDefinitions::Instruction`], [`CIRDefinitions::Phi`], [`CIRDefinitions::Block`], [`CIRDefinitions::Index`], [`CIRDefinitions::NumUses`], [`CIRDefinitions::DefinedBy`]), not a table of the pass's own or a walk of the block | CppCompilerLib |
| A block's phis when a predecessor goes, is renamed, or is joined by another; a phi's argument from one block | [`CIRBlock::RemovePhiArguments`], [`CIRBlock::RenamePhiArguments`], [`CIRBlock::CopyPhiArguments`], [`CIRBlock::FindPhiArgument`] | CppCompilerLib |
| In an optimiser pass: one value put in place of another everywhere, all at the end of the pass | [`CIRPasses::Replace`], then [`CIRPasses::ApplyReplacements`] | CppCompilerLib |
| An integer operation worked out as the target would (folding); a value cut or sign extended to its type; a width's least and greatest | [`IRFoldInteger`], [`IRTruncate`], [`IRSignExtend`], [`IRSignedMin`], [`IRSignedMax`], [`IRUnsignedMax`] | CppCompilerLib |

## In the IDE

Most of the helpers the IDE's features share are the IDE's own, in its application (HCP65IDE in the Library column).
The rest are in the libraries it is built on.

| Need | Use | Library |
|---|---|---|
| A line and column made an offset into a file's text, and back; a syntax range's two offsets; a run of tokens' offsets | [`FindIDETextOffset`], [`FindIDELineColumn`], [`FindIDERangeOffsets`], [`CIDERefactorUnit::GetTokensOffsets`].  FindIDETextOffset walks from the text's start each time: for many places in one text go forward with a [`SIDELineCounter`], and in an editor ask it ([`CTextArea::GetLineStart`], [`CTextArea::FindLine`]) | HCP65IDE, WindowLib |
| Where the line at an offset starts and ends, and where the next begins | [`FindSourceLineStart`] ([`IndexLib/SourceText.h`]), [`FindIDELineEnd`], [`FindIDENextLine`] | HCP65IDE, IndexLib |
| A line's text from a file that may not be open, its indent taken off (a row of results) | [`CIDEFileLines`] ([`CIDEFileLines::AppendLine`]), which keeps the file it read last | HCP65IDE |
| Blanks skipped, forward or back; the comment over a place; a deletion widened to its whole lines, its comment and one of the blank lines round it | [`SkipIDEWhiteSpace`], [`SkipIDEWhiteSpaceBack`], [`SkipIDEBlanksBack`], [`SkipIDEBlanksAndReturns`], [`FindSourceCommentStart`] ([`IndexLib/SourceText.h`]), [`ExtendIDEDeletion`] | HCP65IDE, IndexLib |
| Whether a text has a scoped name as a whole name; the word at an offset; where a name ends (whole words: [`ContainsWholeWord`] in Text) | [`ContainsIDEScopedName`], [`FindIDEWordAt`], [`FindIDENameEnd`] | HCP65IDE |
| Every place a name is written in a file, as a whole word, with comments, strings, raw strings and numbers told apart | [`FindIDECppOccurrences`]; in text that isn't C++, [`FindIDEWords`] | HCP65IDE |
| Whether a text can be a C++ name, or is a keyword; the words of a declaration that aren't its type (`static`, `virtual`) | [`IsIDEName`], [`IsIDEIdentifier`], [`IsIDEKeyword`]; [`NumIDENotTypeWords`], [`GetIDENotTypeWord`] | HCP65IDE |
| In a status message: "1 file" or "3 files"; a file's name and line; a path as the IDE shows it | [`AppendIDECount`], [`AppendIDEPlace`], [`CIDEPaths::AppendShown`], not `(n == 1) ? " file" : " files"` | HCP65IDE |
| Why a refactoring didn't, "Can't inline gi: it is assigned to." | [`AppendIDECannot`]; [`CIDEContent::ShowCannot`] to show it | HCP65IDE |
| A dialog's scripted answers (its ApplyEdits): a text field's text, a box ticked, an item chosen | [`ApplyIDETextEdit`], [`ApplyIDETickEdit`], [`ApplyIDEChoiceEdit`], not a branch of [`FindIDEStepArgument`] for each | HCP65IDE |
| A symbol's key taken apart: its scope, its name, its parameters, its name with its scopes; whether a key is a class's | [`SplitIDESymbolKey`], [`GetIDESymbolScope`], [`GetIDESymbolName`], [`GetIDEScopedName`], [`FindIDENameInKey`], [`CIDECodeModel::IsClassKey`], not strchr and strrchr on the key | HCP65IDE |
| A place in a file copied, moved, sorted or freed; which of two places comes first; whether a place is in a range | [`SIDELocation::Init`] from another, [`MoveIDELocation`], [`SortIDELocations`], [`KillIDELocations`], [`ComesBeforeIDEPlace`], [`SIDEFileRange::Has`], not the struct copied and its file name made again | HCP65IDE |
| A refactoring's changes to several files: given in any order, refused if they overlap or the code stops compiling, made as one undo | [`CIDEFileEdits`] ([`CIDEFileEdits::GetEdits`], [`CIDEFileEdits::HasOverlap`], [`CIDEFileEdits::CountNewErrors`], [`CIDEFileEdits::Apply`]) and each file's [`CIDETextEdits`]; a line put before a statement, [`InsertIDELineBefore`] | HCP65IDE |
| What the index knows of a symbol: its kind, where it is defined (or else declared), every place it is named; the members of a class; a file's index | [`CIDECodeModel::GetSymbolKind`], [`CIDECodeModel::FindDefinition`], [`CIDECodeModel::GetSymbolLocations`], [`CIDECodeModel::FindMembersOf`], [`CWorkspaceIndex::FindProjectFileIndex`], [`CCPPIndex::FindFileIndex`]; not every location fetched to learn the kind, nor every file name compared | HCP65IDE, IndexLib, CppCompilerLib |
| A file parsed for a refactoring, once however many places in it are looked at | [`CIDERefactorUnits`] ([`CIDERefactorUnits::Get`]), a member of the feature, not a [`CIDERefactorUnit`] made and parsed for each place | HCP65IDE |
| In a parsed file: the token at a place, the node of tokens, the node round it of a kind, a node's place in the text, its tokens' text, an expression's declared type | [`CIDERefactorUnit::FindTokenAt`], [`CIDERefactorUnit::FindNodeOfTokens`], [`CIDERefactorUnit::FindNodeAt`], [`CIDERefactorUnit::FindAncestor`], [`CIDERefactorUnit::GetRange`], [`CIDERefactorUnit::GetTokensRange`], [`CIDERefactorUnit::AppendTokens`], [`CIDERefactorUnit::IsToken`], [`CIDERefactorUnit::AppendDeclaredType`]; a declarator's outermost declarator and what declares it, [`CIDERefactorUnit::FindOutermostDeclarator`], [`CIDERefactorUnit::FindDeclarationOf`] | HCP65IDE |
| A list split at its commas outside brackets, comments and literals; a < and the > that closes it; the names a template<...> declares | [`SplitSourceTopLevel`], [`FindSourceAngleBrackets`], [`FindSourceTemplateParameterNames`], not Split on ',' (which breaks a default holding a comma) | IndexLib |
| Whether an expression does something, whether code may throw, how a run of statements leaves | [`CIDEEffectFinder`], [`CIDEThrowFinder`], [`CIDEExitFinder`] | HCP65IDE |
| The call the caret is in and which argument; a declaration as one line of text, with its parameters; the comment that documents it | [`FindIDECall`], [`ReadIDEDeclaration`], [`ReadIDEComment`], each knowing comments and strings, not brackets counted back from the caret | HCP65IDE |
| Whether one file reaches another through its `#include`s (before one is added) | [`CIncludeGraph`] ([`CIncludeGraph::Reaches`]) | IndexLib |
| The step before or after the caret among places in a file (next method, next problem) | [`FindIDEStepPlace`] | HCP65IDE |
| A column counted with tabs; tabs added to reach a column | [`FindIDEVisualColumn`], [`AppendIDETabsTo`], with [`IDE_TAB_WIDTH`], not a 4 | HCP65IDE |
| A line of code's colours for a row that shows it | [`FindIDELineColours`] | HCP65IDE |
| The outline's entry at a place (the function or class the caret is in) | [`CIDEOutline::FindEntryAt`] | HCP65IDE |
| A combo box filled from an array of texts; one of its items chosen by its text | [`CComboBox::AddItems`], [`CComboBox::SelectText`], not a loop over [`CComboBox::GetItemText`] | WindowLib |
| Many ranges of an editor's text changed as one edit | [`CTextArea::ReplaceRanges`], not a replace for each, last first | WindowLib |
| How long an editor's text is | [`CTextArea::GetTextLength`], kept by its document, not strlen of [`CTextArea::GetText`] | WindowLib |
| A gap between a dialog's rows or columns | [`CGridContainer::AddGap`], not a [`CFillContainer`] made, sized and added; a [`CForm`]'s rows are spaced by the theme's [`TM_DialogRowGap`] already | WindowLib |
| Code written from a template with names put in; a class's name without its prefix; a name in upper snake case | [`CTemplateValues`] with the IDE's file templates; [`AppendTemplateWithoutPrefix`], [`AppendTemplateUpperSnakeCase`] | TemplateLib |
| A check's scripted step: the text after its `name:`; a dialog's "check" answer printed | [`FindIDEStepArgument`], [`PrintIDEDialogCheck`] | HCP65IDE |

## Logging and time

| Need | Use | Library |
|---|---|---|
| Reporting an error or a message | [`gcLogger`] ([`CLogger`]) | BaseLib |
| How long something took | [`CTimer`]; [`GetDebugMicroseconds`] | BaseLib |
