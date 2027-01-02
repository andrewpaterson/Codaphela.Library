# Sounds with a Place

<!-- cpp
#include "SoundLib/SoundPlayer.h"
Ptr<CSoundPlayer>		mpPlayer;
Ptr<CSoundDefinition>	mpExplosion;
Ptr<CSoundDefinition>	mpEngineSound;
Ptr<CPlayingSound>		mpEngine;
SFloat32Vec3			sCamera;
SFloat32Vec3			sCameraRight;
SFloat32Vec3			sShip;
-->

A sound may be somewhere in the game: an explosion to the left, a ship's engine going past.  How far away it is sets its
volume, and which way it is sets its pan.

[`CSoundPlayer::PlayAt`] and [`CSoundPlayer::StartAt`] play a sound at a place.  A game moves one it started with
[`CPlayingSound::SetPosition`], and moves the [`CSoundListener`] ([`CSoundPlayer::GetListener`]).  Each Update hears every
sound from where both are now.  A sound that isn't given a place is heard as it was recorded.

```cpp
mpPlayer->GetListener()->Set(&sCamera, &sCameraRight);
mpPlayer->PlayAt(mpExplosion, &sShip);

mpEngine = mpPlayer->StartAt(mpEngineSound, &sShip);
mpEngine->SetPosition(&sShip);      // each frame
```

Positions are in the game's own units.  A stereo recording with a place is made one sound, as its two sides can't both be
where it is.

## The listener

In a game in 3D the listener has a position and the direction of its right ([`CSoundListener::Set`]), usually the
camera's.  A sound's pan is how much of the direction to it lies along that right: 1 straight to the right, 0 ahead,
behind, above or below, and 0.71 at 45 degrees.

In a flat game the listener is the middle of the screen ([`CSoundListener::SetFlat`]), and a sound's pan is how far across
the screen it is.  The half width it's given is the distance at which a sound is heard from one side only.  A larger one
than the screen's own keeps some of every sound in both ears, which is easier on headphones.

The pan keeps a sound's power the same from one side to the other ([Pan](../windowlib/sound.md#pan)), and the voice's
glide joins up its steps, so a sound crossing the screen neither dips in the middle nor clicks.

## Distance

A sound's Range is how far off it can be heard, and its Near how close it's at full volume (a tenth of the range unless
set).  Between them the volume falls as Near over the distance, as sound does when it spreads, brought down so that it's
nothing at the range.

| Distance (Near 10, Range 100) | Volume |
|---|---|
| 10 or less | 1 |
| 20 | 0.44 |
| 50 | 0.11 |
| 100 or more | 0 |

With no Range a sound is at full volume from anywhere, as in a game whose whole world is on the screen.

Within its Near distance in 3D a sound's pan is drawn in towards the middle.  One that passed through the listener would
otherwise jump from one ear to the other.

## Out of range, and out of room

A sound that's played once and is out of range isn't started.  One that loops is, and goes on unheard: an engine is then
still running, and at the right point in its loop, when its ship comes near.  Unheard voices cost little, as the mixer
moves them on without reading a frame ([`CSoundVoice::Skip`]).  Neither counts towards a limit.

A looping sound that gives way to others isn't stopped either.  It waits ([`CPlayingSound::IsWaiting`]), and is heard
again when there is room or when it's loud enough to take another's place.  So of twenty engines with a limit of four, the
nearest four are heard, whichever they are at the time.  It has to be a quarter louder than the one it takes over from,
or two at much the same distance would take it in turns.

## Merging

The same sound in two places at once isn't one sound, so plays within the [gap](index.md#the-same-sound-many-times) are
merged only if they're closer together than a tenth of the sound's range.  For a sound with no range in a flat game it's a
tenth of the half width.

## Doppler

With a speed of sound ([`CSoundListener::SetSpeedOfSound`]) a sound coming closer is higher and one going away lower, by the
velocities the game gives ([`CPlayingSound::SetVelocity`], [`CSoundListener::SetVelocity`]).  The shift is kept within an
octave either way.  It's off unless set.

The velocities are asked for rather than worked out from the positions, as something put in another place at once would
otherwise shriek.

## Tests

| Test | Covers |
|---|---|
| [`TestSoundLib/TestSoundListener.cpp`] | distance, pan and Doppler by themselves |
| [`TestSoundLib/TestSoundPositions.cpp`] | a sweep from side to side, range, the nearest few of many, merging, stereo recordings |
