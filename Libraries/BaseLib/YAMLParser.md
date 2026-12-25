## [`CYAMLParser`]

Reads a subset of YAML into a markup tree, the tree the JSON parser makes.  It is given a text in memory and a
[`CMarkupDoc`] (or the [`CMarkup`] that has one) and fills the document: Init, Parse, Kill, and then the caller reads
the tree.  [`CYAMLFile`] does this for a file, and is what the programs use.

The tree:

- A mapping is a [`CMarkupTag`].  A key whose value is a scalar is an attribute of it, and one whose value is a
  mapping or a sequence is a child tag, each named by the key.
- A sequence is a tag too.  Its scalars are unnamed attributes in order, and its mappings and sequences unnamed child
  tags in order.  The order between the two kinds is lost.
- The root mapping or sequence is a tag named "".  A root that is one scalar is an unnamed attribute of such a tag.
  A document with nothing in it has no root tag, and Parse returns true for it.

A plain scalar is typed as YAML 1.2's core schema types it, less some numbers: `~`, `null` (or with a
capital first, or all capitals) and nothing at all are null; `true` and `false`, in the same three ways, are
booleans; decimal digits with an optional sign and fraction are a [`CNumber`]; anything else is a string.  So `yes`,
`1e5` and `0x1F` are strings.  A number is a default sized [`CNumber`]: one of more than 26 whole digits is kept as
an overflow, and decimals past the sixteenth are dropped, with nothing logged.  A quoted scalar is always a string.

**What it refuses**, each with an error naming the line: anchors, aliases, block scalars (`|` and `>`), complex keys,
directives, tags on collections and keys, tags inside a flow collection, a value that goes on to the next line, a second
document, a tab in an indent, an empty key and a key given twice in one mapping.  A key of a flow mapping isn't checked
for these: an anchor, an alias or a tag before it becomes part of the key (read from the code).

**How it works.**  It reads by indent, a character at a time, looking ahead with Peek.  The functions for a block
(ParseBlockNode, ParseBlockMapping and ParseBlockSequence) start at the first character of what they read and return
at the first character of the next line that has content, whose column says which of them goes on.  The functions
for a value on a line (ParseInlineValue, ParseFlowNode and what they call) stop just after it, and their caller
reads the rest of the line.  Each collection adds its tag with AddTag, which makes it the current one, and goes back
to its parent with [`CBaseParser::EndTag`].

**Nesting is limited.**  Each `[`, `{` or deeper indent is another call, so a text nested deeply enough would overflow
the stack and end the program.  More collections inside one another than the limit the program gave Init
([`PARSER_MAX_DEPTH`] if it gave none: 256, or 32 on the W65C816) is an error.

**A text with a carriage return** isn't read: the text parser logs an error and Parse returns [`TRIERROR`]
([`CBaseParser`]).  [`CYAMLFile`] turns the line ends into line feeds first; a caller of the parser does it itself.

Beside the class are three functions its members use.  [`IsYAMLSeparator`] is true for a space, a tab, a line feed and
the text's end, one of which must follow a mapping's `:` and a sequence's `-`.  [`IsYAMLFlowIndicator`] is true for
`,`, `[`, `]`, `{` and `}`.  [`IsYAMLNumber`] is true for the numbers above.

### [`CYAMLParser::mpcDoc`]

The document being filled.  Init sets it and Kill sets it to NULL; the document is the caller's.

### [`CYAMLParser::Init`]

Initialises the parser over a text, with YAML's white space (a space and a tab), to fill a document, with no current
tag.  The four forms take the text with a length or zero terminated, and the document itself or the markup whose
document it is.  The text isn't copied, so it must stay until Kill.

- `szFileName`: the name the errors start with.
- `pcLogger`: where the errors go.
- `uiMaxDepth`: how many collections may be open at once; one more is an error.  [`PARSER_MAX_DEPTH`] if
  it isn't given: 256, or 32 on the W65C816.

### [`CYAMLParser::Kill`]

Kills the text parser and frees the file's name ([`CBaseParser::Kill`]), and clears the document pointer.  The tree
stays.

### [`CYAMLParser::Parse`]

Reads the text into the document: skips a UTF-8 byte order mark, so that columns are counted from after it, and
reads the one document with ParseRoot.

- Returns: [`TRITRUE`], or [`TRIERROR`] for text it can't read.  It never returns [`TRIFALSE`].  After an error the
  document holds what was read up to it.

### [`CYAMLParser::ParseRoot`]

Reads the whole document: an optional `---` line, the root, an optional `...` line, and then the end of the text.
It chooses the root's reader by its first line, a sequence entry, a key, a flow collection or a scalar, and adds the
tag for a scalar root itself.  A value on the `---` or the `...` line is an error, and so is anything after the
document.

### [`CYAMLParser::StepOverMarker`]

Moves the position over the `---` or `...` it is at and on to the next line's content.  ParseRoot calls it.

- `szError`: the error to give if anything but a comment is on the marker's line.
- Returns: [`TRITRUE`], or [`TRIERROR`] with the error set.

### [`CYAMLParser::ParseBlockNode`]

Reads the value of a key, or of a `- ` entry, that has nothing after it on its line.  It ends that line and looks at
the next one with content:

- Indented more than the parent: it is the value, a sequence, a mapping, or a single value on the line.
- At the parent's indent and a sequence entry, when bSameIndentSequence allows it: the value is that sequence.
- Otherwise there is no value, and it adds a null.

- `szName`: the name the value gets: the key, or "" in a sequence.
- `uiParentIndent`: the column the key or the entry is at.
- `bSameIndentSequence`: true for a key, whose sequence may start at the key's own column, and false for an entry.

### [`CYAMLParser::ParseBlockMapping`]

Adds a tag and reads a key and its value for each line at uiIndent into it, until a line is indented less, a document
marker or the end.  A line indented more is an error, as is a `- ` entry among the keys and a key given twice.

- `uiIndent`: the column of the first key.

### [`CYAMLParser::ParseBlockSequence`]

Adds a tag and reads each `- ` entry at uiIndent into it, until a line is indented less or isn't an entry.  What
follows the `- ` on its line may be a value, the first key of a mapping, whose other keys line up under it, or another
`- `.  With nothing there ParseBlockNode reads the lines below.

- `uiIndent`: the column of the first `-`.

### [`CYAMLParser::CheckBlockIndent`]

Checks the indentation of the line reached after an entry of a block mapping or sequence at uiIndent.  A line indented
more than that is an error.

- Returns: [`TRITRUE`] if the line is at uiIndent, [`TRIFALSE`] if the block has ended (the line is indented less, is
  a document marker or is past the end of the text), or [`TRIERROR`].

### [`CYAMLParser::ParseInlineLine`]

Reads a value that ends its line (ParseInlineValue, then EndLine) and moves on to the next line's content
(SkipToContent).

- Returns: [`TRITRUE`] or [`TRIERROR`].

### [`CYAMLParser::ParseInlineValue`]

Reads a value that starts on the current line and adds it: a tagged scalar, a flow collection, a quoted scalar as a
string, or a plain scalar typed by AddScalar.  It stops just after the value.

### [`CYAMLParser::ParseTagged`]

Reads a tag, such as `!!str` or `!!python/name:a.b`, and the scalar after it, and adds both as one string with a space
between.  The tag isn't acted on: `!!str 12` is the string `!!str 12`.  A tag with nothing after it on its line is
the value, and a tag before a `[` or a `{` is an error.

### [`CYAMLParser::ParseFlowCollection`]

Adds a tag and reads into it the values between `[` and `]`, or with bMapping the keys and values between `{` and
`}` (ParseFlowPair), over several lines if need be.  A comma before the closing bracket is allowed.

### [`CYAMLParser::ParseFlowPair`]

Reads a key and its value inside `{` and `}`.  A key with a `:` and no value is null.

- Returns: [`TRITRUE`] or [`TRIERROR`].

### [`CYAMLParser::ParseFlowNode`]

Reads one value inside a flow collection and adds it: another collection, a quoted scalar or a plain one.  A tag here
is an error, and so is a missing value.

### [`CYAMLParser::ParseBlockKey`]

Appends a block mapping's key to pszKey and moves past its `:`.  A plain key is everything up to a `:` that white
space or the line's end follows, less the white space at its end.  An empty key is an error, and so is one that starts
with a character that has a meaning of its own (CheckIndicator, a `!`, a `[` or a `{`) or has a comment in it.

- Returns: [`TRITRUE`] or [`TRIERROR`].

### [`CYAMLParser::ParseFlowKey`]

Appends a flow mapping's key to pszKey and moves past its `:`, which may be on a later line.  After a quoted key the `:`
needs no space following it, so `{"a":1}` is read as JSON would be.  An empty key is an error, and so is one that starts
with a character that has a meaning of its own, as in a block mapping (ParseBlockKey).

- Returns: [`TRITRUE`] or [`TRIERROR`].

### [`CYAMLParser::ParseQuoted`]

Reads a quoted value with ParseDoubleQuoted or ParseSingleQuoted, by the quote the position is on.

### [`CYAMLParser::ParseDoubleQuoted`]

Appends the text between two `"` to pszValue, with its `\` escapes read by ParseEscape.  A line that ends before the
quote does is an error.

### [`CYAMLParser::ParseSingleQuoted`]

Appends the text between two `'` to pszValue.  Two quotes together are one quote of the text, and nothing else is an
escape.  A line that ends before the quote does is an error.

### [`CYAMLParser::ParseEscape`]

Reads one escape of a double quoted value and appends what it stands for as UTF-8.  It reads YAML 1.2's escapes: the
one letter ones, and `\x`, `\u` and `\U` with two, four and eight hexadecimal digits.  Zero is an error, as a value
ends at one, and so is a code point past U+10FFFF.

A surrogate isn't refused or joined to its pair.  `"\uD83D\uDE00"`, which is how JSON writes one character past
U+FFFF, is appended as two sequences of three bytes that aren't valid UTF-8.

### [`CYAMLParser::ParsePlain`]

Appends an unquoted scalar to pszValue: everything up to the line's end or a comment, less the white space at its end.
In a flow collection it also stops at a `,`, a bracket, or a `:` that white space, a `,` or a bracket follows, so
`[http://x]` is one value.  Outside one, a `:` that white space follows is an error that says to quote the value.

- `bFlow`: whether the scalar is inside a flow collection.

### [`CYAMLParser::AddScalar`]

Adds a plain scalar to the current tag as an attribute of the type its text says: null, a boolean, a number or a
string.

### [`CYAMLParser::AddTag`]

Adds a tag to the current one, or as the document's root when there is none, with the parser's line and column, and
makes it the current one.

- Returns: [`TRITRUE`]; [`TRIERROR`], with an error logged, if as many collections as Init allows are open already, or
  the document has a root already.

### [`CYAMLParser::CheckKey`]

Logs an error if the current tag already has an attribute or a child tag named szKey.

- Returns: [`TRITRUE`] if the key is new, else [`TRIERROR`].

### [`CYAMLParser::CheckIndicator`]

Logs an error if the position is on a character that starts something the parser doesn't read, or that can't start a
value: `&`, `*`, `|`, `>`, `%`, `@`, a backtick, `,`, `]`, `}`, and a `?` or a `-` followed by white space.

- Returns: [`TRITRUE`] if a value may start here, else [`TRIERROR`].

### [`CYAMLParser::SkipToContent`]

Moves over blank lines and comment lines to the first character of the next line that has content, or to the end of
the text.  A tab before that character is an error.

### [`CYAMLParser::EndLine`]

Moves over the white space and the comment after a value, and on to the next line.  Anything else there is an
error, as is a `#` straight after the value.

### [`CYAMLParser::SkipFlowWhitespace`]

Moves over spaces, tabs, line ends and comments inside a flow collection.  Reaching the end of the text is an error,
since the collection hasn't ended.

### [`CYAMLParser::IsLineEnd`]

Whether the position is at the line's end, a comment or the text's end.  The caller has skipped the white space.

### [`CYAMLParser::IsSequenceEntry`]

Whether the position is at a `-` that white space or the line's end follows.

### [`CYAMLParser::IsKeyAhead`]

Whether the rest of the line starts with a key: a plain or quoted text, then a `:` that white space or the line's end
follows.  It only looks; the position stays.

### [`CYAMLParser::IsDocumentMarker`]

Whether the position is at the start of a line that has the marker, alone or before white space.

- `szMarker`: `---` or `...`; three characters are compared.

### [`CYAMLParser::Peek`]

Returns the character uiOffset places after the position, or 0 past the end of the text.

### [`CYAMLParser::Step`]

Moves the position on by uiCount characters.
