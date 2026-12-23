## [`CMarkupReference`]

A place in a markup tree that stands for an entity's substitute.  XML lets a DOCTYPE give a name to a piece of text or
to another file, and the document then says `&name;` where it wants it.  In the tree each `&name;` is a child of the
tag it was written in, a node of one of the three classes derived from this one.

- The parser makes a [`CMarkupNamedRef`], which holds only the name: the entity may be declared in a file not read
  yet.
- [`CMarkupDoc::FixReferences`] replaces each with a [`CMarkupRefText`] or a [`CMarkupRefDoc`], which points at the
  [`CMarkupSubText`] or [`CMarkupSubDoc`] the name stands for.

The class itself has no members.  It is the type [`CMarkupDoc`] keeps its list of references as.

The five entities XML defines (`&amp;` and the rest) aren't references: the parser turns them into their characters.

## [`CMarkupRefText`]

A reference joined to a text substitute: it reads as that text.  [`CMarkupTag::GetText`] appends the substitute's text
where the reference stands, as it would a [`CMarkupText`]'s, so `<a>Hello &who;</a>` reads as one string.

The text is the substitute's, shared by every reference to the entity; the reference counts itself as one holder of
it.

### [`CMarkupRefText::mpcRef`]

The substitute whose text this reference stands for.  Kill sets it to NULL.

### [`CMarkupRefText::Init`]

Initialises the node as a text reference, a child of pcParent, to pcRef, and adds one to the substitute's count.

### [`CMarkupRefText::Kill`]

Takes one off the substitute's count, killing the substitute if that was the last
([`CMarkupSubstitute::RemoveAndKill`]), and clears the pointer.

### [`CMarkupRefText::Print`]

Appends the substitute's text to psz on lines of its own, indented, as [`CMarkupText::Print`] appends a text.

- Returns: the line psz has reached.

## [`CMarkupRefDoc`]

A reference joined to a document substitute: it reads as that root tag.  Where a tag has one among its children,
[`CMarkupTag::GetTag`] and [`CMarkupTag::GetNextTag`] return the root tag of the entity's document, so a file included
with `&name;` is walked as if its root element were written there.

The included document is one tree however many times it is referred to: every reference returns the same root tag, and
that tag's parent is NULL, not the tag the reference is in.

### [`CMarkupRefDoc::mpcRef`]

The substitute whose document this reference stands for.  Kill sets it to NULL.

### [`CMarkupRefDoc::Init`]

Initialises the node as a document reference, a child of pcParent, to pcRef, and adds one to the substitute's count.

### [`CMarkupRefDoc::Kill`]

Takes one off the substitute's count, killing the substitute and its document if that was the last
([`CMarkupSubstitute::RemoveAndKill`]), and clears the pointer.

### [`CMarkupRefDoc::Is`]

Whether the root tag of the document referred to is named szName.  A walk by name tests a reference with it.

### [`CMarkupRefDoc::GetRootTag`]

Returns the root tag of the document referred to, or NULL if that document has none.

### [`CMarkupRefDoc::Print`]

Appends the document referred to, to psz, at this depth ([`CMarkupDoc::Print`]).

- Returns: the line psz has reached.

## [`CMarkupNamedRef`]

A reference as the parser found it: an entity's name, not yet joined.  [`CMarkupTag::AppendNamedReference`] makes one
for each `&name;` in an element's content and adds it to its document's list.  [`CMarkupDoc::FixReferences`] then
replaces it with a reference to what the name stands for, kills it and frees it.

One that is never replaced (a parser used without [`CXMLFile`], a name with no entity, a reference inside an included
file) stays in the tree.  It reads as nothing: neither [`CMarkupTag::GetText`] nor [`CMarkupTag::GetTag`] sees it.

### [`CMarkupNamedRef::mszName`]

The entity's name, without the `&` and `;`.

### [`CMarkupNamedRef::Init`]

Initialises the node as a named reference, a child of pcParent, with a copy of szName.

### [`CMarkupNamedRef::Kill`]

Frees the name.

### [`CMarkupNamedRef::Print`]

Appends the reference to psz as `&name` on a line of its own, indented two spaces for each level of iDepth, with no
`;` after it.  It also sets the node's line and column to where it was printed, overwriting where the parser read it;
the code doesn't say why.

- Returns: the line psz has reached.
