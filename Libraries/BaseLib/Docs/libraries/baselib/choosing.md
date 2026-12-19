# Choosing a Container

This page is read before a container is written or picked: before declaring a struct that points at its own type, a
pointer kept with a count, a loop that looks for a key, or anything from `std::`.  It is by need, not by class;
[Containers](containers.md) says how the classes are built.  What isn't a container (memory kept from use to use,
text parsing, files, threads) is on [Existing Facilities](../facilities.md).

The costs here were read from the code, not measured: they say what an operation allocates, copies and compares.

## What is most often got wrong

A survey of seven libraries (CommonLibraries' `ExistingFacilitiesPlan.txt`, 2026-12-13) found these, most common
first:

| Written | Use | Why |
|---|---|---|
| A loop of string compares over a fixed list of words ("is this a keyword", "which enumerator is this name") | [`IsStringInList`] (whether), [`FindStringInList`] (which), [`FindPrefixInList`], [`FindSuffixInList`], [`FindStringInTable`] ([`BaseLib/StringHelper.h`]) | One call that says what it does.  Not a container: the list is a `static const char*` array, or a field of a table's rows. |
| A [`CMapStringInt`] (or [`CMapStringString`], [`CMapStringTemplate`]) | [`CHashMapString`]`<V>`; [`CHashSetString`] when the value is only "seen" | The sorted map allocates each key apart and finds one by a binary search of string compares through a function pointer; the hash map hashes once and compares once. |
| [`CArrayChars::AddIfUnique`] in a loop, to gather distinct names | [`CHashSetString`]; its entries are in the order added and each has an index | AddIfUnique compares the new text with every text held: gathering n names costs n² / 2 compares. |
| Numbers made into text ("file:line") to be a string map's key | [`CHashMapLongTemplate`]`<V>`, the numbers packed into the key (`(file << 32) | line`) | No text is built, allocated or compared for each lookup. |
| Records kept as twos or threes of numbers in a [`CArrayInt`], read by `i * 2` and `i * 2 + 1` | A struct, and [`CArrayTemplate`] of it | The fields have names, a sort is one call with a compare function, and a field added doesn't change every index. |
| `psNext` in a struct, walked by hand | [`CArrayTemplatePtr`] if the order is only added to; [`CLinkedListTemplate`] if elements leave the middle | The list by hand has its own insert, remove and walk to get wrong, and nothing else can take it. |
| `malloc` of a scratch array, freed at the function's end | [`CArrayTemplate`] (Init, Kill); [`CStackMemory`] for bytes that usually fit on the stack | The array counts and frees itself; CStackMemory allocates only past its size. |
| `malloc(sizeof(T))` and a cast | [`NewMalloc`] ([`BaseLib/ConstructorCall.h`]) | A class with virtual functions needs its table set; NewMalloc does it. |

## By need

### A sequence

| Need | Use | Costs | Not |
|---|---|---|---|
| Elements added at the end, read by index | [`CArrayTemplate`]`<M>`; for a number type the named ones ([`CArrayInt`], [`CArrayUint8`], [`CArraySize`] and the rest), which also compare by value | One block, grown by a chunk that gets larger with the array ([Growing and shrinking](containers.md#growing-and-shrinking)).  An insert or remove in the middle moves what follows.  A pointer to an element lasts until the array next changes. | `std::vector`; a pointer with a count |
| Pointers to things owned elsewhere | [`CArrayTemplatePtr`]`<M>` | As the array; an element is a pointer. | |
| Structs kept by value, each with its own Kill (and Write and Read) | [`CArrayTemplate`]`<M>` with [`KillRecords`], [`WriteRecords`] and [`ReadRecords`] ([`BaseLib/ArrayRecords.h`]) | As the array. | A loop killing, writing or reading each, written again for each array |
| Usually a few elements, sometimes many | [`CArrayTemplateEmbedded`]`<M, I>`, [`CArrayTemplateEmbeddedPtr`], [`CArrayEmbeddedInt`] | No allocation while it holds `I` or fewer; an array after. | A fixed array with a count and an overflow test |
| Elements that must stay at their address | [`CListTemplate`]`<M>` ([`CListBlock`]) | Elements in a [`CFreeList`]'s blocks and an array of pointers to them: by index is one more read than an array. | An array of pointers each allocated apart |
| Elements of different sizes, in order | [`CListVariable`] | An array of pointer and size, the bytes in free lists by size. | |
| Elements added and removed in the middle, pointers to the others kept | [`CLinkedListTemplate`]`<M>`; [`CLinkedListTemplateFreeList`]`<M>` when there are many | Two pointers an element.  One allocation an element, or a share of a free list's block. | `psNext` by hand |
| First in, first out | [`CQueueTemplate`]`<M>` | An array and a front index; taking the front is amortised O(1). | Removing element 0 of an array each time |
| The smallest first | [`BinaryHeapPush`], [`BinaryHeapPop`] on a [`CArrayTemplate`] | O(log n) each, no memory of its own. | Sorting after every add |
| Kept sorted, searched | [`CArrayTemplate`] with [`CArrayBlockBase::InsertIntoSorted`] and [`CArrayBlockBase::FindInSorted`] | A binary search; an insert moves what follows.  Good when it is read far more than it is added to. | |
| Bits | [`CArrayBit`] | A bit an element; scans a word at a time. | An array of bool past a few hundred |
| Text | [`CChars`]; a list of them, [`CArrayChars`] | A CChars is an array of char.  A CArrayChars is an array of CChars: one allocation a string. | `std::string`; a `char` buffer with a guessed size |
| Many objects of one size, made and freed | [`CFreeList`] | Blocks of elements; an element never moves; freeing is O(1). | A malloc each |

### Found by a key

| Need | Use | Costs | Not |
|---|---|---|---|
| Key is text | [`CHashMapString`]`<V>` | A Put hashes the text, copies it into the map's own stack of chunks and adds an entry (hash, pointer and length, value) to one array; two blocks in all that double as it fills.  A Get hashes once and compares the text when a kept hash matches. | [`CMapStringInt`] and its kin; a loop of compares |
| A set of texts; a number for each distinct text | [`CHashSetString`] | As the map with no value.  An entry's index is its number, in the order added, until something is removed. | [`CArrayChars::AddIfUnique`]; [`CSetString`] |
| Key is text that is kept somewhere else and outlives the map | [`CHashMapTemplate`]`<`[`SHashText`]`, V, `[`SHashOfText`]`>` ([`SHashOfTextIgnoreCase`], [`SHashOfFileName`]) | No copy of the text. | |
| Key is an integer, an enum or a pointer | [`CHashMapPrimitiveTemplate`]`<K, V>` ([`CHashMapIntTemplate`], [`CHashMapLongTemplate`]) | An entry is 4 bytes of hash, the key and the value; no allocation an entry. | [`CMapIntTemplate`], [`CMapPtrPtr`] unless walked in order |
| Key is a small integer, mostly all present | [`CArrayTemplate`] indexed by the key | One read. | Any map |
| Key is a struct | [`CHashMapTemplate`]`<K, V>`, with a `HASH` of its own if the struct has padding | As the integer map; keys compared by their bytes. | |
| Only whether a key was seen | [`CHashSetTemplate`]`<K>`; [`CArrayBit`] when the keys are small integers | | A map to bool |
| Walked in the keys' order, or the smallest and the next asked for | [`CMapTemplateTemplate`]`<K, V>`, [`CMapIntTemplate`], [`CMapLongTemplate`]; [`CRedBlackTreeTemplate`] when elements are removed while it is walked or must not move | The sorted map: one allocation an entry, a binary search of compares through a function pointer, and an insert that moves pointers.  The tree: nodes from a free list, O(log n). | A hash map sorted each time it is walked |
| The longest key that starts a text; keys that share long beginnings | [`CIndexTreeMemory`], or [`CIndexBlock`] and its typed forms ([`CIndexBlock::GetLongestPartial`]) | A node for each byte of a key, so a look-up reads as many nodes as the key has bytes and compares nothing; it takes far more memory than a hash map. | Use for an ordinary key |
| Which group a thing is in, groups joined as it goes | [`CUnionFind`] | An array of parents. | |

A hash map's order is the order added (until a Remove), on every build.  Code whose output must be the same from
build to build may walk one; it need not be a sorted map for that.

### On the W65C816

[`size`] is 16 bits there, so a natural container holds at most 64KB and counts to 65,535; past that the large
forms are needed ([`CArrayLargeTemplate`], [Size policies](containers.md#size-policies)).  A hash table's slot is
2 bytes.  Memory is the limit before speed: the trie and a sorted map's allocation for each entry cost the most.

## Every container class

Every class declared in a BaseLib header whose name starts Array, Map, Hash, Index, List, LinkedList, Set, Tree or
Queue has a row, and the site's checks fail when one hasn't (`tools/check_containers.py`): a new container gets its
row, and its place above, when it is written.

- **Use**: for the need given.
- **Ordered only**: a sorted map or set; right only where the keys are walked in order.
- **Prefixes only**: the trie; right only for prefix look-ups or keys walked in byte order.
- **Not for new code**: what to use is named.  Code that has one keeps it until it is changed for a reason.
- **Part**: a base, a node or a wrapper of another class; not declared on its own.
- **Storage**: the Codabase's files ([The Codabase](codabase.md)); not a container to choose.
- **Unused**: nothing outside BaseLib and its tests uses it (2026-12-13).  Ask before building on it: it has had
  no caller to keep it right.

| Class | | |
|---|---|---|
| [`CArrayBit`] | Use | bits, with scans for the next set or clear one |
| [`CArrayBlockBase`] | Part | the untyped array under [`CArrayTemplate`] |
| [`CArrayBlockSorted`] | Part | the sorted array inside [`CMapBlock`] and [`CSetBlock`]; a sorted array of your own is a [`CArrayTemplate`] with [`CArrayBlockBase::InsertIntoSorted`] |
| [`CArrayCharBase`] | Part | the characters of a [`CChars`] |
| [`CArrayChars`] | Use | a list of strings; not as a set (see above) |
| [`CArrayDenseTemplate`] | Unused | only its test uses it |
| [`CArrayEmbeddedInt`] | Use | up to four ints with no allocation |
| [`CArrayFloat32`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayFloat64`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayInt`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayInt2D`] | Use | a grid of ints whose rows and columns are inserted and removed |
| [`CArrayInt32`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayInt64`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayIntAndPointer`] | Use | pairs of an int and a pointer |
| [`CArrayNameIntAndPointer`] | Unused | nothing outside BaseLib declares one |
| [`CArraySize`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArraySparseTemplate`] | Unused | only its tests use it; a sparse integer key is a [`CHashMapIntTemplate`] |
| [`CArrayTemplateBase`] | Part | the template [`CArrayTemplate`] and [`CArrayLargeTemplate`] name |
| [`CArrayTemplateEmbedded`] | Use | a few elements held inside the object, an array past that |
| [`CArrayTemplateEmbeddedPrimitive`] | Use | [`CArrayTemplateEmbedded`] for values compared with == |
| [`CArrayTemplateEmbeddedPtr`] | Use | [`CArrayTemplateEmbedded`] of pointers |
| [`CArrayTemplatePrimitiveBase`] | Part | the template [`CArrayTemplatePrimitive`] names |
| [`CArrayTemplatePtr`] | Use | an array of pointers |
| [`CArrayUint`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayUint16`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayUint32`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CArrayUint8`] | Use | a [`CArrayTemplatePrimitive`] of its type |
| [`CHashBlockBase`] | Part | the untyped table under the hash maps and sets |
| [`CHashFile`] | Part | not a container: a file in a chain that hashes what passes through it |
| [`CHashMapPrimitiveTemplate`] | Use | a key that is an integer, an enum or a pointer |
| [`CHashMapString`] | Use | a key that is text |
| [`CHashMapTemplate`] | Use | a key that is a struct, or text kept elsewhere ([`SHashText`]) |
| [`CHashSetString`] | Use | a set of texts; interning |
| [`CHashSetTemplate`] | Use | a set of keys |
| [`CHashStringBase`] | Part | where the text maps keep their keys' copies |
| [`CIndexAccess`] | Part | a wrapper that reads and writes an index by typed calls |
| [`CIndexBlock`] | Prefixes only | the trie with values of any size |
| [`CIndexMapAccess`] | Part | a wrapper that reads and writes an index by typed calls |
| [`CIndexMapIterator`] | Part | a wrapper that reads and writes an index by typed calls |
| [`CIndexPrimitiveBlock`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexPrimitiveTemplate`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexPtr`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexStringBlock`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexStringInt`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexStringPrimitive`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexStringTemplate`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexTemplate`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexTemplateTemplate`] | Prefixes only | the trie typed; else a hash map |
| [`CIndexTree`] | Part | the trie's base |
| [`CIndexTreeChildNode`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeConfig`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeDataNode`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeDataOrderer`] | Storage | the index tree on disk and its eviction: the Codabase's storage |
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
| [`CIndexTreeHelper`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeIterator`] | Part | a part of the trie (a node, an iterator, a configuration) |
| [`CIndexTreeMemory`] | Prefixes only | the trie itself, a node for each byte of a key |
| [`CIndexTreeMemoryAccess`] | Part | a part of the trie (a node, an iterator, a configuration) |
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
| [`CLinkedListBlock`] | Use | a linked list of elements whose size is given when it is made |
| [`CLinkedListBlockAligned`] | Unused | only its tests use it |
| [`CLinkedListTemplate`] | Use | a linked list: elements added and removed in the middle while pointers to the others are held |
| [`CLinkedListTemplateFreeList`] | Use | [`CLinkedListTemplate`] with its nodes from a [`CFreeList`], not one allocation each |
| [`CListBlock`] | Use | elements that stay where they are, found by index; untyped |
| [`CListCharsMinimal`] | Unused | only its tests use it |
| [`CListTemplate`] | Use | [`CListBlock`] typed |
| [`CListTemplateMinimal`] | Unused | only [`CListCharsMinimal`] uses it |
| [`CListVariable`] | Use | elements of different sizes, in order |
| [`CMapAccess`] | Part | a wrapper that reads and writes a map by typed calls (PutIntInt and the rest) |
| [`CMapBlock`] | Part | the sorted map under the CMap classes |
| [`CMapIndexAccess`] | Part | a wrapper that reads and writes a map by typed calls (PutIntInt and the rest) |
| [`CMapIntInt`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapIntString`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapIntTemplate`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapIterator`] | Part | a wrapper that reads and writes a map by typed calls (PutIntInt and the rest) |
| [`CMapLongLong`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapLongTemplate`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapMapAccess`] | Part | a wrapper that reads and writes a map by typed calls (PutIntInt and the rest) |
| [`CMapMapIterator`] | Part | a wrapper that reads and writes a map by typed calls (PutIntInt and the rest) |
| [`CMapPrimitiveTemplate`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapPtrPtr`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CMapStringBlock`] | Part | the sorted map with text keys |
| [`CMapStringInt`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapStringIntAndPointer`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapStringPrimitive`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapStringString`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapStringTemplate`] | Not for new code | [`CHashMapString`]; the reasons are above |
| [`CMapTemplateTemplate`] | Ordered only | a map walked in its keys' order; else [`CHashMapIntTemplate`], [`CHashMapLongTemplate`] or [`CHashMapPrimitiveTemplate`] |
| [`CQueueTemplate`] | Use | first in, first out |
| [`CSetBlock`] | Part | the sorted set under [`CSetTemplate`] |
| [`CSetString`] | Not for new code | [`CHashSetString`] |
| [`CSetTemplate`] | Ordered only | a set walked in its keys' order; else [`CHashSetTemplate`] |
| [`CTreeBlock`] | Unused | only its test uses it |
| [`CTreeTemplate`] | Use | a tree of parents and children (a hierarchy, not a search tree) |

## Decisions

- [`CMapStringInt`], [`CMapStringString`] and [`CMapStringTemplate`] are not for new code; [`CHashMapString`] and
  [`CHashSetString`] are used for text keys.  InspectionLib's 52 sorted string maps stay until asked for
  (2026-12-13).
- BaseLib has the word-in-a-list helpers, and the loops that did it by hand call them (2026-12-13).
