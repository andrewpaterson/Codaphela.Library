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
#ifndef __PERSON_TASKS_H__
#define __PERSON_TASKS_H__
#include "CreatureTasks.h"


//What the arms do, over the legs (ECreaturePose) in a step's pose.
enum EPersonArms
{
	PAR_Down,
	PAR_Forward,		//Both hands, at the waist.
	PAR_ToHead,
	PAR_Reaching,
	PAR_InPockets,
	PAR_Folded,			//Hands together, low in front, and the head bowed.
	PAR_Embracing,		//Round somebody who's as close as they can be.
};


#define PERSON_ARMS_SHIFT	4
#define PERSON_POSE(eLegs, eArms)	((uint8)((eLegs) | ((eArms) << PERSON_ARMS_SHIFT)))


//What people do beside what any animal does.
enum EPersonTask
{
	PTA_EatAtHome = CTA_Own,
	PTA_EatOut,
	PTA_EatFromMachine,
	PTA_GoToBed,
	PTA_Toilet,
	PTA_Shower,
	PTA_Bathe,
	PTA_WashDressed,	//At a basin or a drum.
	PTA_Television,
	PTA_Read,
	PTA_Music,
	PTA_Terminal,
	PTA_PlayOnFloor,
	PTA_SitAbout,
	PTA_Smoke,
	PTA_DressForHome,
	PTA_DressForStreet,
	PTA_DressForPost,
	PTA_Work,			//On their feet: at a machine, behind a counter.
	PTA_Study,
	PTA_Escort,			//A child to school.
	PTA_Fetch,			//And home.
	PTA_Shop,			//For food.
	PTA_Rubbish,
	PTA_Laundry,
	PTA_Tidy,
	PTA_WorkAtDesk,
	PTA_Rounds,			//Of all of a place, as a guard or a cleaner does.
	PTA_NapAtPost,
	PTA_FindWork,		//They queue where it's to be had.
	PTA_Drink,			//At a bar.
	PTA_PlayCards,		//For a stake, which is what the offer costs.
	PTA_PlayMachine,
	PTA_Dance,
	PTA_Sing,
	PTA_BatheOut,		//At a bathhouse.
	PTA_ShowerOut,
	PTA_Haircut,
	PTA_SeeMedic,
	PTA_BuyMedicine,	//By those who can't pay a medic.
	PTA_Pawn,
	PTA_BorrowMoney,	//Of a moneylender.
	PTA_HangAbout,		//As teens do.
	PTA_LieInWard,		//Those who are very ill, for some hours.
	PTA_Pray,
	PTA_TakeBaby,		//To a nursery.
	PTA_FetchBaby,
	PTA_Patrol,			//Of the streets near where they work.
	PTA_PickPocket,		//Of whom it's about, and home as if nothing had happened.
	PTA_Fight,			//With somebody they can't abide.
	PTA_FightBack,
	PTA_TellPolice,		//What they saw, or what was done to them.
	PTA_Arrest,			//By an officer: after them, and to a cell with them.
	PTA_BeHeld,			//They go with the officer, and are there until they're let go.
	PTA_ArrestIdly,		//The same as PTA_Arrest by an officer who won't run for it.
	PTA_RestInBed,		//With something to read or to listen to, by those who've nothing to do and a bed that they can shut.
	PTA_KeepCompany,	//Whoever's come to be with them.
	PTA_Visit,			//Of a friend at home, for longer than CTA_SeekOut is.
	PTA_JoinMeal,		//At home, of what somebody else cooks.
	PTA_PlayWith,		//A child of theirs who's playing.
	PTA_SeeToBed,		//The same, who's just gone to bed.
	PTA_SitOutside,		//On a bench.
	PTA_Stroll,			//Somewhere out of doors and home again, for the sake of it.
	PTA_PlayOutside,	//By children, about a yard.
	PTA_Part,			//Two who fight, by a friend or an officer.
	PTA_EatAtStall,		//In the street, at its counter.
	PTA_EatAtPost,		//What they sell themselves, where they serve.
	PTA_MoveHome,		//With a bag, to live there.
	PTA_AwaitWork,		//They've come too early.
	PTA_MeetUp,			//With a friend, where the two said that they'd wait for each other.
	PTA_Redeem,			//What they pawned.
	PTA_BuyThing,		//That isn't food.
	PTA_Bank,			//With the cash that there's too much of at home, or for some.
	PTA_Deliver,		//What their work sends out, to one place and then another, and back.
	PTA_Collect,		//Rubbish, from one place after another, into what they drive.
	PTA_PatrolFar,		//Of streets farther from where they work, by car.
	PTA_DriveTaxi,		//Whoever wants to go somewhere, there.
	PTA_DriveAmbulance,	//Whoever's too ill to walk, to a ward.
	PTA_AwaitLift,		//By whoever does either, before whatever they're going for.
	PTA_SellCar,		//Their household's, which they take there.
	PTA_BuyCar,			//And take it home.
	PTA_TakeFind,		//What lies there, home with them.
	PTA_HandIn,			//The same, to the police.
	PTA_FetchLost,		//What they lost, from there.
	PTA_ThrowOut,		//What they've no use for.
	PTA_TakeThing,		//A present, or what was lent to them, to whoever owns it.
	PTA_BorrowThing,	//From a friend at home.
	PTA_Mend,			//What's broken, at somebody's home or in a works.
	PTA_AwaitAmbulance,	//Lying down.
	PTA_BeCarried,		//On a stretcher, by whoever came for them.
	PTA_CallAmbulance,	//For somebody they live with.
	PTA_CallAndAwait,	//One for themselves, and then lying down.
	PTA_StandReady,		//By a street medic at work, near a telephone.
	PTA_LieHurt,		//Where they went down.
	PTA_GiveAid,		//To whoever has, until they're fetched.
	PTA_BeHealed,		//In a tank at a hospital.
	PTA_BeDead,
	PTA_StandBy,		//Whoever has died, by an officer, until they're fetched.
	PTA_LeaveTown,		//By train, for good.
	PTA_SeeOff,			//Whoever does, by an officer.
	PTA_ComeToLive,		//From the station, with a bag.
	PTA_Mourn,			//By whoever has just died, for as long as they're there.
	PTA_Hold,			//Somebody who's grieving, in their arms.
	PTA_BeComforted,	//They are.
	PTA_Grieve,			//At home, with nothing else done.
	PTA_BringMeal,		//To whoever's grieving at home, and stay with them for a while.
	PTA_DressToMourn,
	PTA_Farewell,		//To whoever has died, with everybody else who comes.
	PTA_LayFlowers,		//Where somebody died.
	PTA_Remember,		//Them, by the wall where they rest.
	PTA_DriveBus,		//Along its line, from when they take it over from somebody until somebody takes it over from them.
	PTA_Haul,			//Crates, from one of a place's rounds to another.
	PTA_SellTickets,	//To whoever goes by, for as long as their shift is.
	PTA_MindPlatform,	//By their post until whoever knows the way has them up on it, and again after that.
	PTA_TakeTrain,		//Out of the town, that they were only visiting.  They're had up on the platform too.
	PTA_Busk,			//They sing by a station, for what those who go by give them.
	PTA_Mug,			//Whoever it's about, for what's on them.
	PTA_HandOver,		//They stand still for it.
	PTA_ShopTheft,		//Something out of a shop, that they don't pay for.
	PTA_RunAfter,		//Whoever did that, by whoever minds the shop.
	PTA_Burgle,			//A home that nobody's in, or a shop that's shut.
	PTA_LookOut,		//For whoever does that, by its door.
	PTA_SellStolen,		//To a pawn shop that doesn't ask.
	PTA_PrisonSleep,	//What those in prison do, by the hour, and
	PTA_InPrisonCell,
	PTA_PrisonEat,
	PTA_PrisonYard,
	PTA_PrisonVisited,
	PTA_VisitPrison,	//whoever comes to see them.
	PTA_StealCar,		//To drive it about, and leave it somewhere.
	PTA_FetchCar,		//Their own, from where somebody left it.
	PTA_GetDown,		//Where they are, while somebody shoots.
	PTA_Aim,			//What they've drawn, at somebody.
	PTA_Stunned,		//Off their feet, from a rubber bullet.
	PTA_HoldOut,		//Against the police, with a heavy gun.
	PTA_GiveUp,			//With their hands up.
	PTA_KeepBack,		//An officer, from one who holds out.
	PTA_Enforce,		//Whoever comes for one of those.
	PTA_KeepStreets,	//Of their gang, with some of the others.
	PTA_Protection,		//Money from a shop on those, for leaving it alone.
	PTA_Avenge,			//Somebody of their gang, on whoever it's about.
	PTA_AskRound,		//A detective, after a killing.
	PTA_Job,			//Going in somewhere with others, to rob whoever's there.
	PTA_JobOutside,		//Looking out for them,
	PTA_JobDrive,		//or having a car ready.
	PTA_HeldUp,			//Standing still until they've gone.
	PTA_JobWatch,		//One who looks on, days before.
	PTA_GoAlong,		//A child, with one of its parents who has something to do, until they go home.
	PTA_EatSent,		//What they sent for, that somebody has brought them.
	PTA_SitAlong,		//As PTA_GoAlong, with one who sits down there: for a meal or with a friend.
	PTA_EatLunch,		//What they brought to work with them, where they are.
	PTA_PlayChess,		//At a table out of doors, with whoever sits across from them.
	PTA_PlayOn,			//Something in a playground, and then something else there.
	PTA_Garden,			//They see to flowers, planters and hedges near home, for the pleasure of it,
	PTA_KeepPark,		//or for a wage, round their post.
	PTA_CollectWith,	//As PTA_Collect, by a second one who goes along with whoever drives.
	PTA_LiftWeights,	//Sitting on a bench, at home.
	PTA_Picnic,			//At a table out of doors, with what they bring from home, by whoever asks the others along.
	PTA_JoinPicnic,
	PTA_PlayPool,
	PTA_PlayPinball,	//Where there's drink sold, by grown-ups.
	PTA_PlayRoulette,	//For a stake, as PTA_PlayCards,
	PTA_PlayBandit,		//and so's this.
	PTA_SeeAboutLoan,	//At a bank: to ask for one for a home, or to pay off more of theirs than they've to.
	PTA_CarryCash,		//A bank guard's rounds, with what's been paid in to go to the vault.

	PTA_End,
	PTA_Num = PTA_End - CTA_Own,
	PTA_Own = 208,		//The first of those that a layer adds.
};


enum EPersonAct
{
	PAC_Dress = CAC_Own,	//For what the step's state says, an EPersonDress.
	PAC_DressForPost,
	PAC_Pay,				//What the offer costs.
	PAC_ClockOn,			//They're there, and have the day's wage if they weren't there yet that day.
	PAC_Buy,				//As much food as is wanted, in a bag.
	PAC_Unpack,
	PAC_Litter,				//What was eaten leaves something for the bin.
	PAC_Drop,				//All they carry is left where they are, for somebody to tidy.
	PAC_EmptyBin,			//Into a sack.
	PAC_Gather,				//Their washing.
	PAC_Washed,
	PAC_PickUp,				//What was left lying.
	PAC_Smoked,
	PAC_Amused,				//It was fun, and there's no offer to say how much.
	PAC_AskForWork,
	PAC_Serve,				//A meal's put in their hands.
	PAC_ServeDrink,			//The first of CPersonWorld::DoOuting's.
	PAC_Drank,
	PAC_Cards,				//They've won twice their stake, or nothing.
	PAC_Treated,			//They're well again.
	PAC_Medicine,			//They'll be ill for half as long.
	PAC_Borrow,
	PAC_FetchCash,			//What's to go to the bank, from where it's kept at home.
	PAC_Bank,				//They pay in what's on them, or draw some out.
	PAC_Prayed,
	PAC_Mix,				//With somebody who's there for the same, and may be a friend from then on.
	PAC_TakeUp,				//Whoever the task's about, into their arms (TS_HOLDS).
	PAC_SetDown,			//Where they live, or at their post.
	PAC_Hit,				//The first of CPersonCases::Do's.  False if it can't come to a fight.
	PAC_Tell,
	PAC_Ask,				//Who did it.  False if nobody says.
	PAC_Catch,				//False if they've got away.
	PAC_Pack,				//Their part of the food, in a bag.  False if they aren't to move.
	PAC_MoveIn,				//They live there from then on.  False if they can't any more.
	PAC_FetchThing,			//The first of CPersonBelongings::Do's: what they're to pawn.  False if there's nothing.
	PAC_Pawn,
	PAC_Redeem,				//Into their hands.  False if they can't.
	PAC_BuyThing,			//The same.  False if there's nothing there for them.
	PAC_SellCar,			//They're paid for it (CPersonWorld::SellCar).  False if it isn't there.
	PAC_BuyCar,				//It's theirs from now on (CPersonWorld::BuyCar).  False if there's none that they can pay for.
	PAC_TakeCarBack,		//Their own, that was stolen.  False if it isn't there.
	PAC_PutAway,			//Among what their household owns.
	PAC_Load,				//A crate, into their arms.
	PAC_Deliver,			//What's in it is there from now on (CPersonWorld::Deliver).
	PAC_Unload,				//They've no crate any more, nor a bag of cash.
	PAC_Lunch,				//Whoever's hungry eats what they brought with them.
	PAC_PackPicnic,			//In a bag.
	PAC_EatPicnic,			//It's paid for then, as PAC_Lunch is.
	PAC_Collect,			//A sack of what's in the bins there (CPersonWorld::Collect).
	PAC_TakeFare,			//Whoever's waiting for them comes along.  False if they aren't there.
	PAC_PutDown,			//Whoever they've on a stretcher, where that's to be.
	PAC_TakeFind,			//The first of CPersonLosing::Do's: into their hands.  False if somebody else has it.
	PAC_HandIn,				//The police keep it.
	PAC_FetchLost,			//It's in their hands again.  False if it isn't there.
	PAC_FetchOut,			//What they've no use for, from where it's kept.
	PAC_ThrowOut,			//It lies there, and is nobody's.
	PAC_FetchTheirs,		//What they'll take to somebody, from among what's at home.
	PAC_GiveThing,			//It's its owner's home's.
	PAC_BorrowThing,
	PAC_Mend,				//It works again, and is paid for (CPersonBelongings::Mend).  False if it can't be.
	PAC_CallHelp,			//An ambulance, by telephone.
	PAC_Aid,				//They're kept alive from then on.  False if there's nobody there who needs it.
	PAC_Cover,				//Whoever has died, with a sheet.  The same.
	PAC_Healed,				//They're out of the tank, and well.
	PAC_LeaveTown,			//They aren't in the city any more.
	PAC_Mourned,			//The first of CPersonGrief::Do's: they've seen whoever died.
	PAC_Hold,				//Whoever grieves stays there for it.  False if they've gone.
	PAC_FetchMeal,			//Some of what's in their larder, in a bag.  False if they've too little.
	PAC_GiveMeal,			//It's in the larder of whoever it's for.
	PAC_SaidFarewell,
	PAC_LayFlowers,
	PAC_Remembered,
	PAC_HoldUp,				//The first of CPersonCrimes::Do's: whoever it is stands still.  False if they won't.
	PAC_Rob,
	PAC_PickPocket,			//False if there's nothing in it, or they're seen at it.
	PAC_TakeUnpaid,			//From where a shop has it.  False if there's nobody there, or nothing to take.
	PAC_OpenUp,				//A door that isn't theirs.  False if they can't.
	PAC_Ransack,			//They take what they can carry.  False if there's nothing.
	PAC_Stow,				//What they've stolen, at home.
	PAC_TakeCar,			//They've got into one that isn't theirs.  False if they can't.
	PAC_LeaveCar,
	PAC_Protection,			//They're paid, or do something about it (CPersonCrimes::AskProtection).  False if there's nobody there.
	PAC_Avenge,				//Whatever they have is used on them (CPersonFeuds::Avenge).  False if they aren't there.
	PAC_JobCar,				//Somebody else's, for a crew to get away in.  False if they can't.
	PAC_SellStolen,			//False if the shop hasn't room for it.
	PAC_EndVisit,			//To somebody in prison.
	PAC_TakeSent,			//What's been brought to them to eat.
	PAC_EatenSent,			//It has filled them.
	PAC_SatAlong,			//They've sat down with whoever they're out with (CPersonWorld::SatAlong).
	PAC_BeginGame,			//With whoever's there for the same.  False if nobody is.
	PAC_Wrapping,			//What they ate out of is in their hands, if there's a bin near for it.
	PAC_Throw,				//What they have for the bin's in it (CPersonWorld::Throw).
	PAC_TakeCash,			//A bag of it, from a counter.
	PAC_PayLoan,			//Off what's owed for their home.
	PAC_FillMachine,		//With their washing, which lies in it until they take it out.
	PAC_EmptyMachine,
	PAC_PutAwayWashing,
	PAC_Own = CAC_Own + 128,
};


//Places the town knows of.  Where there's none of something it's where they are, unless a task can't go on without it.
enum EPersonAt
{
	PAT_Wardrobe = CAT_Own,
	PAT_Cooker,
	PAT_Seat,
	PAT_Bin,
	PAT_Bins,			//The building's, or the street's.
	PAT_Washer,
	PAT_Post,
	PAT_Shop,
	PAT_Outside,		//By the door of where they live.
	PAT_Litter,
	PAT_TheirPost,		//Of whom the task's about.
	PAT_Larder,
	PAT_Round,			//Anywhere where they work that there's something to see to, another each time.
	PAT_Goods,			//What a shop has on its shelves.
	PAT_Till,			//Where what the offer's of is paid for.
	PAT_Locker,			//There too, for what they take off.
	PAT_Cell,			//At a police station.
	PAT_Beat,			//Somewhere in the streets about where they work, another each time.
	PAT_SeatByThem,		//Of whom the task's about, or where they are if there's none.
	PAT_Stroll,			//Somewhere out of doors that's a walk from home.
	PAT_Yard,			//Somewhere near home that a child can play, another each time.
	PAT_NewHome,		//Where they're to live.
	PAT_Meeting,		//Where they're to meet whom the task's about.
	PAT_Stop,			//The next place that they've something to see to for their work, away from it.  A task can't go on without one.
	PAT_Vehicle,		//By what they drive for their work, or where they are if they've nothing to take to it.
	PAT_FarBeat,		//Somewhere in the streets that nobody else patrols, another each time.
	PAT_Lift,			//Where whoever's to drive them finds them,
	PAT_Fare,			//or is to find them.  A task can't go on without somebody who's called.
	PAT_FareTo,			//Where they've to be driven.
	PAT_Find,			//Where what they've seen lies.  A task can't go on without it,
	PAT_Police,			//nor without a police station: where they'd stand in it.
	PAT_TheirHome,		//Of whomever they want.
	PAT_Broken,			//By what they've to mend.  A task can't go on without it.
	PAT_Phone,			//The nearest telephone, or one of the police if they're nearer.
	PAT_Station,		//Where trains to other cities stop.  A task can't go on without one.
	PAT_Spot,			//Where whoever they grieve for died,
	PAT_Rest,			//and where they rest.  A task can't go on without either.
	PAT_BusStop,		//Where they take over the bus that they drive.  The same.
	PAT_Pitch,			//Where somebody sings for coins.  A task can't go on without one.
	PAT_Crime,			//Where what they mean to do is to be done,
	PAT_ByDoor,			//and outside its door.
	PAT_PrisonSeat,		//At a table where those in prison eat,
	PAT_PrisonYard,		//somewhere in its yard, another each time, and
	PAT_Booth,			//where somebody sits who's come to see one of them, across from
	PAT_BoothInside,	//where that one does.
	PAT_JoyRide,		//Somewhere far off that a stolen car can be left.  A task can't go on without one,
	PAT_OwnCar,			//nor without theirs, that was stolen and has been found.
	PAT_Back,			//Somewhere that whoever they keep back from can't get at them, or where they are if they can't anyway.
	PAT_Corner,			//Where some of their gang stand about.  A task can't go on without one.
	PAT_ByJob,			//By the door of where a crew's to go in,
	PAT_InJob,			//and inside.
	PAT_JobCar,			//By the car that's for them.
	PAT_GetAway,		//Where they've got away.
	PAT_Asked,			//By whoever may have seen it, or where it was.  The same.
	PAT_Table,			//Where they can sit to eat what they have, or where they are if there's nowhere.
	PAT_NextPlant,		//Something else that grows, to see to.
	PAT_Plaything,		//Something else to play on by where they are.
	PAT_NearPost,		//Somewhere to stand near where they wait to be sent for, another each time,
	PAT_SeatNear,		//and somewhere to sit there, or where they are if there's nowhere.
	PAT_Trolley,		//Where a shop has its trolleys.  If it has none, by its goods, or where they are once they've paid.
	PAT_LitterBin,		//The nearest bin that has room, or where they are if there's none near.
	PAT_Slip,			//Where they're going, something to write at first.
	PAT_Counter,		//Where they work, by somebody who serves at one,
	PAT_Vault,			//and where what's taken there is kept.  They're where they are if there's none of these.
	PAT_Dryer,				//Nowhere if there's none.
	PAT_Own = CAT_Own + 64,
};


enum EPersonItem
{
	PIT_None,
	PIT_Food,
	PIT_Bag,			//Of food: its state is how many meals.
	PIT_Rubbish,
	PIT_Sack,
	PIT_Washing,
	PIT_Drink,			//In its glass.
	PIT_Valuable,		//Something that's owned: its state says what, by the town's numbers.
	PIT_Crate,
	PIT_MedicBag,
	PIT_CashBag,		//A bank's.
	PIT_Meal,			//Something that sells them has one left.
	PIT_Stock,			//What it has left of the first of the things that it sells, in its state.  The others follow it, by the town's numbers.
	PIT_Own = 32,		//A town's own, its clothes among them.
};


#define FOOD_RAW			0
#define FOOD_COOKED			1

#define CLOTHES_DIRTY		0x20	//In the state of an item that's worn.


//What someone's dressed for.
enum EPersonDress
{
	PDR_Street,
	PDR_Work,			//With their hands.
	PDR_Office,			//Or school.
	PDR_Police,
	PDR_Medical,
	PDR_Home,
	PDR_Wash,			//A towel.
	PDR_Bare,
	PDR_Bed,
	PDR_Prisoner,
	PDR_Warder,
	PDR_StreetMedic,
	PDR_Mourning,
	PDR_Enforcer,
	PDR_Gang,			//Its colours.

	PDR_Num,
};


//What a person's task is like, over an animal's.
#define TL_OUTDOORS		0x00008	//It takes them out of doors, so that they dress for it.
#define TL_SOCIAL		0x00010	//More fun with friends, and for those who like noise.
#define TL_SACRED		0x00020	//Prayer, and whatever's done for somebody who has died.  Nobody's robbed or hurt at it.
#define TL_DRESS		0x00040	//At the wardrobe, before they do anything else.
#define TL_WORK			0x00080	//What a post can be for.
#define TL_DRIVER		0x00100	//Out for most of the day with what they drive for their work,
#define TL_FARE			0x00200	//and with somebody in it.
#define TL_STATION		0x00400	//At a post in a station.
#define TL_ARREST		0x00800	//By an officer, whichever way they go about it.
#define TL_STAND		0x01000	//By any of those in a stand-off.
#define TL_AMBULANCE	0x02000	//Hurt, until one comes.
#define TL_CRIME		0x04000	//At something that the police would want them for, until they're away from it.
#define TL_JOB			0x08000	//A crime that several do together.
#define TL_CAR			0x10000	//At a car dealer's.
#define TL_FIND			0x20000	//Of something that they've seen lying.


extern const STaskKind gasPersonTasks[PTA_Num];
extern const STaskKind gsPersonSeekOut;			//CTA_SeekOut, as people do it: they sit down with them if there's somewhere to.


bool	IsRoundsTask(uint16 uiTask);
bool	IsWorkTask(uint16 uiTask);
bool	IsDriverTask(uint16 uiTask);
bool	IsFareTask(uint16 uiTask);
bool	IsStationTask(uint16 uiTask);
bool	IsDressTask(uint16 uiTask);
bool	IsTaskIdle(uint16 uiTask);
bool	IsTaskAtRest(uint16 uiTask);
bool	IsAwaitingAmbulanceTask(uint16 uiTask);
bool	IsArrestTask(uint16 uiTask);
bool	IsStandTask(uint16 uiTask);
bool	IsDressOfLaw(uint8 uiDress);
bool	IsDressForOut(uint8 uiDress);
bool	IsTaskOutdoors(uint16 uiTask);
bool	IsTaskUndressed(uint16 uiTask);
bool	IsTaskSocial(uint16 uiTask);
bool	IsTaskForAge(uint16 uiTask, uint8 uiAge);
uint16	GetTaskOffered(uint16 uiTask);
bool	IsCarTask(uint16 uiTask);
bool	IsFindTask(uint16 uiTask);
bool	IsCrimeTask(uint16 uiTask);
bool	IsJobTask(uint16 uiTask);
bool	IsTaskSacred(uint16 uiTask);


#endif // __PERSON_TASKS_H__

