## [`CXMLParser`]

Reads an XML document into a markup tree, and its prolog and entities.  It is given a text in memory and a
[`CMarkupDoc`] (or the [`CMarkup`] that has one) and fills the document: Init, Parse, Kill.  [`CXMLFile`] does that
for a file, and also does the two things this class leaves undone: it reads the files the entities name, and joins the
tree's `&name;` references to them.  A caller that parses a text itself gets a tree whose entity references are still
[`CMarkupNamedRef`]s.

What it reads, in the order Parse reads it:

- A byte order mark, skipped.
- The prolog, `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>`, if there is one.  The version must be 1.0.
  The encoding and standalone are optional and in that order; the encoding must be one [`CCharEncoding`] knows.  They
  are kept in mcProlog and nothing reads them back: the text is parsed byte for byte whatever encoding it names.
- Comments before the root element, which are kept in the document ([`CMarkupDoc::GetComment`]).
- A DOCTYPE with its entities, `<!DOCTYPE name [ <!ENTITY a "text"> <!ENTITY b SYSTEM "file.xml"> ]>`.  Each entity is
  kept in macEntities for [`CXMLFile`]; nothing else of the DOCTYPE is kept.
- The root element.  An element becomes a [`CMarkupTag`], its attributes string attributes of the tag, its text
  [`CMarkupText`]s, its child elements child tags and each `&name;` a [`CMarkupNamedRef`].  A tag has the line and
  column of its name.

In text and in attribute values the five entities XML defines (`&amp;`, `&lt;`, `&gt;`, `&apos;`, `&quot;`) are turned
into their characters.  Text that is only white space is dropped; other text is kept whole, with the white space round
it.  Comments inside the root element are dropped.

Names are letters, `_` and `:`, then also digits, `-` and `.`; the letters include Latin-1's accented ones as single
bytes.  White space is the space, the tab and the line feed.

It reads a subset.  What isn't read fails the parse unless said otherwise (tested, but for the last two, which are
read from the code):

- CDATA sections.
- Numeric character references in text (`&#65;`).  In attribute values they are decoded, for codes 1 to 255.
- White space round an attribute's `=`.  Before it, the parse fails; after it, see the bug below.
- A version other than 1.0, and white space round the version's `=`.
- A second attribute of the same name in one element.
- Anything after the root element isn't looked at: Parse returns [`TRITRUE`] with the rest unread.
- Processing instructions other than the prolog, and a DOCTYPE with a PUBLIC identifier.
- Parameter entities and the other declarations of a DOCTYPE.

Errors.  Most failures return [`TRIERROR`] with nothing logged: an end tag that doesn't match, an attribute twice, an
unknown encoding.  The few that are logged are warnings, not errors, written by FailAlways with the place
([`CTextParser::PrintPosition`]): a prolog whose version is malformed or not 1.0, and an attribute with no `=` or no
quoted value.  The class doesn't use [`CBaseParser::Error`].

Faults:

- This is a bug: white space between an attribute's `=` and its opening quote puts the quote into the value.  `<a b=
  "v"/>` gives b the value `"v` (tested).
- **Security: nesting has no limit.**  Each element inside another is another call, so a text nested deeply enough
  overflows the stack and ends the program: 1,000 elements in elements were read and 100,000 crashed.
- This is a bug: every `&` in text leaves a saved position on the text parser's stack, entity or reference
  (ParseText).  They are freed by Kill (tested).
- A tag that follows a comment on the same line has a column three too big for each comment before it (tested), from
  [`CTextParser::FindExactCharacterSequence`]'s fault.
- The `;` that ends an entity or a reference is optional: `&ampy` reads as `&y` (tested).
- An entity declaration that fails part way leaves its strings unfreed, and leaves a saved position (ParseEntity,
  ParseExternalEntity; read from the code).

### [`CXMLParser::mcProlog`]

What the prolog said: the version, the encoding and standalone.  The prolog functions set it.  It is protected and has
no function that returns it, so nothing outside reads it; it is a record only.

### [`CXMLParser::miDepth`]

How many elements are open at the place being read.  ParseElement counts it up and down and nothing reads it.

### [`CXMLParser::macEntities`]

The entities the DOCTYPE declared, in order, each a [`CXMLEntity`] with its name, its value and whether it is internal
or external.  [`CXMLFile`] reads them after the parse and makes the document's substitutes from them.  Kill kills
them.

### [`CXMLParser::mpcDoc`]

The document being filled.  Kill sets it to NULL; the document is the caller's.

### [`CXMLParser::Init`]

Initialises the parser over a text, with XML's white space, quoted values and names, to fill a document, with an empty
prolog and no entities.  The four forms take the text with a length or zero terminated, and the document itself or the
markup whose document it is.  The text isn't copied and must not hold a carriage return ([`CBaseParser`]).

- `szFileName`: a name for the text; this class's own messages don't print it.
- `pcLogger`: where the warnings go.

### [`CXMLParser::Kill`]

Kills the text parser and frees the file's name ([`CBaseParser::Kill`]), kills the entities and the prolog, and clears
the document pointer.  The tree stays, for the caller to read and kill.  The entities go, so [`CXMLFile`] makes its
substitutes before it kills the parser.

### [`CXMLParser::Parse`]

Reads the whole document: the byte order mark, the prolog, comments, the DOCTYPE, comments, and the root element.
Only the root element is required.

- Returns: [`TRITRUE`]; [`TRIERROR`] for anything else, an empty text and a text with no root element included.  After
  an error the document may hold part of a tree.

### [`CXMLParser::ParseProlog`]

Reads `<?xml`, the version, the encoding, standalone and `?>`, and puts the position back if any of them fails.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if the text doesn't start with `<?xml`; [`TRIERROR`] if the prolog is wrong or
  the text has ended.

### [`CXMLParser::ParseStandalone`]

Reads `standalone="yes"` or `"no"`, in any case, and sets it in the prolog; with no `standalone` next it sets yes.

- Returns: [`TRITRUE`]; [`TRIERROR`] for any other value.

### [`CXMLParser::ParseVersion`]

Reads `version="1.0"`, in single or double quotes, and sets the number in the prolog.  The version is read as a float,
so `1.00` passes.  Each part that is missing logs a warning that says what was expected, and a version that isn't 1.0
logs `Expected XML version equal to 1.0`.

- Returns: [`TRITRUE`]; [`TRIERROR`] for a part missing or a version other than 1.0.

### [`CXMLParser::ParseEncoding`]

Reads `encoding="name"` and sets the encoding in the prolog ([`CCharEncoding::ParseEncoding`] turns the name into an
[`ECharEncoding`]); with no `encoding` next it sets UTF-8.

- Returns: [`TRITRUE`]; [`TRIERROR`] for a name that isn't known, with nothing logged.

### [`CXMLParser::ParseElement`]

Reads one element: its start tag, and unless that was an empty tag (`<a/>`) its content and its end tag.  The position
is put back if any part fails.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no start tag is next; [`TRIERROR`] if the element is wrong: its content, a
  missing end tag, or an end tag of another name.

### [`CXMLParser::ParseStartTagOrEmptyTag`]

Reads `<name`, the attributes and `>` or `/>`.  It makes the tag as a child of the current tag
([`CMarkupDoc::AppendTag`], the root if there is none) with the line and column of its name, makes it the current tag
for the attributes, and for an empty tag goes back to the parent at the end.  White space is allowed before the `>`
and the `/>`, not between the `/` and the `>`.

- `pbStart`: is set to true for a start tag, which has content and an end tag to come, and false for an empty tag.
- `pszIdentifier`: the element's name is appended to it, for the end tag to be matched with.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no `<` and name are next; [`TRIERROR`] for a bad attribute or a missing `>`.
  A tag made before the error stays in the tree.

### [`CXMLParser::ParseEndTag`]

Reads `</name>` and checks that the name is szIdentifier, the name of the element being ended, then goes back to the
parent tag.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no `</` is next; [`TRIERROR`] for another name or a missing `>`, with nothing
  logged.

### [`CXMLParser::ParseContent`]

Reads what is inside an element until none of the four kinds is next: a comment (dropped), a child element, text, a
reference to an entity.  It stops at the end tag, which its caller reads.

- Returns: [`TRITRUE`], with no content too; [`TRIERROR`] as soon as one of them returns it.

### [`CXMLParser::ParseText`]

Two functions.  ParseText() reads a run of text and adds it to the current tag as a [`CMarkupText`], unless it is only
white space; the text node's line and column are those of the text's end.  ParseText(pszText) does the reading: it
appends characters to pszText up to a `<`, a `>` or an `&` that isn't one of the five entities, turning those five
into their characters.

This is a bug in ParseText(pszText): it saves the position at each `&` and takes it off the stack only on an error, so
each entity, and each `&` that turned out to start a reference, leaves a saved position.

- Returns: [`TRITRUE`] if at least one character was read; [`TRIFALSE`] if none; [`TRIERROR`] if the text ends in an
  entity.

### [`CXMLParser::ParseAttribute`]

Reads `name="value"` and adds it to the current tag as a string attribute.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no name is next, which ends the attributes; [`TRIERROR`] for a missing `=` or
  value, or a name the tag has already.

### [`CXMLParser::ParseNamedReference`]

Reads `&name;` and adds a [`CMarkupNamedRef`] of that name to the current tag, for [`CMarkupDoc::FixReferences`] to
join later.  The `;` isn't required.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no `&` is next; [`TRIERROR`] for an `&` with no name after it, which is how
  `&#65;` in text fails.

### [`CXMLParser::ParseIdentifier`]

Reads a name and appends it to pszIdentifier.  It measures the name first, makes room, goes back and reads it into the
room ([`CTextParser::GetIdentifier`]).  White space before the name is skipped.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no name is next; [`TRIERROR`] if the text has ended.

### [`CXMLParser::ParseValue`]

Reads `=` and a value in single or double quotes, and appends the value to pszValue with its entities decoded
(AppendDecodedValue).  The `=` must come straight after the name.

This is a bug: the start of the value is taken as the character after the `=`, before the white space the string's
read then skips.  With white space there, the value starts one character into that white space and so holds the
opening quote and what was before it.

- Returns: [`TRITRUE`]; [`TRIERROR`], with a warning logged, for a missing `=` or quote, and for a text that ends in
  the value.

### [`CXMLParser::AppendDecodedValue`]

Appends the characters from szStart up to szEnd to pszValue, with entities turned into characters: the five named
ones, and `&#N;` and `&#xN;` for a code from 1 to 255, appended as one byte.  Anything else that looks like an entity,
a code of 256 or more among them, is appended as written; an `&` with no `;` after it is kept as an `&`.

### [`CXMLParser::ParseTextReplacement`]

Reads the name of one of the five entities after an `&`, in any case, and an optional `;`, and appends the entity's
character to pszText.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if the name is none of the five; [`TRIERROR`] if the text has ended.

### [`CXMLParser::ParseComment`]

Reads a comment, `<!--` to the first `-->`.

- `bKeep`: add the comment's text, without its `<!--` and `-->`, to the document's comments.
- Returns: [`TRITRUE`]; [`TRIFALSE`] if no comment is next; [`TRIERROR`] for one that isn't closed.

### [`CXMLParser::ParseComments`]

Reads comments until none is next.

- `bKeep`: keep each in the document, as ParseComment.
- Returns: [`TRITRUE`], with no comments too; [`TRIERROR`] for one that isn't closed.

### [`CXMLParser::ParseDocType`]

Reads a DOCTYPE: `<!DOCTYPE`, the root's name, an optional `SYSTEM` and a quoted string, an optional `[` with entity
declarations and `]`, and `>`.  Only the entities are kept; the name isn't compared with the root element's.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no `<!DOCTYPE` is next; [`TRIERROR`] if it is wrong.

### [`CXMLParser::ParseEntity`]

Reads one `<!ENTITY name "value">` or `<!ENTITY name SYSTEM "file">` and adds it to the entities (ParseInternalEntity,
ParseExternalEntity).  The value is taken as written between its quotes.

It doesn't look at what ParseExternalEntity returns.  On its failure paths after the name it leaves a string unfreed,
and for a missing value a saved position; read from the code.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if no `<!ENTITY` is next; [`TRIERROR`] for a missing name, value or `>`.

### [`CXMLParser::ParseEntities`]

Reads entity declarations until none is next.

- Returns: [`TRITRUE`], with none too; [`TRIERROR`] if one is wrong.

### [`CXMLParser::ParseExternalEntity`]

Adds an external entity named szName to the entities.  A value that starts with `file:` is an XET_ExternalFile and the
rest of it is the file's name; any other value is an XET_External with the whole value as the name.  [`CXMLFile`]
reads the two the same way.

For an empty value it returns [`TRIERROR`] without adding the entity and without killing the text parser it made; read
from the code.

- Returns: [`TRITRUE`]; [`TRIERROR`] for an empty value.

### [`CXMLParser::ParseInternalEntity`]

Adds an internal entity named szName, with szContent as its text, to the entities.

- Returns: [`TRITRUE`] always.

### [`CXMLParser::IsAllowedTextChar`]

Whether uiChar can be read as text as it is: anything but `&`, `<` and `>`.

### [`CXMLParser::FailOnErrorReturnOnFalse`]

Logs a warning, `Expected [...].  Got parser error [...]` with the place, if eResult is [`TRIERROR`], and returns
eResult.  Nothing calls it.

### [`CXMLParser::FailAlways`]

Logs a warning that szExpected was expected, with the text parser's error if eResult is [`TRIERROR`] and the place in
the text under it.

- Returns: [`TRIERROR`] always, for the caller to return.
