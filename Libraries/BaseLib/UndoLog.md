## [`SUndoLogStep`]

One step of an undo log: an edit, a rename, or a document made or removed.  The three flags say which; with none set
it is an edit.  [`CUndoLog::AddStep`] makes every step as an edit and the function that logged it sets the flag and
the other strings.  A document is known by its name, which the HCP65 IDE makes its file's name.

| Step | szDocument | szRenamed | szContent | Its undo |
|---|---|---|---|---|
| An edit | The document edited. | Empty. | Empty. | The document's own history goes back from uiIdAfter to uiIdBefore. |
| A rename (bRename) | The old name. | The new name. | Empty. | The log's user renames it back. |
| A document made (bCreated) | Its name. | The document it was made beside. | Its text, while the making is undone. | The log's user takes the document away and keeps its text in the step. |
| A document removed (bDeleted) | Its name. | The document it was beside. | Its text, from the start. | The log's user makes the document again from the text. |

The ids are those of the document's own undo history ([`CUndoStack`]'s snapshot ids, as [`STextUndoChange`] gives
them), and are 0 for the three steps that aren't edits.  The log reads a step's fields and sets uiIdAfter, uiUndone
and szDocument; its user reads the rest through [`CUndoLog::Get`] and writes szContent.

### [`SUndoLogStep::szDocument`]

The name of the document the step is of: the one edited, made or removed, or a renamed document's old name.
[`CUndoLog::RenameDocument`] changes it on every step of the document but its renames when the document is renamed.

### [`SUndoLogStep::szRenamed`]

Empty for an edit.  For a rename, the document's new name.  For a document made or removed, the name of the document
it was beside: the IDE puts a file it makes again into the projects that one is in.

### [`SUndoLogStep::szContent`]

A document's text, kept so the document can be made again.  [`CUndoLog::Deleted`] sets it for a document removed.  For
a document made it is empty until the making is undone: the log's user sets it then, as the IDE does before it
removes the file, and reads it back to redo.

### [`SUndoLogStep::uiIdBefore`]

For an edit, the id of the document's state before it.  0 for the other steps.

### [`SUndoLogStep::uiIdAfter`]

For an edit, the id of the document's state after it.  [`CUndoLog::Merged`] replaces it when the next letter typed is
merged into the edit.  0 for the other steps.

### [`SUndoLogStep::uiGroup`]

The number of the group the step was logged in.  Steps of one group are undone and redone together.  A step logged
outside [`CUndoLog::BeginGroup`] and [`CUndoLog::EndGroup`] has a group of its own.

### [`SUndoLogStep::uiUndone`]

0 while the step isn't undone.  When it is undone, [`CUndoLog::MarkUndone`] sets it to the log's count of undos, so
the highest one in the log is the step undone last.  [`CUndoLog::MarkRedone`] sets it back to 0.

### [`SUndoLogStep::bRename`]

Whether the step is a document renamed, logged by [`CUndoLog::Renamed`].

### [`SUndoLogStep::bCreated`]

Whether the step is a document made, logged by [`CUndoLog::Created`].

### [`SUndoLogStep::bDeleted`]

Whether the step is a document removed, logged by [`CUndoLog::Deleted`].

## [`CUndoLog`]

The edits of many documents in the order they were made, in groups.  Each document has its own undo history
([`CTextUndo`], in a [`CUndoStack`]); the log is what makes one undo of them all, the newest edit anywhere being the
next one undone.  The HCP65 IDE has one for all its open files, in [`CIDEEdit`].

The log only records.  It never touches a document or a file: its user does each undo with the document's own
history, or by renaming, making or removing a file, and tells the log what it did.

How it is driven:

- The user logs each edit from its text's [`CTextEditingView::UndoChanged`]: [`TUC_Kept`] becomes Kept and
  [`TUC_Merged`] becomes Merged.  A rename, a document made and a document removed are logged with Renamed, Created
  and Deleted.
- The steps logged between BeginGroup and EndGroup are one group, of any number of documents: a rename's edits in
  twenty files, say.  Groups nest, and the outermost is the group.  A step logged outside a group is a group of its
  own.
- To undo, the user asks FindUndoGroup for the group of the newest step not undone, walks the steps from the newest
  (NumSteps, Get), undoes each step of that group that isn't undone and calls MarkUndone for it.  To redo it asks
  FindRedoGroup for the group undone last and walks from the oldest, calling MarkRedone.
- When a document is undone or redone by itself, the user tells the log with Undone or Redone ([`TUC_Undone`],
  [`TUC_Redone`]).  Each marks the step and returns its group, and the user then undoes or redoes the rest of that
  group, so a group isn't left half undone.
- RemoveDocument forgets the edits of a document that closed, as its history went with it.  RenameDocument keeps a
  renamed document's edits under its new name.

A new step of a document, its removal among them, drops that document's undone steps, which can't be redone any more.
The undone steps of other documents stay and can still be redone.

The log keeps 1,000 steps ([`UNDO_LOG_MAXIMUM`]) unless Init is given another number, and drops the oldest past that.
A step is found by its index, which changes whenever a step is dropped, so a user that removes steps while it walks
the log starts its walk again.

Undone and Redone look for one step whose two ids are the ones given.  An undo that takes a document back over
several edits at once ([`CTextEditing::UndoTo`] can) has no such step, and each step from the one state to the other
is marked (MarkSteps).

### [`CUndoLog::masSteps`]

The steps, oldest first.

### [`CUndoLog::muiNextGroup`]

The number the next group gets.  Init sets it to 0; BeginGroup takes one (TakeGroup) for a new outermost group and
AddStep one for a step logged outside a group.  Clear doesn't set it back.

### [`CUndoLog::muiGroupDepth`]

How many BeginGroup calls haven't had their EndGroup.  While it isn't 0, steps go into the open group.

### [`CUndoLog::muiOpenGroup`]

The number of the group steps go into while muiGroupDepth isn't 0.  BeginGroup sets it when it opens the outermost
group.

### [`CUndoLog::muiUndoCount`]

How many times MarkUndone has been called.  Each step undone is stamped with it, which is how FindRedoGroup knows the
step undone last.  Init and Clear set it to 0.

### [`CUndoLog::muiMaximum`]

The most steps kept, set by Init.  AddStep drops the oldest while there are more.

### [`CUndoLog::Init`]

Initialises the log with no steps and no group open.

- `uiMaximum`: the most steps to keep, 1,000 if left out.  0 is taken as 1.

### [`CUndoLog::Kill`]

Frees every step and the collection of them.

### [`CUndoLog::Clear`]

Removes every step and sets the count of undos to 0.  A group that is open stays open, and group numbers go on from
where they were.

### [`CUndoLog::BeginGroup`]

Opens a group: the steps logged until the matching EndGroup are one group.  If a group is open already it only
counts the call, so the steps go on into the outermost group.

### [`CUndoLog::EndGroup`]

Closes the group the last BeginGroup opened; the outermost one's EndGroup ends the group.  It does nothing with no
group open.

### [`CUndoLog::Kept`]

Logs an edit of szDocument that took it from state uiIdBefore to uiIdAfter, as a new step.  The document's undone
steps are dropped first, as its own history has dropped the states they led to.

### [`CUndoLog::Merged`]

Records that szDocument's last edit was merged with the next, as typing is.  It looks for the newest step of the
document that isn't undone and left it in state uiIdBefore, and sets that step's uiIdAfter to the new id.  If there
is no such step (it was dropped as the oldest, or the document was closed and opened) nothing is logged: the state
uiIdBefore is no longer in the document's history, so the log couldn't undo to it.

- `uiIdBefore`: the id the document's current state had before the merge.
- `uiIdAfter`: the id it has now.

### [`CUndoLog::Renamed`]

Logs that the document szOldDocument was renamed szNewDocument, as a step of its own that the log's user undoes by
renaming it back.  The undone steps of both names are dropped first.  It doesn't move the document's edits to the new
name: the user calls RenameDocument for that too.

### [`CUndoLog::Created`]

Logs that the document szDocument was made, beside szBeside, as a step of its own.  The document's undone steps are
dropped first.  The IDE logs the file a refactoring makes for what it moves, in the group of the edits made with it.

### [`CUndoLog::Deleted`]

Logs that the document szDocument was removed, with the text it had, as a step of its own.  The document's undone steps
are dropped first, and its edits are removed from the log as RemoveDocument removes them.

- `szBeside`: the document it was beside.
- `szContent`: its text, copied into the step for the undo that makes it again.

### [`CUndoLog::Undone`]

Marks the step that a document's own undo has just taken back.  It looks for the newest step of szDocument that isn't
undone and went from uiIdAfter to uiIdBefore, and marks it as MarkUndone does.  The ids are named for the undo, so they
are the other way round from the step's.  If no one step has both ids it marks each step between the two states
(MarkSteps).

- `uiIdBefore`: the id of the document's state before the undo.
- `uiIdAfter`: the id of its state after the undo.
- Returns: the group of the step marked, so that the caller can undo the rest of the group.  If it marked several steps,
  the group of the oldest.  [`MAX_SIZE`] if it marked none.

### [`CUndoLog::Redone`]

Marks the step that a document's own redo has just made again.  It looks for the newest undone step of szDocument that
went from uiIdBefore to uiIdAfter and marks it as MarkRedone does.  If no one step has both ids it marks each step
between the two states (MarkSteps).

- Returns: the group of the step marked, so that the caller can redo the rest of the group.  If it marked several steps,
  the group of the newest.  [`MAX_SIZE`] if it marked none.

### [`CUndoLog::RemoveDocument`]

Removes every edit of szDocument from the log.  Its renames and the steps for making and removing it stay: they are
undone on the disk, not in the document.

### [`CUndoLog::RenameDocument`]

Sets the document's name to szNewDocument on every step of szOldDocument that isn't a rename, so its edits, and the
steps for making and removing it, are found under the new name.  Rename steps keep the names they have.

### [`CUndoLog::FindUndoGroup`]

Finds the group the next undo is of: that of the newest step not undone.

- Returns: the group's number, or [`MAX_SIZE`] if every step is undone or there are none.

### [`CUndoLog::FindRedoGroup`]

Finds the group the next redo is of: that of the step undone last, the one with the highest uiUndone.

- Returns: the group's number, or [`MAX_SIZE`] if no step is undone.

### [`CUndoLog::MarkUndone`]

Marks the step at uiIndex as undone: adds one to the count of undos and stamps the step with it.  The index isn't
checked.

### [`CUndoLog::MarkRedone`]

Marks the step at uiIndex as not undone.  The index isn't checked.

### [`CUndoLog::NumSteps`]

How many steps the log has.

### [`CUndoLog::Get`]

Returns the step at uiIndex, for the log's user to read what to undo and to keep a made document's text in.  The
pointer is good until a step is added or removed.

### [`CUndoLog::IsUndone`]

Whether the step at uiIndex is undone.

### [`CUndoLog::IsRename`]

Whether the step at uiIndex is a document renamed.

### [`CUndoLog::IsCreated`]

Whether the step at uiIndex is a document made.

### [`CUndoLog::IsDeleted`]

Whether the step at uiIndex is a document removed.

### [`CUndoLog::FindStep`]

Looks from the newest step back for an edit of szDocument that ends in state uiIdAfter.  Renames and the steps for
making and removing a document are passed over.

- `uiIdBefore`: the state the edit must start from, or [`MAX_SIZE`] for any.
- `bUndone`: true to look among the undone steps only, false among those not undone only.
- Returns: the step's index, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CUndoLog::RemoveAt`]

Removes the step at uiIndex and frees its three strings.  The steps after it move down one.

### [`CUndoLog::TakeGroup`]

Returns muiNextGroup and moves it on by one.  It goes back to 0 rather than to [`MAX_SIZE`], which FindUndoGroup and
FindRedoGroup return for no group.

### [`CUndoLog::AddStep`]

Adds an edit step for szDocument at the end, in the open group or, with none open, in a new group of its own.  Then
it drops the oldest steps while there are more than the maximum.  Renamed, Created and Deleted make their steps with
it and then set what makes them what they are.

- Returns: the step added.  It is never the one dropped, as the maximum is at least one.

### [`CUndoLog::DropUndone`]

Removes every undone step whose document is szDocument, and every undone rename to that name.  Kept, Renamed, Created
and Deleted call it first: a new step of a document means its undone steps can't be redone.

### [`CUndoLog::MarkSteps`]

Marks every step of szDocument that leads from state uiIdFrom to state uiIdTo as undone, or as done again if bRedo.
It follows the steps' ids from one to the next, from the newest back for an undo and from the oldest on for a redo.
If they don't come to uiIdTo it marks none.  Undone and Redone call it when no one step has both ids.

- Returns: the group of the last step marked, or [`MAX_SIZE`] if none was.
