## [`CTextSearch`]

Finds a piece of text or a regular expression in a longer text.  It is what an editor's Find does: every place the
pattern is, whatever the case of its letters unless the case must match, and with whole words only the places where
it isn't part of a longer word.  Init takes the pattern and the choices once; Find is then called for each place, on
any number of texts; Kill frees it.  The HCP65 IDE's find, replace and find in files are made from it.

The text searched is a pointer and a length: it needn't end with a zero and may have zeros in it.  An empty pattern
is never found.  A place is a byte index, and [`TEXT_SEARCH_NOT_FOUND`] is the answer when there is none.  Case is
ASCII's, A to Z, and a word's characters are letters, digits and the underscore ([`IsAsciiNameCharacter`]).

**Whole words.**  A find is refused where the character before it and its own first character are both word
characters, and the same for its last character and the one after.  So a pattern whose own first or last character
isn't a word character isn't held to a word's edge on that side.

**A regular expression** ([`CRegex`]) can be the pattern instead.  What is found is then as long as what the
expression matched (GetFoundLength, after each Find), and is never nothing: a match of no characters is passed
over.  A pattern that isn't a regular expression finds nothing, and IsValid, GetError and GetErrorPosition say so.
With whole words, only the expression's first match at each place is looked at: if that one is part of a longer
word the search moves on a character, so `a|ab` isn't found as the word "ab".

**Replacing.**  AppendReplacement gives what the last find is to be replaced with: the replacement as it is, or for
a regular expression with its `$1` for a group and its `\n` and `\t` ([`CRegex::AppendReplacement`]).

### [`CTextSearch::mszPattern`]

The pattern, a copy.  A plain pattern is kept in lower case unless the case must match, so that only the text's
characters need lowering as they are compared; a regular expression is kept as it was written.

### [`CTextSearch::mbMatchCase`]

Whether the case of letters must match.

### [`CTextSearch::mbWholeWords`]

Whether a find that is part of a longer word is refused.

### [`CTextSearch::mcFirst`]

A plain pattern's first character, in lower case unless the case must match; 0 for an empty pattern and for a
regular expression.  FindText looks for it with `#!text memchr`.

### [`CTextSearch::mcFirstUpper`]

The upper case of mcFirst when the case needn't match, and otherwise the same as mcFirst.  When the two differ
FindText looks for both.

### [`CTextSearch::mbRegex`]

Whether the pattern is a regular expression.

### [`CTextSearch::mbValid`]

Whether the pattern can be searched for: false only for a regular expression that didn't compile.  A plain pattern
and an empty regular expression are valid.

### [`CTextSearch::mcRegex`]

The compiled regular expression.  It is initialised for a plain pattern too, and not compiled.

### [`CTextSearch::msFound`]

What Find last found: where it starts and ends, and for a regular expression its groups.  Init sets it to nothing.  A
regular expression's Find that finds nothing sets it back to nothing, its groups too; a plain pattern's leaves it as it
was.

### [`CTextSearch::Init`]

Initialises the search with a copy of szPattern and the choices.  A NULL pattern is an empty one.  A regular
expression is compiled, with or without case as bMatchCase says, and IsValid is false if it doesn't compile.  A
plain pattern is put in lower case when the case needn't match.

- `bMatchCase`: true if the case of letters must match.
- `bWholeWords`: true to refuse a find that is part of a longer word.
- `bRegex`: true if szPattern is a regular expression.

### [`CTextSearch::Kill`]

Frees the pattern and the compiled expression.

### [`CTextSearch::Find`]

Finds the first place the pattern is in the text at or after index uiFrom, and remembers it for GetFoundLength and
AppendReplacement.  To find the next, call it again from the place found plus GetFoundLength, or plus one to find
places that overlap.  FindText does the work for a plain pattern and FindRegex for a regular expression.

- `szText`: the text to search, which needn't end with a zero.
- `uiLength`: how many characters it has.
- Returns: the index of the find's first character, or [`TEXT_SEARCH_NOT_FOUND`]: for no find, an empty pattern, a
  regular expression that isn't valid, and one whose matching was given up on (GaveUp).

### [`CTextSearch::Count`]

Counts how many times the pattern is in the text, calling Find from the end of each find, so finds that overlap
aren't counted: "aa" is in "aaaaa" twice.  Its last Find finds nothing, so GetFoundLength and AppendReplacement
are afterwards as after any Find that found nothing.

### [`CTextSearch::IsEmpty`]

Whether the pattern has no characters, so that nothing can be found.

### [`CTextSearch::Length`]

Returns the pattern's length.  For a regular expression that is the length of the expression as written, not of
what it finds: use GetFoundLength for that.

### [`CTextSearch::GetPattern`]

Returns the pattern as it is kept: a plain one in lower case unless the case must match.

### [`CTextSearch::IsMatchCase`]

Whether the case of letters must match, as Init was told.

### [`CTextSearch::IsWholeWords`]

Whether only whole words are found, as Init was told.

### [`CTextSearch::IsRegex`]

Whether the pattern is a regular expression, as Init was told.

### [`CTextSearch::IsValid`]

Whether the pattern can be searched for.  It is false only for a regular expression that didn't compile, and Find
then finds nothing.

### [`CTextSearch::GetError`]

Returns the sentence that says why a regular expression didn't compile, or why CheckReplacement refused a
replacement ([`CRegex::GetError`]); an empty string when there is no error and for a plain pattern.

### [`CTextSearch::GetErrorPosition`]

Returns the index in the pattern, or in the replacement, where the error is ([`CRegex::GetErrorPosition`]).

### [`CTextSearch::GaveUp`]

Whether the last Find found nothing because the regular expression's matching was stopped, for taking too many steps or
keeping too many ways still to try ([`CRegex::GaveUp`]), and not because the pattern isn't there.  It is always false
for a plain pattern.

### [`CTextSearch::GetFoundLength`]

Returns how many characters the last find is.  For a plain pattern it is the pattern's length; for a regular
expression it differs from find to find.

This is a trap: after a plain pattern's Find that found nothing, it still returns the length of the find before.  A
regular expression's Find that finds nothing sets it to 0.

### [`CTextSearch::CheckReplacement`]

Says whether a replacement can be used.  A plain pattern's always can.  A regular expression's must name only the
groups the expression has ([`CRegex::CheckReplacement`]), and GetError says which it doesn't.  For a regular
expression that isn't valid it answers true, the pattern being what is wrong.

### [`CTextSearch::AppendReplacement`]

Appends to pszDest what the last find is to be replaced with: szReplacement as it is for a plain pattern, and for a
regular expression what [`CRegex::AppendReplacement`] makes of it with the last find's groups.

- `szText`: the text the last Find was given, which a group's characters are copied from.

### [`CTextSearch::IsAt`]

Says whether the plain pattern is at index uiPosition, where FindText has already found its first character.  It
compares the rest, with `#!text memcmp` when the case must match and otherwise a character at a time against the
lower case pattern.  With whole words it then refuses a place where the character before and the pattern's first
are both word characters, or the pattern's last and the character after.  The caller makes sure the pattern fits
before the text's end.

### [`CTextSearch::FindRegex`]

Finds the regular expression's first match at or after uiFrom that isn't of nothing and, with whole words, isn't
part of a longer word.  It asks the expression for a match ([`CRegex::Find`]) and, if that one won't do, asks again
from one character after where it started.  When there is none it sets msFound to nothing.

- Returns: the index of the match's first character, or [`TEXT_SEARCH_NOT_FOUND`].

### [`CTextSearch::FindText`]

Finds the plain pattern's first place at or after uiFrom.  It looks for the pattern's first character with
`#!text memchr`, which is much the quickest way through text the character isn't in, and checks the rest there
(IsAt).  When the case needn't match it looks for the character in each case, the upper case one only as far as
where the lower case one was found, and takes the nearer.

- Returns: the index, or [`TEXT_SEARCH_NOT_FOUND`] if there is none, the pattern is empty or longer than the text,
  or uiFrom is too near the end for it to fit.
