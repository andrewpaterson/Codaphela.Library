## [`CXMLProlog`]

What an XML document's prolog says: its version, encoding and standalone.  [`CXMLParser`] keeps one, and sets it as it
parses the prolog, `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>`:

- [`CXMLParser::ParseVersion`] sets the version, and fails the document if it isn't 1.0.
- [`CXMLParser::ParseEncoding`] sets the encoding ([`CCharEncoding`]), UTF-8 if the prolog names none, and fails the
  document if it names one it doesn't know.
- [`CXMLParser::ParseStandalone`] sets whether the document is standalone: yes if the prolog doesn't say, and the
  document fails if it says anything other than yes or no.

Nothing reads the values back: the class has no getters, and the parser reads a document the same whatever its prolog
says.  A document without a prolog leaves the values Init set.

### [`CXMLProlog::meEncoding`]

The encoding the prolog names, or CE_NoSet before it is parsed.

### [`CXMLProlog::mbStandalone`]

Whether the document is standalone: true unless its prolog says standalone="no".

### [`CXMLProlog::mfVersion`]

The XML version the prolog names, or -1 before it is parsed.

### [`CXMLProlog::Init`]

Initialises the values as they are before a prolog is read: no encoding, standalone, and version -1.

### [`CXMLProlog::Kill`]

Sets the values back to no encoding, standalone, and version 0.  There is nothing to free.

### [`CXMLProlog::SetEncoding`]

Sets the encoding the prolog names.

### [`CXMLProlog::SetStandalone`]

Sets whether the document is standalone.

### [`CXMLProlog::SetVersion`]

Sets the XML version the prolog names.
