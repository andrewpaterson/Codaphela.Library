## [`CMarkupDoc`]

A markup document: its root tag, its comments and its references.  It is what one parsed text becomes.  A [`CMarkup`]
has one for the text it was made for, and one more for the file of each external entity an XML file declares, each
reached through its [`CMarkupSubDoc`].

Besides the root tag it keeps what XML has outside the elements:

- the comments before the root element, so that a program writing the file again can keep them;
- the references to entities found in the text (`&name;`), which are joined to what they stand for after the parse, by
  FixReferences;
- the substitutes its DOCTYPE declared, which it kills with itself.

A JSON or YAML document uses only the root tag.

The document is allocated from the markup's memory and takes its tags from there too.  A parser builds it with
AppendTag, giving the tag it is inside, and a NULL for the first tag, which becomes the root.

### [`CMarkupDoc::mpcRootTag`]

The root tag, or NULL until SetRootTag has made it.  A document that failed to parse can have a root tag with part of
the tree under it.

### [`CMarkupDoc::macRefs`]

The references to entities in this document, in the order the parser met them ([`CMarkupTag::AppendNamedReference`]
adds each), that haven't been joined.  FixReferences walks it and takes out those it joins.

### [`CMarkupDoc::macSubstitutes`]

The substitutes this document's DOCTYPE declared, each holding one count of its substitute
([`CMarkupSubstitute::AddRef`]).  Kill lets go of them.  GetSubstitute searches this list first, and then the
markup's ([`CMarkup::GetSubstitute`]), so a name declared in any file of the tree serves every
file.

### [`CMarkupDoc::mpcMarkup`]

The markup the document belongs to, which it allocates from.  Kill sets it to NULL.

### [`CMarkupDoc::mbFixing`]

Whether FixReferences is at this document, by which it knows a document that refers back to one it came from.

### [`CMarkupDoc::maszComments`]

The text of each comment before the root element, without its `<!--` and `-->`, in the file's order.  The XML parser
adds them; comments inside elements and after the root aren't kept.

### [`CMarkupDoc::Init`]

Initialises an empty document of pcMarkup: no root tag, no references, substitutes or comments.

### [`CMarkupDoc::Kill`]

Kills the root tag, which kills the tree under it, then lets go of each substitute the document declared, and frees
the comments and the lists.  It frees no node's memory: that is the markup's, freed when the markup is killed.

A substitute is killed when the last to hold it lets go ([`CMarkupSubstitute::RemoveAndKill`]).  This document's own
references have by then, since the root tag is killed first.  The document of another entity may still refer to it,
and kills it when it is killed itself.

### [`CMarkupDoc::GetRootTag`]

Returns the root tag, or NULL if there is none.

### [`CMarkupDoc::SetRootTag`]

Allocates the root tag, initialises it with the name szTagName and no parent, and keeps it.  It does nothing if the
document has a root tag.

- Returns: the new tag, or NULL if there was one already.

### [`CMarkupDoc::AppendTag`]

Makes a tag named szTagName as the last child of pcCurrent, or as the document's root tag if pcCurrent is NULL, and
sets the line and column it was read from.  The parsers make every tag with it, passing the tag they are inside.

- `iLine`: the line of the text the tag starts on, from 0.
- `iColumn`: its column, from 0.
- Returns: the new tag, or NULL if pcCurrent is NULL and the document has a root tag already.

### [`CMarkupDoc::Is`]

Whether the root tag's name is szName.  False with no root tag.  A reference to a document is matched by name with it
([`CMarkupRefDoc::Is`]).

### [`CMarkupDoc::AddReference`]

Adds pcRef to the references FixReferences will join.  [`CMarkupTag::AppendNamedReference`] calls it.

### [`CMarkupDoc::FixReferences`]

Joins each named reference in the document to what its name stands for.  For each it finds the substitute of that name
(GetSubstitute), allocates a [`CMarkupRefText`] or a [`CMarkupRefDoc`] that holds the
substitute, swaps it into the reference's place among its parent's children, then kills the named reference and frees
its memory.  After it [`CMarkupTag::GetText`] and [`CMarkupTag::GetTag`] read through the references as if the
entity's text or root tag were there.

A document that is referred to has its own references joined first, so one call on the main document joins those of
every file it includes.  [`CXMLFile::Read`] makes it after every entity's file has been read.  A document that refers
back to one whose references are being joined is refused with an error, since its tree would never end.

The references joined are taken out of macRefs, so a second call joins only what is left: those met since, or those an
earlier call couldn't join because their names weren't declared yet.

- Returns: true; false at the first name with no substitute or that refers back, with the references before it joined
  and the rest left.

### [`CMarkupDoc::AddSubstitute`]

Adds pcSubstitute to the substitutes the document declared and counts the document as a holder of it.  [`CXMLFile`]
calls it for each entity of a DOCTYPE.

### [`CMarkupDoc::GetSubstitute`]

Returns the substitute szName stands for in this document: the first of that name the document declared itself, as XML
has it, and otherwise the first the whole markup has ([`CMarkup::GetSubstitute`]).  So two files of one tree may each
declare a name for something of their own, and a file may use a name that only the file including it declares.

- Returns: the substitute; NULL if no file declares the name.

### [`CMarkupDoc::GetMarkup`]

Returns the markup the document belongs to.

### [`CMarkupDoc::AddComment`]

Adds a copy of the first uiLength bytes of szText to the comments.  [`CXMLParser::ParseComment`] calls it with the
text between a comment's `<!--` and `-->`.

### [`CMarkupDoc::NumComments`]

How many comments were kept.

### [`CMarkupDoc::GetComment`]

Returns the text of the comment at uiIndex, from 0, zero terminated.

### [`CMarkupDoc::Print`]

Appends the document to psz as text: the root tag and everything under it ([`CMarkupTag::Print`]), or the line `No
root element!` if there is none.  Print(psz) starts at depth 0 and line 0.  The comments aren't printed.

- `iDepth`: how many levels to indent, two spaces each.
- `iLine`: the line psz has reached.
- Returns: the line psz has reached after it.

### [`CMarkupDoc::Dump`]

Prints the document as Print writes it.  Nothing calls it: it is for debugging.
