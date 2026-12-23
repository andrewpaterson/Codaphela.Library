## [`CDateTime`]

A date and the nanoseconds since its midnight.  It is the type behind [`PT_DateTime`], and all it can do is save
and load itself: Init has an empty body, nothing sets the time from a clock, and no function reads the time back as
hours, minutes and seconds.  A holder sets the two fields itself.

[`NAMED_CLASS`] gives it StaticClassName, ClassName and ClassSize.

### [`CDateTime::mcDate`]

The date, a [`CDate`].  Save and Load write and read it first.

### [`CDateTime::miNanosecondsInDay`]

The time of day as nanoseconds since midnight of mcDate, by its name: no code sets or reads it but Save and Load,
so the range and the time zone are the holder's to keep.

### [`CDateTime::Init`]

Does nothing.  The header's comment says it sets the date and time to now, but the body is empty: both fields are
left as they were, uninitialised in a new object.

### [`CDateTime::Save`]

Writes the date ([`CDate::Save`], four bytes) and then the nanoseconds as eight bytes.  It goes on after a write
that fails.

- Returns: false if either write failed.

### [`CDateTime::Load`]

Reads the date and then the nanoseconds, as Save wrote them.  It goes on after a read that fails.

- Returns: false if either read failed.
