## [`CDate`]

A calendar date: a year, a month and a day in four bytes.  It is the type behind [`PT_Date`]
([`CTypeNames`] gives its size), a value that is copied freely and has nothing to free.

Most of the class isn't written.  Only Init(iYear, iMonth, iDay), Save and Load have bodies; every other function
the header declares has none, so a call of one compiles and then fails to link.  Nothing checks that a date is
a real one: the month and day are kept as given.  [`CTypeParser::ParseDate`] returns an error for any text, so a
date can't be read from text either.  [`EDateRounding`] ([`DR_Truncate`], [`DR_RoundDown`]) is declared for
YearsBetween and MonthsBetween, which have no bodies.

[`NAMED_CLASS`] gives it StaticClassName, ClassName and ClassSize.

### [`CDate::miYear`]

The year, as given to Init: the code doesn't say which calendar or what a negative year means.

### [`CDate::miMonth`]

The month, as given to Init.  Whether January is 0 or 1 the code doesn't say, as nothing reads it.

### [`CDate::miDay`]

The day of the month, as given to Init.

### [`CDate::Init`]

Init(iYear, iMonth, iDay) sets the three fields to its arguments, unchecked.  Init() is declared to set the date to
today, but it has no body: a call of it doesn't link.

### [`CDate::Today`]

Declared, with no body: a call of it doesn't link.

### [`CDate::Tomorrow`]

Declared, with no body: a call of it doesn't link.

### [`CDate::Yesterday`]

Declared, with no body: a call of it doesn't link.

### [`CDate::AddDays`]

Declared, with no body: a call of it doesn't link.

### [`CDate::SubtractDays`]

Declared, with no body: a call of it doesn't link.

### [`CDate::ToStringCCYYMMDD`]

Declared, with no body: a call of it doesn't link.

### [`CDate::DaysInYear`]

Declared, with no body: a call of it doesn't link.

### [`CDate::YearsBetween`]

Declared, with no body: a call of it doesn't link.

### [`CDate::MonthsBetween`]

Declared, with no body: a call of it doesn't link.

### [`CDate::GetYear`]

Declared, with no body: a call of it doesn't link.  Read miYear instead.

### [`CDate::GetMonth`]

Declared, with no body: a call of it doesn't link.  Read miMonth instead.

### [`CDate::GetDayInMonth`]

Declared, with no body: a call of it doesn't link.  Read miDay instead.

### [`CDate::GetDayInYear`]

Declared, with no body: a call of it doesn't link.

### [`CDate::CompareTo`]

Declared, with no body: a call of it doesn't link.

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
