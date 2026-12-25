## [`CTimer`]

A stopwatch in milliseconds, updated once a frame.  It reads the clock only when told to: Init and Reset note the
start, and Update works out the time since the start and since the Update before, in whole milliseconds and in
seconds, and the updates a second.  The getters return what the last Update worked out, so they all describe the
same moment however long after it they are asked.

The clock is [`GetDebugTickCount`], milliseconds from a clock that only goes forward (`#!text CLOCK_MONOTONIC` on
Linux, the performance counter on Windows, the kernal's ticks of 3.90625 ms on the HCP65).  A 65C64 program, and
one run with no kernal, has no clock: no time passes.  [`GetDebugMicroseconds`] is the same clock in microseconds,
for timing what takes less than a millisecond, as the time between two updates can.

How it is driven:

- A frame loop calls Update once a frame and reads the frame's length (GetUpdateTimeInSeconds).  WindowLib's window
  keeps one this way.
- Code timing a piece of work calls Init before it and Update after, then reads the total.
  TestLib times a test run so.

[`gcTimer`] is one for a program to use.  Nothing in the libraries initialises or updates it: the program does.
StandardLib's alarms count down by its update time ([`CTimerAlarm::Update`]).

miTotalTime and miUpdateTime are whole milliseconds, so two updates within the same millisecond give a miUpdateTime of
0.  The update time in seconds and the updates a second are worked out from microseconds, so they are 0 only when no
microsecond passed between the two.  On the HCP65 that is any two updates in one of the kernal's ticks.

### [`CTimer::miStart`]

The clock's milliseconds when the timer was initialised or last reset: the total time is counted from it.

### [`CTimer::miStart2`]

The clock's milliseconds at the last Update, or at Init if there has been none: the update time is counted from
it.  Reset doesn't change it.

### [`CTimer::miUpdateMicroseconds`]

[`GetDebugMicroseconds`] at the last Update, or at Init, which mfUpdateTime is counted from.  Reset doesn't change it.

### [`CTimer::miTotalTime`]

The milliseconds from the start to the last Update.  Init and Reset set it to 0.

### [`CTimer::miUpdateTime`]

The milliseconds from the Update before to the last Update; for the first Update, from Init.

### [`CTimer::mfTotalTime`]

miTotalTime in seconds.  Update sets it, and Init and Reset set it to 0.

### [`CTimer::mfUpdateTime`]

The seconds from the Update before to the last Update, worked out from microseconds: two updates can be in one
millisecond, where miUpdateTime is 0.

### [`CTimer::mfUpdatesPerSecond`]

One over mfUpdateTime, which is the rate the updates are coming at, judged from the last one alone: it isn't
averaged.  It is 0 when the update time is less than a microsecond.

### [`CTimer::Init`]

Starts the timer now: notes the clock as the start and as the last update, and sets every time to 0.

### [`CTimer::Update`]

Reads the clock and works out the times: the total since the start, the time since the Update before, both in
seconds too, and the updates a second.  It then notes the clock as the last update.

### [`CTimer::Reset`]

Starts the total again from now: notes the clock as the start and sets both totals to 0.  It leaves the last update's
time alone, so the next Update's update time is still measured from the Update before.

### [`CTimer::Kill`]

Does nothing: the timer owns nothing.

### [`CTimer::GetUpdateTimeInSeconds`]

Returns the seconds between the last two Updates.

### [`CTimer::GetTotalTimeInSeconds`]

Returns the seconds from the start to the last Update.

### [`CTimer::GetUpdateTimeInMillieconds`]

Returns the whole milliseconds between the last two Updates.

### [`CTimer::GetTotalTimeInMillieconds`]

Returns the whole milliseconds from the start to the last Update.
