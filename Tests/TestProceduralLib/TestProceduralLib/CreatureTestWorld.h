#ifndef __CREATURE_TEST_WORLD_H__
#define __CREATURE_TEST_WORLD_H__
#include "ProceduralLib/CreatureWorld.h"


#define TEST_CREATURES		6
#define TEST_CREATURE_DARK	60		//Minutes along the street: from here on it isn't safe at night.


//A street with a home at its start.  0 and 1 are partners, 2 is their baby, 3 their child, 4 a friend and 5 someone 0 avoids,
//who both live further along it.
class CCreatureTestWorld : public CCreatureWorld
{
CONSTRUCTABLE(CCreatureTestWorld);
DESTRUCTABLE(CCreatureTestWorld);
public:
	uint32	muiDiary;							//Changes with everything anyone does.
	uint16	mauiMinutes[TEST_CREATURES * CTA_Num];

	void	Init(uint32 uiSeed);
	void	Class(void) override;
	void	Free(void) override;

	uint16	GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo) override;
	SPlace	GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll) override;
	uint8	GetPlaceSafety(uint16 uiWho) override;

	void	Pass(uint16 uiMinutes);
	int		GetTaskOf(uint16 uiWho);
	int		GetMinutes(uint16 uiWho, uint16 uiTask);

protected:
	void	AddHome(uint16 uiArea, uint16 uiAlong, uint8 uiBeds);
};


Ptr<CCreatureTestWorld>		MakeCreatureTestWorld(uint32 uiSeed);


#endif // __CREATURE_TEST_WORLD_H__

