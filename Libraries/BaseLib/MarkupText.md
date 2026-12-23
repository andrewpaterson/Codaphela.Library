## [`CMarkupText`]

A run of text between the tags of a markup tree.  The XML parser makes one for each stretch of text inside an element
that isn't only white space, so `<a>one<b/>two</a>` gives the tag two texts with a tag between them.  The text is kept
with its entities already turned into characters (`&amp;` is `&`), and with the white space round it as the file had
it.

The JSON and YAML parsers make none: their values are attributes.

A caller seldom meets one.  [`CMarkupTag::GetText`] joins a tag's texts into one string, and is what code reading a
tree calls.

### [`CMarkupText::mszText`]

The text.  [`CMarkupTag::GetText`] appends it to its caller's string.

### [`CMarkupText::Init`]

Initialises the node as a text, a child of pcParent, with an empty text or with a copy of szText.
[`CMarkupTag::AppendText`] calls it, and the XML parser gives it each text whole.

### [`CMarkupText::Kill`]

Frees the text.

### [`CMarkupText::Text`]

Returns the text, zero terminated.  Nothing calls it.

### [`CMarkupText::Print`]

Appends the text to psz on lines of its own, indented two spaces for each level of iDepth, with the white space round
it stripped and XML's five characters written as entities ([`CMarkupBase::Print`]).  A tag that holds only text
doesn't call it: [`CMarkupTag::Print`] writes that text on the tag's own line.

- Returns: the line psz has reached.
