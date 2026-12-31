#ifndef __PERSON_TEST_WORLD_H__
#define __PERSON_TEST_WORLD_H__
#include "ProceduralLib/PersonWorld.h"


#define TEST_PEOPLE			6
#define TEST_DWELLINGS		6
#define TEST_HOME_WIDTH		5		//Minutes along the street.
#define TEST_SCHOOL_ALONG	40
#define TEST_BACK_FAR	5	//That the police keep back from somebody who's armed.
#define TEST_SHOP_ALONG		50
#define TEST_WORK_ALONG		60
#define TEST_CLOTHES		12
#define TEST_CELL_ALONG		40
#define TEST_PRISON_ALONG	110
#define TEST_TREAT_PRICE	10
#define TEST_MEDIC_PRICE	40
#define TEST_WATCH			0		//Things to own.
#define TEST_RADIO			1
#define TEST_PIANO			2
#define TEST_TELEVISION		3
#define TEST_CROWN			4		//That nobody wants.
#define TEST_CAR_PRICE		800
#define TEST_PIPE			5		//And the other weapons after it, in the order of EWeapon.
#define TEST_THINGS			10
#define TEST_STREET			TEST_DWELLINGS	//The area after the homes.


//Nobody goes down there but as often as the test says.
class CPersonTestHurt : public CPersonHurt
{
protected:
	uint32	GetOneIn(uint16 uiWho) override;
};


//Whoever has died rests where the test says.
class CPersonTestGrief : public CPersonGrief
{
public:
	bool	FindRest(uint16 uiWho, const SDead* psDead, SPlace* psDest) override;
};


//A street of six homes on four rungs, a school, a shop and somewhere to work.  0 and 1 are partners with a child, 2, and a
//baby, 3.  4 has a dear home and no work, and 5 a free one and a wage.
class CPersonTestWorld : public CPersonWorld
{
CONSTRUCTABLE(CPersonTestWorld);
DESTRUCTABLE(CPersonTestWorld);
public:
	uint32	mauiLarders[TEST_DWELLINGS];
	uint32	mauiBins[TEST_DWELLINGS];
	uint16	mauiMinutes[TEST_PEOPLE * PTA_End];
	uint32	muiDiary;							//Changes with everything anyone does.
	uint32	muiOffice;							//Where work's to be had, or ITEM_NONE.
	bool	mbServed;							//At work, without going to anything.
	bool	mbCell;								//There's one,
	bool	mbPrison;							//and one of these,
	bool	mbPrisonFar;						//that nobody can be walked to.
	bool	mbShotBlocked;						//There's a wall between any two.
	bool	mbSmuggled;							//Every gun is.
	uint16	muiWitness;							//Of whatever's done to anybody, or BEHAVIOUR_NONE.
	uint16	muiFetcher;							//Who has a car to take somebody there in, or BEHAVIOUR_NONE.
	bool	mbOfficeNear;
	uint16	muiLetByBed;						//The home that is, or BEHAVIOUR_NONE.
	uint16	muiHomeWidth;						//Minutes from each home to the next, as they're found by who looks for one.
	uint32	muiShelf;							//Of the shop, or ITEM_NONE.
	uint16	muiChanges;							//How often anybody's things at home have.
	uint16	muiStop;							//How far along the street the next thing's delivered to, or BEHAVIOUR_NONE.
	uint16	muiDelivered;						//How many things have been.
	uint16	muiCarHousehold;					//Whose car there is, or BEHAVIOUR_NONE,
	uint16	muiCarCost;							//and what it costs them.
	bool	mbCarWanted;						//By any who have none.
	uint8	muiBeatenOf;						//How many of 100 who come off worse in a fight don't get up.
	uint32	muiHurtOneIn;						//How seldom anybody goes down, or 0 for never.
	uint16	muiStation;							//How far along the street trains stop, or BEHAVIOUR_NONE,
	uint16	muiRest;							//and where whoever has died rests.
	uint8	muiWayIn;							//How any door's opened, an EWayIn,
	uint16	muiHears;							//who hears it if it's forced, or BEHAVIOUR_NONE,
	uint16	muiMadeSafe;						//and how often anything's been done about one.

	void	Init(uint32 uiSeed);
	void	Class(void) override;
	void	Free(void) override;

	uint16	GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo) override;
	SPlace	GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll) override;
	bool	IsHome(uint16 uiWho) override;
	void	LookAround(uint16 uiWho, CChooser* pcChooser) override;
	bool	FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt) override;
	uint16	GetPrice(uint32 uiOffer) override;
	bool	IsServed(uint16 uiWho) override;
	bool	DressFor(uint16 uiWho, uint8 uiDress) override;
	void	Settle(uint16 uiHousehold) override;
	uint32	FindWorkOffice(uint16 uiWho) override;
	bool	IsWorkOfficeNear(uint16 uiWho) override;
	uint32	FindOffer(uint16 uiWho, uint16 uiTask) override;
	uint16	FindCompanion(uint16 uiWho) override;
	bool	FindCell(uint16 uiWho, SPlace* psDest, bool bPrison) override;
	bool	CanBringThere(uint16 uiOfficer, SPlace sTo) override;
	uint16	FindFetcher(SPlace sPlace) override;
	bool	IsShotClear(uint16 uiWho, uint16 uiAt) override;
	bool	IsRegistered(uint32 uiItem) override;
	uint16	FindWitness(uint16 uiWho, uint16 uiAgainst) override;
	bool	IsLetByBed(uint16 uiDwelling) override;
	bool	FindDwellingPlace(uint16 uiDwelling, SPlace* psDest) override;
	bool	GetThingTerms(uint8 uiThing, SThingTerms* psDest) override;
	bool	IsThingFor(uint16 uiWho, uint8 uiThing) override;
	uint32	FindShelf(SPlace sPlace) override;
	uint32	FindShelfOf(uint16 uiShop) override;
	uint8	FindWayIn(SCrime* psCrime) override;
	uint16	FindWhoHears(SCrime* psCrime) override;
	void	MakeSafe(uint16 uiWhat, uint16 uiHow) override;
	void	Deliver(uint16 uiWho) override;
	uint16	GetCarCost(uint16 uiHousehold) override;
	bool	IsCarToSell(uint16 uiHousehold) override;
	bool	IsTimeToBuyCar(uint16 uiHousehold) override;
	bool	SellCar(uint16 uiWho) override;
	bool	BuyCar(uint16 uiWho) override;
	void	ThingsChanged(uint16 uiHousehold) override;
	uint8	GetBeatenOf(void) override;
	bool	FindOutside(uint16 uiDwelling, SPlace* psDest) override;
	bool	FindStation(uint16 uiWho, SPlace* psDest) override;

	void	Pass(uint16 uiMinutes);
	int		GetTaskOf(uint16 uiWho);
	uint16	GetMinutes(uint16 uiWho, uint16 uiTask);
	uint32	AddOffer(uint16 uiTask, uint16 uiArea, uint16 uiAlong, uint8 uiNeed, uint8 uiAmount);

	using CPersonWorld::FindHabit;
	using CPersonWorld::IsTimeToRise;
	using CPersonWorld::HasTimeFor;
	using CPersonWorld::PassDay;
	using CPersonWorld::FindTrouble;
	using CPersonWorld::FindPolice;
	using CPersonWorld::FindCare;
	using CPersonWorld::FindMoney;
	using CPersonWorld::FindToPawn;
	using CPersonWorld::FindBank;
	using CPersonWorld::FindCar;
	using CPersonWorld::IsNeededAtHome;
	using CPersonWorld::PayDebt;
	using CPersonWorld::MayBeCouple;
	using CPersonWorld::LiveTogether;
	using CPersonWorld::Part;
	using CPersonWorld::GetWhoGoes;
	using CPersonWorld::MendParted;
	using CPersonWorld::MoveIn;
	using CPersonWorld::MoveNearer;
	using CPersonWorld::MoveHome;
	using CPersonWorld::AddMove;
	using CPersonWorld::GetLongestWay;
	using CPersonWorld::muiDay;
	using CPersonWorld::LetBed;
	using CPersonWorld::LookForRoom;
	using CPersonWorld::PassWeek;
	using CPersonWorld::IsJob;
	using CPersonWorld::GetToBeReady;
	using CPersonWorld::LookNearer;
	using CPersonWorld::GetToSpend;
	using CPersonWorld::FindHeir;
	using CPersonWorld::PassCrimes;
	using CPersonWorld::IsCrimeDue;
	using CPersonWorld::AddRobbed;
	using CPersonWorld::AddRecord;
	using CPersonWorld::Sentence;
	using CPersonWorld::ForgetCrimes;
	using CPersonWorld::AddStolen;
	using CPersonWorld::PassStolen;
	using CPersonWorld::TakeUnpaid;
	using CPersonWorld::GiveBackStolen;
	using CPersonWorld::ForgetStolen;
	using CPersonWorld::DropStolen;
	using CPersonWorld::IsToSell;
	using CPersonWorld::IsForSale;
	using CPersonWorld::FindLoot;
	using CPersonWorld::OpenUp;
	using CPersonWorld::Ransack;
	using CPersonWorld::IsWalkedInOn;
	using CPersonWorld::Wound;
	using CPersonWorld::TakeWeapons;
	using CPersonWorld::HoldUp;
	using CPersonWorld::PickInPassing;
	using CPersonWorld::Tell;
	using CPersonWorld::Chase;

protected:
	void	NewTopics(void) override;
	void	AddDwelling(uint16 uiDwelling, uint8 uiRung, uint16 uiRent, uint8 uiBeds);
};


Ptr<CPersonTestWorld>	MakePersonTestWorld(uint32 uiSeed);
bool					PassUntilDone(CPersonTestWorld* pcWorld, uint16 uiWho, uint16 uiMost);
bool					BeginTask(CPersonTestWorld* pcWorld, uint16 uiWho, uint16 uiTask, uint32 uiOffer);
bool					BeginAbout(CPersonTestWorld* pcWorld, uint16 uiWho, uint16 uiTask, uint16 uiThem);


#endif // __PERSON_TEST_WORLD_H__

