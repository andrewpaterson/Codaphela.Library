## [`CMarkup`]

Owns a markup tree: its memory, its document and its substitutes.  A markup tree is what the XML, JSON and YAML
parsers read a text into, and what a program then walks instead of the text: a [`CMarkupDoc`] with a root
[`CMarkupTag`], each tag with a name, attributes and children, a child being another tag, a [`CMarkupText`] or a
reference to an entity ([`CMarkupReference`]).

How it is driven:

- Init makes the memory and an empty document, mpcDoc.
- A parser is initialised with the markup or its document and fills it: [`CXMLParser`], [`CJSONParser`],
  [`CYAMLParser`].  [`CXMLFile`] and [`CYAMLFile`] each hold a markup and do this for a file.
- The program reads the tree from GetRootTag ([`CMarkupTag::GetTag`], [`CMarkupTag::GetStringAttribute`],
  [`CMarkupTag::GetText`]).
- Kill frees the whole tree at once.

Every node of the tree, and every attribute's name and value, is allocated from mcMemory, and each node reaches it
through its document ([`CMarkupTag::GetMalloc`]).  Nodes aren't freed one at a time (but for a named reference when it
is joined): a tree is built, read and thrown away whole.  So the Allocate functions are for the tree's own classes to
call, and each returns memory whose class's Init has still to be called.

The substitutes are XML's entities: a name declared in a DOCTYPE that stands for a text or for another file's
document.  The markup keeps every one made for it, the nested files' too, in two lists, so one set of names serves the
whole tree.

One markup holds one tree.  Nothing empties it for a second parse: kill it and initialise it again.

### [`CMarkup::mcMemory`]

The allocator the tree's nodes, documents and substitutes come from, and its attributes' names and values.  The tags'
names, the texts and the lists of children come from [`gcSystemAllocator`], which is why Kill kills the document before
it frees this.

### [`CMarkup::mapcSubDocs`]

Every document substitute allocated for this tree (AllocateSubDoc adds each), for GetSubstitute to search.  The list
doesn't own them: the document that declared one kills it ([`CMarkupDoc::Kill`]).

### [`CMarkup::mapcSubTexts`]

Every text substitute allocated for this tree (AllocateSubText adds each), for GetSubstitute to search.  The list
doesn't own them either.

### [`CMarkup::mpcDoc`]

The tree's document, which Init allocates and initialises empty.  The parsers fill it.  The documents of external
entities are others, reached through their substitutes.

### [`CMarkup::Init`]

Initialises the memory and the two lists, and allocates and initialises the document, with no root tag.

### [`CMarkup::Kill`]

Kills the document, which kills its tags and the substitutes it declared, then frees the two lists and all the memory.

### [`CMarkup::AllocateTag`]

Allocates a [`CMarkupTag`] from the tree's memory, constructs it so that its virtual functions work, and sets its
document to pcDoc.  The caller initialises it ([`CMarkupTag::AppendTag`] and [`CMarkupDoc::SetRootTag`] do).

### [`CMarkup::AllocateText`]

Allocates a [`CMarkupText`] from the tree's memory, constructs it and sets its document to pcDoc.  The caller
initialises it ([`CMarkupTag::AppendText`] does).

### [`CMarkup::AllocateSubDoc`]

Allocates a [`CMarkupSubDoc`] from the tree's memory, constructs it, sets its markup and adds it to mapcSubDocs.  The
caller initialises it with its name and document and gives it to the document that declared it ([`CXMLFile`] does, for
each external entity).  It is in the list, and so searched by GetSubstitute, before it has a name: the caller
initialises it straight away.

### [`CMarkup::AllocateSubText`]

Allocates a [`CMarkupSubText`] from the tree's memory, constructs it, sets its markup and adds it to mapcSubTexts.
The caller initialises it with its name and text ([`CXMLFile`] does, for each internal entity).

### [`CMarkup::AllocateRefDoc`]

Allocates a [`CMarkupRefDoc`] from the tree's memory, constructs it and sets its document to pcDoc.
[`CMarkupDoc::FixReferences`] calls it and initialises the reference.

### [`CMarkup::AllocateRefText`]

Allocates a [`CMarkupRefText`] from the tree's memory, constructs it and sets its document to pcDoc.
[`CMarkupDoc::FixReferences`] calls it and initialises the reference.

### [`CMarkup::AllocateNamedRef`]

Allocates a [`CMarkupNamedRef`] from the tree's memory, constructs it and sets its document to pcDoc.
[`CMarkupTag::AppendNamedReference`] calls it and initialises the reference.

### [`CMarkup::AllocateDoc`]

Allocates the memory of a [`CMarkupDoc`] and returns it, not initialised.  Init calls it for the tree's document and
[`CXMLFile`] for each external entity's.

### [`CMarkup::Deallocated`]

Frees a named reference's memory back to the tree's memory.  [`CMarkupDoc::FixReferences`] calls it for each named
reference it has replaced and killed.

### [`CMarkup::SetRootTag`]

Makes the document's root tag with the name szTagName ([`CMarkupDoc::SetRootTag`]).  Nothing calls it: the parsers go
to the document.

- Returns: the tag, or NULL if the document has a root tag already.

### [`CMarkup::GetRootTag`]

Returns the document's root tag, or NULL if nothing has been parsed into it.

### [`CMarkup::GetSubstitute`]

Returns the substitute named szName, searching the document substitutes and then the text ones, in the order they were
allocated; NULL if there is none.  The names are compared exactly.  [`CMarkupDoc::GetSubstitute`] asks it for
a name its own document didn't declare.

### [`CMarkup::GetMemory`]

Returns the tree's allocator, which a tag allocates its attributes from.

### [`CMarkup::Print`]

Appends the tree to psz as text ([`CMarkupDoc::Print`]): each tag on a line of its own, indented two spaces a level.
The text isn't XML or JSON: it is a form of its own for tests and debugging, which shows a JSON array as `[1, 2]` and
separates attributes with commas.

### [`CMarkup::Dump`]

Prints the tree as Print writes it.  Nothing calls it: it is for debugging.
