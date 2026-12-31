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
#include "PersonHouseholds.h"
#include "PersonTasks.h"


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


//A place at work or at school.
struct SPost
{
	SPlace			sPlace;
	STimetableEntry	sHours;
	uint16			uiWho;			//BEHAVIOUR_NONE for one that's empty.
	uint16			uiWage;			//A day.  0 at school.
	uint16			uiWorkplace;	//Those of one are filled from the rank below.  POST_NO_WORKPLACE for none.
	uint8			uiDress;		//EPersonDress.
	uint8			uiRank;			//0 for the lowest.
	uint8			uiTask;			//What's done there, an EPersonTask.
	uint8			uiMarks;		//Against whoever has it.
};

DATA_OF_FIXED_WIDTH(SPost, 24);


//What somebody's done that they could be taken up for.
enum ECaseKind
{
	CK_Theft,
	CK_Fight,
	CK_Mugging,
	CK_ShopTheft,
	CK_Burglary,
	CK_CarTheft,
	CK_Wounding,	//Somebody was badly hurt,
	CK_Killing,		//or died there and then.
	CK_Gun,			//One was shown or fired.
	CK_Defence,		//Something was used on somebody who was robbing them.
	CK_Protection,	//A shop that wouldn't pay a gang had something broken, or its keeper was hit.
	CK_Bribe,		//An officer was paid to look away.
	CK_HomeRobbery,
	CK_BankRobbery,

	CK_Num,
};


//How far it has got with somebody who has a heavy gun when the police come for them.
enum EStandOff
{
	SO_None,
	SO_HoldsOut,	//The officer keeps back until there's an enforcer.
	SO_GivesUp,
};


enum ECaseState
{
	CS_Seen,	//Whoever saw it means to tell the police.
	CS_Told,	//They know, and nobody's gone yet.
	CS_Sent,	//One of them is after whoever did it.
	CS_Caught,	//They're on their way to a cell, or in it.
};


#define CASES_MOST		64		//At once, in all of a town.  What's done when there are as many isn't seen to.


//Where it is with somebody who's to go to a prison that they can't be walked to.
enum ECaseMove
{
	CM_None,
	CM_Waits,		//In a cell, for somebody with a car.
	CM_Fetched,		//Whoever has one is on the way.
};


struct SCase
{
	uint16	uiWho;			//Did it.
	uint16	uiAgainst;
	uint16	uiTells;		//Who saw it.
	uint16	uiOfficer;		//BEHAVIOUR_NONE until one's sent.
	SPlace	sPlace;			//Where it was, and once they're caught, the cell.
	uint16	uiUntil;		//When it's given up, or they're let go.
	uint8	uiKind;			//ECaseKind.
	uint8	uiState;		//ECaseState.
	uint16	uiDays;			//How long they're to be in prison for, or 0 for a cell.
	uint8	uiMove;			//ECaseMove.
	uint8	uiWaited;		//Minutes that whoever's to fetch them hasn't set out for.
	uint16	uiEnforcer;		//Who comes for them if they hold out, or BEHAVIOUR_NONE.
	uint16	uiStood;		//Since when they do.
	uint8	uiStand;		//EStandOff.
	uint8	uiHeldOn;		//Minutes that they've shot at the enforcer for.
	uint8	uiTries;		//Times that they've got away from a stand-off.
	uint8	uiUnseen;		//Nobody saw who it was: whoever it was done to only found out later, and tells of that.
};

DATA_OF_FIXED_WIDTH(SCase, 28);


//What somebody means to do, or is at, that they could be taken up for.
enum ECrimeKind
{
	CRM_Mugging,
	CRM_ShopTheft,
	CRM_Burglary,
	CRM_CarTheft,
	CRM_Protection,	//A town says when.
	CRM_Revenge,	//For somebody of their gang.  SCrime::uiWhat is how many times it's gone to and fro.
	CRM_PickPocket,	//Of somebody whom they walk up to, or are by already (CRS_At).
	CRM_HomeRobbery,	//Those from here on are an SJob's and not an SCrime's.
	CRM_BankRobbery,

	CRM_Num,
};


enum ECrimeState
{
	CRS_Going,		//They've made up their mind.
	CRS_At,			//They're at it.
	CRS_Away,		//It's done, or has come to nothing, and they're getting away.
	CRS_Refused,	//Whoever was to be robbed won't have it.
	CRS_Chased,		//It's done, and somebody runs after them.
};


//How somebody gets in where they've no business.
enum EWayIn
{
	WI_None,
	WI_Code,		//They were told it once.
	WI_Open,		//Whoever went out last didn't lock up, or there's no lock.
	WI_Watched,		//They'd seen it pressed.
	WI_Forced,		//Which can be heard.
};


struct SCrime
{
	SPlace	sPlace;			//Where it's done, for what isn't done to a person.
	uint16	uiWho;
	uint16	uiWith;			//Who looks out for them, or BEHAVIOUR_NONE.
	uint16	uiAgainst;		//BEHAVIOUR_NONE if it isn't done to one person.
	uint16	uiWhat;			//The town's number for what they're after.
	uint16	uiUntil;		//They let it be if they haven't got to it by then.
	uint16	uiHow;			//They got in, an EWayIn.
	uint8	uiKind;			//ECrimeKind.
	uint8	uiState;		//ECrimeState.

	void	Init(uint8 uiSetKind);
};

DATA_OF_FIXED_WIDTH(SCrime, 18);


//What somebody does in a job that several do together.
enum EJobPart
{
	JP_Leads,
	JP_Covers,		//Goes in as well.
	JP_LooksOut,
	JP_Drives,

	JP_Num,
};


enum EJobState
{
	JS_Watched,		//One of them looks on for some days.  The rest are chosen after that.
	JS_Gathers,		//They meet by the door.
	JS_GoesIn,
	JS_At,
	JS_Away,
};


//What they go to a home for.
enum EJobWhy
{
	JW_Cash,
	JW_Ornament,
	JW_Unpaid,		//Somebody there won't pay for their shop to be left alone.
};


struct SJobHand
{
	uint16	uiWho;	//BEHAVIOUR_NONE for nobody.
	uint8	uiPart;	//EJobPart.
	uint8	uiPad;
};


#define JOB_HANDS			6
#define JOB_CAR_HOLDS		3		//How many of the first of them get away in it, besides who drives.
#define JOB_STEP_WAITS		1		//Which step of a crew's task they wait for the others in,
#define JOB_STEP_DRIVEN		3		//which whoever drives waits in,
#define JOB_STEP_BY_CAR		5		//and in which for the car, if there's one.


struct SJob
{
	SPlace		sPlace;		//Where it's done.
	uint16		uiWhat;		//The town's number for what that is.
	uint16		uiAgainst;	//BEHAVIOUR_NONE if it isn't done to one person.
	uint16		uiUntil;	//When its state's over.
	uint16		uiCar;		//That they get away in, or BEHAVIOUR_NONE.
	uint16		uiDay;		//The first that they'd do it on, if it's watched.
	uint8		uiKind;		//ECrimeKind.
	uint8		uiState;	//EJobState.
	uint8		uiGang;
	uint8		uiWhy;		//EJobWhy.
	uint8		uiHow;		//They got in, an EWayIn.
	uint8		uiTries;	//Days that it's been put off.
	SJobHand	asHands[JOB_HANDS];

	void		Init(uint8 uiSetKind);
	bool		Add(uint16 uiWho, uint8 uiPart);
	uint8		NumHands(void) const;
	SJobHand*	Find(uint16 uiWho);
	uint16		GetHand(uint8 uiPart) const;
};


//Somebody who was robbed not long ago.
struct SRobbed
{
	uint16	uiWho;
	uint16	uiHousehold;
	uint16	uiDay;
	uint16	uiKind;			//ECrimeKind.
	uint16	uiHow;			//Somebody got into their home, an EWayIn, until they've come back to it.
	uint16	uiNotices;		//The minutes until they find out what's gone from their pocket, or 0 once they have.
	uint16	uiBy;			//Who had it, if nobody saw that, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SRobbed, 14);


//Something that was, by whoever took it last.
struct SStolenThing
{
	uint32	uiItem;
	uint16	uiBy;			//BEHAVIOUR_NONE once they're gone.
	uint16	uiFrom;			//Whose it was, or BEHAVIOUR_NONE
	uint16	uiShop;			//if it was a shop's, by the town's number for that.
	uint16	uiDay;
};

DATA_OF_FIXED_WIDTH(SStolenThing, 12);


//Somebody whom the police have caught.
struct SCrimeRecord
{
	uint16	uiWho;
	uint16	uiDay;			//The last time,
	uint8	uiCase;			//what it was for, an ECaseKind,
	uint8	uiTimes;		//and how often it's been.
};

DATA_OF_FIXED_WIDTH(SCrimeRecord, 6);


#define CMK_Crime		0x01	//They mean to do something, or look out for somebody who does.
#define CMK_Robbed		0x02	//They were, not long ago,
#define CMK_Unsafe		0x04	//and still feel it.
#define CMK_Loot		0x08	//They've something at home that they stole and mean to sell.
#define CMK_Prison		0x10	//They're in it, or
#define CMK_Visits		0x20	//are to see somebody there today.
#define CMK_Job			0x40	//They're in on one with others.
#define CMK_Awake		0x80	//They were held up in their own home, and sleep badly.


//Somebody who's in prison, from when they've got there.
struct SPrisoner
{
	SPlace	sBunk;
	uint16	uiWho;
	uint16	uiFrom;			//The day they came, and
	uint16	uiOut;			//the day they're let go.
	uint16	uiVisitor;		//Who's to see them today, or BEHAVIOUR_NONE.
	uint16	uiVisited;		//The day that somebody last did, or that they came.
	uint16	uiVisitAt;		//The minute of the day that they're to talk from.
	uint8	uiKind;			//What they did, an ECaseKind.
	uint8	uiBooth;		//Which they talk at.
};

DATA_OF_FIXED_WIDTH(SPrisoner, 18);


//Somebody not grown who lives with others while there's nobody at home but who's in prison.
struct SLeftChild
{
	uint16	uiChild;
	uint16	uiHousehold;	//That they come back to.
};

DATA_OF_FIXED_WIDTH(SLeftChild, 4);


#define FIGHT_STRENGTH		220
#define POLICE_STRENGTH		255		//Enough over the last to break in on it.
#define FIGHT_RESENTED		-30
#define FIGHT_LEAST			8		//Minutes that a fight lasts, with the one that it begins in,
#define FIGHT_MOST			10		//at least and at most.


//Two who are at each other.
struct SFight
{
	uint16	uiWho;			//Began it.
	uint16	uiOther;
	uint16	uiParts;		//Whoever's come to pull them apart, or BEHAVIOUR_NONE.
	uint16	uiBegan;
	uint16	uiUntil;		//If nobody does.
	uint16	uiDrew;			//Whoever's shown a weapon, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SFight, 12);


//How it is with a fight, and what's come of one that's over.
enum EFightEnd
{
	FE_GoesOn,
	FE_Broken,		//Something else has one of them, and it's settled nothing.
	FE_Parted,
	FE_Spent,
	FE_BackedOff,	//One showed a weapon, and that was enough for the other.
	FE_Used,		//It wasn't.
};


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


enum ECoupleState
{
	CU_GoingOut,	//And each lives where they did.
	CU_Together,
};


//Two whose ties to each other are CTI_Partner.
struct SCouple
{
	uint16	uiWho;
	uint16	uiOther;
	uint16	uiSince;	//The day.
	uint16	uiOwner;	//Whichever of them the other came to live with.  BEHAVIOUR_NONE if the home's no more one's than the other's.
	uint8	uiState;	//ECoupleState.
	uint8	uiLow;		//For how many days one of them has thought too little of the other.
};

DATA_OF_FIXED_WIDTH(SCouple, 10);


//Somebody who's to live somewhere else, and goes there when they've time.
struct SMove
{
	uint16	uiWho;
	uint16	uiWith;		//Whom they're to live with, or BEHAVIOUR_NONE.
	uint16	uiDwelling;	//BEHAVIOUR_NONE for wherever that one lives, or if there's nobody, for one who hasn't found anywhere yet.
	uint16	uiUntil;	//The last day that they have for it.
};

DATA_OF_FIXED_WIDTH(SMove, 8);


//How somebody comes to have a thing.
enum EThingHeld
{
	THD_Owned,		//They own it, or their home does.
	THD_Anothers,	//They found it and kept it: it's somebody else's.
	THD_Stolen,		//The same, and it was taken from them or from a shop.
	THD_Pawned,		//It's still its owner's.
	THD_Lost,		//It lies somewhere, and somebody owns it.
	THD_HandedIn,	//To the police, who keep it for them.
	THD_Nobodys,	//It lies somewhere for whoever takes it.
	THD_Lent,		//Its owner lent it to them, or it's a present that they haven't given yet.
	THD_Num,
};


//Something that lies about, or that was handed in to the police.
struct SLostThing
{
	uint32	uiItem;
	uint16	uiDay;		//When it was lost, thrown out or handed in.
	uint16	uiFinder;	//Whoever's seen it and goes to take it, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SLostThing, 8);


enum ELending
{
	LEN_Gift,		//They've bought it, and haven't given it yet.
	LEN_Given,
	LEN_Lent,
};


//Something that somebody has which is for its owner: a present, or what was lent to them.
struct SLentThing
{
	uint32	uiItem;
	uint16	uiFrom;		//Who has it, and takes it there.
	uint16	uiDay;		//Of the birthday, or when it's to be given back.
	uint16	uiKind;		//ELending.
	uint16	uiPad;
};

DATA_OF_FIXED_WIDTH(SLentThing, 12);


//What somebody went down with, or died of.
enum EHurtBy
{
	HB_Illness,
	HB_Fall,
	HB_Machine,
	HB_Vehicle,
	HB_Age,
	HB_Leaves,		//They aren't hurt, and leave the city.
	HB_Beaten,
	HB_Stabbed,
	HB_Shot,

	HB_Num,
};


//How it is with somebody who isn't well enough to do anything, or isn't there any more.
enum EHurtState
{
	HS_Down,		//They'll die unless somebody helps them.
	HS_Kept,		//Somebody does, and they've time to be fetched.
	HS_Carried,		//On a stretcher.
	HS_Healing,		//In a tank.
	HS_Dead,		//And hasn't been fetched yet.
	HS_Leaving,
	HS_Gone,		//The number's for whoever comes next.
};


#define HURT_CALLED		0x01	//Whoever can help knows.
#define HURT_COVERED	0x02


struct SHurt
{
	uint16	uiWho;
	uint16	uiUntil;	//The minute that their state's over, or for HS_Gone the day that somebody else may have the number.
	uint16	uiHelper;	//A medic, or once they're dead an officer, or BEHAVIOUR_NONE.
	uint16	uiCaller;	//Who's on their way to a telephone, or BEHAVIOUR_NONE.
	uint8	uiState;	//EHurtState.
	uint8	uiBy;		//EHurtBy.
	uint8	uiFlags;	//HURT_...
	uint8	uiPad;
};

DATA_OF_FIXED_WIDTH(SHurt, 12);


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


//What somebody who's gone was to whoever grieves for them, those they grieve for longest first.
enum ESorrow
{
	SO_Partner,
	SO_Child,
	SO_Parent,
	SO_Family,
	SO_Friend,
	SO_Known,			//At work, or next door.
	SO_Left,			//A partner parted from them,
	SO_Parted,			//or they did from a partner.
	SO_ParentsParted,

	SO_Num,
};


#define SORROW_CAME		0x01	//They've been with whoever died.
#define SORROW_FAREWELL	0x02	//They've said it.
#define SORROW_FLOWERS	0x04	//They've laid some.


//That somebody's sad, and for whom.
struct SSorrow
{
	uint16	uiWho;
	uint16	uiFor;		//BEHAVIOUR_NONE once somebody else has their number.
	uint16	uiDead;		//Which of those who've died that is, or BEHAVIOUR_NONE.
	uint16	uiBegan;	//The day.
	uint16	uiVisited;	//The day that they last were where whoever died rests.
	uint8	uiDepth;	//0 to 255.
	uint8	uiKind;		//ESorrow.
	uint8	uiFlags;	//SORROW_...
	uint8	uiHeld;		//The day after that they were last held on,
	uint8	uiFed;		//and that they were last brought a meal on.
	uint8	uiPad;
};

DATA_OF_FIXED_WIDTH(SSorrow, 16);


//Something that was somebody's who has died, and who has it from them.
struct SKeepsake
{
	uint32	uiItem;
	uint16	uiWho;
	uint16	uiThing;	//What it is, so that it isn't taken for whatever has its number later.
};

DATA_OF_FIXED_WIDTH(SKeepsake, 8);


#define GANG_NONE		0xff


enum EGangKind
{
	GK_Free,		//Its own.
	GK_Owned,		//Of a family that pays it.
	GK_Family,		//Those who run one.  They've no streets and no colour.

	GK_Num,
};


//Who's in it is in CPersonWorld::GetGangOf.
struct SGang
{
	int32	iMoney;		//Of all of them together.
	uint16	uiLeader;	//BEHAVIOUR_NONE while there's nobody.
	uint16	uiFrom;		//The town's number for where it's from.
	uint8	uiKind;		//EGangKind.
	uint8	uiColour;	//The town's number.
	uint8	uiMost;		//How many it'd have.
	uint8	uiPays;		//The number of the family that a free one pays to be left alone, from 1, or 0.
};

DATA_OF_FIXED_WIDTH(SGang, 12);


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


//A world of people, who share homes and money, have hours to keep and dress for where they're going.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CPersonWorld : public CCreatureWorld
{
CONSTRUCTABLE(CPersonWorld);
DESTRUCTABLE(CPersonWorld);
protected:
	CArrayTemplate<SPerson>		masPeople;
	CArrayTemplate<SPost>		masPosts;
	CArrayTemplate<SCase>		masCases;
	CArrayTemplate<SFight>		masFights;
	CArrayTemplate<SCouple>		masCouples;
	CArrayTemplate<SMove>		masMoves;
	CArrayTemplate<SLostThing>	masLost;
	CArrayTemplate<SLentThing>	masLent;
	CArrayTemplate<SHurt>		masHurts;		//Everybody who isn't well enough to do anything, or isn't there any more.
	CArrayTemplate<SDead>		masDead;		//Everybody who's died, the first first.
	CArrayTemplate<SSorrow>		masSorrows;		//Everybody's who grieves.
	CArrayTemplate<SKeepsake>	masKeepsakes;
	CArrayTemplate<uint8>		mauiSadness;	//By person, the depth of the deepest of their sorrows.  Not saved.
	CArrayTemplate<SCrime>		masCrimes;
	CArrayTemplate<SRobbed>		masRobbed;
	CArrayTemplate<SCrimeRecord>	masRecords;
	CArrayTemplate<SStolenThing>	masStolen;
	CArrayTemplate<SPrisoner>	masPrisoners;
	CArrayTemplate<SLeftChild>	masLeftChildren;
	CArrayTemplate<uint8>		mauiCrimesDue;	//By ECrimeKind, how many somebody still has to be found for.
	CArrayTemplate<uint8>		mauiCrimeMarks;	//By person, CMK_...  Not saved, as it's all in the others.
	CArrayTemplate<SGang>		masGangs;
	CArrayTemplate<uint8>		mauiGangs;		//By person, which they're in, or GANG_NONE.
	CArrayTemplate<uint16>		mauiFaced;		//By person, the minute that they last faced one of another gang.
	CArrayTemplate<SFeud>		masFeuds;
	CArrayTemplate<SOwed>		masOwed;
	CArrayTemplate<SInquiry>	masInquiries;
	CArrayTemplate<SJob>		masJobs;
	Ptr<CHouseholds>			mpHouseholds;

public:
	void				Init(uint16 uiWhos, uint32 uiSeed, uint16 uiDwellings, Ptr<CItemStore> pItems, Ptr<COfferTable> pOffers);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	SPerson*			GetPerson(uint16 uiWho);
	CHouseholds*		GetHouseholds(void);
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

	uint16				AddPost(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank);
	SPost*				GetPost(uint16 uiPost);
	uint16				NumPosts(void);
	virtual void		GivePost(uint16 uiWho, uint16 uiPost);
	virtual bool		MayTakePost(uint16 uiWho, uint16 uiPost);
	bool		HasBaby(uint16 uiWho);
	virtual bool		KeepsPost(uint16 uiWho);
	void				LosePost(uint16 uiWho);
	bool				IsDue(uint16 uiWho, uint16 uiMinutesSooner);
	bool				IsAtPost(uint16 uiWho);
	bool				IsWorking(uint16 uiWho);
	uint16				GetHeld(uint16 uiWho);
	bool				IsLockedUp(uint16 uiWho);
	size				NumPrisoners(void) const;
	size				NumGangs(void) const;
	SGang*				GetGang(size uiGang);
	uint8				GetGangOf(uint16 uiWho);
	bool				IsGangLeader(uint16 uiWho);
	uint8				GetStreetDress(uint16 uiWho);
	uint8				AddGang(uint8 uiKind, uint8 uiColour, uint8 uiMost, uint16 uiFrom);
	int32				CountGang(uint8 uiGang);
	bool				JoinGang(uint16 uiWho, uint8 uiGang);
	void				LeaveGang(uint16 uiWho);
	void				ChooseLeader(uint8 uiGang);
	uint32				GetGangStanding(uint16 uiWho);
	uint16				FindRecruit(uint8 uiGang);
	SPrisoner*			GetPrisoner(size uiPrisoner);
	bool				IsInPrison(uint16 uiWho);
	SPrisoner*			FindPrisoner(uint16 uiWho);
	SPrisoner*			FindVisited(uint16 uiWho);
	size				NumLeftChildren(void) const;
	SLeftChild*			GetLeftChild(size uiChild);
	bool				MayGoToPrison(uint16 uiWho);
	void				GoInside(SCase* psCase);
	uint8				NumCases(void);
	bool				AddReport(uint16 uiWho, uint16 uiAgainst, uint8 uiKind, uint16 uiTells);
	bool				Catch(uint16 uiOfficer, uint16 uiWho);
	SCase*				FindCaseOf(uint16 uiWho, uint8 uiState);
	SCase*				GetCase(uint8 uiCase);
	bool				StartFight(uint16 uiWho, uint16 uiOther);
	size				NumFights(void) const;
	SFight*				GetFight(size uiFight);
	SFight*				FindFightOf(uint16 uiWho);
	bool				IsFighting(uint16 uiWho);
	size				NumCouples(void) const;
	SCouple*			GetCouple(size uiCouple);
	SCouple*			FindCouple(uint16 uiWho);
	void				AddCouple(uint16 uiWho, uint16 uiOther, uint8 uiState);
	uint16				GetPartner(uint16 uiWho);
	size				NumMoves(void) const;
	SMove*				FindMove(uint16 uiWho);
	uint16				GetMoveTo(uint16 uiWho);
	bool				LivesWithEx(uint16 uiWho);
	bool				IsLookingForHome(SCouple* psCouple);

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
	virtual uint16		GetLunchPrice(uint16 uiWho);
	uint16				GetPriceFor(uint16 uiWho, uint32 uiOffer);
	virtual bool		IsServed(uint16 uiWho);
	virtual uint32		FindBedToRest(uint16 uiWho);
	virtual bool		DressFor(uint16 uiWho, uint8 uiDress);
	virtual void		Settle(uint16 uiHousehold);
	virtual uint32		FindWorkOffice(uint16 uiWho);
	virtual bool		IsWorkOfficeNear(uint16 uiWho);
	virtual uint16		FindPost(uint16 uiWho);
	virtual uint32		FindOffer(uint16 uiWho, uint16 uiTask);
	virtual uint16		FindCompanion(uint16 uiWho);
	virtual uint16		GetWashPrice(uint16 uiWho);
	virtual void		TroubleAt(SPlace sPlace, uint8 uiKind);
	virtual uint16		FindWitness(uint16 uiWho, uint16 uiAgainst);
	virtual bool		FindJob(SJob* psDest);
	virtual bool		FindJobCrew(SJob* psJob);
	virtual bool		IsCarForJob(SJob* psJob);
	virtual bool		IsJobOn(SJob* psJob);
	virtual uint8		OpenForJob(SJob* psJob);
	virtual void		JobGoesIn(SJob* psJob);
	virtual void		JobIsAway(SJob* psJob);
	virtual void		FindHeldUp(SJob* psJob, CArrayTemplate<uint16>* pauiDest);
	virtual void		TakeForJob(SJob* psJob);
	virtual bool		StartJobCar(uint16 uiWho);
	size				NumCrewJobs(void) const;
	SJob*				GetCrewJob(size uiJob);
	SJob*				FindJobOf(uint16 uiWho);
	void				BeginJob(SJob* psJob);
	uint16				GetHeldHome(SJob* psJob);
	bool				SleepsBadly(uint16 uiWho);
	virtual uint16		FindDetective(SPlace sTo);
	virtual bool		IsLawKept(SPlace sPlace, uint8 uiKind);
	virtual bool		LooksAway(uint16 uiOfficer, uint16 uiWho);
	size				NumInquiries(void) const;
	SInquiry*			GetInquiry(size uiInquiry);
	bool				Ask(uint16 uiDetective);
	void				DropCase(SCase* psCase);
	void				AddTold(uint16 uiWho, uint16 uiAgainst, uint8 uiKind);
	void				AddInquiry(uint16 uiWho, uint16 uiAgainst, uint16 uiWitness);
	virtual bool		FindCell(uint16 uiWho, SPlace* psDest, bool bPrison);
	virtual uint8		NumBooths(void);
	virtual bool		FindCrime(SCrime* psDest);
	virtual bool		MayBeRobbed(uint16 uiWho);
	virtual void		SlipAway(uint16 uiWho, uint16 uiFrom);
	virtual bool		IsInTown(uint16 uiWho);
	virtual uint16		FindKeeper(SCrime* psCrime, bool* pbGuard);
	virtual uint32		FindShelfOf(uint16 uiShop);
	virtual uint8		FindWayIn(SCrime* psCrime);
	virtual uint16		FindWhoHears(SCrime* psCrime);
	virtual void		MakeSafe(uint16 uiWhat, uint16 uiHow);
	virtual uint16		GetComing(uint16 uiOfficer, SPlace sTo);
	virtual uint16		GetRunThere(uint16 uiWho, SPlace sTo);
	virtual bool		IsMedicsPost(uint16 uiPost);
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
	virtual void		CallHelp(uint16 uiWho);
	virtual uint32		GetHurtOneIn(uint16 uiWho);
	virtual uint32		GetOldAgeOneIn(uint16 uiWho);
	virtual uint8		GetHurtCause(uint16 uiWho);
	virtual bool		CanGoDown(uint16 uiWho);
	virtual uint8		GetBeatenOf(void);
	virtual int32		GetShotFar(uint16 uiWho, uint16 uiAt);
	virtual bool		IsShotClear(uint16 uiWho, uint16 uiAt);
	virtual void		LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots);
	virtual void		Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon);
	virtual int32		GetHeardFar(uint16 uiWho, uint16 uiOther);
	virtual bool		MayTakeFright(uint16 uiWho);
	virtual bool		IsWithChild(uint16 uiWho);
	virtual bool		MayHelp(uint16 uiWho);
	virtual void		Stopped(uint16 uiWho);
	virtual uint16		FindOneNear(uint16 uiWho);
	virtual void		FetchHurt(SHurt* psHurt);
	virtual void		HasGone(uint16 uiWho);
	virtual void		HasLeft(uint16 uiWho, uint16 uiHeir);
	virtual void		HasCome(uint16 uiWho, uint16 uiFirst);
	virtual void		NameDead(uint16 uiWho, SDead* psDead);
	virtual bool		FindSpot(uint16 uiWho, const SDead* psDead, SPlace* psDest);
	virtual bool		FindRest(uint16 uiWho, const SDead* psDead, SPlace* psDest);
	virtual bool		MayComeTo(uint16 uiWho, uint16 uiThem);
	virtual bool		MayJoinGang(uint16 uiWho, uint8 uiGang);
	virtual void		FundGang(uint8 uiGang);
	virtual int32		GetFarFromGang(uint16 uiWho, uint8 uiGang);
	int32				GetGangWage(uint8 uiGang);
	size				NumFeuds(void) const;
	SFeud*				GetFeud(size uiFeud);
	SFeud*				FindFeud(uint8 uiGang, uint8 uiOther);
	uint8				GetHeat(uint8 uiGang, uint8 uiOther);
	void				AddHeat(uint8 uiGang, uint8 uiOther, uint8 uiBy);
	void				EndFeud(uint8 uiGang, uint8 uiOther);
	bool				IsRivals(uint8 uiGang, uint8 uiOther);
	uint16				GetGangSide(uint8 uiGang);
	size				NumOwed(void) const;
	SOwed*				GetOwed(size uiOwed);
	void				FaceOff(uint16 uiWho, uint16 uiOther);
	bool				Avenge(SCrime* psCrime, uint16 uiWho);
	virtual bool		IsFaceToFace(uint16 uiWho, uint16 uiOther);
	virtual void		Glare(uint16 uiWho, uint16 uiAt);
	virtual void		GangWon(uint8 uiWon, uint8 uiLost);
	virtual bool		FindRevenge(SOwed* psOwed, SCrime* psDest);
	void				ShareWithGang(uint16 uiWho, uint16 uiMoney);
	bool				IsFreeForCrime(uint16 uiWho);
	virtual bool		FindOutside(uint16 uiDwelling, SPlace* psDest);
	virtual bool		FindStation(uint16 uiWho, SPlace* psDest);
	virtual uint16		GetCarCost(uint16 uiHousehold);
	virtual bool		IsCarToSell(uint16 uiHousehold);
	virtual bool		IsTimeToBuyCar(uint16 uiHousehold);
	virtual bool		SellCar(uint16 uiWho);
	virtual uint8		StartCar(SCrime* psCrime);
	virtual bool		AskProtection(SCrime* psCrime);
	virtual bool		IsCarToFetch(uint16 uiHousehold);
	virtual bool		TakeCarBack(uint16 uiWho);
	virtual bool		MayBeCaught(uint16 uiWho);
	void				AddRobbed(uint16 uiWho, uint8 uiKind);
	virtual bool		CanBringThere(uint16 uiOfficer, SPlace sTo);
	virtual uint16		FindFetcher(SPlace sPlace);
	virtual bool		BuyCar(uint16 uiWho);
	virtual void		ThingsChanged(uint16 uiHousehold);
	virtual bool		IsBroken(uint32 uiItem);
	virtual bool		Mend(uint16 uiWho);
	virtual void		HouseholdEmptied(uint16 uiHousehold, uint16 uiInto);
	virtual void		MoneyMoved(uint16 uiHousehold, uint16 uiWho, int32 iMoney, EMoneyWith eWith);
	virtual void		HomeTraded(uint16 uiDwelling, int32 iMoney);
	virtual bool		IsLoanToBeHad(uint16 uiHousehold, int32 iMoney);
	virtual bool		FindWhereLost(uint16 uiWho, SPlace* psDest);
	virtual uint16		FindPasser(uint32 uiItem);
	virtual uint32		FindLostProperty(uint16 uiWho);
	virtual void		ShutOut(uint16 uiWho, uint16 uiHousehold);

	size				NumCrimes(void) const;
	SCrime*				GetCrime(size uiCrime);
	SCrime*				FindCrimeBy(uint16 uiWho);
	bool				IsAimedAt(uint16 uiWho);
	void				BeginCrime(SCrime* psCrime);
	uint8				GetProneness(uint16 uiWho);
	size				NumRobbed(void) const;
	SRobbed*			GetRobbed(size uiRobbed);
	bool				IsRobbedLately(uint16 uiWho);
	bool				FeelsUnsafe(uint16 uiWho);
	SCrimeRecord*		FindRecord(uint16 uiWho);
	bool				IsRunAfter(uint16 uiWho);
	bool				IsEverybodyOut(uint16 uiHousehold);
	bool				IsLookingOut(SCrime* psCrime);
	size				NumStolen(void) const;
	SStolenThing*		GetStolen(size uiStolen);
	SStolenThing*		FindStolen(uint32 uiItem);
	void				AddStolen(uint32 uiItem, uint16 uiBy, uint16 uiFrom, uint16 uiShop);

	size				NumHurts(void) const;
	SHurt*				GetHurt(size uiHurt);
	SHurt*				FindHurt(uint16 uiWho);
	bool				GoDown(uint16 uiWho, uint8 uiBy);
	bool				IsDead(uint16 uiWho);
	bool				IsGone(uint16 uiWho);
	bool				IsHelping(uint16 uiWho);
	size				NumDead(void) const;
	SDead*				GetDead(size uiDead);
	SDead*				FindDead(uint16 uiWho);
	size				NumSorrows(void) const;
	SSorrow*			GetSorrow(size uiSorrow);
	uint8				GetSadness(uint16 uiWho);
	SSorrow*			FindSorrow(uint16 uiWho, uint16 uiTask);
	int32				GetToFarewell(const SSorrow* psSorrow);
	bool				StaysHome(uint16 uiWho);
	void				LeaveToGrieve(uint16 uiWho);
	bool				IsKeepsake(uint32 uiItem);
	uint8				GetWeaponKind(uint32 uiItem);
	uint32				FindWeapon(uint16 uiWho);
	uint8				GetWeapon(uint16 uiWho);
	bool				IsLeftAlone(uint16 uiWho);
	bool				MayBeAttacked(uint16 uiWho);
	bool				Shoot(uint16 uiWho, uint16 uiAt);
	uint8				GetCarried(uint16 uiWho);
	virtual uint8		GetInHand(uint16 uiWho);
	bool				IsOnDuty(uint16 uiWho);

	size				NumLost(void) const;
	size				NumLent(void) const;
	SLentThing*			GetLent(size uiLent);
	SLentThing*			FindLent(uint32 uiItem);
	void				AddLent(uint32 uiItem, uint16 uiFrom, uint16 uiOwner, uint16 uiDay, ELending eKind);
	bool				WouldGiveBack(SLentThing* psLent);
	uint16				GetDaysToBirthday(uint16 uiWho);
	SLostThing*			GetLost(size uiLost);
	EThingHeld			GetHeldHow(uint32 uiItem);
	bool				LoseThing(uint16 uiWho);
	bool				WouldTake(uint16 uiWho, uint32 uiItem);
	bool				WouldHandIn(uint16 uiWho, uint32 uiItem);

	uint64				GetThings(uint16 uiHousehold);
	uint64				GetThingsOf(uint16 uiHousehold, uint16 uiOwner);
	bool				AddThing(uint16 uiHousehold, uint8 uiThing, uint16 uiOwner = ITEM_NO_OWNER);
	uint16				GetWorth(uint32 uiItem);
	uint16				GetPledgeCost(uint32 uiItem);

	uint8				CountHeld(uint32 uiHolder, uint8 uiKind);
	uint8				CountDirty(uint16 uiWho);
	void				DressFirst(uint16 uiWho, SWant* psWant);
	bool				IsFreeToGo(uint16 uiWho);
	bool				IsOutdoors(uint16 uiWho, const SWant* psWant);
	void				AddCase(uint16 uiWho, uint16 uiAgainst, uint8 uiKind, bool bNoticed);
	void				EarnCash(uint16 uiWho, uint16 uiMoney, EMoneyWith eWith = MW_Here);
	bool				HasNerve(uint16 uiWho);
	bool				PayFor(uint16 uiWho, uint16 uiMoney, EMoneyWith eWith = MW_Here);

protected:
	bool				StartTurn(uint16 uiWho) override;
	void				EndTurn(uint16 uiWho) override;
	void				PassMinute(uint16 uiWho) override;
	void				PassWeek(uint16 uiHousehold);
	bool				Borrow(uint16 uiHousehold);
	void				Repay(uint16 uiHousehold);
	void				MoveHome(uint16 uiHousehold, bool bUp);
	bool				MoveTo(uint16 uiHousehold, uint16 uiDwelling);
	bool				MoveNearer(uint16 uiHousehold);
	uint16				FindNearerHome(uint16 uiHousehold, int32 iRentMost, uint16 uiFarMost);
	uint16				GetLongestWay(uint16 uiHousehold);
	bool				HasWayToPost(uint16 uiWho);
	virtual void		MeasureHomes(uint16 uiWho, CArrayTemplate<uint16>* pauiLongest);
	bool				IsHomeToLet(uint16 uiDwelling, uint8 uiPeople, int32 iRentMost);

	bool				MayBeCouple(uint16 uiWho, uint16 uiOther);
	void				AskOut(uint16 uiWho, uint16 uiOther);
	void				PassCouple(uint16 uiWho);
	void				WearDown(SCouple* psCouple);
	void				LiveTogether(SCouple* psCouple);
	void				Part(SCouple* psCouple);
	uint16				GetWhoGoes(SCouple* psCouple);
	void				MendParted(uint16 uiWho);
	SDwelling*			GetDwellingOf(uint16 uiWho);
	int32				GetWeeksWages(uint16 uiWho);
	bool				IsHeadOfHome(uint16 uiWho);
	bool				IsChildOf(uint16 uiChild, uint16 uiWho);
	uint8				CountMovers(uint16 uiWho);
	uint16				GetWayFrom(uint16 uiDwelling, uint16 uiWho);
	uint16				FindEmptyHome(uint8 uiRung, uint8 uiPeople, int32 iRentMost, uint16 uiWho, uint16 uiOther);
	uint16				FindHomeForTwo(SCouple* psCouple);
	uint16				FindHomeForOne(uint16 uiWho);
	bool				HasBedToLet(uint16 uiDwelling);
	bool				IsPromised(uint16 uiDwelling);
	void				LookForRoom(uint16 uiWho);
	void				LetBed(uint16 uiHousehold);
	bool				WouldShare(uint16 uiWho, uint16 uiDwelling);
	void				AddMove(uint16 uiWho, uint16 uiWith, uint16 uiDwelling);
	void				ForgetMove(uint16 uiWho);
	void				FindMoving(uint16 uiWho, SWant* psWant);
	void				PassMove(uint16 uiWho);
	bool				Pack(uint16 uiWho);
	bool				MoveIn(uint16 uiWho);
	int32				GetShare(uint16 uiWho);
	int32				CountSharers(uint16 uiWho);
	void				ChangeHousehold(uint16 uiWho, uint16 uiDwelling, bool bChildren);
	void				ChangeHome(uint16 uiWho, uint16 uiHousehold);
	void				BringBabies(uint16 uiHousehold);
	void				MeetFlatmates(uint16 uiWho);
	void				AddFamily(uint16 uiWho);

	void				FindDuty(uint16 uiWho, SWant* psWant);
	void				FindMeal(uint16 uiWho, SWant* psWant);
	bool				IsLunchBrought(uint16 uiWho);
	void				FindWork(uint16 uiWho, SWant* psWant);
	bool				IsJob(uint16 uiWho);
	bool				WasDue(uint16 uiWho, uint16 uiMinutesAgo);
	bool				IsDueAt(uint16 uiWho, uint16 uiDay, uint16 uiMinute);
	int16				GetShiftMinute(uint16 uiWho);
	virtual uint16		GetToBeReady(uint16 uiWho);
	uint16				GetSpare(uint16 uiWho);
	bool				HasTimeFor(uint16 uiWho, uint32 uiOffer);
	bool				IsMealBreak(uint16 uiWho);
	bool				IsTimeToRise(uint16 uiWho);
	bool				IsEarlyNight(uint16 uiWho);
	virtual uint16		GetWayToPost(uint16 uiWho);
	virtual uint16		GetWayToWork(uint16 uiWho, uint16 uiPost);
	bool				ClockOn(uint16 uiWho);
	bool				AskForWork(uint16 uiWho);
	bool				IsNeededAtHome(uint16 uiWho);
	void				FillPost(uint16 uiPost);
	void				SetHoursFor(uint16 uiWho);
	void				PassDay(uint16 uiWho);
	void				LookNearer(uint16 uiWho);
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
	bool				TakeCar(SCrime* psCrime);
	void				PassMove(SCase* psCase);
	bool				BeginMove(SCase* psCase);
	bool				WantOffer(uint16 uiWho, uint16 uiTask, uint8 uiStrength, EBehaviourLevel eLevel, uint8 uiWhat, SWant* psWant);
	int16				GetSocialLiking(uint16 uiWho, uint32 uiOffer);
	bool				DoOuting(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer);
	bool				DoBelongings(uint16 uiWho, const STaskStep* psStep);
	void				AddThingHolders(uint16 uiHousehold);
	uint32				FindToPawn(uint16 uiWho);
	uint32				FindToRedeem(uint16 uiHousehold);
	int32				GetToSpend(uint16 uiHousehold, bool bGift);
	bool				IsThingWanted(uint16 uiWho, uint8 uiThing, uint64 uiHas, int32 iMost);
	bool				IsTimeToBuy(uint16 uiWho);
	void				WantThing(uint16 uiWho, SWant* psWant);
	bool				FetchThing(uint16 uiWho);
	bool				Pawn(uint16 uiWho);
	bool				Redeem(uint16 uiWho);
	bool				BuyThing(uint16 uiWho);
	bool				PutAway(uint16 uiWho);
	void				SellPledges(uint16 uiHousehold);
	void				ShareThings(uint16 uiFrom, uint16 uiTo, int32 iSharers);
	void				MoveThings(uint32 uiFrom, uint32 uiTo, int32 iEach, uint16 uiToHousehold);
	void				PayDebt(uint16 uiHousehold);
	void				AddLost(uint32 uiItem);
	bool				HasLent(uint16 uiWho, bool bGift);
	bool				IsStillLent(SLentThing* psLent);
	SLentThing*			FindToTake(uint16 uiWho);
	uint32				FindToBorrow(uint16 uiWho, uint16 uiOf, uint16* puiOf);
	uint16				FindGiftFor(uint16 uiWho);
	uint32				FindOnShelf(uint32 uiShelf, uint16 uiFor, int32 iMost, bool bGift);
	void				FindLending(uint16 uiWho, SWant* psWant);
	bool				DoLending(uint16 uiWho, const STaskStep* psStep);
	bool				FetchTheirs(uint16 uiWho);
	bool				GiveThing(uint16 uiWho);
	bool				BorrowThing(uint16 uiWho);
	void				SettleLent(uint32 uiItem);
	void				PassLending(void);
	void				PassLosing(void);
	void				PassLost(void);
	bool				IsStillLost(SLostThing* psLost);
	bool				IsHandedIn(SLostThing* psLost);
	SLostThing*			FindSeen(uint16 uiWho);
	SLostThing*			FindHandedIn(uint16 uiWho);
	void				FindLosing(uint16 uiWho, SWant* psWant);
	uint32				FindToThrowOut(uint16 uiWho);
	bool				DoLosing(uint16 uiWho, const STaskStep* psStep);
	bool				TakeFind(uint16 uiWho);
	bool				HandIn(uint16 uiWho);
	bool				FetchLost(uint16 uiWho);
	bool				FetchOut(uint16 uiWho);
	bool				ThrowOut(uint16 uiWho);
	void				Mix(uint16 uiWho);
	void				WantChore(uint16 uiWho, uint8 uiChore, uint16 uiTask, uint8 uiStrength, uint16 uiThem, SWant* psWant);
	void				Claim(uint16 uiWho);

	void				FindTrouble(uint16 uiWho, SWant* psWant);
	void				FindFight(uint16 uiWho, SWant* psWant);
	void				GoFor(uint16 uiWho, uint16 uiThem);
	bool				BeginFight(uint16 uiWho, uint16 uiOther);
	bool				FightBack(uint16 uiWho, uint16 uiAgainst);
	void				PassFights(void);
	uint8				PassFight(SFight* psFight);
	bool				DrawIn(SFight* psFight);
	uint16				GetOtherIn(SFight* psFight, uint16 uiWho);
	void				SettleFight(SFight* psFight, uint8 uiEnd);
	void				WinFight(uint16 uiWho, uint16 uiWorse);
	bool				IsParted(SFight* psFight);
	void				CallParter(SFight* psFight);
	uint16				FindParter(uint16 uiWho, uint16 uiOther);
	uint16				HurtOne(uint16 uiWho, uint16 uiOther);
	bool				Threaten(uint16 uiWho, uint16 uiOther);
	bool				UseWeapon(uint16 uiWho, uint16 uiOn);
	void				HitOthers(uint16 uiWho, uint16 uiAt, uint8 uiWeapon, bool bHit);
	bool				Wound(uint16 uiWho, uint8 uiWeapon, uint16 uiBy, int32 iFar);
	void				AddAttack(uint16 uiWho, uint16 uiOn, uint8 uiWeapon, bool bDefence);
	bool				IsDefending(uint16 uiWho, uint16 uiOn);
	void				TakeAim(uint16 uiWho, uint16 uiAt);
	bool				IsArmoured(uint16 uiWho, uint8 uiWeapon);
	void				TakeWeapons(uint16 uiWho, uint8 uiKind);
	virtual bool		IsRegistered(uint32 uiItem);
	bool				Resists(uint16 uiOfficer, uint16 uiWho);
	void				FireRubber(uint16 uiOfficer, uint16 uiWho);
	bool				IsViolentCase(SCase* psCase);
	bool				IsWaitedFor(SCase* psCase);
	void				HandBack(SCase* psCase);
	bool				FindStand(SCase* psCase, uint16 uiWho, SWant* psWant);
	bool				IsStanding(uint16 uiWho);
	SCase*				FindStandOf(uint16 uiWho);
	bool				MayStand(SCase* psCase);
	void				PassStands(void);
	void				BeginStand(SCase* psCase);
	void				EndStand(SCase* psCase);
	void				PassStand(SCase* psCase);
	void				GetAway(SCase* psCase);
	bool				IsLaidLow(SCase* psCase);
	void				MeetEnforcer(SCase* psCase);
	void				KeepAway(uint16 uiFrom);
	uint16				FindEnforcer(SCase* psCase);
	void				DressForDuty(uint16 uiWho);
	void				HearShot(uint16 uiWho, uint16 uiAt);
	void				TakeFright(uint16 uiWho, uint16 uiFrom, bool bNear);
	void				RunFrom(uint16 uiWho, uint16 uiOther);
	bool				FindPolice(uint16 uiWho, SWant* psWant);
	bool				IsCalled(uint16 uiWho);
	bool				IsComingFor(SCase* psCase);
	bool				IsIdle(uint16 uiWho);
	void				Chase(uint16 uiWho);
	bool				DoTrouble(uint16 uiWho, const STaskStep* psStep);
	void				Resent(uint16 uiWho, uint16 uiOther, int8 iBy, uint8 uiReason);
	void				Tell(uint16 uiWho);
	bool				IsInCare(uint16 uiWho);
	uint16				FindOfficer(SCase* psCase);
	bool				IsOnCase(uint16 uiWho);
	void				PassCases(void);
	bool				HasCaseAgainst(uint16 uiWho, uint16 uiAgainst);

	void				MarkCrimes(void);
	void				PassCrimes(void);
	bool				PassCrime(SCrime* psCrime);
	bool				IsCrimeDue(uint8 uiKind);
	bool				TryCrime(uint8 uiKind);
	bool				IsBusyWithLaw(uint16 uiWho);
	void				FindCrimeWant(uint16 uiWho, SWant* psWant);
	void				Stalk(uint16 uiWho);
	bool				DoCrime(uint16 uiWho, const STaskStep* psStep);
	bool				HoldUp(SCrime* psCrime);
	bool				RobThem(SCrime* psCrime);
	bool				TakeSmall(uint16 uiWho, uint16 uiFrom);
	bool				PickPocket(SCrime* psCrime);
	void				PickInPassing(SCrime* psCrime);
	bool				TakeFromPocket(uint16 uiWho, uint16 uiFrom);
	bool				PocketCash(uint16 uiWho, uint16 uiFrom);
	bool				PocketThing(uint16 uiWho, uint16 uiFrom);
	uint32				FindInPocket(uint16 uiWho);
	bool				IsSeenPicking(uint16 uiWho, uint16 uiFrom);
	void				PassPicked(void);
	void				TellUnseen(uint16 uiBy, uint16 uiFrom);
	uint8				AddRecord(uint16 uiWho, uint8 uiCase);
	bool				Sentence(SCase* psCase);
	void				ForgetCrimes(uint16 uiWho);
	bool				IsAtBooth(uint16 uiWho, uint16 uiTask);
	uint16				GetPrisonTask(SPrisoner* psPrisoner);
	bool				IsEnoughInPrison(uint16 uiWho);
	bool				LeavesChildren(uint16 uiWho);
	void				SendChildren(uint16 uiWho);
	void				TakeChildTo(uint16 uiChild, uint16 uiHousehold);
	void				SettleBoth(uint16 uiFrom, uint16 uiTo);
	void				FetchChildren(uint16 uiHousehold);
	void				LetOut(size uiPrisoner);
	uint16				FindVisitor(SPrisoner* psPrisoner);
	bool				FindBooth(SPrisoner* psPrisoner);
	void				PassPrison(void);
	void				FindPrisonVisit(uint16 uiWho, SWant* psWant);
	bool				EndVisit(uint16 uiWho);
	void				ForgetPrison(uint16 uiWho);
	void				ForgetLeftHome(uint16 uiHousehold);

	void				PassStolen(void);
	void				DropStolen(uint32 uiItem);
	uint32				FindUnderCoat(uint32 uiShelf);
	bool				TakeUnpaid(SCrime* psCrime);
	void				RunAfter(uint16 uiWho);
	void				GiveUpOn(uint16 uiWho);
	void				TakeBack(uint16 uiWho, uint16 uiFrom);
	void				GiveBackStolen(uint16 uiBy, bool bOnThem);
	bool				IsAtHomeOf(uint32 uiItem, uint16 uiWho);
	bool				IsForSale(uint32 uiItem);
	bool				IsToSell(SStolenThing* psStolen);
	uint32				FindLoot(uint16 uiWho);
	bool				SellStolen(uint16 uiWho);
	void				PutBackStolen(SStolenThing* psStolen, uint16 uiBy);
	void				ForgetStolen(uint16 uiWho);

	uint16				GetBurgled(SCrime* psCrime);
	uint16				FindAnyoneIn(uint16 uiHousehold);
	bool				OpenUp(SCrime* psCrime);
	bool				Ransack(SCrime* psCrime);
	int32				TakeDearest(SCrime* psCrime, uint32 uiHolder, uint8 uiSize, int32 iMost);
	int32				TakeDearestOf(uint16 uiBy, uint16 uiAgainst, uint16 uiShop, uint32 uiHolder, uint8 uiSize, int32 iMost);
	void				ShareLoot(SCrime* psCrime, uint16 uiMoney);
	bool				IsWalkedInOn(SCrime* psCrime);
	void				PassBurgled(void);
	uint16				FindWhoStoleFrom(uint16 uiHousehold, uint16 uiDay);

	void				PassDanger(uint16 uiWho);
	void				AddHurt(uint16 uiWho, uint8 uiState, uint8 uiBy, uint16 uiMinutes);
	void				DropAll(uint16 uiWho);
	void				KeepTo(uint16 uiWho, uint16 uiTask);
	bool				FindAid(uint16 uiWho, SWant* psWant);
	bool				SendTo(uint16 uiWho, SHurt* psHurt);
	void				CallFor(SHurt* psHurt);
	uint16				FindHelper(SHurt* psHurt, bool bMedic);
	void				KeepHelper(SHurt* psHurt);
	void				SendHelper(SHurt* psHurt, bool bMedic);
	bool				DoAid(uint16 uiWho, const STaskStep* psStep);
	bool				IsSeenTo(uint16 uiWho, uint16 uiTask);
	bool				IsSeenOff(uint16 uiWho);
	void				GetUp(uint16 uiWho, uint8 uiUnwell);
	void				Heal(uint16 uiWho);
	void				PayCare(uint16 uiHousehold);
	void				PassDown(SHurt* psHurt);
	void				PassBody(SHurt* psHurt);
	void				PassLeaving(SHurt* psHurt);
	void				PassHurts(void);
	void				TakeAway(uint16 uiWho);

	void				Die(SHurt* psHurt);
	void				LeaveAll(uint16 uiWho);
	void				ForgetTies(uint16 uiWho);
	void				SettleDebts(SCreatureTie* psTie, uint16 uiWho);
	void				ForgetInCase(size uiCase, uint16 uiWho);
	bool				TryJob(uint8 uiKind);
	void				FindJobWant(uint16 uiWho, SWant* psWant);
	bool				IsEnoughOfJob(uint16 uiWho, uint16 uiTask);
	bool				KeepCrew(SJob* psJob);
	bool				PassWatch(SJob* psJob);
	void				MarkCrew(SJob* psJob);
	bool				IsCrewByCar(SJob* psJob);
	bool				IsReadyForJob(uint16 uiWho);
	bool				GoInTogether(SJob* psJob);
	bool				MayBeHeldUp(uint16 uiWho);
	void				HoldEverybody(SJob* psJob);
	void				ShareJob(SJob* psJob, int32 iMoney);
	void				GetAwayWithIt(SJob* psJob);
	bool				PassJob(SJob* psJob);
	void				PassJobs(void);
	void				ForgetJobs(uint16 uiWho);
	void				MakeCase(SCase* psDest, uint16 uiWho, uint16 uiAgainst, uint8 uiKind, uint16 uiTells);
	void				DiedOfIt(uint16 uiWho);
	bool				IsKeptQuiet(uint16 uiTells, uint16 uiWho);
	void				ForgetInquiries(uint16 uiWho);
	SInquiry*			FindInquiryOf(uint16 uiDetective);
	bool				MayBeAsked(uint16 uiWho);
	bool				FindToAsk(uint16 uiDetective, SPlace* psDest);
	bool				IsInquiryOver(SInquiry* psInquiry);
	void				PassInquiries(void);
	uint16				FindHeir(uint16 uiWho);
	void				HandOver(uint16 uiFrom, uint16 uiTo, int32 iSharers);
	void				LeaveBehind(uint16 uiWho);
	void				PutAwayCarried(uint16 uiWho);
	void				GiveTheirs(uint16 uiHousehold, uint16 uiWho, uint16 uiHeir);
	void				EndHousehold(uint16 uiHousehold, uint16 uiInto);
	uint16				FindClosest(uint16 uiHousehold, uint16 uiDead);
	int16				GetClosenessTo(uint16 uiHousehold, uint16 uiWho);
	void				FindGuardian(uint16 uiHousehold, uint16 uiDead);
	void				SendAway(uint16 uiHousehold);
	void				SetSadness(void);
	void				AddSorrow(uint16 uiWho, uint16 uiFor, uint16 uiDead, uint8 uiKind);
	uint8				GetSorrowFor(uint16 uiWho, SCreatureTie* psTie);
	void				GrieveFor(uint16 uiDead);
	void				GrieveParting(SCouple* psCouple, uint16 uiGoes);
	void				ForgetSorrows(uint16 uiWho, bool bNew);
	void				EaseSorrow(uint16 uiWho, uint8 uiBy);
	bool				IsTimeFor(SSorrow* psSorrow, uint16 uiTask);
	bool				DrinksItOff(uint16 uiWho);
	bool				IsAngryAtIt(uint16 uiWho);
	bool				SitsAndGrieves(uint16 uiWho);
	bool				IsSleepless(uint16 uiWho);
	void				FindGrief(uint16 uiWho, SWant* psWant);
	void				FindFarewell(uint16 uiWho, SWant* psWant);
	void				FindToFeed(uint16 uiWho, SWant* psWant);
	bool				IsFedToday(uint16 uiWho);
	bool				DoGrief(uint16 uiWho, const STaskStep* psStep);
	bool				HoldThem(uint16 uiWho);
	bool				FetchMeal(uint16 uiWho);
	bool				GiveMeal(uint16 uiWho);
	uint16				FindHolder(uint16 uiWho, uint16 uiFor);
	void				PassHolding(void);
	void				StrainCouple(const SSorrow* psSorrow);
	void				PassSorrows(void);
	uint32				FindKeepsake(uint16 uiWho);
	void				Keep(uint32 uiItem, uint16 uiWho);
	bool				IsStillKept(const SKeepsake* psKeepsake);
	void				GoForGood(uint16 uiWho);

	uint8				FindFreed(uint16* puiFreed, uint8 uiMost);
	uint8				ChooseNewcomers(uint16* puiFreed, uint8 uiFreed, uint16* puiDest);
	void				PassNewcomers(void);
	void				PayGang(uint8 uiGang);
	void				PutInGang(uint16 uiWho, uint8 uiGang);
	void				PassGangs(void);
	void				JoinIn(uint16 uiWho, uint16 uiOther);
	void				PassMeetings(void);
	void				AddOwed(uint16 uiBy, uint16 uiOn);
	void				OweFor(uint16 uiDead);
	void				CoolFeuds(void);
	void				PassRevenge(void);
	void				PassFeuds(void);
	void				ComeToLive(uint16* puiCome, uint8 uiCome, uint16 uiDwelling);
	void				BeSomebodyNew(uint16 uiWho, uint16 uiLike);
	void				Arrive(uint16 uiWho);

	bool				Buy(uint16 uiWho);
	bool				Unpack(uint16 uiWho);
	void				AddLitter(uint16 uiWho);
	void				Drop(uint16 uiWho);
	void				PickUpLitter(uint16 uiWho);
	bool				EmptyBin(uint16 uiWho);
	void				Unload(uint16 uiWho);
	void				EatLunch(uint16 uiWho);
	void				WashClothes(uint16 uiWho);
};


extern const char* const	gaaszPersonScales[PSC_Num][2];
extern const char* const	gaszPersonDuties[PDU_Chore + PCH_Num];
extern const char* const	gaszPersonTies[PTI_End];


const char*	GetHurtBy(uint8 uiBy);


#endif // __PERSON_WORLD_H__

