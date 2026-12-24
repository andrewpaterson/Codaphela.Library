## [`TextParserParameters.h`]

What a [`CTextParser`] is parameterised with:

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
