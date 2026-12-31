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
#ifndef __PERSON_WORLD_H__
#define __PERSON_WORLD_H__
#include "BehaviourTimetable.h"
#include "CreatureWorld.h"
#include "PersonBelongings.h"
#include "PersonBurglaries.h"
#include "PersonCases.h"
#include "PersonCouples.h"
#include "PersonCrimes.h"
#include "PersonFeuds.h"
#include "PersonFights.h"
#include "PersonGangs.h"
#include "PersonGrief.h"
#include "PersonHouseholds.h"
#include "PersonHurt.h"
#include "PersonInquiries.h"
#include "PersonJobs.h"
#include "PersonLending.h"
#include "PersonLosing.h"
#include "PersonPrison.h"
#include "PersonStandOffs.h"
#include "PersonStealing.h"
#include "PersonTasks.h"
#include "PersonWeapons.h"
#include "PersonWork.h"


//What else a person is like, as a creature's scales are.
enum EPersonScale
{
	PSC_Tidy,		//Or slovenly.
	PSC_Driven,		//Or idle.
	PSC_Thrifty,	//Or free with money.
	PSC_Honest,		//Or crooked.

	PSC_Num,
};


#define HABIT_SMOKES		0x01
#define HABIT_DRINKS		0x02
#define HABIT_GAMBLES		0x04
#define HABIT_PRAYS			0x08
#define HABIT_DRANK			0x10	//Today, which begins before anyone's up.
#define HABIT_GAMBLED		0x20
#define HABIT_PRAYED		0x40


enum EPersonTie
{
	PTI_Flatmate = CTI_Own,
	PTI_Neighbour,
	PTI_Friend,
	PTI_Workmate,
	PTI_Owes,		//Money, to whom the tie's to,
	PTI_IsOwed,		//or by them.
	PTI_Parted,		//They were partners.
	PTI_Died,		//They were until one of them died.
	PTI_End,
};


enum EPersonTieReason
{
	PTR_Favour = CTR_Own,
	PTR_Unpaid,
	PTR_Stole,
	PTR_Gift,
	PTR_Kept,		//What was lent.
	PTR_SameWay,	//They go the same way day after day.
	PTR_Threatened,	//Until they paid.
	PTR_End,
};


//What a duty is, in a want's reason.
enum EPersonDuty
{
	PDU_Work,
	PDU_School,
	PDU_FindWork,
	PDU_Unwell,
	PDU_Money,
	PDU_Hair,
	PDU_Prayers,
	PDU_Chance,		//Of somebody else's money.
	PDU_Tell,
	PDU_Wanted,		//Whom the police are after.
	PDU_Caught,
	PDU_Move,		//They live somewhere else from now on.
	PDU_Thing,		//That they'd like to have.
	PDU_Bank,		//There's cash to take there, or to fetch.
	PDU_Car,		//That they can't keep, or that they want.
	PDU_Found,		//Something that lies there.
	PDU_Lost,		//And has been handed in.
	PDU_Useless,	//There's something they've no use for.
	PDU_Gift,		//Somebody has a birthday.
	PDU_Lent,		//They've something that was only lent to them.
	PDU_Borrow,		//A friend has something that they'd like to use.
	PDU_Mend,		//Something's broken, and they're who sees to that.
	PDU_Help,		//Somebody they live with needs an ambulance.
	PDU_Hurt,		//They are.
	PDU_Aid,		//Somebody needs them.
	PDU_Dead,		//Somebody is.
	PDU_Grief,		//Somebody they miss.
	PDU_Crime,		//They mean to take what isn't theirs.
	PDU_Robbed,		//Somebody's robbing them.
	PDU_Thief,		//Somebody's gone off with something that they mind.
	PDU_Prison,		//Somebody they're fond of is in prison.
	PDU_Fight,		//One's begun, or is about to.
	PDU_Chore,		//EPersonChore, from here on.
};


#define LARDER_ROOM			24		//Meals.
#define BIN_FULL			6
#define WASHING_ENOUGH		9		//Pieces of clothing.
#define SHOPPING_MEALS		14		//In one bag.
#define RENT_OF_WAGES		70		//Of 100 that they earn: the most that a home costs.
#define FAR_FROM_WORK		90		//Minutes from home that somebody would sooner work nearer than, or live nearer.
#define PRICE_OF_MEAL		4		//To cook at home.
#define LUNCH_HUNGRY		150		//Whoever isn't as hungry as this leaves what they brought with them,
#define SENT_FILLS			180		//What somebody sent for does, as much as eating out.
#define LUNCH_FILLS			150		//and it fills them by this much.
#define MEALS_FOR_NOTHING	3		//What those with no money are given.
#define HOLDER_THINGS		0x40	//Kinds of item holder.  A town's own are under these.
#define HOLDER_PLEDGED		0x41
#define HOLDER_LOST			0x42	//At a police station, of what's been handed in.
#define LOST_ROOM			200
#define BUY_DAYS			5		//At least, from a household's going to buy something to its going again.
#define PLEDGES_MOST		3		//How many things of a household's a pawn shop has at once,
#define PLEDGE_DAYS			28		//and for how long, before it sells them.
#define THINGS_ROOM			60		//How many a household owns at most.
#define VALUABLES_MOST		64		//How many kinds of thing there can be to own.
#define LOAN				200		//A moneylender's,
#define LOAN_OWED			240		//and what's owed for it from the first day.


//How much it takes to carry off what somebody owns.
enum EThingSize
{
	TZ_Pocket,
	TZ_Armful,
	TZ_ForTwo,
	TZ_Vanload,
};


//What can be used on somebody, the worst last.
enum EWeapon
{
	WE_None,
	WE_Pipe,
	WE_Knife,
	WE_Pistol,
	WE_Shotgun,		//The first heavy gun.
	WE_Automatic,

	WE_Num,
	WE_Police = WE_Num,	//What the police carry,
	WE_Enforcer,		//and what an enforcer does.  Neither is a thing that's anybody's.

	WE_End,
};


bool	IsHeavyWeapon(uint8 uiWeapon);


//A kind of thing to own.
struct SThingTerms
{
	uint16	uiWorth;
	uint8	uiSize;		//EThingSize.
	bool	bOwn;		//It's one person's, and goes where they go.  Any other is the whole home's.
	uint8	uiWeapon;	//EWeapon.
};


//What there is to a person beside the creature they are.
struct SPerson
{
	uint8	uiScales;		//EPersonScale.
	uint8	uiHabits;		//HABIT_...
	uint8	uiColour;		//The one they like, by the town's numbers.
	uint8	uiDress;		//EPersonDress.
	uint16	uiHousehold;
	uint16	uiPost;			//BEHAVIOUR_NONE without one.
	uint32	uiWardrobe;		//The holders of the clothes they own
	uint32	uiWorn;			//and of what they've on.
	uint16	uiSmoked;		//When they last did.
	uint16	uiAtPost;		//When they were last at work, or if they've none, last asked for some.

	void	Init(void);
};

DATA_OF_FIXED_WIDTH(SPerson, 20);


#define SCHOOL_STRENGTH		160			//Of being at school, before what they're like.
#define EARLY_MOST			60			//Minutes before a post's hours that they'd wait there for them.
#define WARD_UNWELL			3			//How many days somebody still has to be ill for, to lie in a hospital for it.
#define CARRIED_MOST			240			//Minutes that a baby's in somebody's arms on the way there or back.
#define NURSERY_PRICE		6			//A day, if they have it.
#define SMOKE_EACH			150			//Minutes between one and the next.
#define HABITS_ANEW			(4 * 60)	//When those of a day are forgotten, and not everybody's in the same minute.


//How often someone has been late or has left early is forgotten a little each week.
#define POST_MARKS_MOST		4			//As many as this and it isn't theirs any more.
#define POST_MARKS_NEW		0xff		//They haven't been there yet.
#define POST_NO_WORKPLACE	0xffff


#define POLICE_STRENGTH		255		//Enough over the last to break in on it.

#define PENSION				260		//A week, for each who's old.
#define FOOD_MONEY			(3 * DAYS_IN_WEEK * PRICE_OF_MEAL)	//A week, for each who has no pay and no pension, to cook at home with.
#define FOOD_WEEKS			2		//Whoever has enough for so many isn't given any.
#define PLENTY_RENTS		3		//Whoever has so many weeks' rent,
#define PLENTY_MONEY		100		//and this much over it, lives better than they have to:
#define PLENTY_PART			3		//they spend one part in so many of the rest each week.
#define WORK_DAYS			5		//In a week.


//Whom somebody pays, or is paid by.
enum EMoneyWith
{
	MW_Here,		//Whoever's place it is that they're in, or that they came to.
	MW_Employer,
	MW_Landlord,
	MW_Lender,
	MW_City,		//The town itself.
	MW_Shops,		//None that's known, such as for what somebody takes along to eat.
	MW_Repairers,	//The same, for what's kept up.
	MW_Bank,		//What's lent for a home, and paid back.
	MW_Person,		//Someone else, who has it from them or gives it to them.
	MW_Care,		//A hospital, for what it did before they'd paid.
	MW_Elsewhere,	//Outside the town, where they'd lived before.
};


//Somebody who died here.  Their number may be somebody else's by now.
struct SDead
{
	uint16	uiWho;
	uint16	uiDay;
	SPlace	sPlace;		//Where it was.
	uint32	uiGiven;	//What they were called, by the town's numbers.
	uint16	uiFamily;
	uint8	uiYears;
	uint8	uiAge;		//ECreatureAge.
	uint8	uiBy;		//EHurtBy.
	uint8	uiFlowers;	//How many days after it some were last laid there, or DEAD_NO_FLOWERS.
	uint8	auiPad[2];
};

DATA_OF_FIXED_WIDTH(SDead, 20);


#define DEAD_NO_FLOWERS		0xff


//A world of people, who share homes and money, have hours to keep and dress for where they're going.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CPersonWorld : public CCreatureWorld
{
CONSTRUCTABLE(CPersonWorld);
DESTRUCTABLE(CPersonWorld);
protected:
	CArrayTemplate<SPerson>		masPeople;
	CArrayTemplate<SDead>		masDead;		//Everybody who's died, the first first.
	Ptr<CHouseholds>			mpHouseholds;
	CPersonHurt*				mpcHurt;
	CPersonLending*				mpcLending;
	CPersonInquiries*			mpcInquiries;
	CPersonFights*				mpcFights;
	CPersonPrison*				mpcPrison;
	CPersonGangs*				mpcGangs;
	CPersonFeuds*				mpcFeuds;
	CPersonGrief*				mpcGrief;
	CPersonLosing*				mpcLosing;
	CPersonCouples*				mpcCouples;
	CPersonBelongings*			mpcBelongings;
	CPersonWeapons*				mpcWeapons;
	CPersonWork*				mpcWork;
	CPersonCases*				mpcCases;
	CPersonStandOffs*			mpcStandOffs;
	CPersonCrimes*				mpcCrimes;
	CPersonStealing*			mpcStealing;
	CPersonBurglaries*			mpcBurglaries;
	CPersonJobs*				mpcJobs;

public:
	void				Init(uint16 uiWhos, uint32 uiSeed, uint16 uiDwellings, Ptr<CItemStore> pItems, Ptr<COfferTable> pOffers);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	SPerson*			GetPerson(uint16 uiWho);
	CHouseholds*		GetHouseholds(void);
	CPersonHurt*		GetHurt(void);
	CPersonLending*		GetLending(void);
	CPersonInquiries*	GetInquiries(void);
	CPersonFights*		GetFights(void);
	CPersonPrison*		GetPrison(void);
	CPersonGangs*		GetGangs(void);
	CPersonFeuds*		GetFeuds(void);
	CPersonGrief*		GetGrief(void);
	CPersonLosing*		GetLosing(void);
	CPersonCouples*		GetCouples(void);
	CPersonBelongings*	GetBelongings(void);
	CPersonWeapons*		GetWeapons(void);
	CPersonWork*		GetWork(void);
	CPersonCases*		GetCases(void);
	CPersonStandOffs*	GetStandOffs(void);
	CPersonCrimes*		GetCrimes(void);
	CPersonStealing*	GetStealing(void);
	CPersonBurglaries*	GetBurglaries(void);
	CPersonJobs*		GetJobs(void);
	int32				GetPlenty(uint16 uiHousehold);
	void				LiveWell(uint16 uiHousehold);
	int32				GetFoodMoney(uint16 uiHousehold);
	bool				IsSavingForHome(uint16 uiHousehold);
	bool				BuyHome(uint16 uiHousehold, uint16 uiDwelling);
	void				SellHome(uint16 uiHousehold);
	SHousehold*			GetHouseholdOf(uint16 uiWho);
	bool				HasHome(uint16 uiWho);
	void				MakeNature(uint16 uiWho);
	uint16				AddHousehold(uint16 uiDwelling, uint16 uiFirst, uint8 uiPeople, int32 iMoney);

	bool				HasBaby(uint16 uiWho);
	uint16				GetHeld(uint16 uiWho);
	uint8				GetStreetDress(uint16 uiWho);

	void				NextMinute(void) override;
	bool				IsNight(uint16 uiWho) override;
	uint8				GetUrgency(uint16 uiWho, uint8 uiNeed) override;
	void				SpendTime(uint16 uiWho, uint16 uiOther) override;

	int16				GetLiking(uint16 uiWho, uint32 uiOffer) override;
	bool				MayTake(uint16 uiWho, uint32 uiOffer) override;
	const STaskKind*	GetTask(uint16 uiTask) override;
	bool				FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt) override;
	bool				DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	bool				IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	void				FindWant(uint16 uiWho, SWant* psWant) override;

	virtual uint16		GetPrice(uint32 uiOffer);
	uint16				GetPriceFor(uint16 uiWho, uint32 uiOffer);
	virtual bool		IsServed(uint16 uiWho);
	virtual uint32		FindBedToRest(uint16 uiWho);
	virtual bool		DressFor(uint16 uiWho, uint8 uiDress);
	virtual void		Settle(uint16 uiHousehold);
	virtual uint32		FindOffer(uint16 uiWho, uint16 uiTask);
	virtual uint16		FindCompanion(uint16 uiWho);
	virtual uint16		GetWashPrice(uint16 uiWho);
	virtual uint16		FindDetective(SPlace sTo);
	virtual uint16		FindKeeper(SCrime* psCrime, bool* pbGuard);
	virtual uint32		FindShelfOf(uint16 uiShop);
	virtual uint16		GetRunThere(uint16 uiWho, SPlace sTo);
	virtual bool		MayFight(uint16 uiWho);
	virtual bool		MayPair(uint16 uiWho, uint16 uiOther);
	virtual bool		IsLetByBed(uint16 uiDwelling);
	virtual bool		FindDwellingPlace(uint16 uiDwelling, SPlace* psDest);
	virtual void		LearnWays(uint16 uiHousehold);
	virtual bool		GetThingTerms(uint8 uiThing, SThingTerms* psDest);
	virtual bool		IsThingFor(uint16 uiWho, uint8 uiThing);
	virtual uint32		FindShelf(SPlace sPlace);
	virtual void		Deliver(uint16 uiWho);
	virtual void		EatSent(uint16 uiWho);
	virtual void		SatAlong(uint16 uiWho);
	virtual bool		Collect(uint16 uiWho);
	virtual bool		TakeFare(uint16 uiWho);
	virtual void		PutDownFare(uint16 uiWho);
	virtual uint8		GetBeatenOf(void);
	virtual int32		GetShotFar(uint16 uiWho, uint16 uiAt);
	virtual bool		IsShotClear(uint16 uiWho, uint16 uiAt);
	virtual void		LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots);
	virtual void		Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon);
	virtual int32		GetHeardFar(uint16 uiWho, uint16 uiOther);
	virtual bool		MayTakeFright(uint16 uiWho);
	virtual bool		IsWithChild(uint16 uiWho);
	virtual void		Stopped(uint16 uiWho);
	virtual void		HasGone(uint16 uiWho);
	virtual void		HasLeft(uint16 uiWho, uint16 uiHeir);
	virtual void		HasCome(uint16 uiWho, uint16 uiFirst);
	virtual void		NameDead(uint16 uiWho, SDead* psDead);
	virtual bool		FindOutside(uint16 uiDwelling, SPlace* psDest);
	virtual bool		FindStation(uint16 uiWho, SPlace* psDest);
	virtual uint16		GetCarCost(uint16 uiHousehold);
	virtual bool		IsCarToSell(uint16 uiHousehold);
	virtual bool		IsTimeToBuyCar(uint16 uiHousehold);
	virtual bool		SellCar(uint16 uiWho);
	virtual bool		IsCarToFetch(uint16 uiHousehold);
	virtual bool		TakeCarBack(uint16 uiWho);
	virtual bool		BuyCar(uint16 uiWho);
	virtual void		ThingsChanged(uint16 uiHousehold);
	virtual bool		IsBroken(uint32 uiItem);
	virtual bool		Mend(uint16 uiWho);
	virtual void		HouseholdEmptied(uint16 uiHousehold, uint16 uiInto);
	virtual void		MoneyMoved(uint16 uiHousehold, uint16 uiWho, int32 iMoney, EMoneyWith eWith);
	virtual void		HomeTraded(uint16 uiDwelling, int32 iMoney);
	virtual bool		IsLoanToBeHad(uint16 uiHousehold, int32 iMoney);
	virtual void		ShutOut(uint16 uiWho, uint16 uiHousehold);

	bool				IsDead(uint16 uiWho);
	bool				IsGone(uint16 uiWho);
	size				NumDead(void) const;
	SDead*				GetDead(size uiDead);
	SDead*				FindDead(uint16 uiWho);
	virtual uint8		GetInHand(uint16 uiWho);

	uint16				GetDaysToBirthday(uint16 uiWho);

	uint8				CountHeld(uint32 uiHolder, uint8 uiKind);
	uint8				CountDirty(uint16 uiWho);
	void				DressFirst(uint16 uiWho, SWant* psWant);
	bool				IsFreeToGo(uint16 uiWho);
	bool				IsOutdoors(uint16 uiWho, const SWant* psWant);
	void				EarnCash(uint16 uiWho, uint16 uiMoney, EMoneyWith eWith = MW_Here);
	bool				HasNerve(uint16 uiWho);
	bool				PayFor(uint16 uiWho, uint16 uiMoney, EMoneyWith eWith = MW_Here);
	void				DropAll(uint16 uiWho);
	void				KeepTo(uint16 uiWho, uint16 uiTask);
	void				Die(SHurt* psHurt);
	void				GoForGood(uint16 uiWho);
	void				Resent(uint16 uiWho, uint16 uiOther, int8 iBy, uint8 uiReason);
	void				RunFrom(uint16 uiWho, uint16 uiOther);
	void				ChangeHome(uint16 uiWho, uint16 uiHousehold);
	void				BringBabies(uint16 uiHousehold);
	void				AddFamily(uint16 uiWho);
	uint16				FindClosest(uint16 uiHousehold, uint16 uiDead);
	bool				MoveTo(uint16 uiHousehold, uint16 uiDwelling);
	bool				IsHomeToLet(uint16 uiDwelling, uint8 uiPeople, int32 iRentMost);
	SDwelling*			GetDwellingOf(uint16 uiWho);
	int32				GetWeeksWages(uint16 uiWho);
	bool				IsHeadOfHome(uint16 uiWho);
	bool				IsChildOf(uint16 uiChild, uint16 uiWho);
	int32				GetShare(uint16 uiWho);
	void				ChangeHousehold(uint16 uiWho, uint16 uiDwelling, bool bChildren);
	virtual bool		IsRegistered(uint32 uiItem);
	bool				WantOffer(uint16 uiWho, uint16 uiTask, uint8 uiStrength, EBehaviourLevel eLevel, uint8 uiWhat, SWant* psWant);
	bool				Unpack(uint16 uiWho);

protected:
	virtual void		NewTopics(void);
	void				MakeTopics(void);
	void				KillTopics(void);
	bool				WriteTopics(CFileWriter* pcFile);
	bool				ReadTopics(CFileReader* pcFile);
	bool				StartTurn(uint16 uiWho) override;
	void				EndTurn(uint16 uiWho) override;
	void				PassMinute(uint16 uiWho) override;
	void				PassWeek(uint16 uiHousehold);
	bool				Borrow(uint16 uiHousehold);
	void				Repay(uint16 uiHousehold);
	void				MoveHome(uint16 uiHousehold, bool bUp);
	bool				MoveNearer(uint16 uiHousehold);
	uint16				FindNearerHome(uint16 uiHousehold, int32 iRentMost, uint16 uiFarMost);
	uint16				GetLongestWay(uint16 uiHousehold);
	bool				HasWayToPost(uint16 uiWho);
	virtual void		MeasureHomes(uint16 uiWho, CArrayTemplate<uint16>* pauiLongest);

	int32				CountSharers(uint16 uiWho);

	void				FindChild(uint16 uiWho, SWant* psWant);
	void				FindBaby(uint16 uiWho, uint16 uiBaby, SWant* psWant);
	bool				IsOtherFreer(uint16 uiWho);
	bool				IsAnyoneHome(uint16 uiHousehold);
	bool				IsOtherWith(uint16 uiWho, uint16 uiBaby);
	bool				TakeUp(uint16 uiWho);
	void				SetDown(uint16 uiWho);
	void				FindChore(uint16 uiWho, SWant* psWant);
	void				FindHabit(uint16 uiWho, SWant* psWant);
	void				FindCare(uint16 uiWho, SWant* psWant);
	void				FindMoney(uint16 uiWho, SWant* psWant);
	void				FindBank(uint16 uiWho, SWant* psWant);
	void				FindCar(uint16 uiWho, SWant* psWant);
	int16				GetSocialLiking(uint16 uiWho, uint32 uiOffer);
	bool				DoOuting(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer);
	void				WantThing(uint16 uiWho, SWant* psWant);
	void				PayDebt(uint16 uiHousehold);
	void				Mix(uint16 uiWho);
	void				WantChore(uint16 uiWho, uint8 uiChore, uint16 uiTask, uint8 uiStrength, uint16 uiThem, SWant* psWant);
	void				Claim(uint16 uiWho);

	void				LeaveAll(uint16 uiWho);
	void				ForgetTies(uint16 uiWho);
	void				SettleDebts(SCreatureTie* psTie, uint16 uiWho);
	uint16				FindHeir(uint16 uiWho);
	void				HandOver(uint16 uiFrom, uint16 uiTo, int32 iSharers);
	void				LeaveBehind(uint16 uiWho);
	void				PutAwayCarried(uint16 uiWho);
	void				GiveTheirs(uint16 uiHousehold, uint16 uiWho, uint16 uiHeir);
	void				EndHousehold(uint16 uiHousehold, uint16 uiInto);
	int16				GetClosenessTo(uint16 uiHousehold, uint16 uiWho);
	void				FindGuardian(uint16 uiHousehold, uint16 uiDead);
	void				SendAway(uint16 uiHousehold);

	uint8				ChooseNewcomers(uint16* puiFreed, uint8 uiFreed, uint16* puiDest);
	void				PassNewcomers(void);
	void				ComeToLive(uint16* puiCome, uint8 uiCome, uint16 uiDwelling);
	void				BeSomebodyNew(uint16 uiWho, uint16 uiLike);
	void				Arrive(uint16 uiWho);

	bool				Buy(uint16 uiWho);
	void				AddLitter(uint16 uiWho);
	void				Drop(uint16 uiWho);
	void				PickUpLitter(uint16 uiWho);
	bool				EmptyBin(uint16 uiWho);
	void				Unload(uint16 uiWho);
	void				EatLunch(uint16 uiWho);
	void				WashClothes(uint16 uiWho);
};


extern const char* const	gaszPersonDuties[PDU_Chore + PCH_Num];


#endif // __PERSON_WORLD_H__
