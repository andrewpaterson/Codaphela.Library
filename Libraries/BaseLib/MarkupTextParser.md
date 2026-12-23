## [`CMarkupTextParser`]

Reads a tag's text as a number or a boolean, logging where it failed.  It is a set of static functions for code that
reads a settings file from a markup tree: get a child tag that must be there, read `<Rate>0.5</Rate>` as a float, and
if either fails log an error that says which tag and which line.  InputLib's device reader is written with it.
Nothing is made of the class.

The numbers are read by a [`CTextParser`] over the tag's text ([`CMarkupTag::GetText`]), not by a [`CTypeParser`]; a
comment in the header asked why, and the code doesn't answer.  A read takes the number at the start of the text and
doesn't look at what follows it, so `12 apples` reads as 12.

An error is logged through the global logger ([`gcLogger`]) as `XML Line 12, Devices.Device.Rate Tag body could not be
parsed as a float.`: the line the tag was read from, counted from 1, the names of the tags from the root down to it,
and the message.  The message says XML whatever the tree was parsed from.

### [`CMarkupTextParser::GetTag`]

Returns the first child tag of pcParentTag named szTagName ([`CMarkupTag::GetTag`]), logging that it wasn't found if
it isn't there.  Nothing calls it.

- `bLogErrors`: false to log nothing.
- Returns: the tag, or NULL.

### [`CMarkupTextParser::ReadFloat`]

Reads the text of pcFloatTag as a decimal number ([`CTextParser::GetFloat`], so with no exponent) and writes it to
pfFloat narrowed to a float.

- `bLogErrors`: false to log nothing.
- Returns: true; false, with pfFloat untouched and an error logged, if the text doesn't start with a number.

### [`CMarkupTextParser::ReadInteger`]

Reads the text of pcIntTag as a decimal whole number ([`CTextParser::GetInteger`]) into piInt.  A number with a
decimal point after it isn't read.

- `bLogErrors`: false to log nothing.
- Returns: true; false, with an error logged, if the text doesn't start with a whole number.  piInt is written to in
  that case too.

### [`CMarkupTextParser::ReadBool`]

Reads the text of pcIntTag as a boolean: `true` or `false` in any case, after any white space.

On each path that returns false it doesn't kill its text parser, so what that allocated is lost.  This is a bug, read
from the code.

- `bLogErrors`: false to log nothing.
- Returns: true with the value in pbBool; false, with an error logged, for any other text or none.

### [`CMarkupTextParser::LogError`]

Logs szError as an error, with the line and the path of pcTag before it.

### [`CMarkupTextParser::LogErrorTagNotFound`]

Logs that pcParentTag has no child tag named szExpectedTag, with the line and path of pcParentTag before it.

### [`CMarkupTextParser::LogErrorTagWasEmpty`]

Logs that pcTag holds no text, with its line and path before it.  Nothing calls it: a caller that finds a tag's text
empty can.

### [`CMarkupTextParser::TagToError`]

Writes to psz where a tag is, for the start of an error: `XML Line n, ` and the names of the tags from the root down
to pcParentTag with full stops between them.  n is the tag's line counted from 1.  It writes nothing for a NULL tag.

The path is found by walking up the parents, so for a tag in an included file it starts at that file's root.
