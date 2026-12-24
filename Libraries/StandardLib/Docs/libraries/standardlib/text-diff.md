# Text Diff

StandardLib compares two texts as IntelliJ IDEA's diff does: the changed blocks of lines, and inside each changed
block the words or characters that changed.  It always works from the full text of both sides, wherever they came
from, and never reads git's diff output or follows git's diff settings.  [Diff View](../windowlib/diff-view.md)
shows what it produces side by side; the IDE's gutter change bars ([`CGitLineChanges`]) use it for lines only.

## Classes

| Class | What it is (IntelliJ's name) |
|---|---|
| [`CTextContent`] | One side: a title and the text split into lines (DocumentContent). |
| [`CSimpleTextDiff`] | The result: two contents, the blocks and their fragments (SimpleDiffRequest). |
| [`CTextDiffProducer`] | Fills a [`CSimpleTextDiff`] under its whitespace and highlight policies (ChangeDiffRequestProducer). |
| [`CTextComparison`] | Tokenises, interns and compares lines, then a block's words or characters (ComparisonManager). |
| [`CMyersDiff`] | Myers' difference algorithm over sequences of ids. |
| [`CTextDiffLineMapper`] | Maps a line of one side to the other, for a view's scrolling (on the view's page). |
| [`CTextRows`] | A text as the rows a text area has, for a merge. |
| [`CTextMerge`] | A merge of three texts: the changes between them and what has been done with each. |
| [`CTextMergeProducer`] | Makes a [`CTextMerge`] from its three texts. |

They are plain Init/Kill classes, not objects.  A view only reads a [`CSimpleTextDiff`]: its mutators are protected,
and [`CTextDiffProducer`] is its friend.  [`CTextDiffProducer::Produce`] recomputes a diff whose contents are already
set, so a view can change policy without reading the texts again; [`CTextDiffProducer::ProduceFromText`] and
[`CTextDiffProducer::ProduceFromFiles`] set the contents first.  A file that can't be read is an empty side, and the
diff is still produced.

## Lines

[`CTextContent`] splits at LF, CRLF or a lone CR and keeps each line's separator ([`ETextLineSeparator`]) so a view
can show it.  A line doesn't include its separator, and text ending in a separator has no empty line after it:
"a\n" and "a" are both one line, the second's separator [`TLS_None`]; empty text has no lines.

## Myers' algorithm

[`CMyersDiff`] is the O(ND) algorithm from Myers' 1986 paper in linear space (the middle snake bisection), as
IntelliJ and git use by default.  It compares sequences of ids, so whatever is compared (lines, words, characters)
is first interned to ids.  Common prefixes and suffixes are trimmed before each bisection, and the halves left to
compare are kept on an explicit stack, not the call stack, so very different sequences can't overflow it.  Changes
come out in order as [`SDiffRange`]s; touching changes from the same [`CMyersDiff::Diff`] are merged, but never with
changes that were in the array before the call (the fragments of earlier blocks).

## Interning

A token ([`STextToken`]) is a line, a word, a whitespace run, a punctuation character or a line separator.  What it
compares as isn't always the text it covers: every separator compares as "\n", and a trimmed line covers its whole
line.  Each token is hashed with FNV-1a as it is made (skipping whitespace when whitespace is ignored, and inverted
for an unterminated last line), and [`CTextComparison::Intern`] gives every token of both sides the index of the
first equal token, through a BaseLib [`CHashMapTemplate`] keyed by those hashes with [`STextToken::Equals`] deciding.
Myers then compares integers, whatever the tokens were.

## Blocks, then fragments

[`CTextComparison::CompareLines`] interns each side's lines under the whitespace policy and diffs them: the result is
the blocks, which are inserted, deleted or modified ([`ETextDiffBlockType`]).

| Whitespace ([`ETextDiffWhitespace`]) | Lines compare | Line separators inside a block | A missing final newline |
|---|---|---|---|
| [`TDW_Default`] | exactly | tokens (any kind equals any other) | a difference |
| [`TDW_Trim`] | without leading and trailing whitespace | ignored | not a difference |
| [`TDW_Ignore`] | without any whitespace | ignored | not a difference |

Whitespace is spaces, tabs, form feeds and vertical tabs ([`IsTextDiffWhitespace`]); line separators are never inside
a line.  Under [`TDW_Default`] the separators are tokens of a block, so text moved across a line break shows.

Then, unless the highlight is [`TDH_Lines`], each modified block (one with lines on both sides) is compared
again ([`CTextComparison::CompareFragments`]) to find its fragments ([`STextDiffFragment`]: character offsets into
each side's whole text; an empty side is the point inserted at or deleted from):

- [`TDH_Chars`]: a token for each character (whitespace left out under [`TDW_Ignore`]).
- [`TDH_Words`], the default: words (letters, digits, underscores and the bytes of UTF-8 sequences,
  [`IsTextDiffWordChar`]), whitespace runs (left out under [`TDW_Ignore`]) and single punctuation characters.  Words
  are compared whole, as IntelliJ does: a changed word is highlighted whole, never "the last letter of it".  Then two
  passes over the word fragments:
    1. Gaps ([`CTextComparison::RefineGaps`]): a fragment that on both sides is only whitespace and punctuation (no
       word characters, no line breaks) is compared again by character, so `a   b` to `a b` highlights the two
       spaces that went, not the whole run.
    2. Squash ([`CTextComparison::Squash`]): fragments separated only by whitespace on both sides are joined into one,
       so `x = a b;` to `x = c d;` is one change `a b` to `c d`, not two.  Line breaks aren't whitespace here, so
       fragments on different lines stay apart.

A block with more than [`TEXT_DIFF_MAX_REFINE_LENGTH`] (20000) characters on either side
([`TextDiffPolicies.h`]) gets no fragments, only its lines.  Myers is O(ND) and character highlighting
takes a token per character, 40 bytes each on the 64-bit hosts and 24 on 32-bit (sizeof, 2026-11-26).

## Printing

[`CSimpleTextDiff::Print`] writes the diff as a unified diff with no context lines and zero-based line numbers (the
blocks'), each fragment after its block as `~[left]>[right]`, and a missing final newline as git marks it.  It is for
reading and for the tests, not a patch:

```text
--- A
+++ B
@@ -0,1 +0,1 @@
-x = a b;
+x = c d;
~[a b]>[c d]
```

## Merging three texts

[`CTextMerge`] is a merge with no window: a left and a right text that each changed a base, and the changes between
them.  It is what a three-pane merge view shows, the result in the middle, and it is tested whole without one.

### Rows

A merge's texts are [`CTextRows`], not [`CTextContent`]: a text split at each line feed, as a text area splits it.  A
carriage return is part of its row, a text that ends with a line feed has an empty last row, and an empty text has one
empty row.  The rows joined with line feeds are the text again, byte for byte, so a result made of rows is exactly the
bytes to write.

[`CTextComparison::CompareRows`] compares two texts' rows byte for byte.  A text's last row, which no line feed
follows, matches only another text's last row.  A row that lost or gained its line feed is then a changed row, as it is
to git, and the empty row after a last line feed is never taken for a blank line.

### Changes

[`CTextMergeProducer::Produce`] compares the base with the left and with the right, and joins the two lists of blocks
in the base's order:

- A block that only puts rows in, or only takes them out, is first slid as far down as rows alike allow
  ([`CTextMergeProducer::Slide`]).  The same row put in by both sides among rows like it is then found at the same
  place in both lists.
- Blocks of the two sides that overlap or touch in the base are one change ([`CTextMergeProducer::Join`]), as they are
  to `git merge-file`.
- A joined change whose left rows and right rows are the same is one both sides made
  ([`STextMergeChange::bSame`]).
- One the sides changed differently is a conflict ([`STextMergeChange::bConflict`]).  It is narrowed by the rows its
  two sides begin with alike and end with alike, which are changes both made
  ([`CTextMergeProducer::AddConflict`]).

A [`STextMergeChange`] has its rows on the left, in the base and on the right, and its rows in the result.  For each
side it has what the side did to the base's rows ([`ETextMergeKind`]) and what has been done with it
([`ETextMergeState`]): waiting, taken or ignored.  A change is resolved when neither side is waiting.

A missing text is given as the empty text.  A file both sides added has no base, so its one empty row is what both
changed; a file one side deleted has that side empty.

### The result

The result is the base to begin with.  The merge doesn't hold its text: it knows each change's rows in it, and what is
done to a change gives the one edit to make ([`CTextMergeEdit`]), which whatever holds the text makes.  A view makes
it in its text area, so it is an undo step like any other; a test makes it in a [`CTextRows`]
([`CTextMergeEdit::Apply`]).

| Function | What it does |
|---|---|
| [`CTextMerge::Take`] | The change's rows in the result become the side's rows, whatever is there.  In a conflict whose other side was taken already, the side's rows go in after the change's rows, so both are kept. |
| [`CTextMerge::Ignore`] | Nothing in the result changes.  It resolves a change that isn't a conflict, and only its own side of one that is. |
| [`CTextMerge::ResolveUsing`] | Takes the side and ignores the other. |
| [`CTextMerge::FindNonConflicting`] | Finds the next change that isn't a conflict with a side waiting, to take every such change from the left, the right or both. |

A change both sides made is taken, or ignored, once for both.  Only a waiting side can be taken or ignored.  The
result always has a row: when every row is replaced by none, one empty row is left.

### Simple conflicts

A simple conflict is one whose two sides changed different words of its rows: the start of a row by one and its end
by the other, say.  [`CTextMerge::ResolveSimple`] resolves it with no choice made, as IntelliJ's Resolve Simple
Conflicts does: the base's rows with both sides' words become its rows in the result, and both sides are taken.

The base's rows are compared with each side's by words ([`CTextComparison::CompareWords`]): a word, a run of
whitespace, or any other character, a line feed among them, each compared whole.  The conflict is simple if no word of
the base is changed by both sides and no change of one side touches a change of the other
([`CTextMerge::MergeWords`]).  So a row added by one side beside a row the other changed is simple, unless the word
changed is at that end of its row.

Only a conflict nothing has been done with is resolved so ([`CTextMerge::CanBeSimple`]): both sides waiting, and its
rows in the result not edited by hand.  One with a side that has no rows isn't simple, nor one whose rows are longer
than a block the diff compares by word ([`TEXT_DIFF_MAX_REFINE_LENGTH`]).  [`CTextMerge::FindSimple`] finds the next
one, to resolve them all.

### Editing the result by hand

The result is typed into as well.  The merge is told each edit as a text document's listeners are
([`CTextMerge::Edited`], given a [`STextDocumentChange`]), and moves its changes' rows in the result:

- Rows put in or taken out above a change move it.
- Rows put in inside a change grow it, and its rows taken out shrink it.  Typing in a change doesn't resolve it; it
  marks it as edited ([`STextMergeChange::bEdited`]).
- A change whose rows are all taken out is a point.  Rows put in at a point, or at a change's first row, go above it.
  A point taken gets the side's rows where it is.

An edit the merge gave ([`CTextMergeEdit`]) isn't told to it as typing: the merge moved its changes when it gave the
edit.  [`CTextMergeEdit::GetReplacement`] says what to replace in a text document to make one.

### Undo

Undo and redo are the text's own.  For each state of its history the merge keeps what has been done with each change,
its rows in the result and whether it was edited ([`STextMergeChangeState`]).  [`CTextMerge::KeepFirstState`] keeps the
changes for the history's first state, and [`CTextMerge::UndoChanged`] is told what a text's view is told of its
history ([`STextUndoChange`]):

| The history | The merge |
|---|---|
| An edit was kept | Forgets the states after the one before it, which the history has dropped, and keeps the changes for the new state. |
| An edit was merged into the one before (typing) | Gives that state its new number and keeps the changes for it again. |
| An undo or a redo | Puts back what was kept for the state it lands on. |

An undo's own edits go through [`CTextMerge::Edited`] first and move the changes; what was kept is put back over
that.  So a change taken and then undone is waiting again, where it was.  No more states are kept than a history keeps
([`TEXT_MERGE_KEPT_STATES`]): the oldest goes first, as the history's does.

### Rows between the panes

[`CTextMerge::TransferRow`] maps a row of one pane of a view (the left, the result or the right,
[`ETextMergePane`]) to the row it lines up with in another, as [`CTextDiffLineMapper`] does for two sides.  Between the
changes rows map one to one; inside a change a row maps across it in proportion.  A side maps to the other side
through the result, so the three panes agree.

### Against git

For texts `git merge-file` merges with no conflict, every change taken gives git's output.  Both use Myers' algorithm,
but where rows alike let a change be found in more than one place they can choose differently, and one then finds a
conflict the other doesn't.  Over generated texts of very few kinds of row, they disagreed less than one time in a
hundred.

## Tests

[`TestStandardLib/TestTextDiff.cpp`]: lines, separators, a missing final newline, each whitespace policy, words, gaps,
squash, characters, offsets, block types, the refine limit, many lines and files (`Input/TextDiff`).  Myers is
tested on its edges, reused, and on random sequences checked to be a minimal edit (n + m - 2 LCS, against a dynamic
programming table).  Gap refinement, squash and unterminated lines were checked by mutation when written
(2026-11-05).  The line mapper's tests are there too.

[`TestStandardLib/TestTextMerge.cpp`]: rows; a change on one side, the same on both, a conflict, blocks that touch, no
base and an empty side; lost line feeds and changed line endings; rows put in among rows alike; a narrowed conflict;
taking, ignoring and resolving, with the result's text after each.  Random texts check that every change resolved
using one side gives that side's text.  Sixty texts merged by `git merge-file` (2.43) with no conflict give its
output.

The result edited by hand is tested by rows (put in and taken out above, inside, below and across changes, and at a
point), and with a text document edited as a text area edits it ([`CTextEditing`]): a change taken, typing, a
selection replaced, undo and redo, the states kept, renumbered, dropped by an edit after an undo and limited to the
history's.  The row mapper's tests are there too.

Simple conflicts: the two ends of a row changed; the same word changed by both; changes that touch; a row added
beside a row changed; two rows, one changed by each side; a conflict typed into, or with a side taken or ignored; and
every simple conflict of a text resolved in turn.

## Not done

- A git revision as a source inside [`CTextDiffProducer`]: the IDE reads revisions itself
  ([`CGitRepository::ReadRevisionText`], [`CGitRepository::ReadHeadText`]) and passes text, so only another user
  would need it.
- The line pass has no size limit: two large, wholly different texts cost Myers' O(ND) in full.
- Blocks over the refine limit show lines only, with no hint in the result that fragments were skipped.
- A merge compares every row alike.  IntelliJ compares the rows that matter first (not blank ones or a lone brace),
  which keeps such rows from lining a change up in the wrong place.
- A merge has no whitespace policy: rows are compared byte for byte.
