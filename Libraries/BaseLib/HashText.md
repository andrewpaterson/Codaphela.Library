## [`SHashText`]

A hash map key that is text kept somewhere else: a pointer and a length.  The map copies the pointer and the
length into its entry and nothing more, so the text must stay where it is for as long as the key is in the map.  It
needn't be terminated.  [`CHashStringBase`] is over maps of these and does keep the texts; a map declared with an
SHashText key directly keeps none, which suits names that already live in something else: [`CDefineMap`] maps a
define's own name to it, and [`CNameSet`] holds names it is given.

Such a map must name a `HASH` that reads the text: [`SHashOfText`], [`SHashOfTextIgnoreCase`] or
[`SHashOfFileName`].  With the default, [`SHashOf`], the pointer and the length themselves would be hashed and
compared, and two keys with the same text in different places would be different keys.

### [`SHashText::sz`]

The text's first character.  The map doesn't own it.

### [`SHashText::uiLength`]

How many characters the text has, a terminator not counted.

### [`SHashText::Init`]

Sets the key to the text at sz: Init(sz, uiLength) to uiLength characters of it, Init(sz) to all of a terminated
text, which it measures.  Nothing is copied.  The definitions name the parameters szText and uiTextLength.

## [`SHashOfText`]

SHashText's HASH: FNV-1a of the text, equal when the texts are.  It is the `HASH` to name for a map or set keyed
by [`SHashText`] when texts are the same key only if they are the same characters; [`CHashMapString`] and
[`CHashSetString`] use it unless told otherwise.

### [`SHashOfText::Hash`]

Returns the hash of the key's text: FNV-1a over its uiLength characters, its high bits folded down
([`HashBytes`]).  The pointer isn't hashed, so the same text anywhere hashes alike.

### [`SHashOfText::Equals`]

Returns TextEquals, which the map's table calls for an entry whose hash matches.

### [`SHashOfText::TextEquals`]

Whether two keys are the same text: the same length and the same bytes.

- `pvKey`: the [`SHashText`] the map was asked about.
- `pvEntryKey`: the SHashText kept in an entry.

## [`SFoldCase`]

Folds a character for SHashOfFoldedText: ASCII letters in either case alike.  It is the `FOLD` of
[`SHashOfTextIgnoreCase`], a map's or set's `HASH` for texts whose case doesn't matter.  It sees a letter as
[`StringInsensitiveCompare`] does: only A to Z are folded, and a character outside ASCII is left as it is.

### [`SFoldCase::Fold`]

Returns c in lower case if it is one of A to Z, and c itself otherwise.

## [`SFoldFileName`]

Folds a character for SHashOfFoldedText: as SFoldCase, and either slash alike.  It is the `FOLD` of
[`SHashOfFileName`], the `HASH` for file names and paths, so that `Src\Main.cpp` and `src/main.cpp` are one key.
It folds nothing else: `.` and `..` parts and doubled slashes still make different keys.  It folds case on every
host, also where the file system tells two such names apart.

### [`SFoldFileName::Fold`]

Returns `/` for a backslash, and otherwise what [`SFoldCase::Fold`] returns for c.

## [`SHashOfFoldedText`]

SHashText's HASH with each character folded by FOLD before it is used.  It hashes and compares the folded
characters, never the text's own, so texts that fold alike are one key.  `FOLD` is a struct with a static `Fold`
that takes a char and returns one.  The header names its two forms: [`SHashOfTextIgnoreCase`] is over
[`SFoldCase`] and [`SHashOfFileName`] over [`SFoldFileName`].  The texts themselves aren't changed: a map keeps a
key as it was first given.

### [`SHashOfFoldedText::Hash`]

Returns the hash of the key's text as folded: FNV-1a over each character's fold, its high bits folded down
([`HashFNVFinish`]).  Texts that fold alike hash alike, and a text with nothing to fold hashes as [`SHashOfText`]
hashes it.

### [`SHashOfFoldedText::Equals`]

Returns TextEquals, which the map's table calls for an entry whose hash matches.

### [`SHashOfFoldedText::TextEquals`]

Whether two keys fold to the same text: the same length, and each character's fold equal to the other's at that
place.

- `pvKey`: the [`SHashText`] the map was asked about.
- `pvEntryKey`: the SHashText kept in an entry.
