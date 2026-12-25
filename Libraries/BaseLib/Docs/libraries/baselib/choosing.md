# Collection Choice

This page is read before a collection is written or picked: before declaring a struct that points at its own type, a
pointer kept with a count, a loop that looks for a key, or anything from `std::`.  It is by need, not by class;
[Collection Types](collections.md) says how the classes are built.  What isn't a collection (memory kept from use to
use, text parsing, files, threads) is on [Existing Facilities](../facilities.md).

The costs here were read from the code, not measured: they say what an operation allocates, copies and compares.

## By need

### A sequence

| Need | Use | Costs | Not |
|---|---|---|---|
| Elements added at the end, read by index | [`CArrayTemplate`]`<M>`; for a number type the named ones ([`CArrayInt`], [`CArrayUint8`], [`CArraySize`] and the rest), which also compare by value | One block, grown by a chunk that gets larger with the array ([Growing and shrinking](collections.md#growing-and-shrinking)).  An insert or remove in the middle moves what follows.  A pointer to an element lasts until the array next changes. | `std::vector`; a pointer with a count |
| Pointers to things owned elsewhere | [`CArrayTemplatePtr`]`<M>` | As the array; an element is a pointer. | |
| Structs kept by value, each with its own Kill (and Write and Read) | [`CArrayTemplate`]`<M>` with [`KillRecords`], [`WriteRecords`] and [`ReadRecords`] ([`ArrayRecords.h`]) | As the array. | A loop killing, writing or reading each, written again for each array |
| Usually a few elements, sometimes many | [`CArrayTemplateEmbedded`]`<M, I>`, [`CArrayTemplateEmbeddedPtr`], [`CArrayEmbeddedInt`] | No allocation while it holds `I` or fewer; an array after. | A fixed array with a count and an overflow test |
| Elements that must stay at their address | [`CListTemplate`]`<M>` ([`CListBlock`]) | Elements in a [`CFreeList`]'s blocks and an array of pointers to them: by index is one more read than an array. | An array of pointers each allocated apart |
| Elements of different sizes, in order | [`CListVariable`] | An array of pointer and size, the bytes in free lists by size. | |
| Elements added and removed in the middle, pointers to the others kept | [`CLinkedListTemplate`]`<M>` | Two pointers an element.  One allocation an element. | `psNext` by hand |
| First in, first out | [`CQueueTemplate`]`<M>` | An array and a front index; taking the front is amortised O(1). | Removing element 0 of an array each time |
| The smallest first | [`BinaryHeapPush`], [`BinaryHeapPop`] on a [`CArrayTemplate`] | O(log n) each, no memory of its own. | Sorting after every add |
| Kept sorted, searched | [`CArrayTemplate`] with [`CArrayBlockBase::InsertIntoSorted`] and [`CArrayBlockBase::FindInSorted`] | A binary search; an insert moves what follows.  Good when it is read far more than it is added to. | |
| Bits | [`CArrayBit`] | A bit an element.  It counts the set bits a word at a time, and looks for the next one a byte at a time (a word on the W65C816). | An array of bool past a few hundred |
| Text | [`CChars`]; a list of them, [`CArrayChars`] | A CChars is an array of char.  A CArrayChars is an array of CChars: one allocation a string. | `std::string`; a `char` buffer with a guessed size |
| Many objects of one size, made and freed | [`CFreeList`] | Blocks of elements; an element never moves.  Freeing one by its address alone looks for its block, one after another (a large list's have 256 elements each); it is O(1) if its [`SFNode`] was kept from the Add ([`CFreeList::Remove(SFNode*, void*)`]). | A malloc each |

### Found by a key

| Need | Use | Costs | Not |
|---|---|---|---|
| Key is text | [`CHashMapString`]`<V>` | A Put hashes the text, copies it into the map's own stack of 2KB chunks and adds an entry (hash, pointer and length, value) to one array.  The entries and the table that finds them are a block each, which grows as it fills.  A Get hashes once and compares the text when a kept hash matches. | [`CMapStringInt`] and its kin; a loop of compares |
| A set of texts; a number for each distinct text | [`CHashSetString`] | As the map with no value.  An entry's index is its number, in the order added, until something is removed. | [`CArrayChars::AddIfUnique`]; [`CSetString`] |
| Key is text that is kept somewhere else and outlives the map | [`CHashMapTemplate`]`<`[`SHashText`]`, V, `[`SHashOfText`]`>` ([`SHashOfTextIgnoreCase`], [`SHashOfFileName`]) | No copy of the text. | |
| Key is an integer, an enum or a pointer | [`CHashMapPrimitiveTemplate`]`<K, V>` ([`CHashMapIntTemplate`], [`CHashMapLongTemplate`]) | An entry is 4 bytes of hash, the key and the value; no allocation an entry. | [`CMapIntTemplate`], [`CMapPtrPtr`] unless walked in order |
| Key is a small integer, mostly all present | [`CArrayTemplate`] indexed by the key | One read. | Any map |
| Key is a struct | [`CHashMapTemplate`]`<K, V>`, with a `HASH` of its own if the struct has padding | As the integer map; keys compared by their bytes. | |
| Only whether a key was seen | [`CHashSetTemplate`]`<K>`; [`CArrayBit`] when the keys are small integers | | A map to bool |
| Walked in the keys' order, or the smallest and the next asked for | [`CMapTemplateTemplate`]`<K, V>`, [`CMapIntTemplate`], [`CMapLongTemplate`], with [`CMapBlock::Pack`] called before each walk; [`CRedBlackTreeTemplate`] when elements are removed while it is walked or must not move | The sorted map: in order only once it is packed ([below](#a-sorted-map-is-packed-before-it-is-walked)); one allocation an entry, a binary search of compares through a function pointer, and an insert that moves pointers.  The tree: nodes from a free list, O(log n) to find, add and step; a remove also looks for its node's block. | A hash map sorted each time it is walked |
| The longest key that starts a text; keys that share long beginnings | [`CIndexTreeMemory`], or [`CIndexBlock`] and its typed forms ([`CIndexBlock::GetLongestPartial`]) | A node for each byte of a key, so a look-up reads as many nodes as the key has bytes and compares nothing; it takes far more memory than a hash map. | Use for an ordinary key |
| Which group a thing is in, groups joined as it goes | [`CUnionFind`] | An array of parents. | |

### Used from several threads

| Need | Use | Costs | Not |
|---|---|---|---|
| An array that several threads change | [`CSafeArrayBlock`] | A [`CArrayBlock`] with a mutex, which every call but the counts takes ([below](collections.md#collections-for-several-threads)). | A mutex of your own round a [`CArrayTemplate`] |
| A linked list that several threads change | [`CSafeLinkedListBlock`] | A [`CLinkedListBlock`] with a mutex, which every call takes. | |

A hash map's order is the order added (until a Remove), on every build.  Code whose output must be the same from
build to build may walk one; it need not be a sorted map for that.

### A sorted map is packed before it is walked

The sorted maps and sets put new entries in up to four small arrays, each in order by itself, and merge them into the
main array later.  A walk goes through the arrays one after another.  So it is sure to give the keys in order only
straight after a merge, or in a map that has never been merged and has never held more than 256 entries.  In a test,
integer keys added in a mixed order were walked in order at 256 entries and out of order at 257, and a packed map of ten
was out of order after one more add.

Call [`CMapBlock::Pack`] ([`CSetBlock::Pack`] for a set) after the last add and before the walk: it merges the arrays,
and does little when there is nothing to merge.  [Sorted array and its holding
arrays](collections.md#sorted-array-and-its-holding-arrays) has the details.  The tree,
[`CRedBlackTreeTemplate`], is always in order.

### On the W65C816

[`size`] is 16 bits there, so a natural collection holds at most 64KB and counts to 65,535; past that the large
forms are needed ([`CArrayLargeTemplate`], [Size policies](collections.md#size-policies)).

A natural hash map or set holds fewer: at most 16,383 entries, and no more than fit in 64KB, which is 5,461 of 12 bytes.
The 4 bytes of hash kept with each entry count towards its size.  Past that, give it [`SArrayLargeSize`].

Memory is the limit before speed: the trie and a sorted map's allocation for each entry cost the most.

## What is most often got wrong

| Written | Use | Why |
|---|---|---|
| A loop of string compares over a fixed list of words ("is this a keyword", "which enumerator is this name") | [`IsStringInList`] (whether), [`FindStringInList`] (which), [`FindPrefixInList`], [`FindSuffixInList`], [`FindStringInTable`] ([`StringHelper.h`]) | One call that says what it does.  Not a collection: the list is a `static const char*` array, or a field of a table's rows. |
| A [`CMapStringInt`] (or [`CMapStringString`], [`CMapStringTemplate`]) | [`CHashMapString`]`<V>`; [`CHashSetString`] when the value is only "seen" | The sorted map allocates each key apart and finds one by a binary search of string compares through a function pointer; the hash map hashes once and compares once. |
| [`CArrayChars::AddIfUnique`] in a loop, to gather distinct names | [`CHashSetString`]; its entries are in the order added and each has an index | AddIfUnique compares the new text with every text held: gathering n names costs n² / 2 compares. |
| Numbers made into text ("file:line") to be a string map's key | [`CHashMapLongTemplate`]`<V>`, the numbers packed into the key (`(file << 32) | line`) | No text is built, allocated or compared for each lookup. |
| Records kept as twos or threes of numbers in a [`CArrayInt`], read by `i * 2` and `i * 2 + 1` | A struct, and [`CArrayTemplate`] of it | The fields have names, a sort is one call with a compare function, and a field added doesn't change every index. |
| `psNext` in a struct, walked by hand | [`CArrayTemplatePtr`] if the order is only added to; [`CLinkedListTemplate`] if elements leave the middle | The list by hand has its own insert, remove and walk to get wrong, and nothing else can take it. |
| `#!text malloc` of a scratch array, freed at the function's end | [`CArrayTemplate`] (Init, Kill); [`CStackMemory`] for bytes that usually fit on the stack | The array counts and frees itself; CStackMemory allocates only past its size. |
| `malloc(sizeof(T))` and a cast | [`NewMalloc`] ([`ConstructorCall.h`]) | A class with virtual functions needs its table set; NewMalloc does it. |

## Every collection class

Every class declared in a BaseLib header whose name starts Array, Map, Hash, Index, List, LinkedList, Set, Tree or
Queue has a row, and the site's checks fail when one hasn't (`tools/check_collections.py`): a new collection gets its
row, and its place above, when it is written.  A collection in a header of another name, such as [`CSafeArrayBlock`],
[`CRedBlackTreeTemplate`] or [`CUnionFind`], is only in the tables of needs.

- **Use**: for the need given.
- **Ordered only**: a sorted map or set; right only where the keys are walked in order, and then packed before the
  walk ([above](#a-sorted-map-is-packed-before-it-is-walked)).
- **Prefixes only**: the trie; right only for prefix look-ups or keys walked in byte order.
- **Not for new code**: what to use is named.  Code that has one keeps it until it is changed for another reason.
- **Part**: a base, a node or a wrapper of another class; not declared on its own.
- **Storage**: the files under the Codabase ([Codabase](codabase.md)), and the trees and caches they are made of; not a
  collection to choose.  The index trees have other users too: CppCompilerLib's [`CSpillStore`] keeps what doesn't fit
  in memory in a [`CIndexTreeEvicting`].
- **Unused**: nothing outside BaseLib and its tests uses it.  Ask before building on it: it has had no caller to keep
  it right.

A row that says only tests use a class, or only BaseLib, asks for the same care.

| Class | | |
|---|---|---|
| [`CArrayBit`] | Use | bits, with scans for the next set or clear one |
| [`CArrayBlock`] | Part | the untyped array under [`CArrayTemplate`], counted in [`size`] |
| [`CArrayBlockBase`] | Part | the untyped array under [`CArrayTemplate`] |
| [`CArrayBlockSorted`] | Part | the sorted array inside [`CMapBlock`] and [`CSetBlock`]; a sorted array of your own is a [`CArrayTemplate`] with [`CArrayBlockBase::InsertIntoSorted`] |
| [`CArrayChar`] | Part | the characters of a [`CChars`]; a byte buffer of your own is a [`CArrayUint8`] |
| [`CArrayCharBase`] | Part | the template [`CArrayChar`] and [`CArrayLargeChar`] name |
| [`CArrayChars`] | Use | a list of strings; not as a set (see above) |
| [`CArrayDenseTemplate`] | Unused | only its test uses it |
| [`CArrayEmbeddedInt`] | Use | up to four ints with no allocation |
| [`CArrayFloat32`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayFloat64`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayInt`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayInt2D`] | Unused | only tests use it: a grid of ints whose rows and columns are inserted and removed |
| [`CArrayInt32`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayInt64`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayIntAndPointer`] | Use | pairs of an int and a pointer |
| [`CArrayLargeBlock`] | Part | the untyped array under [`CArrayLargeTemplate`] |
| [`CArrayLargeChar`] | Use | characters or bytes that may pass 64KB on the W65C816; a [`CMemoryFile`] keeps its bytes in one |
| [`CArrayLargeTemplate`] | Use | [`CArrayTemplate`] for elements that may pass 64KB on the W65C816 |
| [`CArrayLargeTemplatePrimitive`] | Use | [`CArrayTemplatePrimitive`] for numbers that may pass 64KB on the W65C816 |
| [`CArrayNameIntAndPointer`] | Unused | nothing outside BaseLib declares one |
| [`CArraySize`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArraySparseTemplate`] | Use | elements by an index of which few are set, each staying at its address; MicroprocessorLib keeps its memory cards' sectors and its SDRAM's rows in one.  A sparse integer key is a [`CHashMapIntTemplate`] |
| [`CArrayTemplate`] | Use | an array of M: the one to start from |
| [`CArrayTemplateBase`] | Part | the template [`CArrayTemplate`] and [`CArrayLargeTemplate`] name |
| [`CArrayTemplateEmbedded`] | Use | a few elements held inside the object, an array past that |
| [`CArrayTemplateEmbeddedPrimitive`] | Use | [`CArrayTemplateEmbedded`] for values compared with == |
| [`CArrayTemplateEmbeddedPtr`] | Use | [`CArrayTemplateEmbedded`] of pointers |
| [`CArrayTemplatePrimitive`] | Use | [`CArrayTemplate`] for numbers, passed and returned by value; the arrays named for a type are ones |
| [`CArrayTemplatePrimitiveBase`] | Part | the template [`CArrayTemplatePrimitive`] names |
| [`CArrayTemplatePtr`] | Use | an array of pointers |
| [`CArrayUint`] | Use | only tests use it: a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayUint16`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayUint32`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayUint8`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CHashBlock`] | Unused | nothing names it: the hash maps and sets hold [`CHashBlockBase`] itself |
| [`CHashBlockBase`] | Part | the untyped table under the hash maps and sets |
| [`CHashFile`] | Part | not a collection: a file in a chain that hashes what passes through it |
| [`CHashLargeBlock`] | Unused | nothing names it: the hash maps and sets hold [`CHashBlockBase`] itself |
| [`CHashMapIntTemplate`] | Use | a key that is an int32 |
| [`CHashMapLongTemplate`] | Use | a key that is an int64, or two numbers packed into one |
| [`CHashMapPrimitiveTemplate`] | Use | a key that is an integer, an enum or a pointer |
| [`CHashMapString`] | Use | a key that is text |
| [`CHashMapTemplate`] | Use | a key that is a struct, or text kept elsewhere ([`SHashText`]) |
| [`CHashSetString`] | Use | a set of texts; interning |
| [`CHashSetTemplate`] | Use | a set of keys |
| [`CHashStringBase`] | Part | where the text maps keep their keys' copies |
| [`CIndexAccess`] | Part | the base of the wrappers that read and write an index or a map by typed calls |
| [`CIndexBlock`] | Prefixes only | the trie with values of any size |
| [`CIndexMapAccess`] | Part | the calls of a [`CMapAccess`] over a [`CIndexBlock`] |
| [`CIndexMapIterator`] | Part | the [`CMapIterator`] a [`CIndexMapAccess`] makes: walks its index |
| [`CIndexPrimitiveBlock`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexPrimitiveTemplate`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexPtr`] | Prefixes only | only tests use it: the trie typed; else a hash map |
| [`CIndexStringBlock`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexStringInt`] | Prefixes only | only tests use it: the trie typed; else a hash map |
| [`CIndexStringPrimitive`] | Prefixes only | only tests use it: the trie typed; else a hash map |
| [`CIndexStringTemplate`] | Prefixes only | only tests use it: the trie typed; else a hash map |
| [`CIndexTemplate`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexTree`] | Part | the trie's base |
| [`CIndexTreeChildNode`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeConfig`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeDataNode`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeDataOrderer`] | Part | the list of a trie's data in the order it was used, written or added, in memory or on disk |
| [`CIndexTreeDataSize`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeEvictedList`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvicting`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvictingAccess`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvictionCallback`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvictionCallbackWrapper`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvictionCounter`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvictionStrategy`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvictionStrategyDataOrderer`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvictionStrategyFactory`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeEvictionStrategyRandom`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeFile`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeFileAccess`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeFileDataCallback`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeFileDefaultDataCallback`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeFileDiagnosticCallback`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeFileDiagnosticLoggingCallback`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeFileIterator`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeFileKeyDiagnosticCountingCallback`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexTreeHelper`] | Storage | not a collection: the names of a store's primary and backup directories |
| [`CIndexTreeIterator`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeMemory`] | Prefixes only | the trie itself, a node for each byte of a key |
| [`CIndexTreeMemoryAccess`] | Part | a wrapper that reads and writes a trie by typed calls |
| [`CIndexTreeMemoryConfig`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeMemoryIterator`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeNode`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeNodeDebug`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeNodeFile`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeNodeMemory`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeRecursor`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeWriter`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
| [`CIndexedCache`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedCacheResult`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedData`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedDataAccess`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedDataCommon`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedDataConfig`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedDataDescriptor`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedDataEvictedList`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedDataEvictionCallback`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedDataEvictionCounter`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedDescriptorsFile`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedFile`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedFiles`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedFilesEvicting`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedFilesEvictionCallback`] | Storage | the indexed data files: the Codabase's storage |
| [`CIndexedMap`] | Storage | the indexed data files: the Codabase's storage |
| [`CLinkedList`] | Part | the links under the linked lists |
| [`CLinkedListBlock`] | Use | a linked list of elements of any size, each given its size when it is added |
| [`CLinkedListBlockAligned`] | Part | the list of large allocations inside [`CGeneralMemory`] and [`CDataMemory`] |
| [`CLinkedListTemplate`] | Use | a linked list: elements added and removed in the middle while pointers to the others are held |
| [`CListBlock`] | Use | only [`CListTemplate`] uses it: elements that stay where they are, found by index; untyped |
| [`CListCharsMinimal`] | Part | a row of a [`CCSVFileImmutable`] ([`SCSVRowImmutable`]); [`CIndexTreeFile::GetNodesStringKeys`] makes one too, and only tests call that |
| [`CListTemplate`] | Use | [`CListBlock`] typed; only BaseLib's [`CIndexedFiles`] has one ([`CListIndexedFile`]) |
| [`CListTemplateMinimal`] | Part | under [`CListCharsMinimal`]; [`CIndexTreeFile::GetNodesKeys`] returns one too, of the keys a flush removes |
| [`CListVariable`] | Use | elements of different sizes, in order |
| [`CMapAccess`] | Part | the base of the wrappers that read and write a map or an index by typed calls (PutIntInt and the rest) |
| [`CMapBlock`] | Part | the sorted map under the CMap classes |
| [`CMapIndexAccess`] | Part | the calls of a [`CIndexAccess`] over a [`CMapBlock`] |
| [`CMapIntInt`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapIntString`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapIntTemplate`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapIterator`] | Part | what [`CMapAccess::CreateIterator`] makes: [`CMapIterator::Iterate`] hands back each value in turn |
| [`CMapLongLong`] | Ordered only | only tests use it: a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapLongTemplate`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapMapAccess`] | Part | a wrapper that reads and writes a map by typed calls (PutIntInt and the rest) |
| [`CMapMapIterator`] | Part | the [`CMapIterator`] a [`CMapMapAccess`] makes: walks its map |
| [`CMapPrimitiveTemplate`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapPtrPtr`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapStringBlock`] | Not for new code | the sorted map with text keys, under the typed ones, and used on its own by the compiler, ThreadLib and BaseLib's tables of types; [`CHashMapString`] |
| [`CMapStringInt`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapStringIntAndPointer`] | Unused | only its test uses it; [`CHashMapString`] |
| [`CMapStringPrimitive`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapStringString`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapStringTemplate`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapTemplateTemplate`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CQueueTemplate`] | Use | first in, first out |
| [`CSetBlock`] | Part | the sorted set under [`CSetTemplate`] and [`CSetString`] |
| [`CSetString`] | Not for new code | [`CHashSetString`] |
| [`CSetTemplate`] | Ordered only | only tests use it: a set walked in its keys' order; else [`CHashSetTemplate`] |
| [`CTreeBlock`] | Unused | only its test uses it |
| [`CTreeTemplate`] | Unused | only its tests and [`CTreeBlock`] use it: a tree of parents and children (a hierarchy, not a search tree) |
