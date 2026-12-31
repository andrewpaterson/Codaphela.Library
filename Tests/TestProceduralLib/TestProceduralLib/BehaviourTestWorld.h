#ifndef __BEHAVIOUR_TEST_WORLD_H__
#define __BEHAVIOUR_TEST_WORLD_H__
#include "ProceduralLib/BehaviourSteps.h"


#define TEST_WORLD_WHOS		8
#define TEST_WORLD_NEEDS	3
#define TEST_WORLD_AREAS	2


//The test world's needs, items, tasks and what its layer adds to the steps.
enum ETestNeed
{
	TN_Hunger,
	TN_Sleep,
	TN_Fun,
};


enum ETestKind
{
	TK_None,
	TK_Food,
	TK_Dish,
	TK_Bag,
};


#define TEST_FOOD_RAW		0
#define TEST_FOOD_COOKED	1


enum ETestTask
{
	TT_EatAtHome,
	TT_EatOut,
	TT_Sleep,
	TT_Watch,
	TT_Run,
	TT_Change,
	TT_Follow,
	TT_Num,
};


#define TEST_ACT_PAY		TA_OwnAct
#define TEST_AT_COOKER		AT_Own
#define TEST_AT_TABLE		(AT_Own + 1)
#define TEST_AT_SINK		(AT_Own + 2)
#define TEST_AT_SEAT		(AT_Own + 3)
#define TEST_AT_AWAY		(AT_Own + 4)


#define TEST_COOKER			12	//Minutes along the street.
#define TEST_TABLE			14
#define TEST_SINK			15


extern const STaskKind gasTestTasks[TT_Num];


//A street, along which a place is so many minutes from its end.
class CBehaviourTestWorld : public CBehaviourWorld
{
CONSTRUCTABLE(CBehaviourTestWorld);
DESTRUCTABLE(CBehaviourTestWorld);
public:
	CStepQueue	mcSteps;
	uint32		muiSink;
	uint32		muiSeat;						//An offer.
	uint16		mauiMet[TEST_WORLD_NEEDS];
	uint16		mauiTurns[TEST_WORLD_WHOS];
	uint16		mauiSeenTurns[TEST_WORLD_WHOS];
	uint16		muiPaid;
	uint16		muiMost;						//The most turns there've been in one tick,
	uint16		muiInTick;						//and those in this one.
	int16		miLiking;						//For offers with an even number.
	bool		mbCanPay;
	bool		mbEnough;

	void				Init(void);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	void				TakeTurn(uint16 uiWho) override;
	void				TakeSeenTurn(uint16 uiWho) override;

	uint16				GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo) override;
	SPlace				GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll) override;
	int16				GetLiking(uint16 uiWho, uint32 uiOffer) override;

	const STaskKind*	GetTask(uint16 uiTask) override;
	bool				FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt) override;
	bool				DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	bool				IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	void				Meet(uint16 uiWho, uint8 uiNeed, uint8 uiAmount) override;

	uint32				AddOffer(uint16 uiTask, uint8 uiNeed, uint8 uiAmount, uint16 uiMinutesAlong, uint16 uiArea);
	uint16				GetAlong(uint16 uiWho);
};


SPlace				StreetPlace(uint16 uiMinutesAlong);
Ptr<CBehaviourTestWorld>	MakeTestWorld(void);


#endif // __BEHAVIOUR_TEST_WORLD_H__

