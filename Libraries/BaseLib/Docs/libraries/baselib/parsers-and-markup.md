# Parsers and Markup

BaseLib reads XML and YAML into one tree, the markup tree, with one parser for each over one text parser.  It reads JSON
into values of its own ([JSON](#json)).

## Text parser

[`CTextParser`] walks a text held in memory: skipping white space; parsing identifiers, strings, numbers and exact
text; keeping its line and column; and saving and restoring its position so a parser can try something and back out.
How white space, strings and identifiers are recognised is configurable ([`STextParserConfig`]), so each format
gives it its own (the XML and YAML white space files, [`YAMLWhitespace.h`] and its neighbours).

- The text must not contain `\r`: [`CTextParser`] logs an error for one and reads nothing.  [`CXMLFile`] and
  [`CYAMLFile`] turn each `\r\n` and `\r` into a `\n` before they parse.  A caller that gives a parser a text of its
  own does the same first ([`PassifyNewlines`]).
- [`CTextParser::SkipUTF8BOM`] skips a UTF-8 byte order mark only at the very start: nothing is skipped before it,
  it takes up no column, and text without one (empty text included) isn't an error.
- [`CTextParser::GetLineLocationMarkerString`] writes the line a parser stopped on with a marker under the column.

### What a parse returns

Every function that reads something returns one of three values ([`ETristate`]), and a parser is written as a
chain of them:

- [`TRITRUE`]: it was there, and the position is now after it.
- [`TRIFALSE`]: it wasn't there.  The position hasn't moved, so the caller tries the next thing the text may hold.
  The functions that read one character ([`CTextParser::GetExactCharacter`] and its like) leave it after the white
  space they skipped.
- [`TRIERROR`]: the text has ended, or what is there is wrong, such as an escape that isn't one or a decimal point
  with no digit after it.

A text that needs more than one step to know is tried and backed out of.  [`CTextParser::PushPosition`] puts the
position on a stack.  [`CTextParser::PopPosition`] goes back to it, and [`CTextParser::PassPosition`] forgets it
and stays where the parse got to.

A position is an [`STextPosition`]: a pointer into the text, with a line and a column counted from 0.  Code that
keeps one, as JavaParserLib does for each token, can show the place later with a [`CTextPositionPrinter`], which
writes the line and a `^` under the place.  It needs the text still to be there.

### What it reads

- One character, or one of a set ([`CTextParser::GetExactCharacter`], [`CTextParser::GetEnumeratedCharacter`]).
- An exact word or run of characters, or the longest of a list of them ([`CTextParser::GetExactIdentifier`],
  [`CTextParser::GetExactCharacterSequence`], [`CTextParser::GetLongestIdentifier`]): `width` isn't found by a
  search for the identifier `wid`.
- Any identifier, and a string in quotes with its escapes turned into the characters they stand for
  ([`CTextParser::GetIdentifier`], [`CTextParser::GetString`]).
- Numbers: integers, hexadecimal, floats with and without an exponent, and a decimal [`CNumber`]
  ([`CTextParser::GetInteger`], [`CTextParser::GetHexadecimal`], [`CTextParser::GetFloat`],
  [`CTextParser::GetNumber`]).
- Literals as a programming language writes them ([`CTextParser::GetIntegerLiteral`],
  [`CTextParser::GetFloatLiteral`], [`CTextParser::GetCharacterLiteral`], [`CTextParser::GetStringLiteral`]).
- Searches forward for a word, a run of characters or the end of the line, and back for the line's start
  ([`CTextParser::FindExactIdentifier`], [`CTextParser::FindEndOfLine`], [`CTextParser::FindStartOfLine`]).

[`CTextParser::GetIdentifier`] and [`CTextParser::GetString`] write into memory of the caller's, which tells them how
much there is; an identifier or a string that doesn't fit is an error.  For one of any length they are called twice:
first with [`NULL`] for the memory, which only measures, and then with memory of that length.  The XML and type
parsers do.

**Number literals.**  The caller of [`CTextParser::GetIntegerLiteral`] and [`CTextParser::GetFloatLiteral`] says what
its language allows with the flags of [`TextParserParameters.h`], and is told the base and the suffix that were found.
There is a flag for each thing and one for each usual set of them:

| Allowed | Written | Flags for a set |
|---|---|---|
| Prefixes | `0x`, `0b`, a leading `0` for octal | [`INTEGER_PREFIX_ALL`], [`FLOAT_PREFIX_ALL`] |
| An integer's suffixes | `U`, `L`, `LL`, and `U` with either | [`INTEGER_SUFFIX_CPP`], [`INTEGER_SUFFIX_JAVA`] |
| A float's suffixes | `F`, `D`, `L` | [`FLOAT_SUFFIX_CPP`], [`FLOAT_SUFFIX_JAVA`] |
| Exponents | `e` in decimal, `p` in hexadecimal | [`FLOAT_EXPONENT_ALL`] |
| Digit separators | `_`, `'` | none |

A float literal needs its decimal point and a digit before it: `1.` is one, and `1e5`, `1f` and `.5` return
[`TRIFALSE`].

A parser made without a config reads as C++ is written: `/* */` and `//` comments are white space, a string is in
double quotes with C's escapes, and an identifier is letters, digits and underscores
([`CPPWhitespace.h`], [`CPPString.h`], [`CPPIdentifier.h`]).  [`EscapeCodes.h`] has both directions of an escape:
[`GetEscapeCode`] gives the character that follows a backslash its value, and [`GetEscapeString`] writes a character
as it is spelt in a string, a new line as `\n`.

### Values by type

A [`CTypeParser`] reads a value of a named type from a text parser: every width of integer, floats, a boolean, a
string, and vectors of two, three or four numbers with the brackets and the separator the caller names, so
`(1.5, 2, -3)` is one call ([`CTypeParser::ParseFloat3`]).  [`CTypeParser::Parse`] takes the type as an
[`EPrimitiveType`], for code that reads a field it knows only by its type.  An integer too big for its type isn't
read: 300 for a [`uint8`] returns [`TRIFALSE`].  [`CTypeParser::ParseNumber`] and
[`CTypeParser::ParseDate`] aren't written: they return [`TRIERROR`] for every text.

## Markup tree

A [`CMarkup`] owns a tree's memory (a [`CDataMemoryAllocator`] of its own) and its documents.  A [`CMarkupDoc`] has a
root [`CMarkupTag`], the comments before the root (so a program that writes the file again can keep them), and the
references and substitutes an XML document's entities make ([`CMarkupReference`], [`CMarkupSubstitute`]).  A
[`CMarkupTag`] has a name, attributes by name, and its children in order: tags and text ([`CMarkupText`]).

[`CBaseParser`] is what the three parsers share: the text parser; the file's name for errors; the tag being filled;
and adding string, number ([`CNumber`]), boolean and null attributes to it.  [`CBaseParser::Error`] logs
`file(line,column): message` with the marked line; the line and column are counted from 0.

[`CMarkupTextParser`] reads a tag's text as a number or a boolean ([`CMarkupTextParser::ReadFloat`],
[`CMarkupTextParser::ReadInteger`], [`CMarkupTextParser::ReadBool`]) and finds a child tag by name, logging an
error that names the tag's place in the tree when it can't.  InputLib reads its device files with it.

## XML, JSON and YAML

| Format | Reads it | Into | A file | Writer |
|---|---|---|---|---|
| XML | [`CXMLParser`] (prolog, entities) | the markup tree | [`CXMLFile`] | [`CXMLWriter`] |
| JSON | [`CJSONDocument`] | its own values | none | [`CJSONWriter`] |
| YAML | [`CYAMLParser`] | the markup tree | [`CYAMLFile`] | none |

Each element, array or mapping inside another is another call of its parser, so each parser takes no text nested more
than 256 deep, which would overflow the stack if it went on far enough.  On the W65C816, whose stack is small, the
limit is 32.  Past it the parse fails: the XML and YAML parsers log an error ([`CBaseParser::BeginTag`]), and
[`CJSONDocument::GetError`] gives JSON's.  A program that needs more, or wants less, gives the XML or YAML parser's Init
its own limit.

The XML parser reads the prolog into a [`CXMLProlog`] (version, encoding, standalone).  [`CCharEncoding`] knows
four encodings by name, US-ASCII, UTF-8, UTF-16 and ISO-8859-1, and a prolog that names another fails the parse.

It keeps the entities a DOCTYPE declares as [`CXMLEntity`]s, and [`CXMLFile`] makes each a substitute in the
document when the parse is done.  An internal entity is its text.  An external one names another XML file, from the
directory of the file that declares it, which is read as a document of its own.  A name that leads out of the first
file's directory fails the read unless the program allows any folder, and a file that includes itself always does.
[`CMarkupDoc::FixReferences`] then joins each reference in the tree to its substitute.  A name is first looked for among
what its own file declares, so two files may use one name for different things, and then among every file's.

[`CXMLWriter`] escapes text and attribute values as it writes them, and indents each level.  `Init(false)` leaves the
XML declaration out, for an SVG put into an HTML page, and [`CXMLWriter::InlineText`] writes an element's only text on
its start tag's line, `<text x="4">Label</text>`: SVG keeps the blanks round a `<text>`'s text, which
[`CXMLWriter::Text`]'s own line would add.

The YAML parser makes this tree:

- A mapping is a tag: its scalar values are attributes named by their keys, its mappings and sequences child tags
  named by their keys.
- A sequence is a tag whose scalars are unnamed attributes and whose mappings and sequences are unnamed child tags.
- The root is a tag named "" (and an empty document has no root).  A document that is one scalar is an unnamed
  attribute of that tag.

[`CMarkup::Print`] shows a tag with no name and only attributes as `[...]`.

### Names, strings and white space

The XML parser gives [`CBaseParser`] four functions: one that skips white space, one that reads a string, one that looks
for an exact name and one that reads any name.  They return an [`ETristate`]
([What a parse returns](#what-a-parse-returns)), and the ones that read copy the text to the caller's buffer and give
its length.

| Reads | XML |
|---|---|
| White space | [`SkipXMLWhitespace`]: spaces, tabs and line feeds |
| A string | [`ParseXMLValueString`]: an attribute's value in single or double quotes, any `&amp;` in it left as it is |
| A given name | [`ParseXMLExactIdentifier`] |
| Any name | [`ParseXMLIdentifier`]: may have `:`, `_`, and after the first character `-`, `.` and digits, so `xlink:href` is one name |

The exact forms refuse a longer name: looking for `href`, `href2` isn't it, and the parser stays where it was.

YAML's parser reads its own strings and names.  [`SkipYAMLWhitespace`] skips spaces and tabs only
([`IsYAMLWhitespace`]), as a line's end and its indentation mean something there.

### JSON

[`CJSONDocument`] reads all of RFC 8259 and keeps the values itself.  The caller asks it for the root, an object's
members by name and an array's elements in order, and a number is given as it was written.  It reads the text on its
own, without [`CTextParser`], so a carriage return is only white space to it.  Text that is wrong gives false and a
message to ask for; nothing is logged.

[`CJSONWriter`] writes JSON onto the end of a string, a value at a time and all on one line.

A program that wants a markup tree from JSON can read it as YAML, of which JSON is nearly a part.  [`CYAMLParser`]
doesn't join the two `\u` escapes of a character past U+FFFF, keeps a number with an exponent as a string, and refuses
a name given twice in one object.

### YAML

[`CYAMLParser`] reads a subset of YAML 1.2, enough for the website's `mkdocs.yml` and files like it.  The HCP65 IDE
reads `mkdocs.yml`'s `extra.sources` with it, to find the folders the site's pages are in.

- Read: block mappings and sequences (nested, compact `- key: value` entries, a sequence at its key's indent); flow
  `[ ]` and `{ }` collections over several lines too; single and double quoted scalars with escapes; comments; and
  one document with an optional `---` and `...`.
- Typed by the core schema: null (`~`, `null`, empty), true and false, numbers, else strings.  A number is decimal
  digits with an optional sign and fraction; hexadecimal, octal, exponents, `.inf` and `.nan` stay strings.  Quoted
  scalars are strings.  A tagged scalar (`!!python/name:x.y`) is kept as text: the tag, then a space and the value.
- Refused with an error naming the line: anchors and aliases; block scalars (`|` and `>`); complex keys (`?`); plain
  or quoted values continuing on the next line; tags on collections and keys; directives (`%`); a second document;
  tabs as indentation; and duplicate keys and empty keys.

Its tests are [`Tests/TestBaseLib/TestBaseLib/TestYAMLParser.cpp`], with the website's `mkdocs.yml` (and
`extra.sources`) and a CRLF file in `Input/YAML`.

## Not done

- The XML prolog's encoding is read and kept, and nothing reads it back: [`CXMLProlog`] has no function that
  returns it, and the document's bytes are parsed as they are whichever of the four it names.
- No YAML writer, and nothing writes a markup tree as XML: [`CXMLWriter`] writes what its caller gives it a
  call at a time.
- [`CTypeParser`] reads no [`CNumber`] and no date.
- YAML anchors, aliases, block scalars, multi-line values and several documents aren't read.
