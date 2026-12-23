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
- The root object or array is a tag named "".
- A string is a string attribute, a number a [`CNumber`] attribute (so no digits are lost), `true` and `false` boolean
  attributes and `null` a null attribute ([`CMarkupTag::GetAttribute(size, uint*, char**)`] gives each with its type).
- Each tag has the line and column it was read from: for a member, those of its key's opening quote.

It reads less, and more, than JSON:

- A number has no exponent: `1e3` fails the parse.  It is read with [`CTextParser::GetNumber`].
- A string is read as C++ reads one ([`ParseJSONString`] calls [`ParseCPPString`]): `\n`, `\t`, `\"` and `\\` work,
  but `\u0041` and `\/` fail the parse.
- White space is JSON's.  Comments aren't read.
- A comma after the last member or element is accepted: `{"a":1,}`.
- The same key twice in an object is kept twice; reading by name finds the first.
- Text after the root value isn't looked at.

Faults, tested:

- This is a bug: a document whose root is a string, a number or a literal, which JSON allows, crashes.  There is no
  tag to add the value to, and [`CBaseParser::AddNumberAttribute`] and the others use the NULL current tag.
- **Security: nesting has no limit.**  Each `[` or `{` is another call, so a text nested deeply enough overflows the
  stack and ends the program: 1,000 arrays in arrays were read and 100,000 crashed.
- A parse leaves saved positions on the text parser's stack, one for every number read and one for a trailing comma
  ([`CBaseParser::GetString`], which is asked for a string before a number is tried).  They are freed by Kill.

Errors.  Text that is wrong in a way the parser names is logged through [`CBaseParser::Error`] with its line:
`Expected '}'`, `Expected ']'`, `Expected ','`, `Expected ':'` and `Expected Element`.  A text that ends early, a bad
escape and a bad number return [`TRIERROR`] with nothing logged.

### [`CJSONParser::miDepth`]

Init sets it to 0 and nothing else uses it.

### [`CJSONParser::mpcDoc`]

The document being filled.  Kill sets it to NULL; the document is the caller's.

### [`CJSONParser::Init`]

Initialises the parser over a text, with JSON's white space and strings, to fill a document.  The four forms take the
text with a length or zero terminated, and the document itself or the markup whose document it is.  The text isn't
copied and must not hold a carriage return ([`CBaseParser`]).

- `szFileName`: the name the errors start with.
- `pcLogger`: where the errors go.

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

### [`CJSONParser::ParseObject`]

Reads an object, `{` to `}`: makes a tag named by psElement under the current tag ([`CMarkupDoc::AppendTag`]), makes
it the current tag, reads members with commas between them (ParseMember), and at the `}` goes back to the tag it was
in.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no `{` is next; [`TRIERROR`], with an error logged for a missing comma or `}`.

### [`CJSONParser::ParseArray`]

Reads an array, `[` to `]`: makes a tag named by psElement under the current tag, makes it the current tag, reads
values with commas between them, each with an empty name, and at the `]` goes back to the tag it was in.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no `[` is next; [`TRIERROR`], with an error logged for a missing comma or `]`.

### [`CJSONParser::ParseLiteral`]

Reads `true`, `false` or `null` as a whole word (`trueish` isn't one) and adds it to the current tag as a boolean or
null attribute named szElementName, or unnamed if the name is empty.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if none of the three is next; [`TRIERROR`] if the text has ended.

### [`CJSONParser::ParseString`]

Reads a string in double quotes and adds it to the current tag as a string attribute named szElementName, or unnamed
if the name is empty.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no string is next; [`TRIERROR`] if the text ends in it or it has an escape C++
  hasn't.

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
