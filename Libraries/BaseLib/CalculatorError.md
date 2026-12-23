## [`CCalculatorError`]

A calculator's error text, which each error is appended to.  A [`CCalculator`] has one (mcErrors) and gives a pointer
to it to every expression object that is made for it.  The calculator has an error for as long as the text isn't
empty, and a new error is added to the end of the old ones with nothing between them.  [`CCalculator::ClearError`]
empties it by killing it and initialising it again.

### [`CCalculatorError::mszError`]

The errors' text, empty when there is no error.  Init empties it and SetError appends to it.

### [`CCalculatorError::mbUseUserError`]

Whether SetError also gives each error to [`gcUserError`].  Init sets it.

### [`CCalculatorError::Init`]

Initialises the text empty and sets whether errors go to the user error as well.

- `bUseUserError`: true for SetError to call [`CUserError::Set`] with each error too.

### [`CCalculatorError::Kill`]

Frees the text.

### [`CCalculatorError::SetError`]

Appends szError to the text.  If the user error is wanted it also calls [`CUserError::Set`], which logs the error as
"FATAL ERROR", keeps the first one it is given, and on that first one breaks into the debugger if the logger is set to
break on errors.

### [`CCalculatorError::HasError`]

Whether the text isn't empty: an error has been set since Init.

### [`CCalculatorError::GetError`]

Returns the text: every error set since Init, run together.

### [`CCalculatorError::UseUserError`]

Whether errors go to the user error as well.  [`CCalculator::ClearError`] reads it to initialise the text again with
the same choice.
