## [`CDateTime`]

A date and the nanoseconds since its midnight.  It is the type behind [`PT_DateTime`].  Init sets it to now, or to a
time of the C library's, as the machine's local date and time, and it saves and loads itself.  No function reads the
time back as hours, minutes and seconds or compares two times: a holder reads the two fields itself.

[`NAMED_CLASS`] gives it StaticClassName, ClassName and ClassSize.

### [`CDateTime::mcDate`]

The date, a [`CDate`].  Save and Load write and read it first.

### [`CDateTime::miNanosecondsInDay`]

The time of day as nanoseconds since midnight of mcDate.  Init sets it to whole seconds of local time.  Nothing checks
the range of one a holder sets, and no time zone is kept.

### [`CDateTime::Init`]

Sets the date and the time of day to the machine's local time, to the second.  Init() takes the time now, from one
reading of the clock for both fields, so midnight can't fall between them.  If the time can't be made local
(`#!text localtime` fails) both forms set midnight on 1 January 1970.

- `tTime`: the time to set, as the C library's `#!text time` gives it.

### [`CDateTime::Save`]

Writes the date ([`CDate::Save`], four bytes) and then the nanoseconds as eight bytes.  It goes on after a write
that fails.

- Returns: false if either write failed.

### [`CDateTime::Load`]

Reads the date and then the nanoseconds, as Save wrote them.  It goes on after a read that fails.

- Returns: false if either read failed.
