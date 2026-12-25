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
#ifndef __BEHAVIOUR_CHOOSER_H__
#define __BEHAVIOUR_CHOOSER_H__
#include "BehaviourWant.h"
#include "BehaviourWorld.h"


#define CHOOSER_BEST			3	//One of this many is taken, at random,
#define CHOOSER_NEAR_BEST		4	//of those that score no more than a part in this less than the best.
#define CHOOSER_UNDER_WAY		20	//How much more what's under way already scores.
#define CHOOSER_QUEUE_MINUTES	5	//How many minutes further off an offer is as good as, for each who's before them in its queue.


//Scores the offers someone could take against what they need, and chooses among the best.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CChooser : public CObject
{
CONSTRUCTABLE(CChooser);
DESTRUCTABLE(CChooser);
protected:
	CBehaviourWorld*	mpcWorld;	//These are Begin's and good until Choose.
	const uint8*		mpuiLevels;
	const uint8*		mpuiUrgencies;
	uint32				muiUnderWay;
	uint32				mauiBest[CHOOSER_BEST];		//The best offers so far, the best first,
	int16				maiScores[CHOOSER_BEST];	//and what they score.
	uint16				muiWho;
	uint8				muiBest;	//How many.

public:
	void			Init(void);
	void			Class(void) override;
	void			Free(void) override;

	void			Begin(CBehaviourWorld* pcWorld, uint16 uiWho, const uint8* puiLevels, const uint8* puiUrgencies, uint32 uiUnderWay);
	void			LookIn(uint16 uiArea);
	void			LookAt(uint32 uiOffer);
	bool			Choose(SWant* psWant);

	static int16	Score(uint8 uiUrgency, uint8 uiLevel, uint8 uiAmount, uint16 uiMinutes);

protected:
	int16			GetScore(uint32 uiOffer);
};


#endif // __BEHAVIOUR_CHOOSER_H__

