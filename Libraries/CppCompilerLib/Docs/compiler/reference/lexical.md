# Lexical Conventions and the Preprocessor

C++14's clauses 2 and 16: how the compiler reads a source file, splits it into tokens and
preprocesses it; and what each literal is and what value it has on each processor.  Each rule is
said with its section of N4140.  What N4140 leaves to the implementation, where the compiler differs
from C++14 and what it doesn't do are gathered at the end.

The compiler reads a translation unit in the order C++14's phases of translation give.  The
preprocessor ([`CCPPPreprocessor`], [`CPPPreprocessor.h`]) reads each file,
replaces trigraphs and joins spliced lines, splits the text into preprocessing tokens, follows
the directives and replaces macros.  The tokeniser ([`CppTokeniser.h`]) then
makes each preprocessing token a token of C++: a keyword, a name, a punctuator or a literal with
its value.  The same rules hold on both processors; where a literal's type or value depends on
the processor, both are given.

## Source file

<!-- tests TestCPPLexLineEndings -->

A source file is read as UTF-8, its bytes as they are; the source character set is Unicode
([lex.phases] p1.1, where how a file's bytes become characters is the implementation's).  A UTF-8
byte order mark at the start of a file is not part of it.  A byte that doesn't start a UTF-8
character, or a character cut short, is a character of its own in a literal or a comment (a
Latin-1 `é`, the byte `E9`, is the byte `E9` in a narrow string), and is refused in a name.

A line ends at a line feed, a carriage return, a carriage return and a line feed, or a line feed and
a carriage return: each of the four is one new-line, so a file written on Windows, Linux or an old
Macintosh has the same lines, for `__LINE__` too (`#!case TestCPPLexLineEndings`).  A file whose
last line has no new-line is read as if it had one ([lex.phases] p1.2).  Columns in messages are
bytes from the start of the line, a byte order mark's three included.

Characters past ASCII are kept as their UTF-8 through every phase, rather than being made
universal character names as [lex.phases] p1.1 describes; C++14 allows any internal encoding, and
a character written either way is the same character
([Universal character names](#universal-character-names)).

## Phases of translation

<!-- tests LexPhasesStringConcatenation -->

C++14 orders the work of reading a unit in nine phases ([lex.phases] p1).  The compiler does them
in this order:

| Phase | What it does | Here |
|---|---|---|
| 1 | Bytes become source characters; trigraphs are replaced | [Trigraphs](#trigraphs) |
| 2 | A backslash before a new-line joins two lines | [Line splicing](#line-splicing) |
| 3 | The text is split into preprocessing tokens and white space; a comment becomes a space | [Preprocessing tokens](#preprocessing-tokens) |
| 4 | Directives are followed, macros replaced, `_Pragma` read and headers included | [Preprocessing directives](#preprocessing-directives) and after |
| 5 | Escapes and characters in literals become the execution character set's | [Literals](#literals) |
| 6 | Adjacent string literals are joined | [Joining strings](#joining-strings) |
| 7 | Tokens are made, and the unit is parsed and compiled | The other language pages |
| 8 | Templates are instantiated | [Template Instantiation](templates-instantiation.md) |
| 9 | The program is linked | [Assembly Output](output.md), the linker |

Strings are joined after their escapes are worked out, so `"\x41" "B"` is `"AB"`, not the escape
`\x41B`, and an empty `""` between two strings adds nothing (`#!case LexPhasesStringConcatenation`).
In phase 3 white space other than new-lines is kept only as whether a token has space before it,
which is what `#` and the printed form of a token need ([lex.phases] p1.3 leaves whether it is kept
to the implementation).

## Trigraphs

<!-- tests LexTrigraphs LexTrigraphsInComments -->

The nine trigraphs, `??=`, `??/`, `??'`, `??(`, `??)`, `??!`, `??<`, `??>` and `??-`, are the
characters `#`, `\`, `^`, `[`, `]`, `|`, `{`, `}` and `~`, replaced before anything else is done
([lex.trigraph] p1).  They are replaced everywhere, in strings, character literals and comments too,
so `??/` at a line's end splices the next line on and `"??!"` is the string `"|"`
(`#!case LexTrigraphs`).  A `//` comment that ends `??/` goes on to the next line, as one that ends
with a backslash does (`#!case LexTrigraphsInComments`).  `"??\?"` and `"?" "?="` are not trigraphs.

The one place they aren't replaced is a raw string, whose characters are kept as they are written
([lex.pptoken] p3): `R"a(??=)a"` is the three characters `??=`.

C++17 removed trigraphs; the compiler is C++14's and keeps them.

## Line splicing

<!-- tests LexLineSplices TestPreprocessorLineContinuation TestPreprocessorContinuedDefines
TestCPPLexSpliceNeedsNewLine -->

A backslash that is the last character of a line is deleted with the new-line after it, joining the
two lines ([lex.phases] p1.2).  It is done before tokens are made, so it can be anywhere: in a name,
a number, a keyword, a string or a `//` comment, which then goes on onto the next line
(`#!case LexLineSplices`, `#!case TestPreprocessorLineContinuation`).  A `#define` continued over
lines is one line; a continued line that is only a space, and a keyword spelled a letter a line,
still make the same tokens (`#!case TestPreprocessorContinuedDefines`).

A backslash followed by spaces and then the new-line is not a splice: C++14 needs the new-line to
follow the backslash at once, so a `//` comment ending `\ ` doesn't take the next line
(`#!case TestCPPLexSpliceNeedsNewLine`) (g++ splices there, with a warning).  A raw string keeps a
backslash and new-line as they are ([Raw strings](#raw-strings)).

Line numbers count the source's lines, not the spliced ones: a token after a splice is on the
line it was written on, for `__LINE__` and for messages.

## Comments

<!-- tests LexComments LexCommentsDontNestRefused -->

A `/*` comment ends at the first `*/`; a `//` comment at the end of its line ([lex.comment] p1).
`//` in a `/*` comment, and `/*` or `*/` in a `//` comment, are nothing, and neither is a comment in
a string or a character literal: `"/* not a comment */"` is a string (`#!case LexComments`).  A
comment is one space, so it separates tokens: `16 /* / 2 */ /2` is `16 / 2`.

`/*` comments don't nest: in `/* outer /* inner */ still */` the comment ends at the first `*/`, and
`still */` is code, so the program is refused (`#!case LexCommentsDontNestRefused`).

## Preprocessing tokens

<!-- tests
LexMaximalMunch LexMaximalMunchRefused LexPreprocessingNumberRefused LexPreprocessingNumberSpaced
TestCppTokeniserDigraphBeforeScope TestPreprocessorNumbersAndPunctuators TestCPPLexStrayCharacters
-->

The text is split into preprocessing tokens: header names, names, preprocessing numbers, character
and string literals (and their user-defined forms), and operators and punctuators ([lex.pptoken]
p2).  Each next token is the longest that can be made, even when a shorter one would let the program
be read ([lex.pptoken] p3): `a+++b` is `a ++ + b`, `b--- -1` is `b -- - -1`
(`#!case LexMaximalMunch`), and `x+++++y` is `x ++ ++ + y`, which increments what isn't an object
and is refused (`#!case LexMaximalMunchRefused`).

Two exceptions come before that rule ([lex.pptoken] p3):

- A raw string's prefix and opening quote (`R"`, `u8R"` and the rest) start a raw string, which
  is one token to its closing delimiter whatever is in it.
- `<::` is `<` and `::` unless the character after it is `:` or `>`, so a template argument can
  start with `::`: `W<::X>` is `W < ::X >` (`#!case LexMaximalMunch`).  `<:::` is `<:` and `::`, and
  `<::>` is `<:` and `:>` (`#!case TestCppTokeniserDigraphBeforeScope`).  A `<:` made by `##` is the
  digraph.

A preprocessing number is a digit, or a `.` and a digit, followed by any letters, digits, `_`, `.`,
a `'` before a digit or a letter, and `e+`, `e-`, `E+` or `E-` ([lex.ppnumber]).  The compiler also
takes `p+`, `p-`, `P+` and `P-`, C++17's, for hexadecimal floating literals.  It is one token before
it is known to be a literal, so `0xe+1` is one preprocessing number and no literal: it is refused
(`#!case LexPreprocessingNumberRefused`), where `0xe + 1` is 15
(`#!case LexPreprocessingNumberSpaced`).  Numbers, the operators and the other punctuators come out
of preprocessing spelled as they went in: `0x10'0000`, `0x1p-3`, `a<<=b->*c` and `...`
(`#!case TestPreprocessorNumbersAndPunctuators`).

A `'` or a `"` that starts no literal can't be a token ([lex.pptoken] p2 makes it undefined): it is
refused as a literal that doesn't end ([String literals](#string-literals)).  A character no token
starts with, such as `@`, `$` or a ``
` ``, is a preprocessing token of its own, which can be made a string by `#`, and is refused if it is left in the code: `1
@ 2` is `Unexpected character. [@]`, and `int a$b` is refused at the `$` (`#!case
TestCPPLexStrayCharacters).

## Alternative tokens

<!-- tests
LexAlternativeTokens LexAlternativeTokenSpelling TestCppTokeniserKeywordsAndPunctuators
-->

The digraphs `<%`, `%>`, `<:`, `:>`, `%:` and `%:%:` are `{`, `}`, `[`, `]`, `#` and `##`, and the
words `and`, `and_eq`, `bitand`, `bitor`, `compl`, `not`, `not_eq`, `or`, `or_eq`, `xor` and
`xor_eq` are `&&`, `&=`, `&`, `|`, `~`, `!`, `!=`, `||`, `|=`, `^` and `^=` ([lex.digraph] p2,
[lex.key] p2).  Each is the token it stands for in every way but its spelling ([lex.digraph] p2):
`%:define` is a directive, `%:%:` pastes, `int and q = 5;` declares an rvalue reference and
`int bitand p = x;` an lvalue one (`#!case LexAlternativeTokens`,
`#!case TestCppTokeniserKeywordsAndPunctuators`).  `#` makes a string of the spelling: `#x` of `%:`
is `"%:"`, of `and` is `"and"` (`#!case LexAlternativeTokenSpelling`).  In `#if` the words are the
operators, not names that are 0.

## Tokens

<!-- tests TestCppTokeniserLocations TestCppTokeniserErrors -->

After preprocessing each preprocessing token becomes a token ([lex.token] p1): a keyword, a name, an
operator or punctuator, or a literal, whose value is worked out now.  Each token knows where it came
from: the file, line and column it was written at, or, if a macro made it, the macro's body and the
place the macro was used (`#!case TestCppTokeniserLocations`).  A message about a token gives its
line and column, and the token as written in brackets.

A literal that can't be read is refused with a message for each one, and the unit's other literals
are still read: `1.q.`, `0x1FFFFFFFFFFFFFFFF`, `''` and `2..` are each one error
(`#!case TestCppTokeniserErrors`).

## Identifiers

<!-- tests
LexIdentifiers LexIdentifierStartsWithDigitRefused TestCppTokeniserIdentifiers
TestCppTokeniserIdentifierIndex TestCppTokeniserKnownNames
-->

A name is a letter or `_` followed by letters, digits and `_`, of any length and case ([lex.name]
p1): `_`, `_a1`, `A_` and `a_` are four names, and every character of a long name counts, so names
of more than 63 characters that differ in their last are two (`#!case LexIdentifiers`).  A name
doesn't start with a digit: `int 2x` is refused (`#!case LexIdentifierStartsWithDigitRefused`).  The
same name is the same however often it is written (`#!case TestCppTokeniserIdentifiers`,
`#!case TestCppTokeniserIdentifierIndex`).

[lex.name] p1 lets an implementation allow other characters in names.  This compiler allows
none: `$` is not a name's character, though it is to g++ and the Microsoft compiler, and `a$b` is
refused.  Names past ASCII are in the [next section](#names-past-ascii).

`override` and `final` are names with a meaning after a function's declarator or a class's name
([lex.name] p2), and are names anywhere else: `int override = 0, final = 0;` is two variables
(`#!case LexIdentifiers`).  The names C++14 reserves to the implementation, those with `__` or
starting `_` and a capital ([lex.name] p3), are not refused; some of them are the compiler's
([Extensions](extensions.md)).  `__func__`, `__FUNCTION__`, `__PRETTY_FUNCTION__`, `__FUNCSIG__`,
`__FUNCDNAME__`, `#!text memcpy` and `__builtin_memcpy` are names, not keywords: the compiler knows
them when it meets them (`#!case TestCppTokeniserKnownNames`).

### Names past ASCII

<!-- tests
LexUniversalCharacterNameBasicInNameRefused TestCppTokeniserExtendedIdentifiers
TestCPP65IRExtendedIdentifiers TestCPP816ExtendedIdentifiers
-->

A name may have the characters past ASCII that [charname.allowed] lists (letters of most scripts,
and some marks and symbols), but can't start with one of the combining characters
[charname.disallowed] lists ([lex.name] p1).  Each may be written in the source's UTF-8 or as a
universal character name: `café`, `caf\u00E9`, `caf\U000000E9` and `ca\` spliced to `f\u00E9` are
one name, and `cafe` another (`#!case TestCppTokeniserExtendedIdentifiers`).  It is the same name
through `#define`, `#` and `##`.

Refused in a name: a character the list doesn't have (a no-break space, `×`), a combining character
first (`́e`), and bytes that aren't UTF-8 (`#!case TestCppTokeniserExtendedIdentifiers`).  A
universal character name of a basic source character, such as `\u0041` for `A`, is refused outside a
literal ([lex.charset] p2, `#!case LexUniversalCharacterNameBasicInNameRefused`).

A name past ASCII is its UTF-8 in the assembly's labels, which the assembler takes: a class `Größe`
with a member function `Höhe` and a label `über` compile and run on both processors
(`#!case TestCPP65IRExtendedIdentifiers`, `#!case TestCPP816ExtendedIdentifiers`,
[Names](names.md)).

## Universal character names

<!-- tests
LexUniversalCharacterNames LexUniversalCharacterNameShortRefused
LexUniversalCharacterNameSurrogateRefused LexUniversalCharacterNameSurrogateInStringRefused
-->

`\u` and four hexadecimal digits, or `\U` and eight, name the character with that code point
([lex.charset] p2).  In a literal it is the character, encoded as the literal's encoding has it:
`u'\u00E9'` is `0xE9`, `U'\U0001F600'` is `0x1F600`, `u8"\u00E9"` is the two bytes `C3 A9`, and in a
`u` string a character past `0xFFFF` is a surrogate pair, `u"\U0001F600"` being `0xD83D 0xDE00`
(`#!case LexUniversalCharacterNames`).  In a literal it may name a basic character: `U'\u0041'` is
`'A'`.

Refused: fewer digits than four or eight (`u'\u41'`)
(`#!case LexUniversalCharacterNameShortRefused`), and a surrogate's code point, `D800` to `DFFF`, in
a character literal or a string (`#!case LexUniversalCharacterNameSurrogateRefused`,
`#!case LexUniversalCharacterNameSurrogateInStringRefused`); a value past `10FFFF` is refused too.
Outside a literal a universal character name is a name's character ([above](#names-past-ascii)).

## Keywords

<!-- tests
LexKeywords LexKeywordAsNameRefused LexKeywordNullptrAsNameRefused LexKeywordAlignofAsNameRefused
TestCppTokeniserKeywordList
-->

C++14's 73 keywords ([lex.key] p1) and its 11 alternative tokens spelled as words ([lex.key] p2) are
keywords, and can't be names: `int class`, `int nullptr` and `int alignof` are refused
(`#!case LexKeywordAsNameRefused`, `#!case LexKeywordNullptrAsNameRefused`,
`#!case LexKeywordAlignofAsNameRefused`).  C++11's added ones are all there: `alignas`, `alignof`,
`char16_t`, `char32_t`, `constexpr`, `decltype`, `noexcept`, `nullptr`, `static_assert` and
`thread_local` (`#!case LexKeywords`).

Besides them the tokeniser knows the keywords of g++ and the Microsoft compiler that the project's
headers and system headers are written with (`__inline`, `__int64`, `__attribute__`, `__declspec`,
`__cdecl` and the rest), and `final` and `override` as names with a meaning
(`#!case TestCppTokeniserKeywordList`).  What each extension keyword is, is in
[Extensions](extensions.md#other-compilers-keywords).  A keyword is matched whole: `intx` is a name.

`export` and `register` are keywords that do nothing.  A keyword may be a macro's name: the
preprocessor doesn't know keywords, so `#define int 3` is a definition, and the code after it is
what is refused.

## Operators and punctuators

<!-- tests TestCppTokeniserOperators TestCPPLexSpaceshipIsTwoTokens -->

The operators and punctuators are C++14's ([lex.operators] p1):
`{ } [ ] # ## ( ) <: :> <% %> %: %:%: ; : ... new delete ? :: . .* + - * / % ^ & | ~ ! = < > += -= *= /= %= ^= &= |= << >> >>= <<= == != <= >= && || ++ -- , ->* ->`,
and the words of [Alternative tokens](#alternative-tokens).  Of them the assignments are `=` and the
ten compound ones (`+=` ... `>>=`), each of which is its operation and an assignment, and the
comparisons are `==`, `!=`, `<`, `<=`, `>` and `>=` (`#!case TestCppTokeniserOperators`).  C++20's
`<=>` is not a token: it is `<=` and `>`, so `a <=> b` is refused at the `>`
(`#!case TestCPPLexSpaceshipIsTwoTokens`).

## Literals

The literals are integer, character, floating, string, boolean and pointer literals, and the
user-defined forms of the first four ([lex.literal.kinds] p1).  A literal's value is worked out
once its token is made, the same way in code and in `#if`
([Conditional inclusion](#conditional-inclusion)),
and is exact: a value that doesn't fit its type is refused, never cut.

### Integer literals

<!-- tests
LexIntegerLiterals LexOctalDigitRefused LexBinaryDigitRefused LexBinaryNoDigitsRefused
LexHexadecimalNoDigitsRefused LexDigitSeparatorAtEndRefused LexDigitSeparatorDoubledRefused
LexDigitSeparatorAfterPrefixRefused LexIntegerSuffixMixedCaseRefused LexIntegerSuffixUnknownRefused
TestCppTokeniserIntegerLiterals TestCppTokeniserIntegers
-->

An integer literal is one of these ([lex.icon] p1):

- decimal: a digit 1 to 9 and digits;
- octal: `0` and the digits 0 to 7;
- hexadecimal: `0x` or `0X` and hexadecimal digits, of either case;
- binary: `0b` or `0B` and the digits 0 and 1.

`'` may be written between any two of its digits, where it is ignored.  `10`, `012`, `0xA`, `0Xa`,
`0b1010` and `1'0` are all ten, and `0'7` is 7 (`#!case LexIntegerLiterals`).

Refused: `08` (`#!case LexOctalDigitRefused`), `0b12` (`#!case LexBinaryDigitRefused`), and `0b` and
`0x` with no digits (`#!case LexBinaryNoDigitsRefused`, `#!case LexHexadecimalNoDigitsRefused`).  A
`'` that isn't between two digits is refused too: at the end (`1'`), twice (`1''0`), after `0x`
(`0x'1`) or before a suffix (`1'u`) (`#!case LexDigitSeparatorAtEndRefused`,
`#!case LexDigitSeparatorDoubledRefused`, `#!case LexDigitSeparatorAfterPrefixRefused`,
`#!case TestCppTokeniserIntegerLiterals`).

The suffixes are `u` or `U`, and `l` or `L` or `ll` or `LL`, each at most once, in either order:
`1lu`, `1uLL` and `1LLU` are good, `1lL` is refused (`#!case LexIntegerSuffixMixedCaseRefused`), and
so is `1uu` (`#!case LexIntegerSuffixUnknownRefused`).  Any other name after the digits makes the
literal a [user-defined literal](#user-defined-literals), which is refused if no literal operator
takes it.

The compiler also takes the Microsoft compiler's suffixes `i8`, `i16`, `i32` and `i64` (either case
of `i`), with `u` before them: `7i64` is a `long long` and `7ui64` an `unsigned long long`; `i8`,
`i16` and `i32` make an `int` (with `u`, an `unsigned int`), whose width is the processor's
(`#!case TestCppTokeniserIntegers`).  That is on purpose, and differs from the Microsoft compiler,
whose `i8` is a `char`, `i16` a `short` and `i32` a 32 bit `int`: on the W65C816 `7i32` is a 16 bit
`int`, though its `__int32` is a `long`.

A literal's value is exact up to 64 bits.  The tokeniser keeps the first 255 characters of a
literal, and a longer one is refused as too large whatever its value: 300 zeros and a `1` are
refused (`#!case TestCppTokeniserIntegerLiterals`).

### Type of an integer literal

<!-- tests
LexIntegerLiteralTypes LexIntegerLiteralLongLongTypes LexIntegerLiteralTooLargeRefused
-->

An integer literal's type is the first of a list that can hold its value; its suffix and whether
it is decimal choose the list ([lex.icon] p2).  A decimal literal without `u` stays signed, while
an octal, hexadecimal or binary one may be unsigned.  The types' widths
([Data Layout](data.md#integers)) make the answers differ between the processors: `int` is 16
bits on the W65C816 and 32 on the 65C64, `long` 32 on both and `long long` 64.

| Suffix | C++14's list | W65C816 | 65C64 |
|---|---|---|---|
| none, decimal | `int`, `long`, `long long` | `int` to 32767, `long` to 2147483647, then `long long` | `int` to 2147483647, then `long long` |
| none, octal, hex or binary | `int`, `unsigned int`, `long`, `unsigned long`, `long long`, `unsigned long long` | `int` to `0x7FFF`, `unsigned int` to `0xFFFF`, `long` to `0x7FFFFFFF`, `unsigned long` to `0xFFFFFFFF`, then `long long`, `unsigned long long` | `int` to `0x7FFFFFFF`, `unsigned int` to `0xFFFFFFFF`, then `long long`, `unsigned long long` |
| `u` | `unsigned int`, `unsigned long`, `unsigned long long` | `unsigned int` to 65535, then `unsigned long`, `unsigned long long` | `unsigned int` to 4294967295, then `unsigned long long` |
| `l`, decimal | `long`, `long long` | as the list | as the list |
| `l`, octal, hex or binary | `long`, `unsigned long`, `long long`, `unsigned long long` | as the list | as the list |
| `ul` | `unsigned long`, `unsigned long long` | as the list | as the list |
| `ll`, decimal | `long long` | `long long` | `long long` |
| `ll`, octal, hex or binary | `long long`, `unsigned long long` | as the list | as the list |
| `ull` | `unsigned long long` | `unsigned long long` | `unsigned long long` |

So `65535` is a `long` on the W65C816 and an `int` on the 65C64, `0xFFFF` an `unsigned int` on the
W65C816 and an `int` on the 65C64, and `0xFFFFFFFF` an `unsigned long` on the W65C816 and an
`unsigned int` on the 65C64 (`#!case LexIntegerLiteralTypes`).  On both, `4294967296` and
`0x7FFFFFFFFFFFFFFF` are `long long` and `0xFFFFFFFFFFFFFFFF` is `unsigned long long`
(`#!case LexIntegerLiteralLongLongTypes`).

A literal too large for every type of its list is refused only when `unsigned long long` doesn't
hold it either ([lex.icon] p3): `18446744073709551616ull` is refused
(`#!case LexIntegerLiteralTooLargeRefused`).  A decimal literal from `9223372036854775808` to
`18446744073709551615` without `u`, which no signed type holds, is taken as an `unsigned long long`,
with no message; C++14 makes it ill-formed, since the compiler has no wider signed type, and g++
takes it with a warning.

### Character literals

<!-- tests
LexCharacterLiterals LexCharacterLiteralEmptyRefused LexChar16LiteralTwoCharactersRefused
LexChar16LiteralBeyondRefused LexChar32LiteralTwoCharactersRefused TestCppTokeniserCharacterLiterals
TestCppTokeniserFloatingAndCharacters TestCPPLexMulticharacterLiterals
-->

A character literal is characters in single quotes, with a prefix `u`, `U` or `L` or none
([lex.ccon] p1, p2).  Its type and value:

| Literal | Type | Value |
|---|---|---|
| `'a'`, one character | `char` | The character's code; `char` is signed, so `'\xFF'` is -1 |
| `'ab'`, more than one | `int`, or `long` when `int` doesn't hold it | The characters' codes, each 8 bits, the first highest |
| `u'a'` | `char16_t` | The code point, if it is one UTF-16 code unit |
| `U'a'` | `char32_t` | The code point |
| `L'a'` | `wchar_t` | The code point, if it is one UTF-16 code unit |
| `L'ab'` | `int` | As `'ab'` |
| `u8'a'` | `char` | The code point, if it is one byte |

A character is the same written in the source's UTF-8 or as a universal character name.  In a narrow
literal it is its UTF-8 bytes, each a character of the literal, as a string has them: `'é'` and
`'\u00E9'` are both `'\xC3\xA9'`, a two character literal whose value is `0xC3A9`
(`#!case TestCppTokeniserCharacterLiterals`).  A single character's value is its code
(`#!case LexCharacterLiterals`): `'a'` is 97, `L'a'`, `u'z'` and `U'\0'` are 97, 122 and 0,
`u'\u20AC'` is `0x20AC` and `U'\U0010FFFF'` is `0x10FFFF`, and `sizeof('a')` is 1.

What C++14 leaves to the implementation ([lex.ccon] p1, p2):

- **A literal of more than one character**, which C++14 makes an `int` whose value the
  implementation gives.  Each character is a byte of the value, the last the lowest, so `'AB'` is
  `0x4142` and `'abcd'` `0x61626364` (`#!case TestCppTokeniserFloatingAndCharacters`).  Only the
  last four count, as g++ has it: `'abcde'` is `'bcde'`, an `int` on the 65C64 and a `long` on the
  W65C816 (`#!case TestCPPLexMulticharacterLiterals`).

    A value `int` doesn't hold makes the literal a `long`, where C++14 says its type is `int`; the
    compiler keeps the value whole instead.  On the W65C816, whose `int` is 16 bits, `'ab'` and
    `'\x7F\xFF'` are `int`, and `'abc'` and `'\x80\x00'` are `long`.  On the 65C64 four characters
    with the first `0x80` or more are.
- **A wide literal of more than one character**: `L'ab'` is `('a' << 8) | 'b'`, as the narrow one is
  (`#!case TestCppTokeniserCharacterLiterals`).  Its type is `int`, where C++14 makes every `L`
  literal a `wchar_t`.
- **A character the execution character set doesn't have** in a narrow literal: there is none, as
  the narrow set is UTF-8 and every character has bytes in it.  In a wide literal (`wchar_t` is
  16 bits, UTF-16), a character past `0xFFFF` is refused, as it is two code units: `L'\U0001F600'`
  is refused.
- **A byte of the source that isn't UTF-8** is itself: `'\xE9'` and a Latin-1 `'é'` (the byte
  `E9`) are both `0xE9` as a byte, -23 as a `char`.

Refused: an empty literal `''` (`#!case LexCharacterLiteralEmptyRefused`); a `u`, `U` or `u8`
literal of more than one character (`u'ab'`, `U'ab'`)
(`#!case LexChar16LiteralTwoCharactersRefused`, `#!case LexChar32LiteralTwoCharactersRefused`); a
`u` literal of a character past `0xFFFF` (`#!case LexChar16LiteralBeyondRefused`); a `u8` literal of
a character of more than one byte (`u8'é'`); and a numeric escape too large for the literal's type
(`'\x100'`, `u8'\400'`, `u'\x10000'`) (`#!case TestCppTokeniserCharacterLiterals`).

`u8` character literals are C++17's; the compiler takes them, as `char`, with no message, where
C++14 reads `u8'a'` as the name `u8` and a literal, and g++ refuses it.

### Escape sequences

<!-- tests LexEscapeSequences TestCPP65IRStringEscapes -->

In a character or string literal a backslash starts an escape ([lex.ccon] p3).  The simple ones are
`\n` (10), `\t` (9), `\v` (11), `\b` (8), `\r` (13), `\f` (12), `\a` (7), `\\`, `\'`, `\"` and `\?`.
`\` and one to three octal digits is the code they give, so `"\1234"` is `S` and `4`; `\x` and
hexadecimal digits is the code they give, so `"\x41g"` is `Ag` and `"\x000041"` is `A`
(`#!case LexEscapeSequences`).  A `'` needs no escape in a string, nor a `"` in a character literal.

A numeric escape is one code unit, whatever the encoding: in a narrow string `\x41` and `\101` are
one byte each, while `\u00E9` is the character's UTF-8, two bytes
(`#!case TestCPP65IRStringEscapes`).  In a `u` string `\x1234` is one `char16_t`
(`#!case LexEscapeSequences`).

Where C++14 leaves the answer to the implementation, or gives none:

- **An escape that is none of these** (`'\q'`) is conditionally supported in C++14, its meaning the
  implementation's ([lex.ccon] p3).  The compiler refuses it.
- **A numeric escape too large for its type** has a value the implementation gives ([lex.ccon] p4).
  The compiler refuses it: `"\x141"` is `The escape sequence's value is too large for a char`
  (`#!case TestCPP65IRStringEscapes`), as are `"\400"`, and `L"\x10000"` and `u"\x10000"` (16 bit
  elements).
- **A hexadecimal escape's length**: C++14 has no limit to its digits ([lex.ccon] p4).  The compiler
  reads at most eight, and a digit after them is a character of its own: `"\x000000041"` is the byte
  `4` and the character `1`, not `A`.

### Floating literals

<!-- tests
LexFloatingLiterals LexFloatingExponentNoDigitsRefused LexFloatingSuffixUnknownRefused
LexFloatingSuffixDoubledRefused
-->

A floating literal has a fraction, an exponent or both: `1.5`, `.5`, `5.`, `1e2`, `1E+2` and
`15e-1`, with `'` between digits as in integers (`1'0.2'5`, `1e1'0`) ([lex.fcon] p1).  It is a
`double`, or with `f` or `F` a `float`, or with `l` or `L` a `long double`
(`#!case LexFloatingLiterals`).  `float` is IEEE 754 single precision and `double` and `long double`
double precision on both processors ([Data Layout](data.md#floating-point)), so `0.1f != 0.1` and
`0.5f == 0.5`.  The value is the representable one nearest the literal's, ties to even ([lex.fcon]
p1 leaves the choice to the implementation).

Refused: an exponent with no digits, `1.0e` (`#!case LexFloatingExponentNoDigitsRefused`); a suffix
that isn't one of the two, `1.0u` (`#!case LexFloatingSuffixUnknownRefused`); and two suffixes,
`1.0ff` (`#!case LexFloatingSuffixDoubledRefused`).  As in integers, any other name after the
literal makes it a user-defined literal.

The compiler also takes C++17's hexadecimal floating literals, `0x1p-2` being 0.25: the hexadecimal
digits, a `.` if wanted, and a binary exponent `p` or `P`, which they must have (`0x1.8` is refused)
(`#!case TestCppTokeniserIntegerLiterals`).  `__cpp_hex_float` says so.  It gives no message for
them, where C++14 reads `0x1p-2` as `0x1p`, a user-defined literal, minus 2.

### String literals

<!-- tests
LexStringLiterals LexStringUnterminatedRefused WideString TestCPP65IRWideStrings
TestCPP816WideStrings TestCPPLexWideStringSurrogates
-->

A string literal is characters in double quotes, with a prefix `u8`, `u`, `U` or `L` or none, and
ends on its line ([lex.string] p1): a string with no closing quote on its line is refused
(`#!case LexStringUnterminatedRefused`).  It is an array of `const` elements with a zero after the
characters, its type chosen by its prefix ([lex.string] p8 to p12, `#!case LexStringLiterals`):

| Prefix | Elements | Encoding | Element size | `sizeof("abc")` |
|---|---|---|---|---|
| none | `const char` | UTF-8 | 1 | 4 |
| `u8` | `const char` | UTF-8 | 1 | 4 |
| `u` | `const char16_t` | UTF-16 | 2 | 8 |
| `U` | `const char32_t` | UTF-32 | 4 | 16 |
| `L` | `const wchar_t` | UTF-16 | 2 | 8 |

The sizes are the same on both processors: `char16_t` and `wchar_t` are 16 bits and unsigned,
and `char32_t` 32 bits and unsigned ([Data Layout](data.md#characters)).

What C++14 leaves to the implementation:

- **The execution character sets** ([lex.charset] p3): a narrow string is UTF-8, its characters the
  source's bytes, so a plain string and a `u8` one are the same bytes.  A wide string is UTF-16:
  `wchar_t` is 16 bits, as it is on Windows, and a character past `0xFFFF` is a surrogate pair in an
  `L` string as in a `u` one, `sizeof(L"\U0001F600")` being 6, its elements `0xD83D`, `0xDE00` and 0
  (`#!case TestCPPLexWideStringSurrogates`).
- **A character in a wide or Unicode string** written in the source's UTF-8 is its code point:
  `u"é"` is `0xE9` and `U"€"` `0x20AC`, the same as `u"\u00E9"` and `U"\u20AC"`
  (`#!case TestCPP65IRWideStrings`).
- **Whether two literals are one object** ([lex.string] p13): a unit's equal literals are one
  string.  Different units' are not, but for those in functions that units share
  ([Assembly Output](output.md#string-literals)).

A wide string is laid out as its elements, the low byte first, ended by a whole zero element.
`L"ab"[1]` is 98 (`#!case WideString`).  `#!case TestCPP65IRWideStrings` and
`#!case TestCPP816WideStrings` run the same program on each processor: `L`, `u` and `U` strings in
globals, locals and through pointers; `u"\U0001F600"` as the pair `0xD83D 0xDE00`; an array longer
than its string filled with zeros; and `L"p" "q"` joined.  A string initialises only an array of its
own element type: `char a[] = L"x"`, `wchar_t a[] = "x"` and `char a[3] = u"x"` are refused, and so
is an escape too large for the elements (`u"\x10000"`).

A string's elements can't be changed: they are `const`.  A string converted to `char*`, which
C++14 refuses, is taken, with a warning only when one is asked for
([Diagnostics](diagnostics.md#string-literals-as-char-pointers)).

### Raw strings

<!-- tests
LexRawStrings LexRawStringDelimiterTooLongRefused LexRawStringDelimiterSpaceRefused
TestCppTokeniserRawStrings TestCPP65IRRawStrings TestCPP816RawStrings
-->

A raw string, `R"delimiter(characters)delimiter"`, holds its characters as they are written: no
escape is one, and new-lines, quotes and backslashes are characters of it ([lex.string] p2 to p4).
It ends at the first `)` followed by its delimiter and a `"`, so `R"x(a)"b)x"` is `a)"b`
(`#!case LexRawStrings`).  It takes the prefixes `u8R`, `uR`, `UR` and `LR`, and a user-defined
suffix.  A trigraph and a line splice in it are not replaced ([lex.pptoken] p3): `R"(\` then a
new-line is a backslash and a new-line.

A new-line in a raw string is one `'\n'`, however the source ends its lines: a carriage return and a
line feed are one `'\n'` (`#!case TestCPP65IRRawStrings`, `#!case TestCPP816RawStrings`).  A wide
raw string's characters are their code points, so `LR"(é\)"` is `0xE9` and `\`.

A raw string is one token whatever it holds: a `//`, a `/*`, a `"`, a line splice and a line that
looks like a directive are characters of it, and the lines after it are counted from its last
(`#!case TestCppTokeniserRawStrings`).  It may be in a macro's body or an argument; `#` makes a
string of it with its quotes and backslashes escaped and each new-line `\n`; `##` can make one (`R`
and `"(g)"`).  `R` alone, or `R` then a space and a string, is a name and a string.  In lines an
`#if` skips, a raw string's lines are skipped with it, and one that doesn't end takes only its own
line.

The delimiter is at most 16 characters, none of them a space, `(`, `)`, `\`, a tab, a vertical tab,
a form feed or a new-line ([lex.string] p2).  A delimiter of 17 characters, or one with a space, is
refused (`#!case LexRawStringDelimiterTooLongRefused`, `#!case LexRawStringDelimiterSpaceRefused`);
the message says the raw string has no end or its delimiter is not one, at the line it starts on.

### Joining strings

<!-- tests
LexStringConcatenation LexStringConcatenationMixedRefused LexStringConcatenationUtf8WideRefused
LexStringConcatenationUtf8Char16Refused LexStringConcatenationWideChar16Refused
LexStringConcatenationWideChar32Refused
-->

String literals next to each other are one string, joined after their escapes are worked out
([lex.string] p14, [lex.phases] p1.6), so `"\x4" "1"` is the byte 4 then `1`.  A string with no
prefix takes the other's: `u"a" "b"` is a `const char16_t[3]`, `"a" U"b"` a `const char32_t[3]` and
`L"a" "b" L"c"` a `const wchar_t[4]`; `u8"a" "b"` is UTF-8 (`#!case LexStringConcatenation`).  A raw
string joins as any other.

A UTF-8 string next to a wide one is ill-formed ([lex.string] p14): `u8"a" L"b"` is refused
(`#!case LexStringConcatenationUtf8WideRefused`).  Any other two prefixes that differ are joined
only if the implementation supports it; the compiler doesn't, and refuses `u"a" U"b"`
(`#!case LexStringConcatenationMixedRefused`), `u8"a" u"b"`
(`#!case LexStringConcatenationUtf8Char16Refused`), `L"a" u"b"`
(`#!case LexStringConcatenationWideChar16Refused`) and `L"a" U"b"`
(`#!case LexStringConcatenationWideChar32Refused`), as g++ does.

### Boolean and pointer literals

<!-- tests LexBooleanLiterals LexPointerLiteral -->

`true` and `false` are `bool` literals ([lex.bool] p1), 1 and 0 as integers: `true + true` is 2
(`#!case LexBooleanLiterals`).  `nullptr` is the pointer literal, of the type `std::nullptr_t`
([lex.nullptr] p1): it is a null pointer of any pointer type and a null member pointer of any member
pointer type, and `sizeof(nullptr)` is a pointer's 4 bytes on both processors
(`#!case LexPointerLiteral`).

## User-defined literals

<!-- tests
LexUserDefinedLiterals LexUserDefinedWideCharacterLiterals LexUserDefinedRawAndTemplateLiterals
LexUserDefinedLiteralSuffixesDifferRefused LexUserDefinedLiteralNoOperatorRefused
TestCppTokeniserUserLiterals TestCPP65IRUserLiterals TestCPPLexReservedLiteralSuffix
-->

An integer, floating, character or string literal with a name written straight after it, with no
space, is a user-defined literal: the literal and its suffix ([lex.ext] p1).  The suffix is any name
that isn't the literal's own suffix: `10_km`, `0x1F_h`, `1.5_m`, `'a'_c`, `"text"_s` and `u8"w"_w8`
are user-defined literals, and so are `12q`, `1'000uu` and `1e3f_x`, while `1.5f`, `10u`, and
`"s" _s` with its space, are not (`#!case TestCppTokeniserUserLiterals`).  The literal without its
suffix is read as before: its value, or its string's characters.

Each is a call of the literal operator named by its suffix, declared and chosen as
[Overloading](overloading.md) says ([lex.ext] p2 to p6):

- An integer literal calls `operator"" X(unsigned long long)` with its value, or if there is no such
  operator, a raw literal operator `operator"" X(const char*)` with its characters, or a literal
  operator template `operator"" X<'c', ...>()` with them as its arguments
  (`#!case LexUserDefinedLiterals`, `#!case LexUserDefinedRawAndTemplateLiterals`).  `12_i`,
  `0x10_i`, `0b11_i` and `1'0_i` pass 12, 16, 3 and 10; the characters passed are the literal as
  written, prefix and separators too: `0x12_r` gets `"0x12"`, and `1'2_t` three characters.
- A floating literal calls `operator"" X(long double)` with its value, or a raw operator or a
  template with its characters: `1.5e3_r` gets `"1.5e3"`.
- A string calls `operator"" X(const C*, size_t)` with its array and its length without the zero,
  `C` its element type: `"abc"_s` passes 3, `u"ab"_s` the `char16_t` one's 2.  A raw string is a
  string.
- A character literal calls `operator"" X(C)` with the literal as its own type: `'a'_k` the `char`
  one, `L'a'_k` the `wchar_t` one, `u'a'_k` the `char16_t` one and `U'a'_k` the `char32_t` one
  (`#!case LexUserDefinedWideCharacterLiterals`).

A literal with a suffix no literal operator takes is refused: `12_none`
(`#!case LexUserDefinedLiteralNoOperatorRefused`), and `10_km` with no `_km`
(`#!case TestCPP65IRUserLiterals`).

Strings next to each other are joined first, and the suffix one or more of them has is the joined
string's ([lex.ext] p8): `"ab" "cd"_s` and `"ab"_s "cd"` are both `"abcd"_s`
(`#!case LexUserDefinedLiterals`).  Two different suffixes are refused, `"x"_a "y"_b`
(`#!case LexUserDefinedLiteralSuffixesDifferRefused`, `#!case TestCPP65IRUserLiterals`).

A name touching the end of a string is a suffix in C++14, so `"%"PRId64` is one user-defined literal
and the macro [`PRId64`] is not replaced.  As g++ has it, the compiler replaces a macro written that
way unless its name starts with `_`: `"%"PRId64` is `"%" "lld"`, while `"%"_fmt` is a user-defined
literal even if `_fmt` is a macro (`#!case TestCppTokeniserUserLiterals`).  `##` makes a suffix as
writing it does: pasting `"x"` and `_s` gives `"x"_s`.

Suffixes that don't start with `_` are reserved to the standard library ([usrlit.suffix]): the
compiler doesn't refuse them, so `12q` is refused only if no `operator"" q` is declared, and with
one it calls it (`#!case TestCPPLexReservedLiteralSuffix`).  `__cpp_user_defined_literals` is not
defined, though the compiler has them.

## Preprocessing directives

<!-- tests CppDirectiveForms CppNonDirectiveRefused TestPreprocessorPositionErrorsFail -->

A directive is a line whose first token is `#` (or `%:`), with only spaces, tabs or comments before
it, and it ends at the line's end ([cpp] p1, p4): `  #  define`, a tab then `#define`, and
`# /* a comment */ define` are directives, and one continued by a backslash goes on to the next line
(`#!case CppDirectiveForms`).  The tokens of a directive are not macro replaced unless its section
says they are ([cpp] p6).

The directives are `#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`, `#endif`, `#include`,
`#include_next`, `#define`, `#undef`, `#line`, `#error`, `#warning` and `#pragma`, and `#` alone,
the null directive, which does nothing ([cpp.null] p1).  A `#` that ends the file is a null
directive too (`#!case TestPreprocessorPositionErrorsFail`).

A `#` line with a name no directive has is a non-directive, to which C++14 gives no meaning ([cpp]
p1, p2).  The compiler refuses it: `#frobnicate` is `Unknown directive #frobnicate`
(`#!case CppNonDirectiveRefused`).  In a group an `#if` skips it is nothing
([Conditional inclusion](#conditional-inclusion)).  g++'s `#ident`, `#sccs`, `#import` and
`#!text #assert` are non-directives here.

`#include_next` and `#warning` are not C++14's: they are g++'s, and are below.

## Conditional inclusion

<!-- tests
CppConditionalBasics CppConditionalSkippedGroups CppConditionalCommentsAfterDirectives
CppConditionalNoExpressionRefused CppConditionalUnterminatedRefused
CppConditionalEndifWithoutIfRefused CppConditionalElseAfterElseRefused
CppConditionalElifAfterElseRefused CppConditionalIfdefNoNameRefused
CppConditionalIfdefExtraTokensRefused CppConditionalElseExtraTokensRefused
CppConditionalEndifExtraTokensRefused TestPreprocessorConditionals TestPreprocessorBlockSkipping
TestPreprocessorSkippedConditionals TestPreprocessorParentheses
-->

`#if`, `#ifdef` and `#ifndef` start a conditional, `#elif` and `#else` divide it into groups, and
`#endif` ends it ([cpp.cond] p1).  The first group whose condition is true is kept, or the `#else`
group if none is; the others are skipped ([cpp.cond] p6).  `#ifdef X` is `#if defined X`, and
`#ifndef X` `#if !defined X` ([cpp.cond] p5).  Conditionals nest, and a macro defined or undefined
in a kept group is defined from there (`#!case CppConditionalBasics`,
`#!case TestPreprocessorConditionals`, `#!case TestPreprocessorBlockSkipping`).

In a skipped group only the directive names are read, to find where the conditional ends ([cpp.cond]
p6): its `#if`s are not worked out, an unknown directive, an `#error`, a `#warning`, a `#define` and
an `#include` of a missing file are nothing, and lines that aren't C++ are skipped whatever they
hold (`#!case CppConditionalSkippedGroups`, `#!case TestPreprocessorSkippedConditionals`).  Once a
group has been kept, the `#elif`s after it are not worked out, so `#elif 1 / 0` there is not an
error.

Refused, each a conditional that isn't one ([cpp] p1, [cpp.cond] p1):

| Program | Case |
|---|---|
| `#if` with no expression | `#!case CppConditionalNoExpressionRefused` |
| `#if` with no `#endif` before the file's end | `#!case CppConditionalUnterminatedRefused` |
| `#endif`, `#else` or `#elif` with no `#if` | `#!case CppConditionalEndifWithoutIfRefused` |
| A second `#else`, or an `#elif` after `#else` | `#!case CppConditionalElseAfterElseRefused`, `#!case CppConditionalElifAfterElseRefused` |
| `#ifdef` with no name, or with more than one | `#!case CppConditionalIfdefNoNameRefused`, `#!case CppConditionalIfdefExtraTokensRefused` |
| Anything after `#else` or `#endif` | `#!case CppConditionalElseExtraTokensRefused`, `#!case CppConditionalEndifExtraTokensRefused` |

A comment after `#ifdef`'s name, `#else` or `#endif` is white space, and is not anything after them,
a `/*` comment over two lines too (`#!case CppConditionalCommentsAfterDirectives`).  A conditional
begun in a header ends in that header.

`defined` and the `__has_` operators may be in brackets and joined by `&&`, `||` and `!` as any
other operand: `#if (defined _M_ARM || defined X) && !defined Y`
(`#!case TestPreprocessorParentheses`).

### What `#if` works out

<!-- tests
CppConditionalArithmetic CppConditionalDivisionByZeroRefused CppConditionalAssignmentRefused
CppConditionalFloatingRefused CppConditionalStringRefused TestPreprocessorConditionalArithmetic
TestPreprocessorConditionalIntegerSuffixes TestPreprocessorConditionalUniversalCharacterNames
TestPreprocessorOperatorPrecedence TestPreprocessorNegativeExpression
TestPreprocessorDefineEvaluateToZero TestPreprocessorExistingEmpty TestPreprocessorRedefinedEmpty
TestPreprocessorSimpleEmpty TestPreprocessorBrackettedEmpty
-->

An `#if`'s or `#elif`'s tokens are worked out in this order ([cpp.cond] p4):

1. `defined X`, `defined ( X )` and the `__has_` operators are replaced by their values.
2. Macros are replaced, as in the rest of the file.
3. Any `defined` or `__has_` operator the macros made is replaced by its value.  C++14 leaves a
   `defined` made by a macro undefined; the compiler works it out, as g++ does.
4. Each name left, a keyword too, is 0, except `true`, which is 1, and `false`; an `and`, `or`,
   `not` or other alternative token is its operator.
5. The expression is worked out as an integer constant expression.

So a name that isn't a macro is 0: `NOT_DEFINED > 1` is false
(`#!case TestPreprocessorDefineEvaluateToZero`).

The compiler differs from C++14 in two ways here.  A macro defined as nothing is 0 in `#if`, where
C++14 replaces it by nothing: with `EMPTY` defined empty, `#if EMPTY` is false and
`#if EMPTY > 1997L` is `#if 0 > 1997L`, false, where C++14 has `#if > 1997L`, which isn't an
expression (g++ refuses it).  A macro that is such a macro's name is 0 the same way:
`#if REEMPTY > 1996`, `REEMPTY` being `EMPTY` (`#!case TestPreprocessorExistingEmpty`,
`#!case TestPreprocessorRedefinedEmpty`, `#!case TestPreprocessorMacroSubstitution`).

And a name that isn't a macro, followed by parentheses, is 0 with its parentheses, as if it were an
unknown function-like macro.  With no `NONE` or `FUNC` defined, `#if NONE(1)` and
`#if FUNC(X_TOKE | Y_TOKE)` are false where C++14 has `0(1)`, which isn't an expression
(`#!case TestPreprocessorSimpleEmpty`, `#!case TestPreprocessorBrackettedEmpty`).  This lets a
header ask `__has_feature(x)`-like questions of names the compiler doesn't define.

The arithmetic is that of [`intmax_t`] and [`uintmax_t`], 64 bits on both processors, whatever the
processor's `int` ([cpp.cond] p4).  A literal is [`intmax_t`], or [`uintmax_t`] with `u` or if
[`intmax_t`] doesn't hold it.  So `0x7FFFFFFFFFFFFFFF > 0x7FFFFFFF` and `-1 > 0u` are true, and
`18446744073709551615u == -1` (`#!case CppConditionalArithmetic`,
`#!case TestPreprocessorConditionalArithmetic`).

The operators are C's, with C's precedence: the unary `+ - ~ !`, `* / %`, `+ -`, `<< >>`, the
comparisons, `== !=`, `&`, `^`, `|`, `&&`, `||` and `?:`, and brackets
(`#!case TestPreprocessorOperatorPrecedence`, `#!case TestPreprocessorNegativeExpression`).  `&&`,
`||` and `?:` don't work out the operand they don't need: `#if 1 || (1 / 0)` and `#if 0 && (1 / 0)`
are good.  A signed result that overflows 64 bits wraps (`0x7FFFFFFFFFFFFFFF + 1 < 0` is true),
where C++14 makes the expression not a constant; g++ does the same, with a warning.

Integer literals take the same suffixes as in code, `ll`, `LLU` and the Microsoft compiler's `i64`
and `ui64` among them, and `'` between digits (`#!case TestPreprocessorConditionalIntegerSuffixes`).
A character literal is the value it has in code ([cpp.cond] p4 leaves whether the two agree to the
implementation): `'\xFF'` is -1 (`char` is signed), `'AB'` is `0x4142`, `L'\xFFFF'` and `u'\x8000'`
are positive 16 bit values, `U'\xFFFFFFFF'` is 4294967295, and `u8'a'` is 97
(`#!case TestPreprocessorConditionalArithmetic`).  A character is the same in UTF-8 or as a
universal character name: `'\u0041'` is 65, `u'\u00E9'` is `0xE9`, and the narrow `'\u00E9'` is
`0xC3A9` (`#!case TestPreprocessorConditionalUniversalCharacterNames`).

Refused: a division or remainder by zero that is worked out
(`#!case CppConditionalDivisionByZeroRefused`); an assignment
(`#!case CppConditionalAssignmentRefused`); a floating literal
(`#!case CppConditionalFloatingRefused`); a string (`#!case CppConditionalStringRefused`); a
user-defined literal; and tokens left after the expression.  The message quotes the expression after
replacement:
`Cannot evaluate "10_km".  User-defined literal in a preprocessor expression at column 6.`

### `defined` and the `__has_` operators

<!-- tests
TestPreprocessorHasInclude TestPreprocessorHasCPPNameSpaceAttribute TestPreprocessorHasCppAttribute
TestPreprocessorHasOperators
-->

`defined X` and `defined ( X )` are 1 if `X` is a macro, else 0 ([cpp.cond] p1).  Besides it the
compiler has these, each written with its argument in brackets, each defined (so `#ifdef` and
`defined` find it) though none is a macro:

| Operator | Value |
|---|---|
| `__has_include(<h>)`, `__has_include("h")` | 1 if `#include` of the same would find a file, else 0 (`#!case TestPreprocessorHasInclude`) |
| `__has_include_next(...)` | The same for `#include_next` ([below](#include_next)) |
| `__has_cpp_attribute(name)` | The year and month of a standard attribute, or 0 |
| `__has_builtin(x)`, `__has_feature(x)`, `__has_extension(x)`, `__has_attribute(x)` | 0, for every `x` |

`__has_include` is C++17's and `__has_cpp_attribute` the C++ committee's SD-6 (C++20's); neither is
in C++14.  `__has_cpp_attribute` knows the standard attributes, as the name alone or spelled
`__name__`: `noreturn` and `carries_dependency` are 200809, `deprecated` 201309, and `fallthrough`,
`nodiscard` and `maybe_unused` 201603 (`#!case TestPreprocessorHasCppAttribute`).  Each is taken in
code, and only `deprecated` does anything ([Extensions](extensions.md#attributes)).  Anything else
is 0: a name with a namespace (`gnu::noreturn`, `name_space::known_semantics`), an attribute the
compiler doesn't know (`likely`), and brackets that hold more than one name or none
(`#!case TestPreprocessorHasCPPNameSpaceAttribute`).

`__has_builtin` and the other three g++ and Clang operators are always 0
(`#!case TestPreprocessorHasOperators`), so a header that asks them uses its portable code
([Extensions](extensions.md#asking-the-preprocessor)).

## Source file inclusion

<!-- tests CppInclude CppIncludeMissingRefused CppIncludeNoHeaderRefused -->

`#include <h>` and `#include "h"` are replaced by the whole of the file `h` names ([cpp.include] p2,
p3).  A header may be named by macros: if what follows `#include` is neither form, its macros are
replaced and it must then be one ([cpp.include] p4); `#define HEADER <stddef.h>` then
`#include HEADER` includes it (`#!case CppInclude`).  A `<h>` made of several tokens is spelled as
they are, with a space where one was between them (how they are joined is the implementation's,
[cpp.include] p4).  In `"h"` a backslash is a character of the name, not an escape, and either `/`
or `\` separates directories.

A file that isn't found is refused, `Could not include file "no_such_header_file.h"`
(`#!case CppIncludeMissingRefused`), and so is an `#include` that names nothing
(`#!case CppIncludeNoHeaderRefused`).

An `#include` can be anywhere a directive can, inside a namespace or a function too: the file's
text is put where the `#include` is.  The included file's directives work as they would in the
unit, but a conditional must end in the file it starts in.

### Where a file is looked for

<!-- tests
TestPreprocessorCollapseIncludePath TestPreprocessorParentIncludes TestPreprocessorOutsideIncludes
TestPreprocessorNonHeaderIncludes TestPreprocessorHeaderNames
-->

How a header is found is the implementation's ([cpp.include] p2, p3).  A build has a list of include
directories, in order; [Compile Options](options.md#units-include-directories-and-defines) says how
a project gives them.  A solution's build searches Libc65's directory first, then the include
directories of Libc65's project, then each project's own directory and its include directories, the
projects in the solution's order.  `hcp65build`'s plain command line searches its `-I` directories
in the order given ([Building Programs](../building.md)).  After all of these comes the directory of
the unit's own project.

- **`#include "h"`** is first looked for beside the file that includes it, then beside the file
  that included that one, and so on out to the unit, as the Microsoft compiler looks.  Then it is
  looked for as `<h>` is.
- **`#include <h>`** is looked for in each include directory in turn, by its path from the
  directory (`#include <BaseLib/Chars.h>`); the first that has it is used.

A name's `.` parts and `dir/..` pairs are taken out first, so `"Sub/../Engine.h"` and `"./Engine.h"`
are `Engine.h` (`#!case TestPreprocessorCollapseIncludePath`).

A quoted name that goes up from the including file's directory finds the file in the include
directory that holds both: `"../Engine.h"` and `"..\Engine.h"` from `Lib/Sub/User.cpp` are
`Lib/Engine.h` (`#!case TestPreprocessorParentIncludes`).  A quoted name may go up out of every
include directory (`"../Lib/Engine.h"` from `Tool/Tool.cpp`, with only `Tool` an include directory),
or be included from a file in none of them.  Then it is looked for on the disk from the including
file's directory.  The file found is the same header as the include directory's, for `#pragma once`
too (`#!case TestPreprocessorOutsideIncludes`).

A full path, quoted or in `<>` (`"D:\Work\File.h"` on Windows, `"/home/me/File.h"` on Linux), is
that file wherever it is, and is looked for nowhere else (`#!case TestCPPLexFileAndTimestamp`).

An include directory's headers are its files with no extension (`<vector>`) and those ending `.h`,
`.hh`, `.hpp`, `.hxx`, `.inl` or `.rh`.  Any other file is found too, on the disk, when an
`#include` names it: `#include "Sub/Impl.cpp"` and `<Notes.txt>` include them
(`#!case TestPreprocessorNonHeaderIncludes`, `#!case TestPreprocessorHeaderNames`).  Names match a
file's in case on Linux, and whatever their case on Windows, as the system's file names do
([cpp.include] p5 lets case be ignored).

The `<>` and `""` forms search the same include directories; only the quoted one looks beside
the including files first.  A header found in Libc65's directory is a system header, for which
some warnings aren't given ([Diagnostics](diagnostics.md#warnings)).  If a quoted search fails
the file isn't found: there is no other place to look.

### `#include_next`

<!-- tests TestPreprocessorIncludeNext -->

`#include_next <h>` and `#include_next "h"`, g++'s, look for `h` only in the include directories
after the one the current header was found in, so a header can include the header of the same name
it stands in front of.  `__has_include_next` asks the same question
(`#!case TestPreprocessorIncludeNext`).  In the unit's own file, which no include directory found,
both search every include directory, as `#include <h>` does.

### Including a header twice

<!-- tests TestPreprocessorPragmaOnce TestPreprocessorIncludeInNamespace
TestCPPLexPragmaOnceInUnit -->

A header is read again each time it is included, unless it has `#pragma once`, which makes the first
time the only one (`#!case TestPreprocessorPragmaOnce`).  An include guard, `#if !defined(GUARD_H)`
around the header, makes the later times empty: a guarded header that includes itself, or that is
included again inside a namespace, adds nothing (`#!case TestPreprocessorIncludeInNamespace`).
`#pragma once` in the unit's own file, which no `#include` reads, does nothing, and gives no message
(`#!case TestCPPLexPragmaOnceInUnit`).

## Macro replacement

<!-- tests
CppMacroObjectLike CppMacroFunctionLike CppMacroEmptyArguments CppMacroWrongArgumentCountRefused
CppMacroTooManyArgumentsRefused CppMacroUnterminatedCallRefused CppMacroRedefinedDifferentlyRefused
CppMacroDefinedRefused CppMacroDuplicateParameterRefused CppMacroNoNameRefused
TestPreprocessorSimple TestPreprocessorSimpleReplacement TestPreprocessorStringReplacement
TestPreprocessorReplacement TestPreprocessorExactDefine TestPreprocessorDefineBrackettedOmmitted
TestPreprocessorMultiLineArguments
-->

`#define NAME tokens` defines an object-like macro: each later `NAME` is replaced by the tokens, its
replacement list ([cpp.replace] p9).  A macro defined as nothing is replaced by nothing
(`#!case CppMacroObjectLike`, `#!case TestPreprocessorSimple`).  A name is replaced only whole: with
`#define floa ...`, `float` is unchanged (`#!case TestPreprocessorExactDefine`), and with
`#define SIX 6`, `SIX_` is another name.

`#define NAME(a, b) tokens`, with the `(` straight after the name, defines a function-like macro
([cpp.replace] p10).  A use of its name followed by `(` is a call, which goes on to the matching
`)`, over lines if it must; its arguments are split at commas outside brackets, so
`FIRST((1, 2), 3)` has two arguments (`#!case CppMacroFunctionLike`).  The name without a `(` after
it isn't a call and stays as it is: `int F = 5;` beside a macro `F(x)`
(`#!case TestPreprocessorDefineBrackettedOmmitted`).  An argument may be empty: `SECOND(, 1)` and
`WRAP()` (`#!case CppMacroEmptyArguments`).  Each parameter in the replacement list is replaced by
its argument, whose own macros have been replaced first ([cpp.subst] p1,
`#!case TestPreprocessorSimpleReplacement`, `#!case TestPreprocessorReplacement`).

The replacement list's spacing goes with it: tokens that had space between them in the `#define`
have one space between them where it is used, and the white space before and after the list is not
part of it ([cpp.replace] p7).  A comment in a `#define` is white space: `SPACED  1 +   2` and
`SPACED 1 /* a comment */ + 2` are the same definition (`#!case CppMacroObjectLike`).  String and
character literals in a replacement list keep their spelling, `//` and `/*` in them too
(`#!case TestPreprocessorStringReplacement`, `#!case TestPreprocessorReplacement`).

C++14 leaves undefined a line in a call's arguments that would be a directive ([cpp.replace] p11).
The compiler acts on the directive, as g++ and the Microsoft compiler do: a `#define` between `(3,`
and `FOUR)` defines `FOUR` before the argument is read
(`#!case TestPreprocessorMultiLineArguments`).

Refused ([cpp.replace] p1 to p6, p10):

| Program | Case |
|---|---|
| A call with fewer or more arguments than parameters: `ADD(1)` of `ADD(a, b)` | `#!case CppMacroWrongArgumentCountRefused` |
| Commas in braces in an argument, which braces don't hold: `ONE({1, 2})` | `#!case CppMacroTooManyArgumentsRefused` |
| A call with no `)`: `ID(1;` | `#!case CppMacroUnterminatedCallRefused` |
| A macro defined again differently, by its tokens or its parameters | `#!case CppMacroRedefinedDifferentlyRefused` |
| `#define defined` | `#!case CppMacroDefinedRefused` |
| Two parameters of one name: `F(a, a)` | `#!case CppMacroDuplicateParameterRefused` |
| `#define` with no name | `#!case CppMacroNoNameRefused` |
| A parameter list that isn't names and commas, `...` last: `F(a,`, `F(a b)`, `F(..., a)`, `F(1)` | `#!case TestPreprocessorErrors` |

A macro may be defined again the same, its tokens and their spacing the same, spaces of any length
being one ([cpp.replace] p1, p2, `#!case CppMacroObjectLike`).  `#define defined` is undefined in
C++14 ([cpp.predefined] p4); the compiler refuses it.  A keyword may be a macro's name
([Keywords](#keywords)).

### Variadic macros

<!-- tests
CppMacroVariadic CppMacroVariadicNeedsArgumentRefused CppMacroVaArgsOutsideRefused
TestPreprocessorSimpleVariadic TestPreprocessorComplexVariadic TestPreprocessorRedefinedVariadic
TestPreprocessorStandardExample7 TestCPPLexVaOptIsAName
-->

A function-like macro whose last parameter is `...` takes any number of arguments after its named
ones; they are one argument, with their commas, which `__VA_ARGS__` in the replacement list stands
for ([cpp.replace] p12, [cpp.subst] p2): `SUM(1, 2, 3)` is `Sum(1, 2, 3)`, `SUM()` is `Sum()`, and
`#__VA_ARGS__` is `"a, b,c"` with the spacing of the call (`#!case CppMacroVariadic`,
`#!case TestPreprocessorStandardExample7`).

A call needs more arguments than the macro's named parameters ([cpp.replace] p4), though the last
may be empty: `FIRST_REST(4,)` is good, `FR(1)` of `FR(a, ...)` is refused
(`#!case CppMacroVariadicNeedsArgumentRefused`).  C++20 allows leaving out the comma; C++14 and the
compiler don't, and the message says to put one.  `__VA_ARGS__` is refused anywhere but a variadic
macro's replacement list ([cpp.replace] p5, `#!case CppMacroVaArgsOutsideRefused`).

The compiler takes two of g++'s forms besides, with no message, though C++14 has no such forms:

- A named variadic parameter, `args...`, which the replacement list names instead of `__VA_ARGS__`:
  `CHECK1(x, a...)` (`#!case TestPreprocessorComplexVariadic`,
  `#!case TestPreprocessorSimpleVariadic`).  C++14 refuses the parameter list.
- `, ## __VA_ARGS__` (or `, ## args`), whose comma goes when the variable arguments are empty:
  `GNU(fmt, ...)` as `printf(fmt, ## __VA_ARGS__)` makes `GNU("a",)` `printf("a")`
  (`#!case TestPreprocessorStandardExample7`).  The comma goes for an empty argument written, as
  here, too, where C++14 pastes the comma to nothing and keeps it, and g++ keeps it as well (g++
  drops it only when the argument is left out): with `G(a, ...)` as `X(a , ## __VA_ARGS__)` and
  `X(...)` as `#__VA_ARGS__`, `G(1,)` is `"1"` here and `"1 ,"` in C++14.

A variadic macro defined again is checked as any other (`#!case TestPreprocessorRedefinedVariadic`).
C++20's `__VA_OPT__` is not there: it is a name like any other, which a function may have, and a
macro's replacement list may name (`#!case TestCPPLexVaOptIsAName`).

### `#` operator

<!-- tests
CppStringize CppStringizeNotParameterRefused TestPreprocessorHashedArgumentExpansion
TestPreprocessorStandardExample4
-->

In a function-like macro's replacement list, `#` and a parameter is a string of the parameter's
argument as it was written, its macros not replaced ([cpp.stringize] p2, [cpp.subst] p1):
`STR(FOUR)` is `"FOUR"`, and `XSTR(FOUR)`, which passes it through another macro first, is `"4"`
(`#!case CppStringize`, `#!case TestPreprocessorHashedArgumentExpansion`).

The string has the argument's tokens with one space wherever there was white space between them, and
none before or after, so `STR(  a   +    b  )` is `"a + b"`; a comment is white space.  A `"` or `\`
in a string or character literal of the argument gets a `\` before it: `STR("x\n")` is `"\"x\\n\""`.
An empty argument is `""` (`#!case CppStringize`, `#!case TestPreprocessorStandardExample4`).

`#` followed by anything but a parameter is refused ([cpp.stringize] p1,
`#!case CppStringizeNotParameterRefused`).  In an object-like macro `#` is a token like any other.

### `##` operator

<!-- tests
CppTokenPasting CppTokenPastingInvalidRefused CppTokenPastingAtEdgeRefused
TestPreprocessorStandardExample5 TestPreprocessorMacroSubstitution
-->

`##` in a replacement list joins the tokens before and after it into one ([cpp.concat] p3): a
parameter next to `##` is its argument as written, not macro replaced ([cpp.concat] p2), and the
token made is then looked at again for macros.  So `CAT(x, y)` is `xy`, `CAT(1, 2)` is `12` and
`CAT(0x, 1F)` is `0x1F`; `CAT(ONE, 0)` is `ONE0` while `XCAT(ONE, 0)` is `10`; and `CAT(A, B)` is
the macro `AB` (`#!case CppTokenPasting`, `#!case TestPreprocessorMacroSubstitution`).  An empty
argument next to `##` leaves the other token, and two leave nothing
(`#!case TestPreprocessorStandardExample5`).  `# ## #` makes a `##` token that is no operator
(`#!case CppTokenPasting`).

`##` first or last in a replacement list is refused ([cpp.concat] p1,
`#!case CppTokenPastingAtEdgeRefused`).  A join that makes no single token, `x` and `+`, is
undefined in C++14 ([cpp.concat] p3); the compiler refuses it, as g++ does
(`#!case CppTokenPastingInvalidRefused`).  In which order several `#` and `##` are done C++14 leaves
unspecified; the compiler does them left to right.

### Rescanning

<!-- tests CppRescan TestPreprocessorStandardExample3 -->

A macro's replacement, its arguments put in, is looked at again for macros, with the rest of the
file after it ([cpp.rescan] p1).  A macro's own name met while it is being replaced is not replaced,
then or later ([cpp.rescan] p2): `#define x (4 + x)` makes `x` `(4 + x)`, and
`#define AGAIN AGAIN + 1` makes `AGAIN` `AGAIN + 1` (`#!case CppRescan`).  A function-like macro's
name at the end of a replacement takes its arguments from what follows the call: `ID(ID2)(8)` is 8
and `OBJ(3)`, `OBJ` being `ID`, is 3; `f(2)`, with `f(a)` `a * g` and `g(a)` `f(a)`, stops at the
second `f` (`#!case CppRescan`, `#!case TestPreprocessorStandardExample3`).  What a replacement
makes is never a directive, even if it looks like one ([cpp.rescan] p3).

### `#undef`

<!-- tests CppUndef CppUndefNoNameRefused CppUndefNumberRefused -->

A macro lasts until `#undef` names it or the unit ends ([cpp.scope] p1).  `#undef X` ends it, and it
may then be defined again differently; `#undef` of a name that isn't a macro does nothing
([cpp.scope] p2, `#!case CppUndef`).  `#undef` with no name, or with what isn't a name (`#undef 5`),
is refused (`#!case CppUndefNoNameRefused`, `#!case CppUndefNumberRefused`).

## `#line`

<!-- tests
CppLine CppLineZeroRefused CppLineNotNumberRefused TestPreprocessorLine TestPreprocessorLineErrors
-->

`#line N` makes the next line's number `N`, and `#line N "name"` makes the file's name `name` too,
for `__LINE__`, `__FILE__` and every message after it ([cpp.line] p3, p4); a name stays until
another is given (`#!case CppLine`, `#!case TestPreprocessorLine`,
`#!case TestPreprocessorLineErrors`).  What follows `#line` may be made by macros ([cpp.line] p5):
`#line LINE_NUMBER`.  A line written after it counts on from it, so a `__LINE__` on the next line
but one is `N + 1`.  Messages about the lines before the `#line` are not changed.

`#line 0` and a number past 2147483647 are undefined in C++14 ([cpp.line] p3); the compiler refuses
both (`#!case CppLineZeroRefused`).  A `#line` that isn't a number, or whose name isn't in quotes
(`#line 5 Name`), is refused (`#!case CppLineNotNumberRefused`, `#!case TestPreprocessorLine`).

## `#error` and `#warning`

<!-- tests CppErrorRefused TestCPPLexHashWarning -->

`#error tokens` refuses the program, with the tokens as the message ([cpp.error] p1,
`#!case CppErrorRefused`).  `#warning tokens`, g++'s and C++23's, is a warning with the tokens, and
the unit goes on.  Neither does anything in a skipped group (`#!case TestCPPLexHashWarning`).

## Pragmas

<!-- tests CppPragmas TestPreprocessorPragmaPack TestCPPLexPragmaNotExpanded -->

`#pragma tokens` does what the implementation gives it ([cpp.pragma] p1), and a pragma it doesn't
know is ignored (`#!case CppPragmas`).  The compiler acts on two:

- `#pragma once`, in a header: [Including a header twice](#including-a-header-twice).
- `#pragma pack(...)`, which limits the alignment of the members of the classes defined after it
  ([Extensions](extensions.md#pragma-pack)).  The preprocessor passes it to the parser as the
  Microsoft compiler's `__pragma(pack(...))`, on the directive's line, its numbers whole (`0x10` is
  one token) (`#!case TestPreprocessorPragmaPack`).  It is only kept for the HCP65's two processors;
  when the IDE checks code for the host it is dropped.

Every other pragma is ignored: `#pragma warning(...)`, `#pragma GCC ...`, `#pragma STDC ...` and
names no compiler knows.  A pragma's tokens are not macro replaced: with `PACK` a macro of
`pack(1)`, `#pragma PACK` is a pragma no compiler knows, and packs nothing
(`#!case TestCPPLexPragmaNotExpanded`).

`_Pragma("tokens")` is the same as a `#pragma` line in C++14 ([cpp.pragma.op]), and can be made by a
macro.  The compiler takes it anywhere, in a macro's replacement too, and ignores it, whatever it
holds (`#!case CppPragmas`): `_Pragma("once")` and `_Pragma("pack(1)")` do nothing, where
`#pragma once` and `#pragma pack(1)` do.  The Microsoft compiler's `__pragma(...)` is read by the
parser, not the preprocessor: `__pragma(pack(...))` packs as `#pragma pack` does.

## Predefined macros

<!-- tests
CppPredefinedMacros TestPreprocessorPredefinedMacros TestPreprocessorFeatureMacros
TestPreprocessorDefaultNewAlignment TestCPP65TargetsDefaultNewAlignment TestCPP65TargetsStdc
TestCPPLexRedefinePredefinedMacros TestCPPLexFileAndTimestamp
-->

The compiler defines these macros in every unit ([cpp.predefined] p1):

| Macro | W65C816 | 65C64 |
|---|---|---|
| `__cplusplus` | `201402L` | `201402L` |
| `__FILE__` | The current file's name, a string | as the W65C816 |
| `__LINE__` | The current line's number | as the W65C816 |
| `__DATE__` | The date of compiling, `"Mmm dd yyyy"` | as the W65C816 |
| `__TIME__` | The time of compiling, `"hh:mm:ss"` | as the W65C816 |
| `__STDC__` | `1` | `1` |
| `__STDC_HOSTED__` | `1` | `1` |
| `__STDCPP_DEFAULT_NEW_ALIGNMENT__` | `8U` | `8U` |
| `__cpp_binary_literals` | `201304` | `201304` |
| `__cpp_digit_separators` | `201309` | `201309` |
| `__cpp_hex_float` | `201603` | `201603` |
| `__cpp_raw_strings` | `200710` | `200710` |
| `__cpp_unicode_characters` | `200704` | `200704` |
| `__cpp_unicode_literals` | `200710` | `200710` |
| `__cpp_exceptions` | `199711`, if exceptions are compiled | as the W65C816 |
| `__COUNTER__` | 0, then one more each time it is used | as the W65C816 |
| `__TIMESTAMP__` | The time of compiling, `"Ddd Mmm dd hh:mm:ss yyyy"` | as the W65C816 |
| `__W65C816__` | `1` | not defined |
| `__65C64__` | not defined | `1` |
| `__LIBC65__` | `1` | `1` |
| `__W65C816_ASSEMBLY__` | `1`, if the assembly units are built | not defined |

`#!case CppPredefinedMacros` checks C++14's six; `#!case TestPreprocessorPredefinedMacros` their
values, and `__COUNTER__`'s.  The build defines one more, for its machine (below).

- **`__cplusplus`** is `201402L`, C++14, in C sources too ([Extensions](extensions.md#c-sources)).
- **`__FILE__`** is the presumed name of the current file: in a header, the header's; otherwise the
  file's path as the compiler opened it (`"Predefined.cpp"` for a unit given by that name), with its
  backslashes and quotes escaped; after `#line N "name"`, `"name"` as written.  A header included by
  its full path has that path (`#!case TestCPPLexFileAndTimestamp`).
- **`__LINE__`** is the presumed line number, an integer.  Used in a macro's replacement list it is
  the line of the outermost macro name written in the source, even when the call's arguments run
  over several lines, as g++ has it: `int c = M(` on line 6, its arguments on line 8, gives 6
  (`#!case TestPreprocessorPredefinedMacros`).
- **`__DATE__`** and **`__TIME__`** are the local date and time the unit is preprocessed, the
  day's first digit a space below 10: `"Dec  6 2026"`, `"14:05:09"`.  C++14 has them constant
  through a unit ([cpp.predefined] p3); each use reads the clock, so a unit preprocessed over a
  second's change can see two times.
- **`__STDC_HOSTED__`** is 1, which says the implementation is hosted, with C++14's whole
  library.  It isn't: Libc65 has the C library and every freestanding C++ header, but not the rest
  of the standard library ([Supported C++](../language.md#what-isnt-supported-yet)).
- **`__STDCPP_DEFAULT_NEW_ALIGNMENT__`**, C++17's, is the alignment `operator new` gives: Libc65's
  heap aligns to 8 bytes on both processors, though every type's `alignof` on the W65C816 is 1
  (`#!case TestCPP65TargetsDefaultNewAlignment`).  It is a [`size_t`] on the processors, `8U`, and
  on the host (`#!case TestPreprocessorDefaultNewAlignment`).
- **The feature macros** `__cpp_...` are SD-6's, not C++14's.  The compiler defines those of its
  literals, the tokeniser's: binary literals, digit separators, hexadecimal floats, raw strings, and
  the Unicode character and string literals (`#!case TestPreprocessorFeatureMacros`).  The others,
  `__cpp_user_defined_literals`, `__cpp_lambdas`, `__cpp_constexpr` and the rest, are not defined,
  though the compiler has most of what they name.  `__cpp_exceptions` is defined when the program is
  built with exceptions ([Compile Options](options.md#exceptions)).
- **`__COUNTER__`** and **`__TIMESTAMP__`** are g++'s and the Microsoft compiler's.  `__TIMESTAMP__`
  is the time the unit is compiled, its date `__DATE__`'s, where g++'s is when its file was last
  changed (`#!case TestCPPLexFileAndTimestamp`).
- **The processors' own**: `__W65C816__` or `__65C64__`, `__LIBC65__` on both (the program is
  built against Libc65's headers), and `__W65C816_ASSEMBLY__` when the W65C816 build uses the
  hand written assembly units in place of their C++
  ([Compile Options](options.md#assembly-units-and-the-soft-float)).
- **The machine's**: `__HCP65__` or `__SFT65__`, `1`, isn't the compiler's but the build's, which
  defines the one its platform's machine is (HCP65-IDE's and `hcp65build`'s
  [platforms](../building.md#projects-hcp65-settings)): the HCP65 for `HCP65C816` and `HCP65C64`,
  the SFT board for `SFT65C816`.
- **`__STDC__`** is `1` on both processors, as g++ and clang define it in C++ too, so C code that
  tests it takes the branch it takes with them (`#!case TestCPP65TargetsStdc`).

Not defined: `__STDC_VERSION__`, `__STDC_MB_MIGHT_NEQ_WC__`, `__STDC_ISO_10646__`,
`__STDCPP_STRICT_POINTER_SAFETY__` and `__STDCPP_THREADS__`, which C++14 leaves to the
implementation ([cpp.predefined] p2), and no other compiler's (`__GNUC__`, `_MSC_VER`, `_WIN32`).
`__func__` and `__FUNCTION__` are names, not macros ([Extensions](extensions.md)).

C++14 leaves a `#define` or `#undef` of these undefined ([cpp.predefined] p4).  `#define` of one
differently is refused, as any macro defined again is; `#undef` of one is taken, and the macro is
gone from there (`#!case TestCPPLexRedefinePredefinedMacros`).

When the IDE checks a unit for the host rather than for a processor, the processors' macros are
not defined, `__STDCPP_DEFAULT_NEW_ALIGNMENT__` is the host's (8 or 16), and on Windows the
Microsoft compiler's own (`_MSC_VER`, `_WIN32` and the rest) are defined.

### A project's defines

<!-- tests TestPreprocessorConfigDefines TestPreprocessorConfigDefineWithoutValue -->

A project's own defines, a Visual Studio project's preprocessor definitions or `hcp65build`'s `-D`,
are defined in each of its units before the first line
([Compile Options](options.md#units-include-directories-and-defines)).  Each is `NAME` or
`NAME=VALUE`: `NAME` alone is 1, as `-D NAME` and `/D NAME` are, and `NAME=` is defined as nothing
(`#!case TestPreprocessorConfigDefineWithoutValue`).  One with the name of a predefined macro
replaces it: `__cplusplus=201703L` makes `__cplusplus` `201703L`
(`#!case TestPreprocessorConfigDefines`).

## Preprocessing errors

<!-- tests
TestPreprocessorErrors TestPreprocessorSkipFailedDirectives TestPreprocessorFullPathErrors
TestPreprocessorUnreadableFile
-->

A directive that is wrong refuses the unit, with a message at the directive: an unknown directive,
an `#endif` with no `#if`, an `#include` that finds nothing, an `#if` with no `#endif`, a `#define`
or `#undef` with no name, a bad parameter list, a bad `#line`, and an `#if` that can't be worked out
(`#!case TestPreprocessorErrors`, `#!case TestPreprocessorPositionErrorsFail`).  `#error`'s message
is an error and `#warning`'s a warning.  A unit whose file can't be read is an error, not an empty
unit (`#!case TestPreprocessorUnreadableFile`).

A message names the file it is in by its name, `Same.h (2, 9): ...`; the IDE asks for full paths,
which tell two headers of one name apart (`#!case TestPreprocessorFullPathErrors`).  The compiler
stops preprocessing a unit at its first wrong directive.  The IDE's code model goes on past it
instead, so the rest of the unit is still indexed, and the unit still fails
(`#!case TestPreprocessorSkipFailedDirectives`).

## Implementation limits

<!-- tests TestCPPLexIncludeDepth -->

C++14 lets an implementation limit the sizes of programs, and lists recommended least limits
([implimits]).  The compiler's, for what this page covers:

| Quantity | C++14's recommended least | The compiler's |
|---|---|---|
| `#include` nesting | 256 | 200 files, the unit's own the first: a unit includes 199 headers each in the last, and a 200th header is refused, `#include nested too deeply` (`#!case TestCPPLexIncludeDepth`) |
| Characters of a name that count | 1024 | All of them |
| A raw string's delimiter | 16, a rule rather than a limit | 16 |
| Characters of an integer literal | none | 255; a longer one is refused as too large |
| A literal's value | | 64 bits |
| `#if`'s arithmetic | [`intmax_t`] | 64 bits |
| `#line`'s number | 2147483647 | 2147483647 |
| A hexadecimal escape's digits | no limit | 8 ([Escape sequences](#escape-sequences)) |

The compiler sets no limit of its own on conditionals' nesting, macros' parameters and
arguments, macros defined at once, a line's length or a string's length.  The limits of constant
expressions are on [Compile Options](options.md#constant-expressions).

## Left to the implementation

What C++14 leaves to the implementation in these two clauses, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [lex.phases] p1.1 | How a source file's characters are mapped | UTF-8, kept as it is ([Source files](#source-file)) |
| [lex.phases] p1.2 | What an end of line is | A line feed, a carriage return, or both in either order |
| [lex.header] p2 | What a quote, a backslash or a comment in a header's name means | [Source file inclusion](#source-file-inclusion) |
| [lex.ccon] p1, p2 | The value of a literal of more than one character, narrow or wide | [Character literals](#character-literals) |
| [lex.ccon] p3 | An escape that isn't one of C++14's | Refused ([Escape sequences](#escape-sequences)) |
| [lex.ccon] p4, p5 | The value of an escape or character too large for its type | Refused |
| [lex.string] p13 | Whether two equal literals are one object | One in a unit ([String literals](#string-literals)) |
| [lex.string] p14 | Joining strings of two different prefixes | Refused |
| [cpp.cond] p4 | A character constant's value in `#if` | [Conditional inclusion](#conditional-inclusion) |
| [cpp.include] p2, p3 | Where `<h>` and `"h"` are looked for | [Source file inclusion](#source-file-inclusion) |
| [cpp.pragma] p1 | What a `#pragma` does | [Extensions](extensions.md#pragmas) |
| [cpp.predefined] p1, p2 | `__STDC_HOSTED__`, `__STDC__` and the macros defined only by some | [Predefined macros](#predefined-macros) |

## Where the compiler differs

It takes what C++14 refuses:

- a decimal literal from `9223372036854775808` without `u`, as an `unsigned long long`
  ([its type](#type-of-an-integer-literal));
- `u8` character literals and hexadecimal floating literals, which are C++17's;
- the Microsoft compiler's integer suffixes, `i8` to `i64`;
- a string literal given to a `char*` ([String literals](#string-literals));
- `#include_next`, `#warning`, `__COUNTER__`, `__TIMESTAMP__` and the `__has_` operators;
- a macro's named variable arguments, and `, ## __VA_ARGS__`.

It gives these another meaning or type:

- A literal of more than one character may be a `long`, and `L'ab'` is an `int`
  ([Character literals](#character-literals)).
- In `#if`, a macro defined as nothing is 0, and so is a name that isn't a macro with its
  parentheses ([Conditional inclusion](#conditional-inclusion)).
- `_Pragma` is read and ignored.
- `__DATE__` and `__TIME__` are read at each use, so a unit can see two times, and `__STDC_HOSTED__`
  is 1 though the library is mostly the freestanding one ([Predefined macros](#predefined-macros)).

## Not supported

- C++17's and C++20's preprocessor: `__VA_OPT__`, and leaving out the comma before an empty
  variable argument.  `__has_include` and `__has_cpp_attribute` are there.
- Characters other than those of names in names: `$` is refused.
- A `u8` literal of a character of more than one byte, and a `u` or `L` one of a character past
  `0xFFFF`: they are refused rather than given an implementation-defined value.
- Joining strings of two different prefixes, which C++14 lets an implementation support.
- `_Pragma` that does anything: it is read and ignored.
