/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SoundLib

Codaphela SoundLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SoundLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SoundLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SOUND_BANK_H__
#define __SOUND_BANK_H__
#include "BaseLib/HashMapString.h"
#include "BaseLib/MarkupTag.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SongDefinition.h"
#include "SoundDefinition.h"


//A game's sounds and songs by name, read from an XML file:
//
//	<Sounds>
//		<Sound Name="Explosion" Volume="0.8" Priority="2" Limit="3">
//			<Wave>Explosion1.wav</Wave>
//			<Wave>Explosion2.wav</Wave>
//		</Sound>
//		<Song Name="Theme" Volume="0.7">Theme.xm</Song>
//	</Sounds>
//
//The WAVs, and the songs (MODs and XMs), are found from the file's folder.  Each of SSoundSettings has an attribute, and keeps its usual value without
//it.  An attribute or a tag that isn't known is an error, as a misspelt one would otherwise do nothing and not say so.
//Finding a sound looks its name up, so a game finds each once and keeps it.
//Design page: Docs/libraries/soundlib/index.md
class CSoundBank : public CObject
{
CONSTRUCTABLE(CSoundBank);
DESTRUCTABLE(CSoundBank);
protected:
	CArray<CSoundDefinition>	maDefinitions;
	CHashMapString<size>		mcDefinitionIndices;	//By name, each one's index in maDefinitions.
	CArray<CSongDefinition>		maSongs;
	CHashMapString<size>		mcSongIndices;			//The same.

public:
	void					Init(void);
	void					Class(void) override;
	void					Free(void) override;

	bool					Read(const char* szFilename);
	bool					Add(Ptr<CSoundDefinition> pDefinition);
	Ptr<CSoundDefinition>	Find(const char* szName);

	size					NumDefinitions(void);
	Ptr<CSoundDefinition>	GetDefinition(size uiIndex);

	bool					AddSong(Ptr<CSongDefinition> pSong);
	Ptr<CSongDefinition>	FindSong(const char* szName);
	size					NumSongs(void);
	Ptr<CSongDefinition>	GetSong(size uiIndex);

protected:
	bool					ReadTags(CMarkupTag* pcRoot, const char* szDirectory, CChars* pszError);
	bool					ReadSound(CMarkupTag* pcTag, const char* szDirectory, CChars* pszError);
	bool					ReadWaves(CMarkupTag* pcTag, CSoundDefinition* pcDefinition, const char* szDirectory, CChars* pszError);
	bool					ReadSong(CMarkupTag* pcTag, const char* szDirectory, CChars* pszError);
	Ptr<CSongDefinition>	LoadSong(const char* szName, const char* szPath);
};


#endif // __SOUND_BANK_H__

