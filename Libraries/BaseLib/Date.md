## [`CDate`]

A calendar date: a year, a month and a day in four bytes.  It is the type behind [`PT_Date`]
([`CTypeNames`] gives its size), a value that is copied freely and has nothing to free.

Most of the class isn't written.  Only the two Inits, Today, Save and Load have bodies; Equals, After and Before
have none, so a call of one compiles and then fails to link.  Nothing checks that a date is
a real one: the month and day are kept as given.  [`CTypeParser::ParseDate`] returns an error for any text, so a
date can't be read from text either.

[`NAMED_CLASS`] gives it StaticClassName, ClassName and ClassSize.

### [`CDate::miYear`]

The year, as given to Init: the code doesn't say which calendar or what a negative year means.

### [`CDate::miMonth`]

The month, as given to Init.  Whether January is 0 or 1 the code doesn't say, as nothing reads it.

### [`CDate::miDay`]

The day of the month, as given to Init.

### [`CDate::Init`]

Init(iYear, iMonth, iDay) sets the three fields to its arguments, unchecked.  Init() sets the date to today (Today).

### [`CDate::Today`]

Sets the date to the machine's local date now, which it takes from a [`CDateTime`] ([`CDateTime::Init`]).

### [`CDate::Equals`]

Declared, with no body: a call of it doesn't link.

### [`CDate::After`]

Declared, with no body: a call of it doesn't link.

### [`CDate::Before`]

Declared, with no body: a call of it doesn't link.

### [`CDate::Save`]

Writes the year as two bytes, then the month and the day as a byte each.  It goes on after a write that fails.

- Returns: false if any of the three writes failed.

### [`CDate::Load`]

Reads the year, the month and the day as Save wrote them.  It goes on after a read that fails, so the fields after
it may be read from the wrong bytes.

- Returns: false if any of the three reads failed.
