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
#ifndef __PERSON_INQUIRIES_H__
#define __PERSON_INQUIRIES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"


//A killing that the police haven't been told who did.
struct SInquiry
{
	SPlace	sPlace;
	uint16	uiWho;			//Did it.
	uint16	uiAgainst;
	uint16	uiWitness;		//BEHAVIOUR_NONE if nobody saw it.
	uint16	uiDetective;	//Who's off to ask, or BEHAVIOUR_NONE.
	uint16	uiDay;			//When it was,
	uint16	uiLast;			//and when anybody last asked.
};


class CPersonWorld;
class CFileReader;
class CFileWriter;


//Killings that nobody's told the police who did: a detective asks round for some days, and whoever saw it may say after all.
class CPersonInquiries
{
protected:
	CPersonWorld*				mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SInquiry>	masInquiries;

public:
	void		Init(CPersonWorld* pcWorld);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	size		Num(void) const;
	SInquiry*	Get(size uiInquiry);
	bool		Ask(uint16 uiDetective);
	void		Add(uint16 uiWho, uint16 uiAgainst, uint16 uiWitness);
	bool		IsKeptQuiet(uint16 uiTells, uint16 uiWho);
	void		Forget(uint16 uiWho);
	bool		FindToAsk(uint16 uiDetective, SPlace* psDest);
	void		Pass(void);

protected:
	SInquiry*	FindOf(uint16 uiDetective);
	bool		MayBeAsked(uint16 uiWho);
	bool		IsOver(SInquiry* psInquiry);
};


#endif // __PERSON_INQUIRIES_H__

