## [`SNameMatchRange`]

A run of a name's characters a pattern matched, to be highlighted.  An [`SNameMatch`] has an array of them, in the
name's order.  Matched characters that follow one another are one run.

### [`SNameMatchRange::uiStart`]

The index of the run's first character in the name that was matched.  For [`CNameMatcher::MatchPath`] that is in the
path's file name, counted from the file name's first character.

### [`SNameMatchRange::uiLength`]

How many characters the run has, 1 or more.

## [`SNameMatch`]

How well a name matched a pattern, and the runs of it to highlight.  [`CNameMatcher::Match`] and
[`CNameMatcher::MatchPath`] fill one for a name that matches.  The caller keeps it beside the name, sorts its names
by iScore, highest first, and draws the ranges.

For a name Match refuses it is left with a score of 0 and no ranges.  For a path MatchPath refuses it may have the file
name's score and ranges, so only the return value says whether the path matched.

### [`SNameMatch::iScore`]

How good the match is: higher is better, and it can be negative.  [`CNameMatcher::Score`] works it out, and its
section has the sums.  For an empty pattern it is the name's length, negative, so shorter names come first.  For a
path, a quarter of each folder piece's own score is added.

### [`SNameMatch::uiNumRanges`]

How many of asRanges are filled: at most [`NAME_MATCHER_RANGES`], 16.  A match with more runs than that keeps the
first 16.

### [`SNameMatch::asRanges`]

The runs of the name the pattern's characters matched, in the order they are in the name, for the lists that show
matches to draw in another font.  [`CNameMatcher::Score`] makes one for each unbroken run of matched characters.

## [`CNameMatcher`]

Matches names against a few typed letters, and scores the matches.  It is what a go to class or go to file box
does with what is typed, as IntelliJ IDEA's do.  It is initialised with the pattern and then asked about one name
after another: Match for a name, MatchPath for a file's path.  Each answers whether the name matches and fills an
[`SNameMatch`] with a score to sort by and the runs to highlight.  WindowLib's go to dialog, chooser and filtered
lists use it, and through them the HCP65 IDE's navigation.

The rule: the pattern's characters are found in the name in order, ignoring case, each either straight after the
one before or at the start of a word of the name.  The first must start a word.  "CTA" and "TeArea" find
CTextArea, and "tarea" finds TextArea; "ext" doesn't find CTextArea.  A '*' or a space in the pattern lets the
next character be anywhere further on, so "*ext" does.

A word starts ([`IsNameWordStart`], a free function in [`NameMatcher.h`]):

- at the name's first character, if it is a letter or a digit;
- at an upper case letter after a lower case one or a digit;
- at the last upper case letter of a run of them followed by a lower case one (the P of HTMLParser);
- at a digit after a letter;
- at a letter or digit after anything else (an underscore, a dot).

Letters are ASCII's, and every byte of 0x80 or more counts as a letter of neither case, so a UTF-8 name matches byte
for byte.

A path matches when the pattern's last piece, after its last '/', matches the file name and each piece before it
matches one of the path's folders, in order: "wl/tf" finds WindowLib/TextField.h.

The limits: a pattern of more than [`NAME_MATCHER_PATTERN`] characters (64) or a name of more than
[`NAME_MATCHER_NAME`] (512) doesn't match, and a match gives back at most [`NAME_MATCHER_RANGES`] runs (16).

### [`CNameMatcher::mszPattern`]

The pattern, as it was typed but for the white space at its ends.  Init sets it and Kill frees it.

### [`CNameMatcher::Init`]

Initialises the matcher with a copy of szPattern, with the spaces and tabs at its start and end taken off.  A NULL
is an empty pattern.

### [`CNameMatcher::Kill`]

Frees the pattern.

### [`CNameMatcher::IsEmpty`]

Whether the pattern has no characters.  An empty pattern matches every name, all with the same score but for their
lengths.

### [`CNameMatcher::GetPattern`]

Returns the pattern, as Init kept it.

### [`CNameMatcher::Match`]

Says whether a name matches a pattern, and fills psDest.

- Match(szName, psDest) matches a zero terminated name against the matcher's pattern.
- Match(szName, uiLength, szPattern, uiPatternLength, psDest) matches the first uiLength characters of szName
  against the first uiPatternLength of szPattern, which needn't be the matcher's own: MatchPath matches the pieces
  of a path with it.

It first sets psDest to a score of 0 and no ranges.  An empty pattern matches, with the name's length, negative, as
the score.  A pattern or a name over the limits doesn't match.  Otherwise it finds where the pattern's characters
go (Find) and scores them (Score).  For Find it allocates, with `#!text malloc`, two bits for each character of the
pattern at each place in the name, and frees them before it returns.  If there is no memory for them the name doesn't
match.

- Returns: true if the name matches.

### [`CNameMatcher::MatchPath`]

Says whether a path matches the pattern, taking both in pieces at each '/' or '\'.  The pattern's last piece is
matched against the path's last, the file name (Match), and psDest's ranges are in the file name.  Then each piece
before it, first to last, must match one of the path's folders after the folder the piece before matched; folders
may be skipped between them.  An empty piece, as before a leading '/', is passed over.  A quarter of each folder
match's own score is added to psDest's.

A pattern with no '/' is matched against the file name alone.  When the path doesn't match, psDest is left with
the file name's match or with nothing, whichever stage failed: only the return value says.

- Returns: true if the path matches.

### [`CNameMatcher::Find`]

Finds where the pattern's characters from index uiPattern on can go in the name from index uiName on, calling itself
for each next character.  A character goes straight after the one before it if that matches there, and otherwise
at the first word start further on where it matches; when what follows can't be placed from there it tries the
next such place.  A '*' or a space is given no place, and lets the character after it go anywhere further on.
Trying straight after first keeps the characters together, so the first way found is the one kept.

It tries every way of placing the characters, and remembers in auiFailed each pattern character and place it has
found to lead nowhere, so that a long name with many repeats of a letter can't take long.

- `bAnywhere`: the character at uiPattern follows a wild card, so it may match at any place from uiName on.
- `auiMatched`: gets the name index each pattern character matched at, and a not matched value for a wild card.
- `auiFailed`: the bits Match allocated, all clear at the start.
- Returns: true if the rest of the pattern was placed.

### [`CNameMatcher::Score`]

Fills psDest's ranges from the places Find gave the pattern's characters, and works out the score:

- 10 for each character matched, and 2 more if its case is the same as the pattern's;
- 15 off for each run of matched characters;
- 500 if the first match is the name's first character; 1000 more if every character of the name was matched; and
  1000 more again if the pattern starts with the name's own bytes, case and all (only wild cards can follow them);
- otherwise 1 off for each character before the first match;
- 1 off for each character of the name.

So an exact name comes first, then a name the pattern is the start of, then fewer and longer runs nearer the start
and in the same case, then shorter names.  A run past the sixteenth is scored and not kept.

- Returns: the score, which Match puts in psDest's iScore.
