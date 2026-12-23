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

The sets that exist: C++'s ([`SkipCPPWhitespace`], [`ParseCPPString`], [`ParseCPPExactIdentifier`],
[`ParseCPPIdentifier`]), which a parser initialised without a config gets; XML's ([`SkipXMLWhitespace`],
[`ParseXMLValueString`], [`ParseXMLExactIdentifier`], [`ParseXMLIdentifier`]); JSON's ([`SkipJSONWhitespace`],
[`ParseJSONString`]); and YAML's white space ([`SkipYAMLWhitespace`]).  GerberLib has its own and changes the string
and identifier functions as it reads ([`CTextParser::SetStringParser`]).

The parser copies the struct (it is four pointers), so the caller's can be a local.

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
