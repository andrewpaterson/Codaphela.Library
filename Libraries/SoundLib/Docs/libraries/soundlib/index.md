# SoundLib

<!-- cpp
#include "SoundLib/SoundBank.h"
#include "SoundLib/SoundPlayer.h"
#include "WindowLib/Window.h"
Ptr<CWindow>			mpWindow;
Ptr<CSoundBank>			mpBank;
Ptr<CSoundPlayer>		mpPlayer;
Ptr<CSoundDefinition>	mpExplosion;
float64					fSeconds;
-->

SoundLib plays a game's sounds.  A game says what happened ("an explosion, here"), and SoundLib decides what is heard:
which recording, how loud, and what stops to make room.  The mixing is WindowLib's
([Playing Sound](../windowlib/sound.md)), and the sounds and songs are SupportLib's ([Sound](../supportlib/sound.md)).

| Page | Covers |
|---|---|
| [Sounds with a Place](positions.md) | the listener, distance, pan, and what's out of range |
| [Music](music.md) | songs, cross-fades, turning the music down under a sound, and fading groups |

| Class | Is |
|---|---|
| [`CSoundDefinition`] | one of the game's sounds: its recordings and how it's played |
| [`CSoundBank`] | the game's sounds and songs by name, read from an XML file |
| [`CSoundPlayer`] | plays them, and has the game's groups |
| [`CPlayingSound`] | one being played, for the game to change |
| [`CSoundListener`] | who hears them, and from where |
| [`CMusicPlayer`] | the player's music |

A game makes one player with its window's mixer, calls [`CSoundPlayer::Update`] each frame with the time since the last,
and asks for sounds in between:

```cpp
mpBank = OTMalloc<CSoundBank>();
mpBank->Read("Data/Sounds/Sounds.xml");
mpExplosion = mpBank->Find("Explosion");
mpPlayer = OTMalloc<CSoundPlayer>(mpWindow->GetSoundMixer());

mpPlayer->Play(mpExplosion);
mpPlayer->Update(fSeconds);
```

## Defining sounds

```xml
<Sounds>
	<Sound Name="Explosion" Volume="0.8" Priority="2" Limit="3">
		<Wave>Explosion1.wav</Wave>
		<Wave>Explosion2.wav</Wave>
	</Sound>
</Sounds>
```

The WAVs are found from the file's folder.  With more than one, each play picks one at random.

| Attribute | Usually | Is |
|---|---|---|
| Name | | what [`CSoundBank::Find`] finds it by; the only one that must be given |
| Volume | 1 | |
| VolumeVariation | 0.05 | each play's volume is up to this share more or less |
| Pitch | 1 | 2 is an octave up |
| PitchVariation | 0.03 | each play's pitch is up to this share more or less |
| Kind | Effects | its group: Music, Effects, Ambience or Interface |
| Priority | 0 | the more, the later it gives way to other sounds |
| Limit | 4 | how many of it play at once, 0 for any number |
| GivesWay | Oldest | at its limit, what stops: Oldest, Quietest, or New, which is then not played |
| GapMs | 30 | asked for again within this, it's made louder rather than played again |
| Loop | false | it goes on until it's stopped |
| Range | 0 | how far off it can be heard, 0 from anywhere ([Distance](positions.md#distance)) |
| Near | Range / 10 | it's at full volume this close |
| Music | 1 | what the music is turned down to while it's heard ([Lowering the music](music.md#lowering-the-music)) |

An attribute or a tag that isn't known is an error, as a misspelt one would otherwise do nothing and not say so.  A
program can also make a [`CSoundDefinition`] itself and set its [`SSoundSettings`].

The variation is there because the ear notices an exact repeat.  A sound that should be the same each time, such as a
menu's click, sets both to 0.

## Playing them

[`CSoundPlayer::Play`] is for a sound that's asked for and forgotten.  [`CSoundPlayer::Start`] is for one the game goes on
changing, such as an engine: it gives back a [`CPlayingSound`], whose volume and pitch can be set, and which can be paused,
faded out and stopped.  Start gives NULL if the sound isn't played.  One that loops is always given: while there's no room
for it, it [goes on unheard](positions.md#out-of-range-and-out-of-room).

A [`CPlayingSound`] keeps the definition's volume, this play's variation, the game's own volume and its copies apart and
gives its voice their product.

### The same sound many times

Ten ships may explode in one frame.  Ten copies of one recording started together would be ten times its height, and
started a few milliseconds apart they would sound hollow, as each cancels parts of the others.

So a sound asked for again within its gap is made part of the one playing, which gets louder.  Sounds' powers add up
rather than their heights: two are 3 dB louder than one, four are 6 dB, and it never gets louder than that
([`CPlayingSound::AddCopy`]).

| Plays | Together | 10 ms apart | 40 ms apart |
|---|---|---|---|
| 2 | one voice, 1.41 times as loud | the same | two voices |
| 10 | one voice, twice as loud | four voices | ten, or as many as its limit |

Past the gap each is a voice of its own, and the variation in pitch and volume makes them differ.  The gap is counted from
the first, so a steady stream of them doesn't become one that never ends.  A sound given by Start is never merged, as
the game holds it.

### What gives way

A sound at its own limit stops another of the same, or isn't played, as its GivesWay says.  Then, if
[`CSoundPlayer::SetLimit`]'s number are already heard (32 unless set), the one of the lowest priority stops, and among
those the quietest.  If all of them are of a higher priority than the new one, the new one isn't played.

What gives way fades out over 20 ms, so it doesn't click, and isn't counted while it does.  One that loops isn't stopped,
but waits for room.

## Groups

The player has a group for each [`ESoundKind`] ([`CSoundPlayer::GetGroup`]), all in its master
([`CSoundPlayer::GetMaster`]).  A game that is paused pauses its effects and ambience, and its menu is still heard.  Its
settings page sets the groups' volumes.

## Without a mixer

A player given no mixer, as in a test or a game with no window, plays its sounds unheard by the time given to Update.
They end, pause and fade when they would have, so a game doesn't wait for one that never finishes.  A mixer on a computer
with no sound device does the same by the clock ([Outputs](../windowlib/sound.md#outputs)).

The player's random numbers are its own, and can be given a seed, so a game that replays itself from its random numbers
isn't changed by what it sounds like.

## Tests

| Test | Covers |
|---|---|
| [`TestSoundLib/TestSoundBank.cpp`] | the file, and each thing that can be wrong with it |
| [`TestSoundLib/TestSoundListener.cpp`], [`TestSoundLib/TestSoundPositions.cpp`] | sounds with a place |
| [`TestSoundLib/TestMusicPlayer.cpp`] | the music and the groups' fades |
| [`TestSoundLib/TestSoundPlayer.cpp`] | merging, limits, priorities, groups, variation, and playing with no mixer or no device |
