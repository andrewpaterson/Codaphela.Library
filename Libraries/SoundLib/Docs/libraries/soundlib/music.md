# Music

A game's music is one song at a time, a MOD or an XM, or a cross-fade from one to another.  [`CMusicPlayer`] plays it.  The
[`CSoundPlayer`] has one ([`CSoundPlayer::GetMusic`]) and updates it.

Songs are defined in the same file as the sounds:

```xml
<Song Name="Theme" Volume="0.7">Theme.xm</Song>
<Song Name="Ending" Loop="false">Ending.mod</Song>
```

A song loops, from where the song itself says, unless Loop is false.  [`CSoundBank::FindSong`] gives its
[`CSongDefinition`].

## Changing song

[`CMusicPlayer::Play`] fades from the song playing to another over the seconds given, or to quiet for NULL
([`CMusicPlayer::Stop`]).  The new song starts from its start, even if it's the one playing.

The fade keeps the music's power the same all the way over.  The new song's gain is a sine and the old one's a cosine, so
their squares add up to one.  Half way, each is at 0.71.  With both at 0.5 the music would dip by 3 dB in the middle of
every change.

A song asked for while a fade goes on waits for it to end.  Only the last one asked for is played, so a player who goes
quickly through a game's menus doesn't hear each screen's song in turn.

With no time to fade over, the old song still takes 20 ms to go, so it doesn't click.

[`CMusicPlayer::IsQuiet`] says when nothing plays, fades or waits.  A game that fades its music out as it closes waits for
that.  The fades move on by the time given to Update, so it comes with no mixer and with no sound device too.

## Lowering the music

A sound's Music attribute is what the music is turned down to while the sound is heard: 0.3 for an explosion that should
be heard over it, 1 (the usual) to leave it alone.  With several, the music goes to the lowest.  It goes down in 0.1
seconds and comes back up in 0.5, as music that came back at once would be noticed.

That's done by a group of its own between the music's group and the master, so it doesn't undo the volume or the fade a
game gives the music.

## Fading groups

[`CSoundPlayer::FadeGroup`] and [`CSoundPlayer::FadeMaster`] fade a group, or all of it, over a time, as at the end of a
level.  The fade is apart from the group's volume, so fading back to 1 comes back to whatever the settings page set.

Each fade is a [`CSoundFade`], which moves in a step each Update.  The voices' own glide
([No clicks](../windowlib/sound.md#no-clicks)) joins the steps up.

## Tests

[`TestSoundLib/TestMusicPlayer.cpp`]: the cross-fade's power, a song that waits, fades with no mixer, a song played once,
lowering the music, and groups' fades.
