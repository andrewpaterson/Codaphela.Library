## [`STextParserConfig`]

How a text parser skips white space and reads strings and identifiers.  It is four function pointers, which a
[`CTextParser`] is initialised with and calls from then on, so that one text parser serves every format: each format
has its own white space, its own quotes and escapes, and its own idea of a name.

Each function is given the parser and works it through its public functions ([`CTextParser::Current`],
[`CTextParser::StepRight`], [`CTextParser::IsOutside`]).  The four types are declared in this header:

- [`TextParserSkipWhitespace`] moves the parser past white space and returns nothing.
- [`TextParserParseString`] reads a string in quotes into a destination and gives its length.
- [`TextParserParseExactIdentifier`] reads one given identifier if it is next.
- [`TextParserParseIdentifier`] reads any identifier into a destination and gives its length.

The three that read return an [`ETristate`] as the parser's own functions do, and the two that write must take a NULL
destination and still give the length, since callers measure with them first.  They don't skip white space or restore
the position on a failure: [`CTextParser::GetString`], [`CTextParser::GetIdentifier`] and
[`CTextParser::GetExactIdentifier`] do both round the call.

BaseLib's sets are C++'s ([`SkipCPPWhitespace`], [`ParseCPPString`], [`ParseCPPExactIdentifier`],
[`ParseCPPIdentifier`]), which a parser initialised without a config gets; XML's ([`SkipXMLWhitespace`],
[`ParseXMLValueString`], [`ParseXMLExactIdentifier`], [`ParseXMLIdentifier`]); JSON's ([`SkipJSONWhitespace`],
[`ParseJSONString`], [`ParseJSONExactIdentifier`], [`ParseJSONIdentifier`]); and YAML's white space
([`SkipYAMLWhitespace`]) with C++'s other three.  A reader outside BaseLib makes a set of its own where its format needs
one.  GerberLib's changes the string and identifier functions as it reads ([`CTextParser::SetStringParser`]).

The parser copies the struct (it is four pointers), so the caller's can be a local.

A format whose identifiers differ from another's only in their characters needn't write the two identifier functions
out.  This header declares two that take the characters as a function, [`TextParserIdentifierCharacter`], which says
whether the character at the parser is an identifier's and moves the parser past it if so.  It is told which character
is the first, as fewer may start an identifier.

- [`ParseExactIdentifierWith`] reads one given identifier: the text must be szIdentifier, and no character of an
  identifier may follow it.  It is what [`ParseCPPExactIdentifier`] and [`ParseXMLExactIdentifier`] call.
- [`ParseIdentifierWith`] reads an identifier of any name into szIdentifier, with its terminator, and gives its length
  in piLength; either may be NULL.  It is what [`ParseCPPIdentifier`], [`ParseXMLIdentifier`] and GerberLib's own
  function call.

Both return [`TRITRUE`] with the parser past the identifier, [`TRIFALSE`] with the parser where it was if it isn't
there, and [`TRIERROR`] if the parser was already at the end of the text.

A format with no comments needn't write its white space function out either.  [`SkipWhitespaceAndFeeds`] moves the
parser past spaces, tabs and line ends, to the next other character or the end of the text.  It is what
[`SkipJSONWhitespace`] and GerberLib's [`SkipGerberWhitespace`] call.

### [`STextParserConfig::fSkipWhitespace`]

The function [`CTextParser::SkipWhitespace`] calls.  It must not be NULL: nearly every read calls it.

### [`STextParserConfig::fParseString`]

The function [`CTextParser::GetString`] calls to read a string in quotes.

### [`STextParserConfig::fParseExactIdentifier`]

The function [`CTextParser::GetExactIdentifier`] calls to read one given identifier, which must end where the
identifier in the text ends.

### [`STextParserConfig::fParseIdentifier`]

The function [`CTextParser::GetIdentifier`] calls to read an identifier of any name.

### [`STextParserConfig::Init`]

Sets the four functions from its four parameters.
