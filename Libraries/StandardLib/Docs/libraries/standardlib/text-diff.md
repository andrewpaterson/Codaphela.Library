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

### Important rows first

Compared all at once, rows are matched so that as many as can be are, whatever they are.  A blank row or a lone brace
is then as good a match as a statement, and a function that was rewritten or put in is matched with the braces and
blank rows of the functions around it.  Its change comes out as many small ones spread over them, which touch what
the other side changed there.

So [`CTextComparison::CompareRows`] compares in two steps, as IntelliJ compares lines (its `ByLineRt.compareSmart`):

- A row is important if it has more than [`TEXT_COMPARISON_UNIMPORTANT_CHARS`] bytes that aren't whitespace
  ([`IsImportantTextRow`]; a carriage return is whitespace there, so a row is as important whatever its line
  ending).  A blank row, a brace and `};` aren't.
- The important rows of the two texts are compared alone, with Myers.  Each two that are matched are a matched pair
  of rows, whatever is around them.
- The rows between one matched pair and the next, before the first and after the last, are then compared with each
  other ([`CTextComparison::CompareGap`]): the rows that aren't important, and the important ones no match was found
  for.  A blank row or a brace is matched only with one between the same important rows.

Rows are still compared byte for byte in both steps.  IntelliJ's first step ignores whitespace and a later one
corrects it; a merge has no whitespace policy, so there is nothing to correct.  Texts with no important rows are
compared all at once, as before.

### Changes

[`CTextMergeProducer::Produce`] compares the base with the left and with the right, and joins the two lists of blocks
in the base's order:

- A block that only puts rows in, or only takes them out, among rows like its own could be at any of several places.
  It is first put at one that only the rows around it decide ([`CTextMergeProducer::Slide`], below), so the same row
  put in by both sides among rows like it is found at the same place in both lists.
- Blocks of the two sides that overlap or touch in the base are one change ([`CTextMergeProducer::Join`]), as they are
  to `git merge-file`.
- A joined change whose left rows and right rows are the same is one both sides made
  ([`STextMergeChange::bSame`]).
- One the sides changed differently is a conflict ([`STextMergeChange::bConflict`]).  It is narrowed by the rows its
  two sides begin with alike and end with alike, which are changes both made
  ([`CTextMergeProducer::AddConflict`]).

### Where a block is put

A function put in before one that starts as it does can be found as the function, or as the end of one function and
the start of the next: the rows are the same either way.  The second splits the function below it, and a change the
other side made in that function then touches the block.

[`CTextMergeProducer::Slide`] moves each such block down as far as rows alike allow, a row being left between it and
the next block, and counts how far up it could go from there ([`CTextMergeProducer::CountRowsUp`]), a row being left
after the block before it.  Of those places it takes the first that has one of these, looking from the lowest up
([`CTextMergeProducer::FindBounded`]), as IntelliJ's `LineChunkOptimizer` prefers them:

1. the row after the block, or the row before it, is blank;
2. the block's own first or last row is blank;
3. and 4. the same two, with a row that isn't important for the blank one.

With none of them anywhere the block stays as far down as it went.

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

For the texts of the tests that `git merge-file` merges with no conflict, every change taken gives git's output.  Both
compare with Myers' algorithm, but git compares every row at once and chooses a block's place its own way, so where
rows alike let a change be found in more than one place the two can choose differently.  One then finds a conflict
the other doesn't.

Measured over generated C functions (2026-12-24, git 2.43), 4,000 texts at each of three sizes of vocabulary, from
6 kinds of statement to 20:

- Where each side changed, put in or took out functions of its own, never ones that touch, the merge that was meant
  is known.  Git found a conflict in 66, 52 and 40 of the 4,000; this merge in 41, 22 and 6.  Comparing every row
  at once and putting blocks as far down as they go, as it did before, it found 73, 58 and 40.
- Each gave a merge that wasn't the one meant, with no conflict, in at most 5 of the 4,000 (this merge in 2, 3 and
  none).  Those were functions beside their own copies, or with the statements of another, where the rows don't say
  which of the two the other side's change belongs to.
- Where rows were put in, taken out and changed at random, with no thought for functions, no merge is the one
  meant.  The two disagreed about whether there was a conflict in 75 of 3,000 texts: only this merge found one in
  42, only git in 33.  Comparing every row at once, it had disagreed in 40.

## Tests

[`TestStandardLib/TestTextDiff.cpp`]: lines, separators, a missing final newline, each whitespace policy, words, gaps,
squash, characters, offsets, block types, the refine limit, many lines and files (`Input/TextDiff`).  Myers is
tested on its edges, reused, and on random sequences checked to be a minimal edit (n + m - 2 LCS, against a dynamic
programming table).  Gap refinement, squash and unterminated lines were checked by mutation when written
(2026-11-05).  The line mapper's tests are there too.

[`TestStandardLib/TestTextMerge.cpp`]: rows; a change on one side, the same on both, a conflict, blocks that touch, no
base and an empty side; lost line feeds and changed line endings; rows put in among rows alike; a narrowed conflict;
taking, ignoring and resolving, with the result's text after each.  Random texts, some of their rows important,
check that every change resolved using one side gives that side's text.  Seventy-two texts merged by
`git merge-file` (2.43) with no conflict give its output, twelve of them functions.

The two steps of the comparison are tested on rows alone: an important row matched where more braces could have
been, no important rows and nothing else, the rows before the first matched pair and after the last, important rows
with no match, the last row, and blocks added to a list.  Two merges that comparing every row at once got wrong, and
that `git merge-file` finds a conflict in, give the merge that was meant: one needs the important rows first, the
other the block put beside a blank row.  Where a block is put is tested by each of its rules, with nothing to choose
by, and against the block before it.  Each part was checked by mutation when written (2026-12-24).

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
- The diff's lines ([`CTextComparison::CompareLines`]) are compared all at once, not the important ones first as a
  merge's rows are: a diff view can show a rewritten function as several small changes around braces it kept.
- IntelliJ's `LineChunkOptimizer` also joins two changes that rows alike let be one; a merge's blocks aren't joined.
- A merge has no whitespace policy: rows are compared byte for byte.
