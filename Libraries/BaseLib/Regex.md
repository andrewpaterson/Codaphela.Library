## [`SRegexInstruction`]

One instruction of the program a pattern compiles to.  [`CRegex::Compile`] makes the program and [`CRegex::Run`]
steps through it against a text.  What an instruction does is its uiOp, one of [`ERegexOp`], and the other three
fields are that operation's operands.  It is six bytes.

A jump is counted from its own instruction, not from the program's start, so a run of instructions can be moved or
copied as it is: [`CRegex::Repeat`] copies a repeated piece's instructions out for each time it must match.

### [`SRegexInstruction::uiOp`]

What the instruction does, an [`ERegexOp`]: match a character ([`RO_Char`], [`RO_CharNoCase`], [`RO_Any`],
[`RO_Class`]), go on at one of two places or at another ([`RO_Split`], [`RO_Jump`]), remember where a group starts
or ends ([`RO_Save`]), guard a loop ([`RO_Mark`], [`RO_Progress`]), test the place ([`RO_LineStart`],
[`RO_LineEnd`], [`RO_WordBoundary`], [`RO_NotWordBoundary`]), match again what a group matched
([`RO_BackReference`]), or end with a match ([`RO_Match`]).

### [`SRegexInstruction::uiChar`]

The character an [`RO_Char`] matches, or the lower case letter an [`RO_CharNoCase`] matches in either case.  It is
0 for every other operation.

### [`SRegexInstruction::iX`]

The first operand: for [`RO_Split`] and [`RO_Jump`] how far on, in instructions, to go, which is negative to go
back; for [`RO_Class`] the index of the class in the pattern's classes; for [`RO_Save`] the capture, twice a
group's number for its start and one more for its end; for [`RO_Mark`] and [`RO_Progress`] the mark's index; for
[`RO_BackReference`] the group's number.

### [`SRegexInstruction::iY`]

The second operand: for [`RO_Split`] how far on the second way is, the one tried if the first fails; for
[`RO_Progress`] how far on to go to leave the loop.

## [`SRegexClass`]

A set of characters, a bit for each.  A pattern's `[a-z]`, `\d`, `\W` and the like each compile to one, kept in
the [`CRegex`], and an [`RO_Class`] instruction names it by its index.  A set that is turned over (`[^abc]`) is
stored with its bits turned over, and with case ignored a letter in the set has both its cases' bits set, so
matching is one bit test.

### [`SRegexClass::auiBits`]

The 256 bits, one for each value a byte can have: the bit for value v is bit v & 7 of byte v >> 3, and is set if a
character of that value is in the set.

## [`SRegexFrame`]

An entry of the matcher's stack: a way to try, or a value to put back.  Where the program can go on two ways
[`CRegex::Run`] takes the first and pushes the second.  Before it writes where a group starts or ends, or where a
loop's turn starts, it pushes the value it writes over.  When a way fails it pops entries until it reaches another
way to try, putting each old value back as it passes it, so the groups are as they were when that way was pushed.

### [`SRegexFrame::uiType`]

What the entry is, an [`ERegexFrame`]: [`RF_Thread`], a way to try; [`RF_Capture`], a capture's old value;
[`RF_Mark`], a mark's old value.

### [`SRegexFrame::uiIndex`]

Which one: for [`RF_Thread`] the index of the instruction to go on at; for [`RF_Capture`] the capture; for
[`RF_Mark`] the mark.

### [`SRegexFrame::uiValue`]

For [`RF_Thread`] the position in the text to go on from; for the other two the value to put back.

## [`SRegexMatch`]

Where a pattern matched: all of it, and each of its groups.  [`CRegex::MatchAt`] and [`CRegex::Find`] fill one,
and [`CRegex::AppendReplacement`] reads one.  Every position is an index into the text that was matched, and an end
is the index after the last character, so a match of nothing has its start and its end the same.

### [`SRegexMatch::uiStart`]

The index of the match's first character.

### [`SRegexMatch::uiEnd`]

The index after the match's last character.

### [`SRegexMatch::auiGroupStarts`]

Where each group's text starts, by the group's number: element 0 is the whole match's start, and 1 to 9 the
remembered groups'.  A group that took no part in the match, or that the pattern doesn't have, is
[`REGEX_NO_POSITION`].

### [`SRegexMatch::auiGroupEnds`]

The index after each group's last character, by the group's number, as auiGroupStarts: [`REGEX_NO_POSITION`] for a
group that took no part.

### [`SRegexMatch::Init`]

Makes it a match of nothing: from 0 to 0, with every group [`REGEX_NO_POSITION`].  [`CTextSearch`] calls it before its
first search and after one that finds nothing.

## [`CRegex`]

A regular expression, compiled once and then matched against any text.  The syntax is a part of the one IntelliJ IDEA's
find takes, which is Java's.  It differs in that `\v` is the vertical tab alone and `\0` the zero byte, as in
ECMAScript, and a `{` that starts no count is a character.  Init and then Compile make it; MatchAt says whether the
pattern matches at one place in a text and Find looks for the first place it does; Kill frees it.  The text is a pointer
and a length, so it needn't end with a zero.  [`CTextSearch`] is the search made from it, and the HCP65 IDE's to-do pane
uses it directly.

| Written | Matches |
|---|---|
| `x` | The character x.  A `\` before a character that means something here (`\.` `\*` `\(` `\[` `\\`) is it. |
| `.` | Any character but a line feed or a carriage return. |
| `[abc]` `[a-z0-9_]` `[^abc]` | One of a set of characters, a range of them, or one that isn't in the set. |
| `\d` `\w` `\s` | A digit; a letter, a digit or an underscore; white space.  They can be in a set too. |
| `\D` `\W` `\S` | A character that isn't one of those. |
| `\t` `\n` `\r` `\f` `\v` `\0` `\xHH` | A tab, a line feed and so on; the byte with a two digit hexadecimal code. |
| `^` `$` | The start and the end of a line, or of the text. |
| `\b` `\B` | At a word's start or end, and not at one. |
| `(x)` | A group, remembered: `\1` to `\9` match what the group matched again. |
| `(?:x)` | A group that isn't remembered. |
| `x|y` | x, or if no match comes of that, y. |
| `x*` `x+` `x?` | None or more, one or more, none or one: as many as it can. |
| `x{n}` `x{n,}` `x{n,m}` | n of them, n or more, n to m. |
| `x*?` `x+?` `x??` `x{n,m}?` | The same repeats, as few as it can. |

What a reader may not expect:

- A `{` that doesn't start one of the counts, or that has nothing before it to repeat, is a `{`, so C++ can be searched
  for without escaping every brace.
- Matching works a byte at a time, so a character outside ASCII is the bytes it is written with, and ignoring case
  is for the letters A to Z only.
- `^` is the text's start or just after a line feed; `$` is the text's end or just before a line feed or a
  carriage return and line feed.  A carriage return alone isn't a line's end.
- A pattern can remember nine groups ([`REGEX_MAX_GROUPS`] counts the whole match as one more), and a count is at
  most [`REGEX_MAX_REPEAT`], 1,000.
- An empty pattern compiles, and matches nothing at every place.

The matcher backtracks.  Where the pattern can go on two ways (`x*`, `x|y`) it takes the first and remembers the
second on a stack of its own, not the machine's, so a long text doesn't overflow the machine's, which on the
W65C816 is small.  A loop whose turn matches nothing ends rather than turn for ever (`(a*)*`).

It gives up on a match, and GaveUp says so, in two cases.  A pattern that backtracks without end on a text
(`(a+)+b` on a run of a) is stopped after a number of steps in proportion to the text.  A match that has more ways
kept than the stack may hold is stopped too: [`REGEX_MAX_STACK`] entries, 1,000,000, or 2,730 where a [`size`] is 16
bits, so there a `.*` can't cross a line longer than that.  A compiled pattern is at most [`REGEX_MAX_PROGRAM`]
instructions, 16,000, or 2,730 where a [`size`] is 16 bits.

A replacement (AppendReplacement) is text with `$0` to `$9` for the groups; `\$` and `\\` are those characters,
`\n` a line feed and `\t` a tab.

### [`CRegex::masProgram`]

The compiled pattern: its instructions in order, the last an [`RO_Match`].  Compile fills it, and empties it again
if the pattern is wrong.

### [`CRegex::masClasses`]

The pattern's sets of characters, which its [`RO_Class`] instructions name by index.  Compile fills it.

### [`CRegex::masStack`]

The matcher's stack of ways not yet tried and values to put back ([`SRegexFrame`]).  Its memory is kept from one
match to the next so that a match doesn't allocate once the array has grown: muiStackDepth says how many of its
elements are in use.  Compile doesn't free it; Kill does.

### [`CRegex::mauiMarks`]

Where the current turn of each guarded loop started, by the mark's index.  Compile makes it one element for each
mark the pattern has (muiNumMarks), and Run writes it at an [`RO_Mark`] and reads it at an [`RO_Progress`].

### [`CRegex::mszError`]

Why the last pattern wasn't one, or why a replacement was refused: a sentence for a person.  It is empty after a
Compile that worked.  Error and CheckReplacement set it and GetError returns it.

### [`CRegex::muiErrorPosition`]

The index in the pattern, or for CheckReplacement in the replacement, where the error is.

### [`CRegex::mauiSaves`]

The captures of the match being made: element 2n is where group n starts and 2n + 1 where it ends,
[`REGEX_NO_POSITION`] until the match passes there.  Run sets them all to that when it starts and writes them at
each [`RO_Save`]; FillMatch copies them into an [`SRegexMatch`].

### [`CRegex::muiStackDepth`]

How many entries of masStack are in use.  PushFrame and PopFrame count it up and down, and Run sets it to 0 when it
starts and when it returns a match or gives up.

### [`CRegex::muiSteps`]

How many instructions the match from the current place has stepped through.  Run sets it to 0 when it starts and
gives up when it passes muiStepLimit.

### [`CRegex::muiStepLimit`]

The most steps a match from one place may take.  SetStepLimit works it out from the length of text there is to
match.

### [`CRegex::muiNumGroups`]

How many remembered groups the pattern has, not counting the whole match: 0 to 9.  ParseGroup counts them as it
meets them.  Compile sets it to 0 when it starts and doesn't when it fails, so after a pattern that was wrong it is the
number of groups parsed before the error.

### [`CRegex::muiNumMarks`]

How many loops of the pattern are guarded against a turn that matches nothing.  Repeat gives each such loop the
next index.

### [`CRegex::muiDepth`]

How many groups the parser is inside, while compiling.  ParseSequence uses it to tell a `)` that ends a group from
one with no `(` before it, and ParseGroup to refuse a pattern nested deeper than [`REGEX_MAX_DEPTH`].

### [`CRegex::mbCaseSensitive`]

Whether the case of letters counts, as Compile was told.  The compiling functions read it to choose the
instructions, and Run reads it for a back reference.

### [`CRegex::mbCompiled`]

Whether there is a compiled pattern to match with.

### [`CRegex::mbGaveUp`]

Whether the last MatchAt or Find stopped because a match took too many steps or too deep a stack.

### [`CRegex::Init`]

Initialises the object with no pattern: its arrays empty and IsCompiled false.  Until Compile has worked, MatchAt
and Find return false.

### [`CRegex::Kill`]

Frees the program, the classes, the stack, the marks and the error text.

### [`CRegex::Compile`]

Compiles szPattern, in place of any pattern there was.  It empties the program and the error, parses the pattern
with a [`CTextParser`] (ParseAlternation and the functions under it), which add the instructions as they go, and
adds the [`RO_Match`] at the end.  It may be called again and again on one object.

If the pattern is wrong it empties the program, leaves IsCompiled false, and GetError and GetErrorPosition say what
is wrong and where.  A pattern with a carriage return in it is refused before it is parsed, since the text parser
doesn't take them: `\r` matches one.

- `bCaseSensitive`: false to match letters in either case.
- Returns: true if the pattern compiled.

### [`CRegex::IsCompiled`]

Whether the last Compile worked, so that MatchAt and Find have a pattern to match.

### [`CRegex::GetError`]

Returns the sentence that says why the last Compile failed, or why CheckReplacement refused a replacement; an empty
string if neither did.  The text is the object's and is good until the next Compile or CheckReplacement.

### [`CRegex::GetErrorPosition`]

Returns the index in the pattern where the parser was when it found the error, or in the replacement of the `$`
that names a missing group.  It is 0 when there was no error.

### [`CRegex::NumGroups`]

Returns how many remembered groups the pattern has, 0 to 9, not counting the whole match.  After a Compile that
failed it is the number parsed before the error, not 0: a pattern with ten groups leaves it 9.

### [`CRegex::NumInstructions`]

Returns how many instructions the pattern compiled to, the [`RO_Match`] included; 0 if there is no compiled
pattern.  The tests use it to check what repeats cost.

### [`CRegex::MatchAt`]

Says whether the pattern matches the text starting exactly at index uiPosition.  It sets the step limit from the
text left after uiPosition and runs the program from there (Run).  The match needn't reach the text's end.

- `szText`: the text, which needn't end with a zero and may have zeros in it.
- `uiLength`: how many characters the text has.
- `uiPosition`: where the match must start.  Past uiLength nothing matches; at uiLength a pattern that can match
  nothing does.
- `psMatch`: gets where the match and its groups are.  It may be NULL, and isn't written if there is no match.
- Returns: true for a match; false for none, for a match given up on (GaveUp) and when no pattern is compiled.

### [`CRegex::Find`]

Finds the first match that starts at or after index uiFrom.  It runs the program from each place in turn, uiLength
included, until one matches.  When the pattern starts with a plain character, other than a letter with case ignored, it
skips from one place that character is to the next with `#!text memchr`.

The step limit is for each place, so a pattern that fails slowly from every place can take long without ever giving
up.  If the matcher gives up at one place the search ends there.

A match can be of nothing (`x*` where there is no x).  To find the next match after one of those, look from one
past its end, or the same match is found again.

- `psMatch`: gets where the match and its groups are.  It may be NULL.
- Returns: true if a match was found; false if there is none, the matcher gave up (GaveUp), uiFrom is past
  uiLength or no pattern is compiled.

### [`CRegex::GaveUp`]

Whether the last MatchAt or Find returned false because a match was stopped, by the step limit or by the stack's
limit, rather than because the pattern doesn't match.  A caller can then say that the search wasn't finished.

### [`CRegex::CheckReplacement`]

Says whether a replacement only names groups the pattern has: each `$` and digit in it, not after a `\`, must be
`$0` or a group's number up to NumGroups.  If one isn't, it sets the error to a sentence naming the group and the
error position to that `$`.  It doesn't clear an error when the replacement is right.

- Returns: true if AppendReplacement would find every group the replacement names.

### [`CRegex::AppendReplacement`]

Appends to pszDest what a match is to be replaced with: szReplacement's characters, with each `$0` to `$9` as the
text that group matched, `\n` as a line feed, `\t` as a tab, and any other character after a `\` as itself.  A
group that took no part, or that the pattern doesn't have, adds nothing.  A `$` not before a digit and a `\` at the
end are themselves.

- `szText`: the text the match was made in, which the groups' characters are copied from.
- `psMatch`: the match, as MatchAt or Find filled it.

### [`CRegex::ParseAlternation`]

Compiles `x|y|z`: alternatives, up to a `)` or the pattern's end.  It compiles each with ParseSequence.  When a `|`
follows one, it inserts an [`RO_Split`] before that alternative, to it or to the next, and adds an [`RO_Jump`]
after it, which it points past the last alternative once all are compiled.  So the alternatives are tried in the
order they are written.

- `pbNullable`: gets whether what was compiled can match nothing: true if any alternative can.
- Returns: false if the pattern is wrong or too big, the error set.

### [`CRegex::ParseSequence`]

Compiles one thing after another (ParseQuantified), up to a `|`, a `)` or the pattern's end.  A `)` when the parser
is inside no group is the error "There is a ) with no ( before it."

- `pbNullable`: gets whether the sequence can match nothing: true if everything in it can, and for an empty one.
- Returns: false if the pattern is wrong or too big.

### [`CRegex::ParseQuantified`]

Compiles one thing and its repeat, if it has one: `x`, `x*`, `x+?`, `x{2,3}`.  It compiles the thing (ParseAtom),
reads the repeat after it (ParseQuantifier), and if there is one turns the thing's instructions into the repeat
(Repeat).  A second repeat straight after the first (`a**`, `a{2}{3}`) is an error.

- `pbNullable`: gets whether it can match nothing: the thing can, or the repeat's least count is 0.
- Returns: false if the pattern is wrong or too big.

### [`CRegex::ParseAtom`]

Compiles one thing.  It reads a character and goes by it: `(` is a group (ParseGroup), `[` a set (ParseClass), `\`
an escape (ParseEscape), `.` an [`RO_Any`], `^` and `$` the tests of a line's start and end, and anything else the
character itself (EmitCharacter).  A `*`, `+` or `?` here has nothing before it to repeat, which is an error, and so
is the pattern's end.

- `pbNullable`: gets whether the thing can match nothing: `^` and `$` do, and a group or an escape says for itself.
- Returns: false if the pattern is wrong or too big.

### [`CRegex::ParseGroup`]

Compiles a group, the `(` already read, up to its `)`.  A group that starts `(?:` isn't remembered; any other that
starts `(?` is an error.  A remembered group gets the next number, and its contents (ParseAlternation) go between
two [`RO_Save`] instructions, for where it starts and where it ends.  A tenth remembered group is an error, and so
is a group with no `)`, or one inside [`REGEX_MAX_DEPTH`] others: the parser calls itself for each, and a pattern
nested without limit would run it out of stack.

- `pbNullable`: gets whether the group's contents can match nothing.
- Returns: false if the pattern is wrong or too big.

### [`CRegex::ParseClass`]

Compiles a set of characters, the `[` already read, up to its `]`: single characters, ranges (`a-z`) and the sets
`\d`, `\w`, `\s` and their opposites.  A `-` first or last in the set is a `-`.  A `^` straight after the `[` turns
the set over.  With case ignored a letter in the set is put in in both cases before the set is turned over, so
`[^a]` leaves out A too.  It adds the set to the pattern's classes and an [`RO_Class`] for it.

A range whose characters are the wrong way round, a range that ends with a set and a `[` with no `]` are errors.

- Returns: false if the pattern is wrong or too big.

### [`CRegex::ParseEscape`]

Compiles what follows a `\` outside a set:

- `\d`, `\w`, `\s` and `\D`, `\W`, `\S` are a set of characters and its opposite (EmitClass).  A word character is
  a letter, a digit or an underscore; white space is a space, a tab, a line feed, a carriage return, a form feed
  or a vertical tab.
- `\b` and `\B` are the tests of a word's edge.
- `\t`, `\n`, `\r`, `\f`, `\v` and `\0` are those characters, and `\x` and two hexadecimal digits the byte with
  that code.
- `\1` to `\9` are an [`RO_BackReference`].  A number with no group of that number before it is an error.
- Any other letter or digit is an error ("A \ before this letter means nothing."), and any other character is
  itself.

- `pbNullable`: gets true for `\b`, `\B` and a back reference, which can match nothing.
- Returns: false if the pattern is wrong or too big.

### [`CRegex::ParseClassCharacter`]

Works out one element of a set, its first character already read into pc.  A character that isn't a `\` is itself.
After a `\`, `\d` and the other five sets are added to psClass; `\t`, `\n`, `\r`, `\f`, `\v`, `\0` and `\xHH` are
those characters, and `\b` is here a backspace; any other letter or digit is an error and any other character is
itself.

- `pc`: the character read; gets the character the escape stands for.
- `pbSet`: gets true if it was a set, which has been added to psClass, and false if pc is one character for
  ParseClass to add or to make a range of.
- Returns: false if the pattern is wrong.

### [`CRegex::ParseHexadecimal`]

Reads the two hexadecimal digits after `\x`, in either case, and makes the byte of them.  Fewer than two is an
error.

- `pc`: gets the byte.
- Returns: false if there weren't two digits.

### [`CRegex::ParseQuantifier`]

Reads the repeat after a thing, if there is one: `*`, `+`, `?`, `{n}`, `{n,}` or `{n,m}`, and a `?` after it for as
few as will do.  A `{` that doesn't go on as one of the three counts is left unread, for ParseAtom to take as a
character: `x{,5}` and `x{2` are those characters.  Numbers the wrong way round (`{3,2}`) are an error.  So is a number
over [`REGEX_MAX_REPEAT`], whatever follows it (`x{2000`).

- `puiMinimum`: gets the fewest times the thing must match.
- `puiMaximum`: gets the most, [`REGEX_UNBOUNDED`] for no limit.
- `pbLazy`: gets whether a `?` followed, so that as few as will do are taken.
- Returns: 1 if a repeat was read, 0 if there is none, -1 for one that is wrong, the error set.

### [`CRegex::ParseCount`]

Reads a count's decimal digits.  A count over [`REGEX_MAX_REPEAT`] sets the error.

- `puiCount`: gets the count.
- Returns: false if there were no digits or the count is too big; ParseQuantifier tells the two apart by whether
  the error is set.

### [`CRegex::Repeat`]

Turns the instructions compiled from index uiAtom to the program's end into a repeat of them.  It takes them off
the program and puts them back (EmitBlock) as many times as they must match.  Then, for a repeat with no limit, it
adds a loop: an [`RO_Split`] and an [`RO_Jump`] back round the instructions for none or more, or the last of the
copies with an [`RO_Split`] back to its start for one or more.  For a repeat with a limit it adds as many more
copies as there may be, each behind an [`RO_Split`] that can skip to the end.

A split's first way is tried first: into the instructions for as many as it can, past them when bLazy.

If the instructions can match nothing (bNullable), a loop of them could turn for ever without moving.  Such a loop
gets a mark: an [`RO_Mark`] at the start of each turn and an [`RO_Progress`] at its end, which leaves the loop when
the turn ended where it started.

The copies are why a pattern's size is its counts multiplied together: `(?:a{30}){30}` is 901 instructions, and
`(a{1000}){1000}` is refused as too big.

- `uiAtom`: the index of the first instruction of the thing to repeat.
- `uiMinimum`: the fewest times it must match.
- `uiMaximum`: the most, [`REGEX_UNBOUNDED`] for no limit.
- `bLazy`: true to take as few as will do.
- `bNullable`: whether the thing can match nothing.
- Returns: false if the program grew too big.

### [`CRegex::Emit`]

Adds an instruction to the program's end, its uiChar 0.  If the program already has as many as it may
([`REGEX_MAX_PROGRAM`], or fewer where a [`size`] is 16 bits) it sets the error "The pattern is too big: its repeats
multiply out to too much." instead.

- `pcParser`: the parser, for the error's position.
- Returns: false if the program is full.

### [`CRegex::EmitCharacter`]

Adds the instruction that matches the character c: an [`RO_CharNoCase`] with c in lower case if c is a letter and
case is ignored, and otherwise an [`RO_Char`].

- Returns: false if the program is full.

### [`CRegex::EmitClass`]

Adds a copy of psClass to the pattern's classes and an [`RO_Class`] instruction for it.  With case ignored it first
sets, in psClass itself, both cases' bits of every letter that has either.  ParseEscape calls it for `\d` and the
like; ParseClass adds its own.

- Returns: false if the program is full, or the pattern has 32,767 classes already.

### [`CRegex::EmitBlock`]

Adds a copy of pasBlock's instructions to the program's end.  Their jumps are relative, so they are right wherever
they are put.  If they don't all fit it adds none and sets the "too big" error.

- Returns: false if the program would be too big.

### [`CRegex::Error`]

Sets the error to szError and the error position to where the parser is, or to the pattern's length if the parser
has passed its end.  Only the first error of a Compile is kept: a later call changes nothing.

- Returns: false always, so that a caller can return it.

### [`CRegex::Run`]

Matches the program against the text from index uiStart.  It is the matcher: MatchAt calls it once and Find for
each place.

It sets every capture to [`REGEX_NO_POSITION`], empties the stack and the step count, and steps through the
instructions with a position in the text.  At an [`RO_Split`] it pushes the second way and takes the first.  At an
[`RO_Save`] or an [`RO_Mark`] it pushes the old value and writes the position.  When an instruction fails it pops
entries, putting old values back, until it pops a way to try, and goes on from that.  It reaches [`RO_Match`] with
a match, or empties the stack with none.

It gives up, setting mbGaveUp, when it has taken more than muiStepLimit steps or a push found the stack full.

How the tests of place are made: a line starts at index 0 or after a line feed; it ends at uiLength, before a line
feed, or before a carriage return with a line feed after it.  A word's edge is where one side is a letter, a
digit or an underscore and the other isn't.  A back reference fails if its group took no part, and compares
without case when the pattern does.

- `puiEnd`: gets the index after the match's last character.
- Returns: true for a match; false for none or when it gave up.

### [`CRegex::PushFrame`]

Puts an entry on the matcher's stack, in an element left from an earlier match if there is one and otherwise by
growing the array.

- Returns: false if the stack already holds as many as it may ([`REGEX_MAX_STACK`], or fewer where a [`size`] is 16
  bits) or the array couldn't grow.  Run then gives the match up.

### [`CRegex::PopFrame`]

Takes the last entry off the stack into psDest.  The array keeps its memory for the next push.

- Returns: false if the stack is empty.

### [`CRegex::FillMatch`]

Fills psMatch from a match Run just made: the start and end given, the same as group 0, and groups 1 to 9 from the
captures.  A group with either capture unset gets [`REGEX_NO_POSITION`] for both.

### [`CRegex::SetStepLimit`]

Sets the most steps a match from one place may take, 200,000 and 16 more for each of uiLength characters, and
clears mbGaveUp.  A length so great that the sum doesn't fit in 32 bits gets the largest limit there is.  MatchAt
and Find call it with the length of the text after where they start.
