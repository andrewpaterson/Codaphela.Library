## [`CTimer`]

A stopwatch in milliseconds, updated once a frame.  It reads the clock only when told to: Init and Reset note the
start, and Update works out the time since the start and since the Update before, in whole milliseconds and in
seconds, and the updates a second.  The getters return what the last Update worked out, so they all describe the
same moment however long after it they are asked.

The clock is [`GetDebugTickCount`], milliseconds from a clock that only goes forward (`#!text CLOCK_MONOTONIC` on
Linux, the performance counter on Windows, the kernal's ticks of 3.90625 ms on the HCP65).  A 65C64 program, and
one run with no kernal, has no clock: no time passes.  [`GetDebugMicroseconds`] is the same clock in microseconds,
for timing what takes less than a millisecond; the timer doesn't use it.

How it is driven:

- A frame loop calls Update once a frame and reads the frame's length (GetUpdateTimeInSeconds) and the frame rate
  (GetUpdatesPerSecond).  WindowLib's window keeps one this way.
- Code timing a piece of work calls Init before it and Update after, then reads the total or calls HumanReadable.
  TestLib times a test run so.

[`gcTimer`] is one for a program to use.  Nothing in the libraries initialises or updates it: the program does.
StandardLib's alarms count down by its update time ([`CTimerAlarm::Update`]).

The times are whole milliseconds, so two updates within the same millisecond give an update time of 0, and the
updates a second are then 0 too, not a large number: more than 1,000 updates a second read as none.

### [`CTimer::miStart`]

The clock's milliseconds when the timer was initialised or last reset: the total time is counted from it.

### [`CTimer::miStart2`]

The clock's milliseconds at the last Update, or at Init if there has been none: the update time is counted from
it.  Reset doesn't change it.

### [`CTimer::miTotalTime`]

The milliseconds from the start to the last Update.  Init and Reset set it to 0.

### [`CTimer::miUpdateTime`]

The milliseconds from the Update before to the last Update; for the first Update, from Init.

### [`CTimer::mfTotalTime`]

miTotalTime in seconds.  Update sets it and Init clears it.  Reset doesn't: after a Reset it keeps the old total
until the next Update, while miTotalTime is 0 (run to see it).

### [`CTimer::mfUpdateTime`]

miUpdateTime in seconds.

### [`CTimer::mfUpdatesPerSecond`]

One over mfUpdateTime, which is the rate the updates are coming at, judged from the last one alone: it isn't
averaged.  It is 0 when the update time is 0.

### [`CTimer::Init`]

Starts the timer now: notes the clock as the start and as the last update, and sets every time to 0.

### [`CTimer::Update`]

Reads the clock and works out the times: the total since the start, the time since the Update before, both in
seconds too, and the updates a second.  It then notes the clock as the last update.

### [`CTimer::Reset`]

Starts the total again from now: notes the clock as the start and sets miTotalTime to 0.  It leaves the last
update's time alone, so the next Update's update time is still measured from the Update before, and it leaves
mfTotalTime at its old value until then.

### [`CTimer::Kill`]

Does nothing: the timer owns nothing.

### [`CTimer::GetUpdateTimeInSeconds`]

Returns the seconds between the last two Updates.

### [`CTimer::GetUpdatesPerSecond`]

Returns the updates a second as the last Update worked it out; 0 if the last two Updates were in the same
millisecond.

### [`CTimer::GetTotalTimeInSeconds`]

Returns the seconds from the start to the last Update.

### [`CTimer::GetUpdateTimeInMillieconds`]

Returns the whole milliseconds between the last two Updates.

### [`CTimer::GetTotalTimeInMillieconds`]

Returns the whole milliseconds from the start to the last Update.

### [`CTimer::HumanReadable`]

Appends the total time to psz as a person reads it: under a second as milliseconds (`21ms`), otherwise as seconds
to three decimals with an `s` after them.  It is the total as of the last Update.
