## [`CMarkupSubstitute`]

What an entity's name stands for in a markup tree, counted by its users.  An XML DOCTYPE declares entities, each a
name for a piece of text or for another file; a substitute is one of them made ready for the tree: [`CMarkupSubText`]
holds the text and [`CMarkupSubDoc`] the other file's parsed document.  This class is what the two share: the name,
which of the two it is, and a count.

One substitute serves every `&name;` that refers to it.  The count is how many hold it: one for the document that
declared it ([`CMarkupDoc::AddSubstitute`]) and one for each reference joined to it ([`CMarkupRefText::Init`],
[`CMarkupRefDoc::Init`]).  A reference or a document that is killed takes one off, and kills the substitute if none are
left.

[`CXMLFile`] makes them after a parse, from the parser's entities; [`CMarkup`] allocates them and keeps a list of each
kind to find them by name.

### [`CMarkupSubstitute::mszName`]

The entity's name, which a reference is matched to it by.

### [`CMarkupSubstitute::meType`]

Whether it is a text (MST_Text) or a document (MST_Doc).  Each derived class's Init passes its own.

### [`CMarkupSubstitute::miReferences`]

How many hold the substitute.  Init starts it at 0.

### [`CMarkupSubstitute::Init`]

Initialises the substitute with a copy of szName and its type, held by none.

### [`CMarkupSubstitute::Kill`]

Frees the name and sets the count to 0.  The derived classes' Kill call it and free what they hold.

### [`CMarkupSubstitute::AddRef`]

Adds one to the count of holders.

### [`CMarkupSubstitute::RemoveRef`]

Takes one off the count of holders, unless it is 0 already.

- Returns: true if no holder is left, which tells the caller to kill the substitute.

### [`CMarkupSubstitute::RemoveAndKill`]

Takes one off the count of holders and kills the substitute if none is left.  The references, and [`CMarkupDoc::Kill`],
call it as they are killed.

### [`CMarkupSubstitute::Is`]

Whether the substitute's name is szName, compared exactly.

### [`CMarkupSubstitute::IsText`]

Whether it is a [`CMarkupSubText`].

### [`CMarkupSubstitute::IsDoc`]

Whether it is a [`CMarkupSubDoc`].

## [`CMarkupSubText`]

A substitute that is text: an internal entity's value.  `<!ENTITY who "World">` in a DOCTYPE becomes one named `who`
with the text `World`, and each `&who;` in the document becomes a [`CMarkupRefText`] pointing at it.

The text is kept as the entity's declaration had it.  It isn't parsed: markup inside an entity's value stays text.

### [`CMarkupSubText::mszText`]

The text the name stands for.  [`CMarkupTag::GetText`] appends it for each reference.

### [`CMarkupSubText::mpcMarkup`]

The markup that allocated it.  [`CMarkup::AllocateSubText`] sets it and nothing reads it.

### [`CMarkupSubText::Init`]

Initialises the substitute as a text one named szName, with a copy of szText.

### [`CMarkupSubText::Kill`]

Frees the name and the text.

## [`CMarkupSubDoc`]

A substitute that is a document: an external entity's file, parsed.  `<!ENTITY part SYSTEM "part.xml">` becomes one
named `part` whose document [`CXMLFile`] reads from that file, and each `&part;` becomes a [`CMarkupRefDoc`] that
reads as the file's root tag.

The substitute owns its document: killing it kills the document and the tree under it.

### [`CMarkupSubDoc::mpcDoc`]

The document the name stands for.  It is allocated and initialised by the caller before Init is given it, and filled
after.

### [`CMarkupSubDoc::mpcMarkup`]

The markup that allocated it.  [`CMarkup::AllocateSubDoc`] sets it and nothing reads it.

### [`CMarkupSubDoc::Init`]

Initialises the substitute as a document one named szName, standing for pcDoc.

### [`CMarkupSubDoc::Kill`]

Frees the name and kills the document.
