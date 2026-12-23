## [`CWorkProgress`]

How far along some work is, told in a word another thread may read.  Whoever does the work calls Step with how
much is done of how much; that writes a number from 0 to [`WORK_PROGRESS_WHOLE`] (10,000, all of it) into a 16 bit
word of the caller's.  Whoever shows it reads the word when it likes, on another thread too
([`AtomicLoadShort`]): the write is atomic ([`AtomicStoreShort`]) and nothing else is shared.

Work made of parts gives each part a progress of its own, a share of the whole's: Init(pcWhole, uiFrom, uiTo), made
as the work comes to that part.  So a function that takes a CWorkProgress pointer steps through its own work from
none to all and needn't know what it is a part of.  A function that was given NULL tells no one, and neither do
its parts: Init(pcWhole, ...) takes a NULL whole, so the pointer is passed on unchecked.

A Step is a multiply, a divide and a few tests.  Where that shows beside a loop's own work, step every sixteenth
time.  The mesh cooker and the scene loader report this way.

A progress has no Kill: it owns nothing.  Nothing stops the word going backwards: a part made out of order, or a
Step with less done than before, writes the lower number.

### [`CWorkProgress::mpuiDone`]

The word the progress is written to, or NULL if there is no one to tell.  A part's is its whole's.

### [`CWorkProgress::muiFrom`]

What is done before this work begins, of [`WORK_PROGRESS_WHOLE`]: 0 for the whole work, and for a part where its
share starts.  Step adds this work's own progress to it.

### [`CWorkProgress::muiShare`]

How much of [`WORK_PROGRESS_WHOLE`] this work is: all of it for the whole work, and for a part its share of the
whole's share.

### [`CWorkProgress::Init(uint16*)`]

Initialises the progress of the whole work, told in *puiDone, and writes 0 there: none of it is done.

- `puiDone`: the word to write; NULL to tell no one.

### [`CWorkProgress::Init(CWorkProgress*, uint16, uint16)`]

Initialises the progress of a part of pcWhole's work, the part from uiFrom to uiTo, and writes where the part
starts: what came before it is then done, and none of the part is.  The part's start and share are worked out in
whole units of the 10,000, rounded down, so parts of a small share lose a little.

- `pcWhole`: the work this is a part of; NULL, or one that tells no one, makes a part that tells no one.
- `uiFrom`: where the part starts in pcWhole's work, from 0 to [`WORK_PROGRESS_WHOLE`].
- `uiTo`: where it ends, on the same scale; it must not be less than uiFrom.

### [`CWorkProgress::Step`]

Writes how far this work has got: uiDone of its uiTotal are done.  The number written is where this work starts
plus that fraction of its share, rounded down.  When uiDone is uiTotal or more, a total of 0 included, all of this
work's share is written.  Totals above 65,535 are halved, with what is done, until they fit, so the arithmetic
stays in 32 bits.  It does nothing if there is no one to tell.

- `uiDone`: how much is done, in any unit.
- `uiTotal`: how much there is, in the same unit.
