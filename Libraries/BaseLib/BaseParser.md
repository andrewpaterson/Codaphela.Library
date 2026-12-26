## [`CBaseParser`]

What the XML, JSON and YAML parsers share: the text, the tag and how deep it is.  [`CXMLParser`], [`CJSONParser`] and
[`CYAMLParser`] derive from it.  It holds the [`CTextParser`] the format's parser reads with, the file's name for
messages, the logger the messages go to, and the tag of the markup tree that is being filled.  It is never made on its
own (a test derives from it to reach its logger).

How a derived parser uses it:

- Its Init calls Init here with the text and the four functions that say what white space, a string and an identifier
  are in its format ([`STextParserConfig`]).  The text isn't copied and must outlive the parser.
- As it reads it keeps mpcCurrent on the tag it is inside: BeginTag makes a tag and sets it, and EndTag sets it back
  to the tag's parent.  BeginTag also limits how deep the text may nest, to [`PARSER_MAX_DEPTH`] tags inside one
  another (256, or 32 on the W65C816) unless the program gives the parser's Init another limit.
- It adds the values it reads to that tag with the four Add functions.  A value with no name, as an element of a JSON
  array has none, becomes an unnamed attribute.
- The JSON and YAML parsers report text that is wrong with Error, which returns [`TRIERROR`] for the caller to return.
  The XML parser logs a warning of its own instead ([`CXMLParser::FailAlways`]), and only BeginTag's errors come from
  Error.

A text with a carriage return in it isn't read by any of these parsers: [`CTextParser::Init`] logs an error for it and
refuses it, and then the format's Parse returns [`TRIERROR`].  [`CXMLFile`] and [`CYAMLFile`] pass their files' line
ends before they parse, and a caller with a text of its own does the same ([`CChars::PassifyNewlines`]).

### [`CBaseParser::mcParser`]

The text parser, over the text Init was given, with the format's white space, strings and identifiers.  The derived
parsers read everything through it.

### [`CBaseParser::mbRefused`]

Whether the text parser refused the text, which it does for one with a carriage return.  Init sets it, and the
formats' Parse functions return [`TRIERROR`] at once when it is set.

### [`CBaseParser::mszFilename`]

The file's name, copied by Init, that Error starts its messages with.  It names the text for the reader of a message;
nothing opens it.

### [`CBaseParser::mpcLogger`]

The logger Error writes to.  It isn't owned.  A caller that wants a parse's messages kept apart from the program's
gives a logger of its own.

### [`CBaseParser::mpcCurrent`]

The tag being filled: the one whose start has been read and whose end hasn't.  Init sets it to NULL, which is what it
is before the root tag is made and after the root tag ends.  BeginTag and EndTag move it.  The Add functions add to it
and don't test it, so a value needs a tag to be read into: a document that is one value is put in a tag named "".

### [`CBaseParser::muiDepth`]

How many tags are open: the depth of the place being read.  BeginTag adds one to it and EndTag takes one away.

### [`CBaseParser::muiMaxDepth`]

How many tags may be open at once.  Init sets it to [`PARSER_MAX_DEPTH`], and the format's Init to what the program
gave.  [`PARSER_MAX_DEPTH`] is 256, and 32 on the W65C816, whose whole stack holds 200 levels and not 256 (measured).
A thread's stack there is 3 KB, so a parser run on one needs a limit of its own.

### [`CBaseParser::Init`]

Initialises the text parser over the text with the format's four functions, copies the file's name, and keeps the
logger.  mpcCurrent starts NULL.  Init(szText, szFileName, ...) measures a zero-terminated text and calls the other.

- `szText`: the text, which is pointed at and not copied.
- `szFileName`: the name Error's messages start with.
- `pcLogger`: where Error's messages go.

### [`CBaseParser::Kill`]

Frees the file's name and kills the text parser.  It frees neither the text nor the tree.

### [`CBaseParser::Error`]

Logs szError as an error with the place the text parser is at, and sets the text parser's error to a syntax error.
The message is the file's name, the line and column in brackets, both counted from 0, the text, and under it the line
of the text with a `^` below the position ([`CTextParser::GetLineLocationMarkerString`]):
`settings.json(3,14): Expected ','`.  An error found past the end of the text has no line to show, and the message
ends with `!! Could not find start of line at parser position [n] !!` instead.

[`LogParserError`] is what does this, with the parser, the file's name and the logger given to it, for a parser that
doesn't derive from this class: GerberLib's calls it too.

The logger's break on error is turned off while the message is logged and its configuration put back after, so that
text that is wrong doesn't stop a program in the debugger.

- Returns: [`TRIERROR`] always, so that a parser writes `return Error("...")`.

### [`CBaseParser::BeginTag`]

Appends a tag to the current one, or as the root when there is none ([`CMarkupDoc::AppendTag`]), and makes it the
current one.  A tag more than muiMaxDepth deep isn't made: each level a text nests is another call of the parser, so
enough of them would overflow the stack and end the program.

- `pcDoc`: the document being filled.
- `uiLine`, `uiColumn`: where the tag is in the text.
- Returns: [`TRITRUE`]; [`TRIERROR`], with the error `Nested more than 256 deep` (or whatever the limit is) logged, or
  `The document has a root tag already` for a second parse into one document.

### [`CBaseParser::EndTag`]

Makes the current tag's parent the current one, for a tag BeginTag began.

### [`CBaseParser::GetString`]

Reads a string in quotes into psString, with the line and column of its opening quote, for a parser that needs to say
later where a name was.  It measures the string first, initialises psString's string to that length, goes back and
reads into it; the caller kills psString after a [`TRITRUE`], and it isn't initialised otherwise.

- `bSkipWhitespace`: skip white space before the string.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no string is next; [`TRIERROR`] if the text ends in it, it has an escape
  that is wrong or there is no memory for it.

### [`CBaseParser::AddStringAttribute`]

Adds szString to the current tag as an attribute named szElementName, or as an unnamed attribute if the name is empty
or NULL ([`CMarkupTag::AddStringAttribute`]).  The string is copied.

- `bAllowDuplicates`: add it even if the tag has an attribute of that name.
- Returns: [`TRITRUE`]; [`TRIERROR`] if the tag refused it, as it does a name it has already when duplicates aren't
  allowed.

### [`CBaseParser::AddNumberAttribute`]

Adds a copy of pcNumber to the current tag as an attribute named szElementName, or as an unnamed attribute if the name
is empty or NULL ([`CMarkupTag::AddNumberAttribute`]).

- `bAllowDuplicates`: add it even if the tag has an attribute of that name.
- Returns: [`TRITRUE`]; [`TRIERROR`] if the tag refused it.

### [`CBaseParser::AddBooleanAttribute`]

Adds bValue to the current tag as an attribute named szElementName, or as an unnamed attribute if the name is empty or
NULL ([`CMarkupTag::AddBooleanAttribute`]).

- `bAllowDuplicates`: add it even if the tag has an attribute of that name.
- Returns: [`TRITRUE`]; [`TRIERROR`] if the tag refused it.

### [`CBaseParser::AddNullAttribute`]

Adds a null, an attribute with no value, to the current tag under the name szElementName, or as an unnamed attribute
if the name is empty or NULL ([`CMarkupTag::AddNullAttribute`]).

- `bAllowDuplicates`: add it even if the tag has an attribute of that name.
- Returns: [`TRITRUE`]; [`TRIERROR`] if the tag refused it.
