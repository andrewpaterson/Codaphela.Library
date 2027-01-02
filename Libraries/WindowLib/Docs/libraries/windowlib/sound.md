# Playing Sound

A [`CSoundMixer`] plays sounds on the computer: it adds up its voices and writes the mix to the host's output, as a
canvas adds up its draws and shows them.  Each thing playing is a [`CSoundVoice`]: a sound effect, a song, an emulated
sound chip.  The sounds themselves, and the players of tracker modules, are SupportLib's
([Sound](../supportlib/sound.md)).

## The mixer

A window given a [`CNativeSoundFactory`] has a mixer ([`CWindow::GetSoundMixer`]), which mixes on a thread of its own
while the window is shown.  However long the window's thread is busy, what is playing is still heard.

[`CSoundMixer::Mix()`] keeps the host a lead ahead of what it is playing ([`CSoundMixer::SetLead`], 100 ms unless
set): it asks the output how many frames are still queued and mixes the rest of the lead.  The thread does that every
quarter of the lead.

StandardLib's objects can't be used from two threads, so the work is divided:

- voices are added, removed and freed only on the window's thread, under the mixer's lock;
- the mixer's thread plays them through raw pointers, and makes, copies and lets go of no [`Ptr`];
- a voice that has finished stays in the mixer until [`CSoundMixer::RemoveFinishedVoices`], which the window calls each
  tick.

## Voices

Each kind of voice fills a block with its next frames ([`CSoundVoice::Play`]), and [`CSoundVoice::Mix`] puts the
block in the mix at the voice's gain and pan.  So every kind has the same controls.

| Voice | Plays |
|---|---|
| [`CSoundCelVoice`] | a sound cel, once or round its loop |
| [`CSoundStreamVoice`] | frames made as it goes, by a subclass's [`CSoundStreamVoice::Fill`] |
| [`CModuleVoice`] | a MOD or an XM, as a stream |

### Controls

| Control | Does |
|---|---|
| [`CSoundVoice::SetVolume`], [`CSoundVoice::SetDistance`], [`CSoundVoice::SetFade`] | its gain, which is the three multiplied |
| [`CSoundVoice::SetPan`] | puts it from the left (-1.0) to the right (1.0) |
| [`CSoundVoice::SetMono`] | makes one sound of a stereo sound's two sides, for the pan to place |
| [`CSoundVoice::SetPitch`] | plays it faster or slower: 2.0 is an octave up |
| [`CSoundVoice::SetPaused`] | holds it where it is, or lets it go on |
| [`CSoundVoice::FadeOut`] | takes it down to nothing over a time, and it has then finished |
| [`CSoundVoice::Stop`] | finishes it at once, which may click |

The three gains are apart so that what sets one doesn't undo another: a cross-fade sets the fade while a sound that
moves sets the distance.

The controls are set on the window's thread and read on the mixer's.  The voice has a small lock over them, which the
mixer's thread holds only to copy them as it begins a block, so setting one never waits for a mix.

### Groups

Voices in a [`CSoundGroup`] ([`CSoundVoice::SetGroup`]) are turned down, faded and paused together: a game's music, or its
effects.  The group's gain multiplies each voice's own, and a voice is paused if it is or its group is, so a game that
pauses its effects still has the sounds of its menu.  A group may be in another ([`CSoundGroup::GetParent`]), as a game's
groups are all in its master.  A voice reads its group as it begins each block, so a group needs no list of its voices.

### No clicks

A gain that jumps is heard as a click, so a change glides ([`CSoundGlide`]): the gain goes in a straight line to its new
value over the next block mixed, and over at least 5 ms ([`SOUND_VOICE_GLIDE_MS`]) if the block is shorter.  A voice's
first block starts at the gain it was given before it.  Paused, a voice goes down over the same 5 ms and then stays
where it got to.

### Pan

A mono sound's pan keeps its power the same all the way across ([`CSoundVoice::GetPanGains`]).  The left gain is a
cosine and the right a sine, so left² + right² is always 2, and the sound is as loud in the middle as at the sides.
Fading one side down as the other goes up in a straight line would be 3 dB quieter in the middle.

| Pan | Left | Right |
|---|---|---|
| -1.0 | 1.41 | 0 |
| -0.5 | 1.31 | 0.54 |
| 0 | 1.0 | 1.0 |
| 1.0 | 0 | 1.41 |

A stereo sound already has its two sides, so its pan is a balance: it turns the far side down and leaves the near one.

### Voices that can't be heard

A voice with no gain, as one out of range has, is moved on without being mixed ([`CSoundVoice::Skip`]).  A cel's position
is all that changes, so it costs next to nothing and is at the right place when it's heard again.  A stream's frames still
have to be made, and are thrown away.

### Streams

A stream and the host's output have clocks of their own, so the frames waiting go up and down.  A stream starts once
it is its latency ahead (60 ms unless set, [`CSoundStreamVoice::SetLatency`]), starts again the same way if it runs
out, and drops its oldest frames if it gets too far ahead.  The latencies are of the time the frames are heard for, so
at twice the pitch they are twice as many frames.

A tracker module's frames are rendered as 16 bit stereo by SupportLib's [`CModPlayer`] or [`CXMPlayer`], on the mixer's
thread.  A song that loops never runs out, so [`CModuleVoice::Fill`] renders only until the stream is halfway between
its latency and its most latency ahead (155 ms by default), not until its buffer comes back short.  The voice holds the
song.  A song played once finishes when the last of what it rendered has been played, and a tail shorter than the
latency is played without waiting for the stream to fill.

## Full scale

A mix of many voices can pass what the host's samples hold.  [`CSoundLimiter`] then turns the whole mix down, both sides
alike, rather than cut the tops off its waves, which is heard as a crackle.

It turns down at the very frame that is too loud, by just enough, stays there for 10 ms after the last peak (the cycle of
a low note), and comes back up over 250 ms at most.  It doesn't look ahead, so it adds no delay.  A mix that stays within
full scale isn't changed at all.

## Outputs

| Factory | Library | Plays through |
|---|---|---|
| [`CWinWaveoutSoundFactory`] | WinWaveoutLib | Windows' waveOut |
| [`CPulseAudioSoundFactory`] | PulseAudioLib | PulseAudio, loaded when the program runs |
| [`CWinRefSoundFactory`] | WinRefLib | nothing: it keeps the frames for a test to read |

The sound factory is separate from the window factory, so a window library doesn't depend on a sound library.

A game sets a shorter lead, 30 to 40 ms, so that a sound is heard when it happens.  waveOut counts a buffer as full until
it ends, so its buffers are 5 ms, and Windows' timer is made finer while it's open, or the mixer's thread would be woken
too late ([`CWinWaveoutSoundMixer`]).

With no output, because none could be opened or PulseAudio's stream was lost, the mixer goes by the clock and throws
away what it mixes ([`CSoundMixer::NumClockFrames`]).  Voices still play and finish, so a program that waits for one
before it goes on isn't left waiting.

## Tests

| Test | Covers |
|---|---|
| [`TestWindowLib/TestSoundMixer.cpp`] | the lead, cels, loops, streams, modules against their players' own renders, the thread, no output |
| [`TestWindowLib/TestSoundVoice.cpp`] | the glide, volume, pan, pitch, pause, fading out, groups and the limiter |

TestSoundVoice also runs on the 65C64 and the W65C816.
