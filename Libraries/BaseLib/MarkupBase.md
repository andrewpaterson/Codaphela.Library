## [`CMarkupBase`]

A node of a markup tree: a tag, a text or a reference.  It is the base of everything a [`CMarkupTag`] can hold as a
child: another [`CMarkupTag`], a [`CMarkupText`], and the three references to an entity ([`CMarkupNamedRef`],
[`CMarkupRefText`], [`CMarkupRefDoc`]).  It says which of them the node is, which tag the node is in, which document
it belongs to, and where in the text it was read.

A tag keeps its children as pointers to this class and asks each what it is (IsTag, IsText) before casting it;
[`EMarkupType`] has a value for each class, and MUT_Unknown for none.

The line and column are counted from 0.  The XML parser sets them for tags, texts and named references, the JSON and
YAML parsers for tags.  An XML tag's are those of the first character of its name, after the `<`; a text's and a named
reference's are where the parser was when it had read them, which is their end.

Nodes are allocated by the tree's [`CMarkup`], which sets mpcDoc; the node's own Init sets the rest.  Kill, which each
derived class has, frees what the node holds and not the node: its memory goes when the markup is killed.

### [`CMarkupBase::meType`]

Which class the node is.  Each derived class's Init passes its own value to Init here.

### [`CMarkupBase::mpcParent`]

The tag the node is a child of, or NULL for a root tag.  The root tag of an external entity's document has NULL too,
though it is reached as a child of the tag that referred to the entity, so walking up from inside an included file
stops at that file's root.

### [`CMarkupBase::mpcDoc`]

The document the node belongs to.  The [`CMarkup`] function that allocates the node sets it
([`CMarkup::AllocateTag`]); Init doesn't.  A tag reaches the tree's memory through it.

### [`CMarkupBase::miLine`]

The line of the text the node was read from, from 0.  It is [`ARRAY_LARGE_ELEMENT_NOT_FOUND`] from Init until a parser
calls SetLineAndColumn, and stays so for a node no parser read.  Printing a tag overwrites it
([`CMarkupTag::Print`]).

### [`CMarkupBase::miColumn`]

The column of the text the node was read from, from 0 and in bytes.  It is set and overwritten where miLine is.

### [`CMarkupBase::Init`]

Sets the node's type and its parent, and its line and column to [`ARRAY_LARGE_ELEMENT_NOT_FOUND`] until a parser sets
them.  It doesn't touch the document, which is set already.

### [`CMarkupBase::IsTag`]

Whether the node is a [`CMarkupTag`].

### [`CMarkupBase::IsText`]

Whether the node is a [`CMarkupText`].

### [`CMarkupBase::IsRefDoc`]

Whether the node is a [`CMarkupRefDoc`], a reference joined to an external entity's document.

### [`CMarkupBase::IsRefText`]

Whether the node is a [`CMarkupRefText`], a reference joined to an internal entity's text.

### [`CMarkupBase::IsNamedRef`]

Whether the node is a [`CMarkupNamedRef`], a reference not yet joined to what it stands for.

### [`CMarkupBase::GetLine`]

Returns the line the node was read from, from 0.  Nothing calls it: callers read miLine.

### [`CMarkupBase::GetColumn`]

Returns the column the node was read from, from 0.  Nothing calls it.

### [`CMarkupBase::SetLineAndColumn`]

Sets the line and column the node was read from.  The parsers call it as they make a node, with the text parser's
position.

### [`CMarkupBase::ReplaceIllegalChars`]

Replaces the five characters XML can't hold in text with their entities, in pszMutableSource itself: `&`, `<`, `>`,
the apostrophe and the double quote.  The ampersand is replaced first, so those of the entities it writes aren't
replaced again.

### [`CMarkupBase::Print`]

Two functions.  The pure virtual Print(psz, iDepth, iLine) is each derived class's way of appending itself to a text,
indented two spaces for each level of iDepth, and returns the line the text has reached.

Print(pszDest, pszMutableSource, iDepth, iLine, bAllowSameLine) is the helper the text nodes print with.  It appends a
text to pszDest, with XML's five characters replaced by their entities:

- A text with no line feed, when bAllowSameLine is true, replaces the last character of pszDest, which is the line
  feed after the tag's `<name>`, so that the text is on the tag's line.  The line number goes back one.
- Any other text has the white space round it stripped and is written indented, each of its lines at iDepth, with a
  new line after it.

It changes pszMutableSource, which is why callers give it a copy.

- `iLine`: the line pszDest has reached.
- Returns: the line pszDest has reached after the text.
