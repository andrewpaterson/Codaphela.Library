## [`CJSONParser`]

Reads a JSON document into a markup tree: objects and arrays become tags.  It is given a text in memory and a
[`CMarkupDoc`] (or the [`CMarkup`] that has one) and fills the document: Init, Parse, Kill, and then the caller reads
the tree.  There is no file class for JSON as there is for XML and YAML; a caller reads the file and passes its line
ends itself.

The tree it makes, which [`CYAMLParser`] makes too:

- An object is a [`CMarkupTag`].  Each member whose value is a string, a number, `true`, `false` or `null` is an
  attribute of the tag named by its key; each member that is an object or an array is a child tag named by its key.
- An array is a tag as well.  Its strings, numbers and literals are unnamed attributes in order, and its objects and
  arrays unnamed child tags in order.  The order between an array's plain values and its nested ones is lost: they are
  kept in two lists.
- The root object or array is a tag named "".  A document that is one string, number or literal is an unnamed attribute
  of such a tag.
- A string is a string attribute, a number a [`CNumber`] attribute, `true` and `false` boolean attributes and `null` a
  null attribute ([`CMarkupTag::GetAttribute(size, uint*, char**)`] gives each with its type).
- A number's [`CNumber`] is of the default size.  It keeps 26 whole digits and 16 decimals exactly.  A number with more
  whole digits is kept as an overflow, and further decimals are dropped, with nothing logged.
- Each tag has the line and column it was read from: for a member, those of its key's opening quote, where the YAML
  parser gives those of the value.

It reads less, and more, than JSON:

- A number has no exponent ([`CTextParser::GetNumber`] reads it).  In an object or an array `1e3` fails the parse with
  `Expected ','`.  As the whole document it is read as 1, because the text after the root isn't looked at.
- A string's escapes are the one letter ones that C++ has ([`GetEscapeCode`]): `\n`, `\t`, `\r`, `\b`, `\f`, `\"` and
  `\\` work, and so do some that JSON hasn't, such as `\'`.  `\u0041` and `\/`, which JSON has, fail the parse.
- White space is JSON's, and form feeds and vertical tabs too.  Comments aren't read.
- A comma after the last member or element is accepted: `{"a":1,}`.
- The same key twice in an object is kept twice; reading by name finds the first.
- Text after the root value isn't looked at.

Errors.  Text that is wrong in a way the parser names is logged through [`CBaseParser::Error`] with its line:
`Expected '}'`, `Expected ']'`, `Expected ','`, `Expected ':'`, `Expected Element` and `Nested more than 256 deep` (or
whatever limit Init was given).  These return [`TRIERROR`] with nothing logged: a text that ends early, a bad escape, a
bad number, and a root that isn't a value, such as a bare word.

### [`CJSONParser::mpcDoc`]

The document being filled.  Kill sets it to NULL; the document is the caller's.

### [`CJSONParser::Init`]

Initialises the parser over a text, with JSON's white space and strings, to fill a document.  The four forms take the
text with a length or zero terminated, and the document itself or the markup whose document it is.  The text isn't
copied and must not hold a carriage return ([`CBaseParser`]).

- `szFileName`: the name the errors start with.
- `pcLogger`: where the errors go.
- `uiMaxDepth`: how many objects and arrays may be open at once; one more is an error.  The default is 256, or 32 on
  the W65C816 ([`PARSER_MAX_DEPTH`]).

### [`CJSONParser::Kill`]

Kills the text parser and frees the file's name ([`CBaseParser::Kill`]), and clears the document pointer.  The tree
stays, for the caller to read and kill.

### [`CJSONParser::Parse`]

Reads the whole document: skips a byte order mark if the text starts with one, then reads one value as the root, with
an empty name.  It doesn't check that the text ends after it.

- Returns: [`TRITRUE`]; [`TRIERROR`] for anything else, an empty text included.  After an error the document may hold
  part of a tree.

### [`CJSONParser::ParseElement`]

Reads one value with the white space before and after it, and puts the position back if there isn't one.

- `psElement`: the name the value goes under (a key, or empty), and the line and column to give a tag made for it.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no value is next; [`TRIERROR`].

### [`CJSONParser::ParseValue`]

Reads one value by trying each kind in turn: an object, an array, a literal, a string, a number.  The first that is
there is read.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if the text is none of them; [`TRIERROR`] as soon as one of them returns it.

### [`CJSONParser::ParseItems`]

Reads an object, `{` to `}`, or an array, `[` to `]`: makes a tag named by psElement under the current tag
([`CMarkupDoc::AppendTag`]), makes it the current tag, reads what is in it with commas between, and at the closing
bracket goes back to the tag it was in.  An object has members (ParseMember); an array has values, each with an
empty name.

- `bObject`: an object; false for an array.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if its opening bracket isn't next; [`TRIERROR`], with an error logged for a
  missing comma or closing bracket, which says the bracket that is its own.

### [`CJSONParser::ParseLiteral`]

Reads `true`, `false` or `null` as a whole word (`trueish` isn't one) and adds it to the current tag as a boolean or
null attribute named szElementName, or unnamed if the name is empty.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if none of the three is next; [`TRIERROR`] if the text has ended.

### [`CJSONParser::ParseString`]

Reads a string in double quotes and adds it to the current tag as a string attribute named szElementName, or unnamed
if the name is empty.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no string is next; [`TRIERROR`] if the text ends in it or it has an escape that
  [`GetEscapeCode`] doesn't know.

### [`CJSONParser::ParseNumber`]

Reads a decimal number with an optional sign and fraction and adds it to the current tag as a number attribute named
szElementName, or unnamed if the name is empty.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no number is next; [`TRIERROR`] if the text has ended or a decimal point has
  no digit after it.

### [`CJSONParser::ParseMember`]

Reads one member of an object: a key in double quotes, a `:` and a value, which is added to the current tag under the
key.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no key is next, which is how an object's end and a trailing comma are met;
  [`TRIERROR`], with an error logged for a missing `:` or value.

### [`CJSONParser::Require`]

Logs szError at the parser's place when eResult says something wasn't there.  ParseMember calls it for the colon and
the value a name must have after it.

- `eResult`: what parsing the thing returned.
- Returns: [`TRIERROR`] for [`TRIFALSE`]; any other eResult as it is.
