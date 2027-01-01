/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PERSON_HOBBIES_H__
#define __PERSON_HOBBIES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourTask.h"
#include "PersonTopic.h"


//What somebody likes to do with time of their own.
enum EPersonHobby
{
	PHB_Chess,		//With somebody across from them.
	PHB_Cards,		//Whoever gambles has it.
	PHB_Gardening,
	PHB_Arcade,		//The machines in a games hall.
	PHB_Reading,
	PHB_Jogging,
	PHB_Music,		//Records, tapes and the radio.

	PHB_Num,
};


//The one or two hobbies that everybody has, from who they are.  They're chosen once, and what comes of them is a want of its own for the
//machines, a liking for what's at home, and otherwise the town's to say.
class CPersonHobbies : public CPersonTopic
{
protected:
	CArrayTemplate<uint8>	mauiHobbies;	//A bit for each EPersonHobby, by person.

public:
	void		Init(CPersonWorld* pcWorld) override;
	void		Kill(void) override;
	bool		Write(CFileWriter* pcFile) override;
	bool		Read(CFileReader* pcFile) override;
	void		Forget(uint16 uiWho) override;

	void		Choose(uint16 uiWho);
	bool		Has(uint16 uiWho, EPersonHobby eHobby);
	int16		GetLiking(uint16 uiWho, uint16 uiTask);
	void		FindWant(uint16 uiWho, SWant* psWant);

protected:
	int32		GetWeight(uint16 uiWho, EPersonHobby eHobby);
	void		Add(uint16 uiWho, uint32 uiChance);
	bool		IsHourFor(uint16 uiWho, uint32 uiFor, uint32 uiDays, uint32 uiFrom, uint32 uiUntil);
};


const char*	GetHobbyName(EPersonHobby eHobby);	//As what somebody does: "Plays chess".


#endif // __PERSON_HOBBIES_H__

