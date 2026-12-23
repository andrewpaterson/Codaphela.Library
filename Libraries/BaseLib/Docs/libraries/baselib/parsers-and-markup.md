# Parsers and Markup

BaseLib reads XML, JSON and YAML into one tree, the markup tree, with one parser for each over one text parser.  A
program that reads a configuration doesn't care which of the three it was written in: the JSON and YAML parsers make
the same shape of tree, and code reads it the same way.

## Text parser

[`CTextParser`] walks a text held in memory: skipping white space; parsing identifiers, strings, numbers and exact
text; keeping its line and column; and saving and restoring its position so a parser can try something and back out.
How white space, strings and identifiers are recognised is configurable ([`STextParserConfig`]), so each format
gives it its own (the XML, JSON and YAML white space files, [`YAMLWhitespace.h`] and its neighbours).

- The text must not contain `\r`: [`CTextParser`] logs an error for one.  A file reader passes its newlines first
  (the YAML file turns `\r\n` and `\r` into `\n` before it parses).
- [`CTextParser::SkipUTF8BOM`] skips a UTF-8 byte order mark only at the very start: nothing is skipped before it,
  it takes up no column, and text without one (empty text included) isn't an error.
- [`CTextParser::GetLineLocationMarkerString`] writes the line a parser stopped on with a marker under the column.

### What a parse returns

Every function that reads something returns one of three values ([`ETristate`]), and a parser is written as a
chain of them:

- [`TRITRUE`]: it was there, and the position is now after it.
- [`TRIFALSE`]: it wasn't there.  The position hasn't moved, but for white space skipped on the way, so the caller
  tries the next thing the text may hold.
- [`TRIERROR`]: the text has ended.  A parser built on this one returns it too for text that is wrong.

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
- Numbers: integers, hexadecimal and octal, floats with and without an exponent, and a decimal [`CNumber`]
  ([`CTextParser::GetInteger`], [`CTextParser::GetHexadecimal`], [`CTextParser::GetFloat`],
  [`CTextParser::GetNumber`]).
- Literals as a programming language writes them ([`CTextParser::GetIntegerLiteral`],
  [`CTextParser::GetFloatLiteral`], [`CTextParser::GetCharacterLiteral`], [`CTextParser::GetStringLiteral`]).  The
  caller says which prefixes (`0x`, `0b`, a leading `0`), suffixes (`U`, `L`, `F`) and digit separators (`_`, `'`)
  its language allows, with the flags of [`TextParserParameters.h`], and is told the base and the suffix it
  found.  There is a flag for each and one for a set of them: every prefix ([`INTEGER_PREFIX_ALL`],
  [`FLOAT_PREFIX_ALL`]), C++'s suffixes ([`INTEGER_SUFFIX_CPP`], [`FLOAT_SUFFIX_CPP`]) and Java's
  ([`INTEGER_SUFFIX_JAVA`], [`FLOAT_SUFFIX_JAVA`]).  The Java parser reads its numbers with these.
- Searches forward for a word or a run of characters, and for the start or end of the line
  ([`CTextParser::FindExactIdentifier`], [`CTextParser::FindEndOfLine`]).

[`CTextParser::GetIdentifier`] and [`CTextParser::GetString`] write into memory of the caller's and aren't told how
much there is.  They are called twice: first with [`NULL`] for the memory, which only measures, and then with
memory of that length.  The XML, JSON and type parsers do.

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
read: 300 for a [`uint8`] returns [`TRIFALSE`].  A [`CNumber`] has a function and it isn't written
([`CTypeParser::ParseNumber`] returns an error for every text).

## Markup tree

A [`CMarkup`] owns a tree's memory (a [`CDataMemoryAllocator`] of its own) and its documents.  A [`CMarkupDoc`] has
a root [`CMarkupTag`], the comments before the root (so a file written again keeps them), and the references and
substitutes an XML document's entities make ([`CMarkupReference`], [`CMarkupSubstitute`]).  A [`CMarkupTag`] has a
name, attributes by name, and its children in order: tags and text ([`CMarkupText`]).

[`CBaseParser`] is what the three parsers share: the text parser; the file's name for errors; the tag being filled;
and adding string, number ([`CNumber`]), boolean and null attributes to it.  [`CBaseParser::Error`] logs
`file(line,column): message` with the marked line; the line and column are counted from 0.

[`CMarkupTextParser`] reads a tag's text as a number or a boolean ([`CMarkupTextParser::ReadFloat`],
[`CMarkupTextParser::ReadInteger`], [`CMarkupTextParser::ReadBool`]) and finds a child tag by name, logging an
error that names the tag's place in the tree when it can't.  InputLib reads its device files with it.

A string a parser keeps with the place it started, for an error found later, is an [`SBaseParserString`].

## XML, JSON and YAML

| Format | Parser | File | Writer |
|---|---|---|---|
| XML | [`CXMLParser`] (prolog, entities) | [`CXMLFile`] | [`CXMLWriter`] |
| JSON | [`CJSONParser`] | none | none |
| YAML | [`CYAMLParser`] | [`CYAMLFile`] | none |

Each element, array or mapping inside another is another call of its parser, so each parser takes no text nested more
than 256 deep, which would overflow the stack if it went on far enough.  A program that needs more, or wants less,
gives the parser's Init its own limit.  On the W65C816, whose stack is small, the limit is 64.  Past it the parse
fails and an error is logged ([`CBaseParser::BeginTag`]).

The XML parser reads the prolog into a [`CXMLProlog`] (version, encoding, standalone).  [`CCharEncoding`] knows
four encodings by name, US-ASCII, UTF-8, UTF-16 and ISO-8859-1, and a prolog that names another fails the parse.

It keeps the entities a DOCTYPE declares as [`CXMLEntity`]s, and [`CXMLFile`] makes each a substitute in the
document when the parse is done.  An internal entity is its text.  An external one names another XML file in the
same directory, which is read as a document of its own.  [`CMarkupDoc::FixReferences`] then joins each reference
in the tree to its substitute.

[`CXMLWriter`] escapes text and attribute values as it writes them, and indents each level.  `Init(false)` leaves the
XML declaration out, for an SVG put into an HTML page, and [`CXMLWriter::InlineText`] writes an element's only text on
its start tag's line, `<text x="4">Label</text>`: SVG keeps the blanks round a `<text>`'s text, which
[`CXMLWriter::Text`]'s own line would add.

JSON and YAML have the same data, so they make the same tree:

- A mapping is a tag: its scalar values are attributes named by their keys, its mappings and sequences child tags
  named by their keys.
- A sequence is a tag whose scalars are unnamed attributes and whose mappings and sequences are unnamed child tags.
- The root is a tag named "" (and an empty YAML document has no root).

[`CMarkup::Print`] shows a tag with no name and only attributes as `[...]`.

### Names, strings and white space

Each XML and JSON parser gives [`CBaseParser`] four functions: one that skips white space, one that reads a string,
one that looks for an exact name and one that reads any name.  They return an [`ETristate`] ([What a parse
returns](#what-a-parse-returns)), and the ones that read copy the text to the caller's buffer and give its length.

| Reads | XML | JSON |
|---|---|---|
| White space | [`SkipXMLWhitespace`]: spaces, tabs and line feeds | [`SkipJSONWhitespace`]: those, and form feeds, vertical tabs and carriage returns |
| A string | [`ParseXMLValueString`]: an attribute's value in single or double quotes, any `&amp;` in it left as it is | [`ParseJSONString`]: a C++ string, its escapes read |
| A given name | [`ParseXMLExactIdentifier`] | [`ParseJSONExactIdentifier`] |
| Any name | [`ParseXMLIdentifier`]: may have `:`, `_`, and after the first character `-`, `.` and digits, so `xlink:href` is one name | [`ParseJSONIdentifier`]: a C++ name, so `a-b` is read as `a` |

The exact forms refuse a longer name: looking for `href`, `href2` isn't it, and the parser stays where it was.

Two more functions are in [`XMLString.h`], and no parser uses either.  [`ParseXMLTextString`] reads an element's text
as far as the next tag, turning `&amp;`, `&lt;`, `&gt;`, `&apos;` and `&quot;` into their characters.
[`ParseXMLStringUnset`] only logs that no string parser was set.

YAML's parser reads its own strings and names.  [`SkipYAMLWhitespace`] skips spaces and tabs only
([`IsYAMLWhitespace`]), as a line's end and its indentation mean something there.

### YAML

[`CYAMLParser`] reads a subset of YAML 1.2, enough for the website's `mkdocs.yml` and files like it.  It was built
so that the HCP65 IDE and the docs tools can read `mkdocs.yml`'s `extra.sources` (its users are HCP65-IDE's
`IndexLib/DocsSite.cpp` and HCP65's TestAssembler65Lib, which finds the site's `65c64` pages through it).
It is built on the XML and JSON parsers' design ([`CBaseParser`], the markup tree in JSON's shape) rather than
as a reader of its own.

- Read: block mappings and sequences (nested, compact `- key: value` entries, a sequence at its key's indent); flow
  `[ ]` and `{ }` collections over several lines too; single and double quoted scalars with escapes; comments; and
  one document with an optional `---` and `...`.
- Typed by the core schema: null (`~`, `null`, empty), true and false, numbers, else strings.  A number is decimal
  digits with an optional sign and fraction; hexadecimal, octal, exponents, `.inf` and `.nan` stay strings.  Quoted
  scalars are strings.  A tagged scalar (`!!python/name:x.y`) is kept as text: the tag, then a space and the value.
- Refused with an error naming the line: anchors and aliases; block scalars (`|` and `>`); complex keys (`?`); plain
  or quoted values continuing on the next line; tags on collections; directives (`%`); a second document; tabs as
  indentation; and duplicate keys and empty keys.

Its tests are [`Tests/TestBaseLib/TestBaseLib/TestYAMLParser.cpp`], with the website's `mkdocs.yml` (and
`extra.sources`) and a CRLF file in `Input/YAML`.  On 2026-11-24 its tree of the website's `mkdocs.yml` was compared
with PyYAML's (SafeLoader, its Python tags kept as text), printed the same way: identical.

## Not done

- [`CTypeParser::ParseBool`] reads the words the wrong way round: `true` gives false and `false` gives true.  `1`
  and `0` are read rightly.  A text that is none of the four returns [`TRIERROR`], not [`TRIFALSE`].
- A caller that gives [`CTextParser::GetIdentifier`] or [`CTextParser::GetString`] an array of a fixed size has it
  written past by a longer identifier or string.
- **A JSON document whose root is a string, a number or a literal crashes**: there is no tag to add the value to.
  JSON allows such a document.
- **[`CTextParser::GetFloatLiteral`] takes a hexadecimal float's exponent as a power of 16**: it gives `0x1.8p1` as
  24, where it is 3.  It names an `L` suffix as [`FLOAT_SUFFIX_D`].  The Java tokeniser reads its floats with it.
- [`CTextParser::GetInteger`] with both separators allowed looks only for the apostrophe, so `1_000` reads as 1.
- [`CTextParser::Init`] refuses a text with a carriage return, and the parsers' own Inits don't pass that on.  A parse
  then goes ahead with no text and may crash, or say it succeeded with an empty tree.  The file classes turn the line
  ends into line feeds first.
- Spaces between an XML attribute's `=` and its opening quote put the quote into the value.
- [`CXMLFile`] joins the references of the main document only.  One inside an entity's file reads as nothing.
- [`CMarkupDoc::FixReferences`] called a second time reads references it has freed.  Nothing calls it twice.  This is
  read from the code.
- The column is wrong after a comment in XML, and after stepping back over the first line's end.
- The XML prolog's encoding is read and kept, and nothing reads it back: [`CXMLProlog`] has no function that
  returns it, and the document's bytes are parsed as they are whichever of the four it names.
- [`CXMLFile`] opens the file an external entity names without checking the name.  A name with `..` in it leads out
  of the directory, and a file that names itself is read again without end.  XML from a source that isn't trusted
  shouldn't be read with it.  This is read from the code.
- No JSON or YAML writer.
- YAML anchors, aliases, block scalars, multi-line values and several documents aren't read.
