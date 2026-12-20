## [`CCharEncoding`]

The character encodings an XML prolog may name, and a parser for their names.  Only [`CXMLParser::ParseEncoding`]
uses it.  It reads the encoding a document's prolog names, as in `<?xml version="1.0" encoding="UTF-8"?>`, and fails
the document if the name is empty or isn't one of the four ParseEncoding knows.  A prolog without an encoding is taken
as UTF-8.

What the parser finds is kept in its [`CXMLProlog`], which nothing reads back, so a document's bytes are read the same
whatever encoding it names.

### [`CCharEncoding::ParseEncoding`]

Returns the encoding a name stands for, ignoring the case of its letters: "US-ASCII", "UTF-8", "UTF-16" or
"ISO-8859-1".

- Returns: CE_NoSet for an empty name, and CE_Unkown for a name that isn't one of the four.
