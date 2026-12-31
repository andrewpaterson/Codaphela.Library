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
#ifndef __PERSON_FEUDS_H__
#define __PERSON_FEUDS_H__
#include "BaseLib/ArrayTemplate.h"


//What two gangs have against each other.
struct SFeud
{
	uint8	uiOne;
	uint8	uiOther;
	uint8	uiHeat;		//Of 100.
	uint8	uiFights;	//There have been between them.
	uint16	uiFought;	//The minute that the last one began.
};


enum EOwedState
{
	OS_Hurt,		//They may still die of it.
	OS_Killed,
};


//One gang is to pay another back for somebody.
struct SOwed
{
	uint16	uiDead;
	uint16	uiBy;
	uint16	uiDay;		//The first that they'd do it on.
	uint8	uiGang;		//That has it to do,
	uint8	uiOf;		//and to whom.
	uint8	uiRound;	//How many times it's gone to and fro.
	uint8	uiState;	//EOwedState.
	uint8	uiTries;
	uint8	uiPad;
};


class CPersonWorld;
class CFileReader;
class CFileWriter;
struct SCrime;


//What gangs have against each other, what comes of it when their people meet, and what's owed for one who was killed.
class CPersonFeuds
{
protected:
	CPersonWorld*			mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<uint16>	mauiFaced;	//By person, the minute that they last faced one of another gang.
	CArrayTemplate<SFeud>	masFeuds;
	CArrayTemplate<SOwed>	masOwed;

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	size			NumOwed(void) const;
	SOwed*			GetOwed(size uiOwed);
	uint8			GetHeat(uint8 uiGang, uint8 uiOther);
	void			AddHeat(uint8 uiGang, uint8 uiOther, uint8 uiBy);
	void			End(uint8 uiGang, uint8 uiOther);
	bool			IsRivals(uint8 uiGang, uint8 uiOther);
	bool			Avenge(SCrime* psCrime, uint16 uiWho);
	virtual void	Won(uint8 uiWon, uint8 uiLost);
	virtual bool	FindRevenge(SOwed* psOwed, SCrime* psDest);
	void			AddOwed(uint16 uiBy, uint16 uiOn);
	void			OweFor(uint16 uiDead);
	void			OweNothingFor(uint16 uiWho);
	void			Pass(void);

protected:
	size			Num(void) const;
	SFeud*			Get(size uiFeud);
	SFeud*			Find(uint8 uiGang, uint8 uiOther);
	uint16			GetSide(uint8 uiGang);
	void			FaceOff(uint16 uiWho, uint16 uiOther);
	virtual bool	IsFaceToFace(uint16 uiWho, uint16 uiOther);
	virtual void	Glare(uint16 uiWho, uint16 uiAt);
	void			JoinIn(uint16 uiWho, uint16 uiOther);
	void			PassMeetings(void);
	void			Cool(void);
	void			PassRevenge(void);
};


#endif // __PERSON_FEUDS_H__

