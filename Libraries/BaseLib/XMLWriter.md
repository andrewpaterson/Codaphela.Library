## [`CXMLWriter`]

Writes an XML document as text, escaped and indented, an element at a time.  It builds the text in memory, and the
caller takes it (GetText) or writes it to a file (Write).  LogiCim saves its circuits and settings with it, and the
HCP65 IDE its settings, workspaces and run configurations.

How it is driven:

- Init, which starts the text with the XML declaration, or Init(false) for none, as an SVG put into an HTML page
  wants.
- For each element: Begin with its name, Attribute for each attribute, then its children (Begin again, Text, Comment),
  then End.  The attributes come straight after Begin: once anything else has been written the start tag is closed.
- Kill.

What it writes:

- Each element starts a line, indented two spaces a level (SetIndent changes what a level is).  An element with no
  children is written `<name a="1"/>`.
- Text and attribute values are escaped, so any text reads back as it was given: `<`, `>` and `&` always, and both
  quotes in attribute values.
- Text is put on a line of its own, indented.  A parser reads that white space back as part of the text, so for an
  element whose text must be exact there is InlineText, which writes the text on the start tag's line, `<text
  x="4">Label</text>`; SVG keeps the blanks round a text.
- Floats are written with enough digits to read back as the same value: 9 for a [`float32`], 17 for a [`float64`].  So
  0.1 as a [`float32`] is written `0.100000001`.

What it doesn't check.  Names are written as given, not escaped or tested.  An End too many does nothing, and an End
too few leaves the document unfinished, which IsComplete tells.  A comment's text isn't escaped and can't hold `--`.
A call in the wrong place is ignored without a sign (an Attribute after the start tag closed).  A second root element,
or text after the root, is written though XML has neither.

### [`CXMLWriter::mszText`]

The document written so far.

### [`CXMLWriter::maszOpen`]

The names of the elements begun and not yet ended, outermost first.  Its count is the depth, which the indenting is
made from, and End takes the name for its end tag from it.

### [`CXMLWriter::mbStartOpen`]

Whether the last element's start tag is still open, `<name` with no `>` yet, and so still takes attributes.  Begin
sets it; anything written inside the element, and End, close the tag and clear it.

### [`CXMLWriter::mbHasChildren`]

Whether the innermost element has children.  It is set and cleared as elements begin and end, and nothing reads it.

### [`CXMLWriter::mbInline`]

Whether the innermost element's text was written by InlineText, so that End writes the end tag on the same line and
not on an indented one of its own.

### [`CXMLWriter::mszIndent`]

The text that indents one level, two spaces unless SetIndent has changed it.

### [`CXMLWriter::Init`]

Initialises the writer with no elements open.  Init() and Init(true) start the text with `<?xml version="1.0"
encoding="UTF-8"?>` and a line feed; Init(false) starts it empty.  The declaration says UTF-8 and the writer converts
nothing: the caller's text is to be UTF-8.

### [`CXMLWriter::Kill`]

Frees the text, the open names and the indent.

### [`CXMLWriter::SetIndent`]

Sets the text that indents each level, a tab for a file kept with tabs.  It applies from the next line written.

### [`CXMLWriter::Begin`]

Starts an element named szName: closes the start tag of the element it is inside, if that is still open, and writes
the indent and `<name`.  The new start tag stays open for Attribute.

### [`CXMLWriter::End`]

Ends the innermost element.  If its start tag is still open, it had no children and is closed as `/>`.  Otherwise it
writes the end tag, indented on its own line, or straight after the text if InlineText wrote it.  With no element open
it does nothing.

### [`CXMLWriter::Attribute`]

Writes an attribute of the element just begun, ` name="value"`, the value escaped.  The forms other than the string
one write the value as text: a whole number in decimal, a boolean as `true` or `false`, a float with 9 or 17
significant digits.  [`CMarkupTag::GetInt32Attribute`] and the other typed readers read these forms back.

It does nothing if the start tag is no longer open, which is after any child, text or comment has been written.

### [`CXMLWriter::Text`]

Writes text inside the innermost element, on a line of its own at the children's indent, escaped.  It closes the
element's start tag first.  Line feeds inside the text are written as they are, without indent.

### [`CXMLWriter::InlineText`]

Writes text as the only content of the element just begun, straight after its start tag with no white space round it,
and makes End put the end tag on the same line.  It is called after the attributes and before End, with nothing else
written in the element.

It does nothing if the start tag is no longer open.  An element begun inside the element after it isn't laid out
rightly (tested): the text is the element's only content.

### [`CXMLWriter::Comment`]

Writes `<!--text-->` on a line of its own at the current indent, closing the innermost element's start tag first.
Before the first Begin it writes a comment ahead of the root element, which [`CXMLParser`] keeps when it reads the
file ([`CMarkupDoc::GetComment`]).  The text isn't escaped, and must not hold `--`.

### [`CXMLWriter::IsComplete`]

Whether every element begun has been ended.  It is true before the first Begin too.

### [`CXMLWriter::GetText`]

Returns the document written so far, zero terminated.  The pointer is the writer's and is good until the next call
that writes.

### [`CXMLWriter::Write`]

Writes the document to the file szFilename, replacing it ([`CTextFile::Write`]).  It doesn't check that the document
is complete.

- Returns: whether the file was written.

### [`CXMLWriter::CloseStart`]

Writes the `>` and line feed that close an open start tag, if one is open, and notes that the innermost element has
children.

### [`CXMLWriter::AppendEscaped`]

Appends szText to the document with XML's characters written as entities: `<`, `>` and `&`, and, when bAttribute is
true, both quotes.

### [`CXMLWriter::Indent`]

Appends the indent text uiLevels times.
