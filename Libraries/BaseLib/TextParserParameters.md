## [`SParseState`]

A text parser's position and its saved positions, to go back to later.  [`CTextParser::SaveState`] fills one with
everything that says where a [`CTextParser`] is: the position with its line and column, and a copy of the stack of
positions saved with [`CTextParser::PushPosition`].  [`CTextParser::LoadState`] puts the parser back there.  It is for
going back further than the stack allows: a pushed position can only be popped in order, and a state can be loaded
whatever has been pushed or popped since.

The caller owns it: SaveState initialises it, and the caller kills it when it is no longer wanted.  Nothing in the
libraries saves or loads one.

This header also declares what else a text parser is parameterised with:

- [`CArrayTextPosition`], the array of [`STextPosition`] that the stack of saved positions is.
- [`ETextParseError`], why a read failed: the text ended, or the text was wrong ([`CTextParser::meError`]).
- The flags [`CTextParser::GetIntegerLiteral`] and [`CTextParser::GetFloatLiteral`] take and give: the prefixes a
  language allows ([`NUMBER_PREFIX_BINARY`], [`NUMBER_PREFIX_OCTAL`], [`NUMBER_PREFIX_HEXADECIMAL`]), the suffixes
  ([`INTEGER_SUFFIX_L`] to [`INTEGER_SUFFIX_ULL`], [`FLOAT_SUFFIX_F`], [`FLOAT_SUFFIX_D`], [`FLOAT_SUFFIX_L`]), the
  exponents ([`FLOAT_EXPONENT_DECIMAL`], [`FLOAT_EXPONENT_BINARY`]) and the digit separators
  ([`NUMBER_SEPARATOR_UNDERSCORE`], [`NUMBER_SEPARATOR_APOSTROPHE`]).  Each group has its own bits, so a set of flags
  of several groups fits one 16 bit number.  [`INTEGER_SUFFIX_CPP`], [`INTEGER_SUFFIX_JAVA`], [`FLOAT_SUFFIX_CPP`] and
  [`FLOAT_SUFFIX_JAVA`] are what those languages allow.
- [`PARSER_NO_DIGIT`], what [`CTextParser::GetDigit`] returns for a character that isn't a digit.

### [`SParseState::sCurrent`]

The parser's position when the state was saved: its pointer into the text, its line and its column.

### [`SParseState::asPrev`]

A copy of the parser's stack of saved positions when the state was saved.

### [`SParseState::Init`]

Clears sCurrent and initialises asPrev empty.  [`CTextParser::SaveState`] calls it, so a caller doesn't.

### [`SParseState::Kill`]

Clears sCurrent and frees asPrev.
