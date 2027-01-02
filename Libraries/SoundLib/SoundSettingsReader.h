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
#ifndef __SOUND_SETTINGS_READER_H__
#define __SOUND_SETTINGS_READER_H__
#include "BaseLib/Chars.h"
#include "BaseLib/MarkupTag.h"
#include "WindowLib/SoundVoice.h"
#include "SoundDefinition.h"


//Reads a tag's attributes into settings, each of which is left as it is without its attribute.  The first that can't be
//read sets the error and the rest are then left alone, so a caller reads them all and asks Finish once.  Finish also
//finds an attribute none of them asked for.
//Design page: Docs/libraries/soundlib/index.md
class CSoundSettingsReader
{
protected:
	CMarkupTag*		mpcTag;
	CChars*			mpszError;
	size			muiRead;		//How many of the tag's attributes have been.
	bool			mbFailed;

public:
	void			Init(CMarkupTag* pcTag, CChars* pszError);

	const char*		ReadName(void);
	void			Read(const char* szAttribute, float64* pfValue, float64 fMin, float64 fMax);
	void			Read(const char* szAttribute, int32* piValue);
	void			Read(const char* szAttribute, uint32* puiValue);
	void			Read(const char* szAttribute, size* puiValue);
	void			Read(const char* szAttribute, bool* pbValue);
	void			ReadKind(const char* szAttribute, ESoundKind* peKind);
	void			ReadGivesWay(const char* szAttribute, ESoundGivesWay* peGivesWay);
	bool			Finish(void);

protected:
	bool			Has(const char* szAttribute);
	void			Fail(const char* szMessage, const char* szAttribute);
	bool			ReadWhole(const char* szAttribute, int32 iMin, int32* piValue);
	size			ReadWord(const char* szAttribute, const char* const* aszWords, size uiWords);
};


#endif // __SOUND_SETTINGS_READER_H__

