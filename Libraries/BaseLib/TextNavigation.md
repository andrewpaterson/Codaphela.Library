## [`STextRange`]

A range of a text, uiStart to uiEnd (exclusive).  Both are positions: counts of bytes from the start of the UTF-8
text.  [`CTextNavigation::FindOccurrences`] returns ranges, [`CTextEditing::ReplaceRanges`] and
[`CTextEditing::GetBoxRanges`] work in them, and a [`CTextSelectionRanges`] adds them for Extend Selection.

### [`STextRange::uiStart`]

The position of the range's first byte.

### [`STextRange::uiEnd`]

The position just after the range's last byte.  A range whose end is its start is empty: a place in the text.

## [`CTextNavigation`]

Finds characters, lines, words, brackets and comments in a UTF-8 text.  It is given a [`CChars`] once and reads it as
it is at each call, keeping nothing else, so it is never out of date.  Positions go in and positions come out.  A
[`CTextDocument`] has one over its text ([`CTextDocument::GetNavigation`]), and [`CTextEditing`] moves the caret,
selects and edits with it.

Its units:

- **A position** is a count of bytes from the start of the text.  0 is before the first byte and the text's length
  is after the last.
- **A character** is what a caret steps over: a code point of one to four bytes, code points joined by zero width
  joiners (as an emoji made of several is), a carriage return with the line feed after it, or a byte that doesn't
  start valid UTF-8, by itself.  Only a zero width joiner joins: a letter and a combining accent are two characters.
- **A line** ends at a line feed.
- **A column** is a count of characters from the start of a line.  A tab is one column.
- **A word** is a run of letters, digits and underscores.  Every byte that isn't ASCII counts as a letter, so a word
  in any script holds together, and so does a dash or a quotation mark that isn't ASCII with the word beside it.

A word is found in three ways, each for one use.  FindWordLeft and FindWordRight are where a caret goes by words: a
run of spaces is a word there, line ends are spaces, and any other character is a word by itself.  FindWordAround is
the word a double click selects: the same, but a run of spaces and tabs stays on its line.  FindWordOver is the word
Extend Selection grows to: only a run of letters, digits and underscores, so from spaces or punctuation Extend
Selection goes on to the next thing around.

The brackets are `(`, `[` and `{` and what closes them.  Brackets, quotes and comments are read as characters, not as
a language: a bracket in a string or in a comment is paired like any other.

The functions that take a range return false for one that is backwards or past the text's end, and the others take a
position past the end as the end, or answer that nothing is there.  Four don't.  FindClosingBracket and
FindOpeningBracket read the byte they are given without a check, and FindLineIndent and FindColumn give a line start
past the end back as it is.  Nothing checks that a position is at the start of a character: FindCharacterStart gives the
start of the character that a position may be inside of.

The five character tests are static, and the HCP65 IDE's inspections call IsWordChar and IsSpaceOrTab on their own.

### [`CTextNavigation::mpszText`]

The text, which the navigation doesn't own: its document's.  Every function reads its bytes and its length as they
are when it is called.

### [`CTextNavigation::Init`]

Sets the text the navigation reads.  There is no Kill, as nothing is held.

### [`CTextNavigation::CharacterLength`]

Returns how many bytes the character at uiPosition has: a code point, with any code points joined to it by zero width
joiners ([`CUTF8::PeekUTFBytes`] measures it).  A joiner joins nothing over a line's end.  One with nothing to join
before it, at a line's start or after another, is a character of its own.  A byte that doesn't start valid UTF-8, or a
character cut short by the end of the text, is one byte.  It doesn't treat a carriage return and line feed as one;
NextPosition does.

- Returns: the length in bytes, or 0 at or past the end of the text.

### [`CTextNavigation::NextPosition`]

Returns the position after the character at uiPosition.  A carriage return with a line feed after it is stepped over
as one character.  At or past the end of the text it returns the text's length.

### [`CTextNavigation::PreviousPosition`]

Returns the start of the character before uiPosition, which is the one FindCharacterStart finds for the byte before
uiPosition.  At a line's start it returns the position of the line feed before, or of the carriage return before that.
At 0 it returns 0.  From inside a character it returns that character's start, and from past the end of the text what
it returns from the end.

### [`CTextNavigation::FindCharacterStart`]

Returns the start of the character uiPosition is in, or uiPosition itself if a character starts there.  Between a
carriage return and its line feed it returns the carriage return, and between two code points that a zero width joiner
joins the first of them.  At or past the end of the text it returns the text's length.
Characters can only be measured going forward, so unless the byte at uiPosition shows that a character starts there it
steps from the start of uiPosition's line.
[`CTextEditing::SetCaretPosition`] and [`CTextEditing::Select`] put the caret with it.

### [`CTextNavigation::IsInsideCodePoint`]

Whether uiPosition is between two bytes of one valid UTF-8 code point, so that a text cut there would no longer be
UTF-8.  It is false at a code point's start, among bytes that aren't valid UTF-8, between code points that are joined
and at or past the end of the text.  [`CTextEditing::ReplaceRanges`] and [`CTextEditing::MoveText`] refuse a position
it is true for.

### [`CTextNavigation::FindLineStart`]

Returns the start of the line uiPosition is on: it goes back to just after the line feed before uiPosition, or to 0.
A position past the end of the text is on the last line.

### [`CTextNavigation::FindLineEnd`]

Returns the end of the line uiPosition is on: the position of its line feed, or of the carriage return before the line
feed, or the end of the text.  So it is where a caret at the end of the line is.  From between a carriage return and its
line feed it returns the line feed.  A position past the end of the text is on the last line.
[`CTextDocument::GetLineEnd`] differs on a line that ends with a carriage return and a line feed: it gives the line
feed.

### [`CTextNavigation::FindLineIndent`]

Returns the position of the first character that isn't a space or a tab on the line that starts at uiLineStart, or
the line's end if it has no other.

### [`CTextNavigation::CountColumns`]

Counts the characters from uiLineStart to uiPosition.  It doesn't look for the line's end, so it counts across lines
if it is asked to.  With uiPosition past the end of the text it counts to the end.

- `uiLineStart`: where to count from, a line's start.
- `uiPosition`: where to count to.

### [`CTextNavigation::FindColumn`]

Returns the position uiColumn characters along the line that starts at uiLineStart, or the line's end if the line
has fewer.

### [`CTextNavigation::FindWordLeft`]

Returns where a caret at uiPosition goes by a word to the left.  It steps back one character.  If that is a letter,
digit or underscore it goes on back to the start of the run of them; if it is a space, tab or line end, to the start
of the run of those; any other character is a word by itself.  From 0 it returns 0.

### [`CTextNavigation::FindWordRight`]

Returns where a caret at uiPosition goes by a word to the right: the end of the run of letters, digits and
underscores that starts there, or of the run of spaces, tabs and line ends, or the position after any other
character.  Because line ends count as spaces, a move from the end of a line crosses the line end and the next
line's indent in one step.  At the end of the text it returns the text's length.

### [`CTextNavigation::FindWordAround`]

Finds the word the character at uiPosition is in, as a double click selects it: the run of letters, digits and
underscores around it, the run of spaces and tabs around it, or that one character if it is anything else.  Words
don't cross a line end.

- `puiStart`: set to the word's start.
- `puiEnd`: set to the position after its end.
- Returns: false, with both set to uiPosition, if uiPosition is at a line feed, a carriage return or the end of the
  text.

### [`CTextNavigation::FindLineAround`]

Finds the whole line uiPosition is on, with the line feed that ends it (and the carriage return before that), as a
triple click selects it.  The last line ends at the end of the text.

- `puiStart`: set to the line's start.
- `puiEnd`: set to the start of the next line, or the end of the text.

### [`CTextNavigation::IsOccurrenceText`]

Whether the text from uiStart to uiEnd is worth finding the other occurrences of: it is not empty, not past the end
of the text, has no line feed or carriage return in it, and isn't only spaces and tabs.  WindowLib's
[`CTextAreaOccurrences`] asks it of a selection before it calls FindOccurrences.

### [`CTextNavigation::FindOccurrences`]

Adds to pasDest the other places the text from uiStart to uiEnd is in the text, byte for byte, in order.  It
searches from the start of the text and, after a match, goes on from the match's end, so the ranges it adds don't
overlap each other.  The match at uiStart itself isn't added.  An occurrence can still overlap the range asked
about: for the middle two letters of `aaaa` it adds the first two and the last two.  It adds nothing for an empty
range or one past the end of the text.

- `uiMaxOccurrences`: the most ranges to add; the search stops there.
- `pasDest`: an initialised collection, added to and not emptied first.

### [`CTextNavigation::FindWordOver`]

Finds the run of letters, digits and underscores that uiStart to uiEnd is in, for Extend Selection.  Every byte of
the range must be one of those; the run then grows over those before and after it.  An empty range, a caret, finds
the word it is in or beside.

- `puiStart`: set to the run's start.
- `puiEnd`: set to the position after its end.
- Returns: false if the range isn't a range of the text, has another character in it, or is a caret with no such
  character on either side.

### [`CTextNavigation::FindQuotesAround`]

Finds the quotes, single or double, whose inside holds uiStart to uiEnd.  It pairs the quotes of uiStart's line from
the line's start: each opening quote is closed by the next one of its kind, a backslash skipping the character
after it.  A range from just after the opening quote to just before the closing one is inside; a caret before the
opening quote or after the closing one is not.

It never looks past the line, so a string over several lines isn't found.  A quote with no partner on the line ends
the search: after the apostrophe in `don't` nothing later on the line is found.

- `puiOpen`: set to the position of the opening quote.
- `puiClose`: set to the position of the closing quote.
- Returns: false if no pair on the line is around the range.

### [`CTextNavigation::FindBracketsAround`]

Finds the nearest pair of brackets around uiStart to uiEnd.  It looks back from the range's first character (from
the caret, for an empty range) for an opening bracket that isn't closed before it, counting the brackets between as
they nest, and takes the bracket that closes it (FindClosingBracket).  A closing bracket that the range starts with
isn't counted: its own pair is around it.  The pair must be more than the range: the
brackets with what is in them reach at least as far as the range at both ends and further at one.  A pair that
fails that, or an opening bracket closed by another kind or not at all, is passed over and the search goes on
outwards.

A caret just after an opening bracket or just before its closing one is inside the pair.  A caret just before an
opening bracket, or just after a closing one, is not.

- `puiOpen`: set to the position of the opening bracket.
- `puiClose`: set to the position of the closing bracket.
- Returns: false if no pair is around the range.

### [`CTextNavigation::FindClosingBracket`]

Finds the bracket that closes the opening bracket at uiOpen, counting the brackets after it as they nest, whatever
their kinds.  uiOpen isn't checked: a character there that isn't `(` or `[` is taken for a `{`.

- `puiClose`: set to the position of the closing bracket found, also when it is of the wrong kind.
- Returns: false if nothing closes it, or what closes it is of another kind, as in `(a]`.

### [`CTextNavigation::FindOpeningBracket`]

Finds the bracket that opens the closing bracket at uiClose, counting the brackets before it as they nest.  uiClose
isn't checked: a character there that isn't `)` or `]` is taken for a `}`.  [`CTextEditing::AlignClosingBrace`] finds
the `{` of a `}` just typed with it.

- `puiOpen`: set to the position of the opening bracket found, also when it is of the wrong kind.
- Returns: false if nothing opens it, or what opens it is of another kind.

### [`CTextNavigation::FindMatchingBracket`]

Finds the partner of the bracket at uiBracket: the one that closes an opening bracket, or opens a closing one.

- `puiMatch`: set to the partner's position.
- Returns: false if uiBracket is at or past the end of the text, the character there isn't a bracket, or it has no
  partner of its kind.

### [`CTextNavigation::FindBlockAround`]

Finds the nearest `{` and `}` around uiPosition.  It asks FindBracketsAround for the pair around the position and, if
that isn't a pair of braces, for the pair around that pair, and so on outwards.  A position just before a `{` is in
the block around that one, not in it, and so is a position just after a `}`.

- `puiOpen`: set to the position of the `{`.
- `puiClose`: set to the position of the `}`.
- Returns: false if the position is in no block.

### [`CTextNavigation::FindCommentAround`]

Finds the comment uiStart to uiEnd is in.  It looks for a line comment first: a `//` on uiStart's line, at or before
uiStart and not inside quotes (FindQuotesAround), with uiEnd no further than the line's end.  The comment is then
from the `//` to the end of the line.

Otherwise it looks back from uiStart for a `/*` and forward from that for the first `*/`.  If that closes at or after
uiEnd, the comment is from the `/*` to just after the `*/`.  A caret just before the `/*` or just after the `*/`
counts as in the comment.  The marks are fixed: they are not those given to
[`CTextEditing::SetComments`].

- `puiStart`: set to the comment's start.
- `puiEnd`: set to the position after its end.
- Returns: false if the range is in no comment, or isn't a range of the text.

### [`CTextNavigation::IsSpaceOrTab`]

Whether c is a space or a tab: the spaces a line has in it, not the characters that end it.

### [`CTextNavigation::IsOpeningBracket`]

Whether c is `(`, `[` or `{`.

### [`CTextNavigation::IsClosingBracket`]

Whether c is `)`, `]` or `}`.

### [`CTextNavigation::IsWhitespace`]

Whether c is a space, a tab, a line feed or a carriage return, as [`IsWhitespace`] says.  [`IsAsciiSpace`] takes a form
feed and a vertical tab too.

### [`CTextNavigation::IsWordChar`]

Whether c is part of a word: an ASCII letter, a digit or an underscore ([`IsAsciiNameCharacter`]), or any byte from
0x80 up, so every byte of a character that isn't ASCII.

### [`CTextNavigation::IsRange`]

Whether uiStart to uiEnd is a range of the text: the start isn't after the end and the end isn't past the text's
length.

### [`CTextNavigation::ExpandRun`]

Grows the range its two pointers give over the bytes before it and after it that fIsInRun is true of, stopping at the
ends of the text.  It goes a byte at a time, which is right for the two tests it is given: IsWordChar takes all of a
character's bytes past 0x7F or none, and IsSpaceOrTab takes single bytes.

- `puiStart`: the range's start, moved back.
- `puiEnd`: the range's end, moved on.
