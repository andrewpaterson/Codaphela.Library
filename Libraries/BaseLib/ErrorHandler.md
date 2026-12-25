## [`CUserError`]

Keeps the first fatal error's message for the program to show its user.  There is one, [`gcUserError`], and code
that fails in a way its user must be told of calls Set on it: the type converter given a pair of types it can't
convert, the calculator, the preprocessor and StandardLib's channels do.  The program asks Get when it is ready to
show the message.

Every Set logs its text through [`gcLogger`] as a line starting `FATAL ERROR: `.  Only the first is kept: what
follows a failure is usually its consequence, so later ones are logged and dropped.  Each Set returns false, so
a function that returns a bool can fail in one line, `return gcUserError.Set(...)`.

The message is kept in the object itself, [`MAX_USER_ERROR_CHARS`] (4,096) characters with its end, so setting an
error allocates nothing.  Nothing in the libraries calls Init on gcUserError: as a global it starts as zeros, which
is no error.  A test that expects an error calls Init to clear the one before.  The fields have no lock: two
threads that fail at once can both find no error kept and both copy their text.

### [`CUserError::mszUserError`]

The message kept, a C string.  Set copies the first error's text into it, cut to fit.

### [`CUserError::mbUserError`]

Whether a message is kept.  Set sets it with the first error; Init and Kill clear it.

### [`CUserError::Init`]

Clears the error: no message is kept, and the next Set's is.

### [`CUserError::Kill`]

Calls Init, so it clears the error too.  There is nothing to free.

### [`CUserError::Set`]

Logs the error, and keeps it if none is kept yet.

Set(szError) writes `FATAL ERROR: `, the text and a newline to the logger, holding its lock ([`CLogger::Lock`]) so
that no other thread's message comes between them.  If no error is kept it copies the text into mszUserError, cut to
4,095 characters, and marks an error kept, still under the lock; then it calls [`CLogger::Break`], which stops in
the debugger if the logger is set to break on an error.  A later error is logged only.

Set(pszError, bKillErrorString) does the same with a [`CChars`]' text.

- `bKillErrorString`: true, the default, to kill pszError afterwards, so a caller can build a message in a string
  and hand it over.
- Returns: false, always.

### [`CUserError::Set2`]

Joins its arguments into one text and calls Set with it.  Every argument is a C string, and the last must be
[`NULL`], which ends the list.  An argument whose pointer is at or below [`CORRUPT_MEMORY`] (a number passed where
a string was meant, say) ends the list too, with `:Error args corrupt!` added in its place.  A NULL szError sets an
empty message.

- Returns: false, always.

### [`CUserError::Get`]

Returns the message kept.

- Returns: the message, which is the object's own buffer and stays until Init or Kill; NULL if no error was set.
