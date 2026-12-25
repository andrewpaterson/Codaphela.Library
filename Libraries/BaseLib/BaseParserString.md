## [`SBaseParserString`]

A string a parser read, with the line and column where it started.  [`CJSONParser`] keeps the name of the element it
is parsing in one, and reads a string's value into another.  The name is a member's name, which
[`CBaseParser::GetString`] reads, or an empty string for the document's top element and for an array's elements.

What the JSON parser makes of the element is named by it:

- An object or an array becomes a tag of that name, at that line and column ([`CMarkupDoc::AppendTag`]).
- A string, a number or a literal (true, false, null) becomes an attribute of that name on the tag around it.

### [`SBaseParserString::szString`]

The string itself: an element's name, or a string's value.

### [`SBaseParserString::uiLine`]

The line the string started on, as the parser's [`CTextParser::Line`] counts lines.

### [`SBaseParserString::uiColumn`]

The column the string started at, as the parser's [`CTextParser::Column`] counts columns.

### [`SBaseParserString::Init`]

Initialises the string empty, at a line and column.  It takes the column first, then the line.

### [`SBaseParserString::Kill`]

Frees the string.

### [`SBaseParserString::GetString`]

Returns the string's text.
