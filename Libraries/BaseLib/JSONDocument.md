## [`CJSONDocument`]

Reads one JSON text (RFC 8259) and keeps its values for the caller to ask for.  They are the root, an object's
members by name and an array's elements in order.  Init, Parse, read the values, Kill; one document can Parse again and
again, and each Parse takes the place of the last.  The HCP65 IDE reads Claude Code's output and its index server's
messages with it.  [`CJSONWriter`] writes JSON.

It doesn't make a markup tree, as [`CXMLParser`] and [`CYAMLParser`] do, and isn't a [`CBaseParser`].  A [`CYAMLParser`]
reads most JSON into one, as JSON is nearly all YAML.

A value is given as its index in the document, a [`size`], with [`JSON_NONE`] for a value that isn't there.  Every
function that takes an index takes [`JSON_NONE`] too and answers as for nothing, so a caller can ask for a member of a
member without testing each step:

```cpp
cDocument.Init();
if (cDocument.Parse(szText))
{
	uiUsage = cDocument.GetMember(cDocument.GetRoot(), "usage");
	szTokens = cDocument.GetString(uiUsage, "output_tokens");  //NULL if either is missing.
}
cDocument.Kill();
```

What a value is, an [`EJSONType`]: [`JT_Null`], [`JT_False`], [`JT_True`], [`JT_Number`], [`JT_String`], [`JT_Array`] or
[`JT_Object`].  `true` and `false` are a type each.

What it reads:

- The whole of the text must be one value, of any kind, with only white space round it.  A UTF-8 byte order mark before
  it is skipped.
- A string is unescaped into UTF-8.  The two `\u` escapes of a surrogate pair are one character, and a surrogate without
  its pair is U+FFFD.  The string's own bytes are kept as they are, and aren't checked to be UTF-8.
- A number is kept as it was written, `-0.075e-2`, for the caller to convert.  A leading zero, a point with no digit on
  each side and an exponent with no digits are refused.
- The same name twice in an object is kept twice, and GetMember finds the first.
- Comments, a comma after the last member or element, and names without quotes aren't JSON, and are refused.

A name or a string is given as a C string, so one that has a `\u0000` in it seems to end there.

An object or an array inside another is another call of the parser, so a text nested more than [`PARSER_MAX_DEPTH`] deep
(256, or 32 on the W65C816) is refused: enough levels would overflow the stack.

Finding a member or an element walks the object or array from its first.  A caller that wants them all uses GetFirst and
GetNext.

### [`CJSONDocument::masNodes`]

The values, in the order the text has them, so the root is the first and an object comes before its members.

### [`CJSONDocument::mszText`]

Every name, string and number of the document one after another, each ended with a zero.

### [`CJSONDocument::mszError`]

Why the last Parse failed, empty if it didn't.

### [`CJSONDocument::mszPos`]

The next character to read, while Parse runs; NULL otherwise.  The text isn't copied.

### [`CJSONDocument::mszEnd`]

The end of the text, while Parse runs; NULL otherwise.  Nothing at it or past it is read, so the text needs no zero
after it.

### [`CJSONDocument::muiDepth`]

How many objects and arrays are open at the place being read.

### [`CJSONDocument::Init`]

Makes a document with no values.

### [`CJSONDocument::Kill`]

Frees the values and the texts.  What GetName, GetText, GetString and GetError gave goes with them.

### [`CJSONDocument::Parse`]

Reads a text as the document's values, in place of those it had.  Parse(szText) reads up to the text's zero, and
Parse(szText, uiLength) that many bytes.  The text isn't needed afterwards.

- Returns: true; false, with no values and GetError saying why, if the text isn't JSON or there is no memory for what it
  holds.

### [`CJSONDocument::Clear`]

Removes the values, the texts and the error.  Parse calls it first.

### [`CJSONDocument::GetRoot`]

- Returns: the value the text is; [`JSON_NONE`] if none has been read.

### [`CJSONDocument::GetType`]

- Returns: what the value is; [`JT_Null`] for [`JSON_NONE`] too, so a member that is `null` and one that isn't there are
  told apart by GetMember.

### [`CJSONDocument::GetName`]

- Returns: an object's member's name; NULL for an array's element, the root and [`JSON_NONE`].

### [`CJSONDocument::GetText`]

- Returns: a string's text unescaped, or a number as it was written; NULL for any other value and [`JSON_NONE`].

### [`CJSONDocument::GetFirst`]

- Returns: an object's first member or an array's first element; [`JSON_NONE`] if it is empty or neither.

### [`CJSONDocument::GetNext`]

- Returns: the member or element after this one; [`JSON_NONE`] after the last.

### [`CJSONDocument::NumChildren`]

- Returns: how many members an object or elements an array has, which it counts each time; 0 for any other value.

### [`CJSONDocument::GetMember`]

Finds a member of an object by its name, which must match exactly.

- Returns: the first of that name; [`JSON_NONE`] if there is none, or uiObject isn't an object.

### [`CJSONDocument::GetElement`]

Finds an element of an array by its place in it, from 0.

- Returns: the element; [`JSON_NONE`] past the last, or if uiArray isn't an array.

### [`CJSONDocument::GetString`]

GetText of the member named szName, so a number's text is given too.

- Returns: the text; NULL if there is no such member or it is neither a string nor a number.

### [`CJSONDocument::GetBool`]

- Returns: true or false as the member named szName is; bDefault if there is no such member or it is anything else.

### [`CJSONDocument::GetError`]

- Returns: why the last Parse failed, such as `Expected ',' or '}'`, without its place in the text; an empty string if
  it didn't fail.

### [`CJSONDocument::AddNode`]

Adds a value to the end of masNodes, and to the end of uiParent's children.

- `uiParent`: the object or array it is in; [`JSON_NONE`] for the root.
- `uiName`: where its name is in mszText; [`JSON_NONE`] for none.
- Returns: its index; [`JSON_NONE`], with the error set, if there is no memory for it.

### [`CJSONDocument::AppendText`]

Adds uiLength bytes to the end of mszText.  A name or a text is added in pieces, the last of them its zero.

- Returns: true; false, with the error set, if there is no memory for them.

### [`CJSONDocument::ParseValue`]

Reads the value at mszPos as uiParent's next child.  The character it starts with says what it is.

- `uiName`: where its name is in mszText; [`JSON_NONE`] for none.
- Returns: true; false with the error set, as the other functions that read do.

### [`CJSONDocument::ParseObject`]

Reads an object's members and its `}`, once ParseValue has passed its `{` and added it as uiNode.

### [`CJSONDocument::ParseArray`]

Reads an array's elements and its `]`, once ParseValue has passed its `[` and added it as uiNode.

### [`CJSONDocument::ParseSeparator`]

Reads what follows a member or an element, with the white space before it.

- `cEnd`: the bracket that ends the object or array.
- `szError`: the error if neither it nor a comma is next.
- Returns: [`TRITRUE`] past cEnd; [`TRIFALSE`] past a comma, when another must follow; [`TRIERROR`].

### [`CJSONDocument::ParseString`]

Reads a string from its opening quote to its closing one onto the end of mszText, with its zero.  A control character
in it, a line end among them, is an error.

- `puiText`: is set to where it starts in mszText.

### [`CJSONDocument::ParseEscape`]

Reads an escape, after its `\`, onto the end of mszText: `\"`, `\\`, `\/`, `\b`, `\f`, `\n`, `\r`, `\t` or `\u`.

### [`CJSONDocument::ParseUnicodeEscape`]

Reads the digits after a `\u`, and the second escape of a surrogate pair, onto the end of mszText as UTF-8.

### [`CJSONDocument::ParseHex`]

Reads four hexadecimal digits, in either case, into puiValue.

### [`CJSONDocument::ParseNumber`]

Reads a number as uiParent's next child.  It is what ParseValue tries when the character starts no other value, so its
error for text that isn't a number is `Expected a value`.

### [`CJSONDocument::ParseLiteral`]

Reads szLiteral, `true`, `false` or `null`, as uiParent's next child, a value of type eType.

### [`CJSONDocument::SkipWhitespace`]

Moves past JSON's white space: spaces, tabs, line feeds and carriage returns.

### [`CJSONDocument::Error`]

Sets the error, unless there is one already: the first is the one that says what is wrong.

- Returns: false always, so that a function writes `return Error("...")`.

## [`SJSONNode`]

One value of a [`CJSONDocument`]: what it is, and where its parts are.  They are its name, its text and its children,
each [`JSON_NONE`] if it has none.  A caller doesn't see one: it asks the document by the value's index.

### [`SJSONNode::eType`]

What the value is.

### [`SJSONNode::uiName`]

Where its name starts in the document's text, for an object's member.

### [`SJSONNode::uiText`]

Where its text starts in the document's text, for a string, unescaped, or a number, as it was written.

### [`SJSONNode::uiFirst`]

An object's or array's first child: its index in the document's values.

### [`SJSONNode::uiLast`]

An object's or array's last child, so that another can be added without walking them.

### [`SJSONNode::uiNext`]

The child after this one of the same object or array.
