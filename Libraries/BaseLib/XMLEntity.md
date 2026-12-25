## [`CXMLEntity`]

An entity an XML document's DOCTYPE declares: its name and what it stands for.  [`CXMLParser`] keeps one for each
entity declaration it reads:

- An internal entity, `<!ENTITY name "text">`, stands for its text ([`CXMLParser::ParseInternalEntity`]).
- An external entity, `<!ENTITY name SYSTEM "Other.xml">`, stands for another XML file
  ([`CXMLParser::ParseExternalEntity`]).

After the parse, [`CXMLFile`] adds each one to the document as a substitute ([`CMarkupDoc::AddSubstitute`]).  An
internal one is added as its text.  For an external one it reads the file, from the directory of the file that declares
it, into a document of its own; if that file can't be read, the whole read fails.

### [`CXMLEntity::mszName`]

The entity's name.

### [`CXMLEntity::mszValue`]

What the entity stands for: its text if it is internal, or the file's path if it is external, without any "file:" in
front of it.

### [`CXMLEntity::meType`]

The kind of entity: XET_Internal, XET_External, or XET_ExternalFile for an external one whose path started "file:"
(in any case).  CXMLFile reads the two external kinds the same way.

### [`CXMLEntity::Init`]

Initialises the entity with its name, value and type, copying both strings.

### [`CXMLEntity::Kill`]

Frees the entity's name and value.
