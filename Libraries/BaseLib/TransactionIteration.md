## [`CTransactionIteration`]

The sorted lists of indices and names a transaction iterates.  A store iterates by walking its tree, but a
transaction's records come from two places, the store and its own changes or old versions, so it gathers the
candidates into a list when an iteration starts and steps through that.  [`CReadTransaction`] and
[`CWriteTransaction`] each hold one.

A transaction drives it the same way for indices and for names:

1. Its start function calls StartIndices (or StartNames), which empties the list and returns it to be filled.
2. The transaction fills it, from the store and from what it holds itself, then calls SortIndices (or SortNames),
   which sorts it and takes out what is there twice.
3. Each step calls NextIndex (or NextName).  The transaction checks that the record or name is still one it sees
   before it returns it, so the list may hold more than the iteration gives.

There is one list of each kind, so a transaction has one index iteration and one name iteration at a time: starting
another forgets the first.

[`CopyTransactionName`], declared beside the class, is the transactions' way to give a name found as a [`CChars`]
to a caller's char buffer: it copies the name, cut to fit, and its length when the name was found, and an empty
string and 0 when it wasn't.  It writes to the buffer either way, so the buffer mustn't be NULL.

### [`CTransactionIteration::maoiIndices`]

The indices of the index iteration, sorted and each once after SortIndices.

### [`CTransactionIteration::miIndexPosition`]

Which of maoiIndices NextIndex gives next.

### [`CTransactionIteration::maszNames`]

The names of the name iteration, sorted and each once after SortNames.

### [`CTransactionIteration::miNamePosition`]

Which of maszNames NextName gives next.

### [`CTransactionIteration::Init`]

Initialises both lists, empty, with both positions at the start.

### [`CTransactionIteration::Kill`]

Frees both lists.

### [`CTransactionIteration::StartIndices`]

Empties the list of indices and puts its position back to the start.

- Returns: the list, for the transaction to add its indices to.

### [`CTransactionIteration::SortIndices`]

Sorts the list of indices, lowest first, takes out the repeats, and puts its position back to the start.

### [`CTransactionIteration::NextIndex`]

Sets poi to the next index of the list and moves on.

- Returns: false, with poi unchanged, when the list is used up.

### [`CTransactionIteration::StartNames`]

Empties the list of names and puts its position back to the start.

- Returns: the list, for the transaction to add its names to.

### [`CTransactionIteration::SortNames`]

Sorts the list of names, takes out the repeats, and puts its position back to the start.

### [`CTransactionIteration::NextName`]

Returns the next name of the list and moves on.  The name is the list's own string: it lasts until the next
StartNames or Kill.

- Returns: the name, or NULL when the list is used up.
