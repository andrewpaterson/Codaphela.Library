# Behaviour

What people and animals do, and why. It's in layers, each of which uses only those before it: support for decisions,
creatures, and people. Whatever is particular to a town, such as its shops, is that town's.

- It includes nothing from the mesh code, has no floating point, and keeps what's worked with often in 8 and 16 bits,
  so it's compiled for the W65C816 as well.
- Its working classes are objects, saved as any objects are. What there are many of, such as items and offers, are plain
  structs of a fixed size in arrays that those objects own.
- A place ([`SPlace`]) is four bytes that only the world understands. The code here asks whether two are the same and
  how far one is from another.
- Time is a count of minutes in 16 bits. It begins again after 45 days, so a minute is past if it's in the half of them
  before now ([`IsMinutePast`]). Days are counted and asked about in the same way ([`IsDayPast`],
  [`CBehaviourWorld::GetDaysSince`]).

## Needs

A need is a level of 8 bits that says how well it's met: 255 when nothing's wanted, down to 0. So hunger growing is its
level falling. What a need is like is a row of a table ([`SNeedKind`]):

| Field | Is |
|---|---|
| Fall | how much its level falls in an hour, or 0 for one that's set from outside |
| Steep | how its urgency grows as its level falls: evenly, as the square of what's missing, or as the cube |
| Weight | its urgency at level 0 |

[`GetNeedFall`] gives how much falls in some minutes. The minute of the hour it starts from is one of the things it's
given, so falling minute by minute comes to the same as falling all at once, with no fraction kept for anyone.

[`GetNeedUrgency`] is how much it counts for in choosing. Squared, a low need counts for far more than a middling one:
half met, it has a quarter of its weight.

A scale is one way, the other, or neither, in 2 bits ([`EScaleSide`]). It changes an amount, such as how fast a need
falls ([`ScaleAmount`]).

## Items

Every item is a thing of its own, kept in 8 bytes ([`SItem`]): its kind, its state, where it is, and whose it is
([`CItemStore::GetOwner`]), which stays the same whoever has it. It's in one place at a time: lying at a place, in something that holds items, or carried by someone. [`CItemStore`] has them all.

- What holds items has room for so many ([`SItemHolder`]), and nobody carries more than a number that's the store's.
  What doesn't fit stays where it was, and [`CItemStore::PutIn`] and [`CItemStore::PickUp`] say so.
- The kind and the state are numbers that mean something to the layers above. Kind 0 is an item there isn't.
- The items in one place are a linked list in the order of their numbers ([`CNumberLists`]). The lists aren't saved:
  they're made from the items when a store is loaded, and come out the same.
- An item that's used up leaves its number to the next one made, which has the lowest that's free
  ([`CNumberLists::FindFree`]). Offers are numbered and listed in the same way.

## Offers

An offer is something that can be done somewhere ([`SOffer`]): which need it answers and by how much, where it is, what's
done to have it, and who it's for. Things and places make offers, so a new kind of place needs no change to those who
use it. [`COfferTable`] has them all, in a list for each area, which is a home, a street or whatever the world says one
is.

An offer that's taken is held ([`COfferTable::Take`]) for whoever chose it from then, before they've got to it, and
nobody else has it until they've done or given up ([`COfferTable::Leave`]). A hold runs out if they don't come in good
time. Nothing has to look for those: an offer is seen to when it's next asked about.

What serves many has a queue, of so many at most. Whoever's next has it as soon as it's free, for 5 minutes
([`OFFER_GRACE`]). If they don't step up it's the turn of the one after them. Nobody is in two queues. A task for which people come a long
way says on its first step that nothing's kept for them meanwhile ([`TS_ARRIVES`]): they only queue once they're there, so
whoever serves isn't held for somebody who's still walking.

What a holder has in it turns an offer on and off ([`COfferTable::IsOn`]): a fridge with a meal in it offers a meal, and
an empty one doesn't.

## Wants and reasons

What someone would do is a want ([`SWant`]): a task, the offer it's done at, how strong it is, and why. Strengths are on
one scale whatever they come from, so that a need can be told against a duty.

A want breaks in on another only if it's stronger by [`WANT_STRONGER`], so nobody goes back and forth between two
([`SWant::BreaksIn`]). A reaction breaks in on anything that isn't one.

The reason is four bytes ([`SReason`]): the level that wants it, what of that level it is, and whom it has to do with.
The levels are reactions, acts, tasks, needs, duties and ties ([`EBehaviourLevel`]). It's kept for as long as the task
is under way, so that it can be shown.

## The world

[`CBehaviourWorld`] is what those who decide share and what they ask about where they are. It has the clock, the items,
the offers, where everyone is, and the one source of chance, so the same world always goes the same way. How far chance
has got is saved with it ([`CRandom::Write`]): saving changes nothing in the world that's saved, and one that's read has
the same chance from then on.

What a world points to is read after the world itself. A world of people that has been read is therefore told to go on
([`CPersonWorld::GoOn`]), which works out what isn't saved from its households and its items.

Whoever's deciding has a chance of their own ([`CBehaviourWorld::Random`] gives it by itself), which comes from who they
are, the day and the minute. So it makes no difference who else decides, or in what order, and deciding twice says the
same.

By itself it's an empty plain where it takes no time to get about. Each layer's world is a class of the one before's,
and the last is a town. It answers:

| Question | Is |
|---|---|
| [`CBehaviourWorld::GetDistance`] | how many minutes away a place is, or as good as |
| [`CBehaviourWorld::GetLiking`] | how much more or less someone likes an offer than their need for it says |
| [`CBehaviourWorld::MayTake`] | whether an offer is for the likes of them |
| [`CBehaviourWorld::GetTask`] | a task's steps, by its number |
| [`CBehaviourWorld::FindAt`] | where a step is done, if it's one of the layer's own places, such as the nearest free seat |
| [`CBehaviourWorld::DoAct`] | what an act of the layer's own does, such as paying |
| [`CBehaviourWorld::IsEnough`] | whether someone gets up now, from what goes on until they've had enough |

and is told that a need has been met ([`CBehaviourWorld::Meet`]).

## Choosing

[`CChooser`] is given someone's needs ([`CChooser::Begin`]), looks at the offers of each area they might go to
([`CChooser::LookIn`]), and chooses ([`CChooser::Choose`]). An offer's score ([`CChooser::GetScore`]) is:

- the need's urgency times what it's met by, which is no more than what's missing;
- less a little for how far off it is, and more the more urgent the need;
- more or less for liking;
- a little more if it's what they're doing already.

One that's shut, held, full or not for them isn't scored, and each who's before them in a queue is as good as 5 minutes
of distance.

One of the best three is taken at random, so that nobody is mechanical, but none that scores less than three quarters of
the best. Without that limit someone starving with one stall near by would walk past it two times in three.

## Tasks

A task is a table of steps ([`STaskStep`]), so a new one needs no code. A step has an act, where it's done, how they
stand, sit or lie, the kind of item, and its minutes. The acts here ([`ETaskAct`]) are getting somewhere, waiting in a
queue, finding a place, and all that can happen to an item. A layer adds others from [`TA_OwnAct`], and places from
[`AT_Own`].

Each step says which one to go on from if the task is broken off at it, to tidy up. Those steps come after the task's
last. This is a meal at home:

<!-- cpp
#include "ProceduralLib/BehaviourTask.h"
-->
```cpp
static const STaskStep gasEatAtHome[] =
{
	//Act			At			Pose	Item	State	Tidy		Flags					Minutes
	{ TA_Go,		AT_Offer,	0,		0,		0,		TIDY_NONE,	0,						0 },	//To the fridge.
	{ TA_Take,		AT_Offer,	0,		1,		0,		TIDY_NONE,	TS_FREES,				0 },	//A meal, and the fridge is free.
	{ TA_Go,		AT_Own,		0,		0,		0,		5,			0,						0 },	//To the table.
	{ TA_Do,		AT_Here,	0,		0,		0,		5,			TS_MEETS | TS_LONG,		20 },	//Eating.
	{ TA_Use,		AT_Here,	0,		1,		0,		5,			TS_LAST,				0 },	//It's eaten.
	{ TA_PutDown,	AT_Here,	0,		0,		0,		TIDY_NONE,	TS_LAST,				0 },	//Broken off: the meal's left where they are.
};
```

[`IsTaskSound`] says whether every run of a task's steps comes to an end, for a test of a layer's tables.

A task's row ([`STaskKind`]) also says whom it's for, a bit for each age, and what it's like, in bits that a layer names for
itself. The people's are [`TL_OUTDOORS`], [`TL_CRIME`] and so on, and each has a function that asks it, such as
[`IsTaskOutdoors`].

## Doing

[`CStepQueue`] is a part of its world. It has what each of them is doing ([`SDoing`]) and takes it a step at a time. Someone who's free is given a
want ([`CStepQueue::Begin`]), and from then has a turn at least once a minute ([`CStepQueue::TakeTurn`]) until they've
done.

- What a step does is done at its end. A meal's in their hands after the minute it takes to get it out.
- A need is met bit by bit over the minutes of the step that meets it, so half a night's sleep does half the good.
- A step ends at a tick of a minute. One of up to 35 minutes is brief: it's 20 ticks to a minute of it, so it takes as long to
  watch however long the world's own minutes are, and so does queueing. Anything longer goes by the clock ([`GetStepTicks`]).
- Whoever isn't seen has only a turn a minute, so their next step begins at the tick the one before was over.
- A step that can't be done, because the last meal's gone or there's no seat, breaks the task off.
- A stronger want breaks in ([`CStepQueue::BreakIn`]). They stop at once if they're on their way, waiting, or at
  something long. Otherwise they finish the act they're in first. Then they tidy up, and are free to choose again.
- What they do because of what somebody else does, such as running or fighting back, begins at once
  ([`CCreatureWorld::React`]) if it can break in.
- Whoever goes after somebody who's on the move is there as soon as they're near enough ([`CStepQueue::ArriveBy`]).
- The offer is theirs until the task's over, or until a step that lets it go ([`TS_FREES`]). A seat found on the way is
  held as well.

Out of view, getting somewhere takes the minutes the world says, and every step that takes none is done in the same
turn, so a task is a few turns' work. Someone who's seen ([`CStepQueue::SetSeen`]) is on the way until whoever draws
them says they're there ([`CStepQueue::Arrive`]), and is at least a minute over each act. Both go through the same
steps, so whoever comes into view is where they should be, with what they should be carrying.

## Timetables

A timetable is a table of hours in a day ([`STimetableEntry`]): when, on which days of the week, how strong a want it
is, what chance it has of happening, and how many minutes early or late it may be. [`FindInTimetable`] gives the
strongest that's on. One that's over midnight belongs to the day it begins on.

Whether something happens on a day, and how late, come from whose timetable it is and the day, and not from a throw. So
it's asked every minute and says the same, and someone who's broken in on at work goes back to it.

## The stepper

[`CBehaviourStepper`] gives everyone their turns. A minute of the world's is 30 ticks ([`TICKS_IN_MINUTE`]), of which
20 are a second to whoever's watching, so a day takes 36 minutes. Each has one turn a minute
([`CBehaviourWorld::TakeTurn`]), and they're spread evenly over the ticks, so that no tick has more work than another.
Those who are seen have one every tick too ([`CBehaviourWorld::TakeSeenTurn`]). Who's seen isn't saved.

Those of a tick take theirs together ([`CBehaviourWorld::TakeTurns`]), which is one after another unless a layer above
does something else.

## Creatures

The second layer is what any animal does. [`CCreatureWorld`] is a world whose creatures have needs, ties and a home, and
see to them. Each is 22 bytes ([`SCreature`]).

There are seven needs ([`ECreatureNeed`]): hunger, tiredness, the toilet, dirt, company, fun and safety. Six fall with
time, at a pace that changes with age and with what someone's like ([`GetCreatureFall`]). Asleep, they fall more slowly. The
toilet is needed half as fast by whoever's holding on, which the world decides ([`CCreatureWorld::IsHoldingOn`]), and
nobody leaves a farewell for it.
Nobody does anything about one that's less urgent than [`NEED_BOTHER`].

Tiredness counts for more in someone's night and for much less in their day ([`GetTirednessUrgency`]), so they sleep at
night and only nap if they're worn out. A night's hours are by age, and an owl's are later ([`IsCreaturesNight`]). Whoever's
grown, a teenager or old needs six hours' sleep a day in an ordinary bed, and a child a little over eight.

Safety doesn't fall. It's how safe the place they're in is ([`CCreatureWorld::GetPlaceSafety`]), less if one they avoid
is near. When it's low they get away from whoever they avoid, whatever they were doing. With
nobody like that near they go home, unless what they're at matters about as much.

What someone's like is four scales ([`ECreatureScale`]), and most people are neither way on most of them:

| Scale | Changes |
|---|---|
| sociable or solitary | how fast they're lonely |
| bold or timid | how much safety weighs |
| lively or quiet | how fast they're bored |
| calm or hot-tempered | whether time together ends in a quarrel |

A tie is what one feels for another, from -100 to 100, who may not feel the same ([`SCreatureTie`]). Everyone has eight
at most ([`CTieTable`]). Family and a partner are kept, and the weakest of the others makes room for a new one. Time together adds to a
feeling and a quarrel takes from it. Someone who's liked is sought out for company, and one who's disliked enough is
kept away from.

A baby does nothing for itself. The grown people of its family who are at home see to it, one at a time.

Each minute ([`CCreatureWorld::TakeTurn`]) someone's needs fall, they go on with what they're doing, and if they're free
they do whatever they want most ([`CCreatureWorld::FindWant`]). Someone who's busy looks for something better every 4
minutes. A layer above adds what else they might want by its own `FindWant`, and says what's around them by
[`CCreatureWorld::LookAround`]. If there's something in the way that they won't face, its `PutOff` gives them something
else to do for now: the city's has them wait until a way they gave up on is clear.

Those who take their turns together do it in three parts ([`CCreatureWorld::TakeTurns`]):

1. The minute goes by for each, in order.
2. Each who's to decide does, from the world as it is by then. [`CCreatureWorld::FindWants`] may share this out among
   threads, each a decider of its own ([`CBehaviourWorld::GetDecider`]). So **whatever `FindWant` asks may only read**.
   What it would find to be over is put away beforehand by `SettleBefore`.
3. Each does it, in order. If what they want has just been taken they wait for their next turn. They decide again there
   and then if somebody before them has begun something it might depend on: one they live with, so that two don't see to
   the same chore, or one who has to do with whoever they were going to.

The same world goes the same way however many threads there are.

## People

The third layer is what only people do. [`CPersonWorld`] is a world whose creatures are people as well: each has 20
bytes more ([`SPerson`]), with four more scales, their habits, a household, a post, and the holders of what they own to
wear and of what they've on.

What goes on between people is in classes of its own, one for each subject: their work ([`CPersonWork`]), whom they're a
couple with ([`CPersonCouples`]), crimes ([`CPersonCrimes`]) and so on. Each is a [`CPersonTopic`] with its own lists, and the
world has one of each, by [`EPersonTopic`]. The world makes them, saves them and frees them with itself, in that order.
Code asks the topic, not the world: `GetWork()->IsJob(uiWho)`.

- A town that has more to say about a subject derives its own class from the topic's, and makes it in
  [`CPersonWorld::NewTopics`]. A topic that the town hasn't made is the library's own.
- When somebody dies or goes for good, [`CPersonWorld::Forget`] tells every topic, and each undoes what it has of them
  ([`CPersonTopic::Forget`]).
- When somebody new comes with the same number, [`CPersonWorld::BeNew`] does the same for what was still left, such as the
  wounds that the first one died of ([`CPersonTopic::BeNew`]).

A household ([`SHousehold`]) shares a home, its rent and its money. It has the first of its people, and
[`CHouseholds::GetNext`] has whoever's next of them, so their numbers needn't follow each other. [`CHouseholds`]
keeps them all and every home there is ([`SDwelling`]). By itself the library has only their side of what's paid. The other
side is the town's: [`CPersonWorld::MoneyMoved`] says whose household it was, how much, and who with ([`EMoneyWith`]):
where they are, whoever they work for, their landlord, a lender, the city, shops in general, whoever repairs things, or
another person, for whom nothing's left to do. Rent's due each week
([`CHouseholds::PayRent`]). Those with more than [`PLENTY_RENTS`] weeks' rent and [`PLENTY_MONEY`] over live better than they
have to: they spend a part of the rest each week ([`CPersonHomes::LiveWell`]) and mind less what something costs. Those who are saving
for a car don't, nor do the thrifty while there's a better home than theirs to be had ([`CPersonHomes::IsSavingFor`]).

A home with a price ([`SDwelling::iPrice`]) belongs to those who live there, and its rent is only what it takes to keep it
up. Whoever moves up to one needs [`HOME_DEPOSIT`] of 100 of the price, and a bank lends them the rest if the town says that
there's one that would ([`CPersonWorld::IsLoanToBeHad`]). They pay that back with interest over [`HOME_LOAN_WEEKS`] weeks
([`CHouseholds::PayLoan`]), and after [`LOAN_WEEKS_MISSED`] weeks that they couldn't they have to go. A home's sold when
they move or when the last of them goes ([`CPersonHomes::Sell`]): the bank has what's owed first, and the rest is theirs.
Who buys and sells is the town's to say ([`CPersonWorld::HomeTraded`]). Couples and those who live alone only look for a home
that's let.

How somebody comes to have a thing isn't written down. [`CPersonBelongings::GetHeldHow`] works it out from where the item is and
whose number it has:

- it's theirs, or their home's;
- it's at a pawn shop, and still its owner's;
- it's in somebody else's home or hands, who found it and kept it, or who was lent it;
- it lies somewhere and has an owner, so it's lost, or has none, so it's for whoever takes it;
- it's been handed in to the police, who keep it for its owner.

Now and then somebody who's out loses something small of theirs ([`CPersonLosing::PassLosing`]). Whoever comes by sees it
([`CPersonLosing::PassLost`], which asks the town with [`CPersonLosing::FindPasser`]) and either takes it home or hands it in,
by how honest they are ([`CPersonLosing::WouldHandIn`]). Its owner fetches it from the police. A home that has two of
something throws one out, which others who haven't one take. What nobody takes is swept up after some days.

Everybody has a birthday, a year of [`DAYS_IN_YEAR`] days after the last one, and is a year older on it
([`CCreatureWorld::GetYears`], [`CCreatureWorld::GetDaysToBirthday`]). In the days before it their partner and
close friends may buy them something that they'd like and haven't got ([`CPersonLending::FindGiftFor`]). It's the other's from
then on, and [`SLentThing`] says who has it for them. On the day they take it there with [`PTA_TakeThing`], or it's simply
given if they live together. Now and then somebody borrows a thing they can't pay for from a friend who's in
([`PTA_BorrowThing`]), for [`BORROW_FOR`] days. The same task takes it back. The honest do that on the day and the others
sooner or later ([`CPersonLending::WouldGiveBack`]), but the crooked don't. After [`GIVES_BACK_LATE`] days more nobody expects it
back, the two are on bad terms, and it's simply somebody else's thing. All that is in PersonLending.cpp.

What people own can break if the town says that it does ([`CPersonBelongings::IsBroken`]), and isn't pawned or lent then. Whoever
the town sends to mend it goes there with [`PTA_Mend`], to the town's [`PAT_Broken`], and [`CPersonBelongings::Mend`] has it paid
for and working again. SiberCity's part of it is in CityBreaking.cpp.

The homes are a ladder of rungs: those who owe [`RENT_WEEKS_OWED`] weeks move to an empty
home on a rung below, and those who've saved [`RENT_WEEKS_SAVED`] weeks of the next rung's rent move up. The bottom rung
is free, so everyone always has a home. Whoever moves takes the smallest empty home that's big enough
([`CHouseholds::FindDwelling`]), so the bigger ones are left for those who need them. Those who are short borrow a
week's rent from a friend first. It's a tie from then on, and the friend likes them a little less each week that it
isn't given back.

A household that rents looks for a home nearer to work every three weeks if any of them goes more than [`FAR_FROM_WORK`] minutes
to work or to school ([`CPersonHomes::MoveNearer`]). It has to make the longest way of any of them half as long, and be on
the same rung or one beside it. They need two weeks of its rent in hand, and the rent can't be more than [`RENT_OF_WAGES`] of 100
of what they earn. A town that has streets measures the way along them ([`CPersonWorld::MeasureHomes`]). Moving for a post
that somebody hasn't got yet is the town's to see to. SiberCity's part of it is in CityMovingToWork.cpp. Nobody moves to a home that's
promised to somebody else ([`CPersonCouples::IsPromised`]).

That money is one sum. Some of it is cash, at home and in each one's pocket ([`CHouseholds::GetPocket`]), and the rest is in
the bank ([`CHouseholds::GetInBank`]), so whatever changes the sum only has to see that the cash still fits in it
([`CHouseholds::FitCash`]). A wage is cash ([`CHouseholds::EarnCash`]). Somebody pays with what's on them, then with what's at
home if they're there, and then by cheque ([`CHouseholds::Pay`]), and evens out what they carry when they're at home
([`CHouseholds::PutBy`]). A thief gets no more than what's on somebody ([`CHouseholds::Rob`]).

With more than [`HOME_CASH_MOST`] at home, or almost nothing there and enough in the bank, it's time for the bank
([`CHouseholds::IsTimeToBank`]). One of the household who's grown and has nothing pressing goes
([`CPersonWorld::FindBank`]). They take what's to be paid in along ([`CHouseholds::TakeCash`]), and it's in their pocket
until they're served ([`CHouseholds::Bank`]).

A household with a car pays something for it each week, or as much of that as it has ([`CPersonWorld::GetCarCost`]). The first
of them sells it when the town says that they should ([`CPersonWorld::IsCarToSell`]) and buys one when they can
([`CPersonWorld::IsTimeToBuyCar`]), on a day when they're due nowhere for hours and aren't worn out
([`CPersonWorld::FindCar`]). `PTA_SellCar` and `PTA_BuyCar` are both done at an offer of `PTA_BuyCar`. The town says what's
paid and whose the car is then ([`CPersonWorld::SellCar`], [`CPersonWorld::BuyCar`]). By itself the library has no cars.

A post ([`SPost`]) is a place at work or at school, with its hours, its wage and how to dress for it. In its hours it's
a strong want, not a lock ([`EPersonDuty`]): a need that's low enough breaks in, and they go back afterwards. How strong
it is differs with how driven they are, and from day to day. They set off in time to be there, and nobody goes when
they're ill. What they allow for the way there is how far it is ([`CPersonWork::GetWayToPost`]), and a world with
stairs, crossings and crowds in it makes that more. Getting dressed first is counted too, from wherever they are at home to
their wardrobe, and a town may have more for them to do before they go ([`CPersonWork::GetToBeReady`]). It can't be much more than the way takes, as whoever comes over
[`EARLY_MOST`] minutes early isn't let in yet, and waits there (`PTA_AwaitWork`). They get up in time for the way there
([`CPersonWork::IsTimeToRise`]), and go to bed early the night before if that's early ([`CPersonWorld::IsNight`]). Before work and in the middle of it they only go to what there's time for, there and
back, unless they can't wait, and nobody goes to bed ([`CPersonWork::HasTimeFor`]). Somebody takes a young child to school
and fetches them, and goes home with them. A town may also send a child along with a parent who has something else to do
([`PTA_GoAlong`]). With one who sits down there, for a meal or with
a friend, it sits by them and is served too ([`PTA_SitAlong`]).

A baby can have a post as well: a cot at a nursery, for when nobody's at home. Its hours are the cot's, it pays
nothing, and somebody of the household carries it there and fetches it. While it's carried it goes where they go
([`CPersonWorld::GetHeld`]). The steps in which it's in their arms say so ([`TS_HOLDS`]), and if the task's broken off
they take it home first.

What's done at a post is its task: standing at a machine or a counter, sitting at a desk, or going round the whole
place, with now and then something to see to elsewhere. About the middle of their hours those who are hungry go to eat.
With nothing near enough they eat what they brought with them where they work ([`PTA_EatLunch`]), if they could pay for it. It
costs what a meal at home does, unless the world has another price for whoever has no kitchen ([`CPersonWork::GetLunchPrice`]).
They don't go anywhere that they couldn't be back from soon enough, by the way they know it to be and not as the crow flies,
unless they've no choice ([`CPersonWork::HasTimeFor`]). However hungry they are, they don't go so far for a meal that they'd
lose their work by it.
A meal that's bought is handed over a counter ([`PAC_Serve`]), and taken to a seat if one's free. At a stall in the street
(`PTA_EatAtStall`) they eat it at the counter, and keep their place there until they're done. Whoever serves there eats where
they stand (`PTA_EatAtPost`).
One who works at night has their nights by day ([`SCreature::iHours`]). They're paid for a day when they come in.
What somebody else has brought them is eaten where they find a seat ([`PTA_EatSent`]). A town that has such a thing sees to
who sends for it, and hears when it's eaten ([`CPersonWorld::EatSent`]).

Coming more than 45 minutes late, being away too long and leaving early each count against someone ([`SPost::uiMarks`]), being ill doesn't, and
a mark's forgotten every three days. After [`POST_MARKS_MOST`] the post isn't theirs ([`CPersonWork::Lose`]), unless the town says that they keep it, as
whoever's place it is does ([`CPersonWork::Keeps`]). It goes to one of
the rank below in the same workplace, the driven first, and theirs is filled in the same way. One with no work queues
where it's to be had ([`CPersonWork::FindOffice`]) and is given the nearest empty post of the lowest rank that they
can get to ([`CPersonWork::Find`]). Whoever would leave a baby with nobody, as the others all work and it has no
place in a nursery, doesn't ask ([`CPersonWork::IsNeededAtHome`]). Where there's nowhere near to ask, they hear of one after some days
([`CPersonWork::IsOfficeNear`]). Whoever has a long way to work changes to an empty post that's no more than half as far
and pays about as well ([`CPersonWork::LookNearer`]). Nobody loses one for being too far off while they're about to move.

A household that has next to nothing is given food money by the town each week, after its rent: enough to cook at home with, for
each of them who has neither work nor a pension, children too ([`CPersonHomes::GetFoodMoney`]).

A chore ([`EPersonChore`]) comes from what a home has run out of or has too much of: little in the larder is shopping, a
full bin is a walk to the bins, clothes that are dirty are washing, and what somebody dropped is tidied up. One person
at a time has a chore in hand.

What people go out for is an offer that the town finds for them ([`CPersonWorld::FindOffer`]). Some of it is a habit:
a drink once a day for those who drink, cards every other day for those who gamble, a prayer at a shrine every third
for those who pray, a haircut now and then ([`CPersonWorld::FindHabit`]). Nobody walks far for one of those. Whoever's
ill sees a medic, or buys medicine if that's all they can pay for, and whoever's very ill ([`WARD_UNWELL`]) lies in a
hospital's bed until they're well ([`CPersonWorld::FindCare`]). What's done in company ([`IsTaskSocial`]) is better where a friend's at it, and those who
are at it side by side get to know each other ([`CPersonWorld::Mix`]). Each task is for some ages only
([`IsTaskForAge`]).

A household with nothing left pawns something that it owns ([`CPersonWorld::FindMoney`]), up to [`PLEDGES_MOST`] things at
a time (see "What people own"). With nothing more to pawn they borrow from a
moneylender, who takes half of what they have each week and adds a tenth to the rest ([`CPersonHomes::PayDebt`]).

Before they do something they dress for it ([`EPersonDress`]), if they aren't, for the same reason and just as strongly.
What there is to wear is the town's to say ([`CPersonWorld::DressFor`]).

Somebody with nothing to do sits about, or lies in bed with a book (`PTA_RestInBed`) if the town says that their bed's the
place for it ([`CPersonWorld::FindBedToRest`]): one that can be shut, where it's all the room that they have to themselves.

Everybody but a baby has a hobby or two ([`CPersonHobbies`]): chess, cards, gardening, the machines of a games hall, reading,
jogging or music. They're chosen once, by age and by what somebody's like ([`CPersonHobbies::Choose`]); whoever gambles has
cards. A hobby makes them likelier to pick what it's done at ([`CPersonHobbies::GetLiking`]), and those who like the machines
go to a games hall for an hour of every other day. Chess, gardening and jogging are done out of doors, so when is the
town's to say.

Some tasks are only begun by a town, which says when ([`EPersonTask`]):

- `PTA_KeepCompany`: they stay where they are for somebody who's come to be with them.
- `PTA_Visit`: they're with a friend at home, for about three times as long as when they only seek company.
- `PTA_JoinMeal`: they eat at home while somebody else cooks.
- `PTA_PlayWith` and `PTA_SeeToBed`: they play with a child who's playing, or see one to bed.
- `PTA_SitOutside`: they sit on a bench for a quarter of an hour or so.
- `PTA_Stroll`: they walk to somewhere that the town picks (`PAT_Stroll`), look about there and go home.
- `PTA_MeetUp`: they go to where they said they'd meet somebody (`PAT_Meeting`), and wait there until the town says that it's
  enough. What the two do then is the town's to begin.
- `PTA_PlayOutside`: a child runs about between places near home that the town picks (`PAT_Yard`).
- `PTA_PlayChess`: they sit at a table and wait for up to 25 minutes for whoever's to sit across from them, which the town
  says ([`CPersonWorld::FindCompanion`]). They wait on while somebody's on their way, give up if nobody
  comes (`PAC_BeginGame`), and it's over when either gets up.
- `PTA_PlayOn`: a child or a teen plays on something in a playground, then on something else there that the town finds
  (`PAT_Plaything`), and once more.
- `PTA_Garden`: they see to something that grows near home, and then to two more that the town finds (`PAT_NextPlant`).
  `PTA_KeepPark` is the same as work, round a post, for a post whose `uiTask` it is.

- `PTA_Deliver`: the work of a post whose `uiTask` it is. They load a crate (`PIT_Crate`), take it to one stop and then to
  another, and go back to their post. The town picks the stops (`PAT_Stop`), and says what bringing something there does
  ([`CPersonWorld::Deliver`]). With no stop they stay at their post. Nobody loses the post while they're out on it. They eat a
  packed lunch at a stop if they're hungry (`PAC_Lunch`), and nobody with a baby takes such a post
  ([`CPersonWork::MayTake`]).
- `PTA_CollectWith`: the work of a second one on a rubbish truck. They wait until whoever drives it goes, which the town says
  ([`CPersonWorld::IsEnough`]), go along to where the town says (`PAT_Stop`), empty bins there and wait by the truck again.
- `PTA_Collect`: the same with rubbish. At each of three stops they take a sack out of the bins ([`CPersonWorld::Collect`])
  to what they drive (`PAT_Vehicle`).
- `PTA_PatrolFar`: an officer's `PTA_Patrol` by car, of three places farther off that the town picks (`PAT_FarBeat`).
- `PTA_DriveTaxi` and `PTA_DriveAmbulance`: they wait at their post until the town has somebody for them to drive, go to where
  the two are to meet (`PAT_Fare`), wait there for whoever it is ([`CPersonWorld::TakeFare`]) and drive them (`PAT_FareTo`).
- `PTA_AwaitLift`: the other's part. They go to the same place (`PAT_Lift`) and wait. The town has them go on with what they
  wanted once whoever drives them has set out.
- `PTA_CallAmbulance` and `PTA_CallAndAwait`: somebody's too ill to walk. Whoever they live with runs to a telephone
  (`PAT_Phone`) and rings for help, or they ring themselves and lie down again. `PAC_CallHelp` calls
  [`CPersonHurt::CallHelp`], and the town sends whoever's to come. `IsAwaitingAmbulanceTask` says whether somebody's waiting
  for that.

A person who seeks company, or visits, sits down by the other if the town finds them a seat there (`PAT_SeatByThem`).

A town adds the rest: where things are ([`EPersonAt`], by `FindAt`), what an offer costs ([`CPersonWorld::GetPrice`]),
which places look after whoever's in them without its being shown ([`CPersonWorld::IsServed`]), and what's done when a
household moves ([`CPersonWorld::Settle`]).

### What people own

`PersonBelongings.cpp` is what a household has that's worth something: a radio, a watch, whatever a world says there is.
Each is an item, a `PIT_Valuable`, whose state says which of the world's things it is. [`CPersonBelongings::GetTerms`] says
what one's worth and how big it is ([`EThingSize`]). There can be [`VALUABLES_MOST`] kinds, and a household has one of each
at most, or one for each of its people if it's a thing of their own, so [`CPersonBelongings::Get`] is a number with a bit for each.

A household has two holders for as long as its number's in use: what's at home (`SHousehold::uiThings`), and what's at a
pawnshop and still theirs (`SHousehold::uiPledged`).

A thing is one person's (`SThingTerms::bOwn`: a watch, a camera) or the whole home's (a television). One person's is
bought by them for themself, is pawned by nobody else, and goes where they go. What's the whole home's is shared out
when somebody leaves ([`CPersonBelongings::Share`]).

* **Pawning.** Somebody fetches the thing worth least that brings in enough, carries it there, and gets half of what it's
  worth. Nobody pawns what takes two to carry.
* **Getting it back.** It costs five eighths of its worth, and they go when they've five times that
  ([`CPersonBelongings::GetPledgeCost`]).
* **Not getting it back.** After [`PLEDGE_DAYS`] days it's the shop's to sell.
* **Buying.** Every [`BUY_DAYS`] days or more, those who owe nobody anything look for something that they'd like and
  haven't got. They keep four weeks' rent back, and spend no more than half of the rest. They take the best on the shelf
  and carry it home.
* **Moving and parting.** Everything goes with a household that moves. Whoever leaves one takes their part.

A world overrides these for this, and nobody owns anything in one that doesn't:

* [`CPersonBelongings::GetTerms`]: what each thing is worth, and its size.
* [`CPersonBelongings::IsFor`]: whether somebody would like one, for themself or for their home.
* [`CPersonBelongings::FindShelf`]: the holder of what's sold at a place.
* [`CPersonBelongings::Changed`]: something's come or gone at a household's home, which may be seen there.
* [`CPersonBelongings::HomeLeft`]: nobody lives in a home any more, and nothing of theirs is left there to be seen.
* [`CPersonEstate::HouseholdEmptied`]: the last of a household has gone to live in another, with whatever else was theirs, such as a car.

### Couples

`PersonCouples.cpp` is how two people come to live together, and stop. An [`SCouple`] is two who are together, whether
they live in one home yet or not ([`ECoupleState`]). The tie between them is a `CTI_Partner` one from the day that one of
them asks, so everything that looks for a partner finds one ([`CPersonCouples::GetPartner`]).

* **Asking.** When two have just spent time together (`SpendTime`), [`CPersonCouples::MayBe`] says whether they could be a couple:
  grown, single, within ten years of each other, not family, and both of them liking the other. The bolder one asks, and
  a yes is likelier the more they're liked and the nearer their homes are. A no costs a little of what each thinks of the
  other.
* **Living together.** After a week or more they look for somewhere (`LiveTogether`): one of their homes if it has the
  beds, or else an empty one that they can pay for between them. If there's neither they look again a week later.
* **Wearing off.** Each week takes a little off what they think of each other, and now and then a week's a bad one. That's
  oftener for the hot-tempered, for those who owe rent and for those who hardly meet. Being together makes up for it.
* **Parting.** When either has thought little of the other for a week, it ends (`Part`). Whoever the children are closest
  to stays, or else whoever's home it was. They're a `PTI_Parted` tie to each other from then on, which keeps them apart
  for some weeks.

Whoever moves has an [`SMove`], and walks there with a bag in their own time ([`PTA_MoveHome`]). If they haven't found the
time in two days they're there all the same. They bring their part of the money, of what they own and of what's owed, and the children who
are theirs alone. A home is looked for near where they work (`FindEmptyHome`). A bed that's left in a home that's let by the
bed is let again each week.

A household's people can change, so [`CHouseholds`] opens one for whoever goes to live by themselves and closes one that
has nobody left. A closed one has no home, and its number is used again.

A world overrides these, and nobody moves by themselves in one that has no homes to find:

* `MayPair`: whether two people could be a couple, beyond what's above.
* `IsLetByBed`: whether a home is shared by people who don't know each other.
* `FindDwellingPlace`: where a home is.
* `LearnWays`: what a household has to find out about a home that they've just moved to.

### Fights and the police

[`CPersonCases`] is what the police know of the trouble people make for one another. A hot-tempered one sometimes goes for somebody they don't like
([`PTA_Fight`]). Only the grown do, or are gone for.

`PersonFights.cpp` is the fights. `GoFor` has whoever begins one run after the other, wherever the other goes, for at most
8 minutes. When they reach them, [`CPersonFights::Begin`] adds an [`SFight`], and the other fights back ([`PTA_FightBack`]). Once a
minute `PassFight` sees whether a fight's over, which it is after 8 to 10 minutes, in one of these ways:

* **Somebody pulls them apart** ([`PTA_Part`]). An officer at work comes from up to 8 minutes away, or else a friend of
  one of them who's near and isn't timid. They get hold of the two, and it's over once it has lasted 8 minutes.
* **One runs** ([`CTA_Leave`]). It's whoever came off worse, about two times in three.
* **Both are spent**, and go back to what they'd do otherwise.

One of the two may be hurt by it. They think the worse of each other, but leave it at that for four days. A world
overrides `MayFight` to say who can't be in a fight where they are now.

What's seen becomes an [`SCase`]: who did it, to whom, who saw, and where. There are at most [`CASES_MOST`] (64) of
them. The police come to know of something in one of these ways:

* [`CPersonCases::Add`]: it's seen, or whoever it's done to notices, and they think the worse of whoever did it.
* [`CPersonCases::AddReport`]: somebody found out later or only heard it. It's no case if they like whoever did it, or
  are crooked themselves.
* [`CPersonCases::AddTold`]: the police know already, as when a bank's bell is pressed.
* [`CPersonCases::TellUnseen`]: something's gone, and whoever had it doesn't know who took it.

| State | What's happening | Ends when |
| --- | --- | --- |
| [`CS_Seen`] | Whoever saw it wants to tell the police ([`PTA_TellPolice`]) | They've told, or an hour is past |
| [`CS_Told`] | Somebody with a post in [`PDR_Police`] who's at work is looked for | One's sent, or an hour is past, or a day after something violent |
| [`CS_Sent`] | That officer runs after them ([`PTA_Arrest`]) | They're caught, or four hours are past |
| [`CS_Caught`] | They're in a cell ([`PTA_BeHeld`]) | Their hours there are over |

What becomes of somebody who's caught goes by what it was and how often they've been caught in the last 60 days
([`CPersonCrimes::Sentence`], and the table of [`SSentence`]): a fine, some hours in a cell, or days in prison. `FindCell` says
where, for either. Where there's no prison they get a day or so in a cell, and where there's no cell either it's a fine.

### Crimes

Crimes are drawn: once a minute [`CPersonCrimes::Pass`] decides by chance
whether one of each [`ECrimeKind`] is to be tried, from how many there should be in a day among 10,000 people and how that
goes by the hour. So a town has about the same number whoever's about. The town then finds who and against whom ([`CPersonCrimes::Find`]),
and tries again some minutes later if there's nobody.

- `GetProneness` says how ready somebody is for it: the crooked, more so with nothing or no work, and others only when
  they've nothing. Never the honest, a child, whoever's at work or due there, or somebody caught in the last four days.
- An [`SCrime`] is what one of them means to do, from when they've made up their mind until they've got away.
- `MayBeRobbed` says whom nobody robs: children, the police, medics, whoever's at prayer or at a farewell, and anybody
  robbed in the last three weeks.
- A robber ([`PTA_Mug`]) goes after somebody as they move. Most hand over what they have ([`PTA_HandOver`]), some run, and a
  few fight. What's taken from them is still theirs.
- A pickpocket ([`PTA_PickPocket`], `PersonPickPockets.cpp`) walks up to somebody with their hands in their pockets, and has some
  of the cash that's on them or one small thing. It's never a weapon. They leave it if whoever it is has got on something. The
  town can also find two who are beside each other already, as on a train ([`CRS_At`]). Then it's done there and then
  (`PickInPassing`), and `SlipAway` is how the town gets whoever's seen at it off.
- One in five notices at once, and now and then somebody else sees it. Then it goes on as after any other theft, and the thief
  runs. Otherwise the thief walks home, and nobody knows of it yet: there's no case, and the place is no less safe.
- Whoever noticed nothing finds out some hours later (`PassPicked`, [`SRobbed`]), but never in their sleep. They feel unsafe from
  then on, and tell the police unless they've left the town (`IsInTown`). They can't say who it was (`SCase::uiUnseen`), so
  the police seldom find out, and the case is dropped when they don't.
- Somebody who steals from a shop ([`PTA_ShopTheft`]) goes to where it has something small, waits until nobody looks and takes
  it, or a little food where there's only that. Whoever minds the shop may see it, a guard more often (`FindKeeper`). Then
  they run after the thief for up to five minutes ([`PTA_RunAfter`]), and have it back if they get hold of them. They tell the
  police about half of those they catch, and about everybody who gets away.
- Somebody burgles a home that nobody's in, not even somebody asleep, or a shop that's shut ([`PTA_Burgle`]). Mostly there's
  somebody else by the door on the look-out ([`PTA_LookOut`]), who gets half the cash. How they get in is an [`EWayIn`]
  (`FindWayIn`): they know the code, it's open, they've seen the code pressed, or they force it. A neighbour may hear a door being
  forced and tell the police (`FindWhoHears`). They take one thing that needs an arm and three small ones, the dearest first, and
  the cash that's kept there.
- If somebody comes home they run for it. Whoever comes home knows who it was only if there was nobody on the look-out.
- Those who live there find out when one of them comes home. They feel unsafe from then on, and `MakeSafe` is what the town
  does about the door. In one in four, what's missing says who took it.
- An [`SStolenThing`] says who took a thing, and whom or which shop it was taken from. What the police find with whoever
  they've caught goes back: to the shop's shelf, or to where its owner can fetch it ([`CPersonStealing::GiveBack`]). That's so for what
  they've sold too, as long as it's still for sale.
- A thief keeps some of what they take. The rest they take to a pawnshop after some days ([`PTA_SellStolen`], `IsToSell`), for
  a third of what it's worth, and it's for sale there (`IsForSale`). Which shops buy such things is for the town to say.
- A car's taken from where it stands ([`PTA_StealCar`]). The town picks which one, starts it (`StartCar`, or not, and then they go
  away without it) and says where it's left. Nobody is caught while they're driving (`MayBeCaught`), so the police go to where
  the car's going. Its owners fetch it once it's found ([`PTA_FetchCar`], `IsCarToFetch`, `TakeCarBack`).
- After 60 days nobody looks for a thing any more, and it belongs to whoever has it. It does at once when somebody buys it.
- Whoever's been robbed feels unsafe for five days (`FeelsUnsafe`).

What the police do comes before everything but getting dressed (`FindPolice`): an officer who's sent goes, and whoever's
held stays. `IsLockedUp` says whether somebody is. What else they did is seen to along with what they were caught for.

#### In prison

`PersonPrison.cpp` is what happens to whoever's sentenced to days in prison. `FindCell` gives them a bunk there if it's
asked for one, and once they've come to it `GoInside` makes them an [`SPrisoner`]: their bunk, what for, and the day they get out.
Their work is lost at once. A world without a prison gives no bunk, and then they spend longer in a cell.

- An officer walks them there if the town says that they can (`CanBringThere`). If not they wait in a cell, and `FindFetcher`
  finds an officer who has a car for it. [`ECaseMove`] says how far that has got. Another is looked for if the one who's to
  come hasn't set out within twenty minutes. If nobody ever comes, their day or so in the cell is all of it.
- [`CPersonPrison::Pass`], once a minute, lets out whoever's time is up from 10:00.
- [`CPersonPrison::GetTask`] says what they do by the hour. Half of them eat and are in the yard while the others are in their cells:
  [`PTA_PrisonEat`], [`PTA_PrisonYard`], [`PTA_InPrisonCell`] and [`PTA_PrisonSleep`]. Their needs are seen to there.
- Every third day at most, whoever they're closest to of those who could come does ([`PTA_VisitPrison`]). `FindBooth`
  gives them a booth and a time in the afternoon. A world says how many booths there are (`NumBooths`), and each is for one visit
  at a time. The visitor sets out by how far they have to come, and the prisoner is sent there a quarter of an hour before.
  The two talk through the glass ([`PTA_PrisonVisited`]), which brings them closer. Visits are over by 16:15, and whoever
  hasn't got there by then turns round.
- They keep their home for as long as its rent is paid.
- Nobody's sent there who'd leave children with nobody to go to ([`CPersonPrison::MayGo`]). Children who would be left alone go to
  whoever they're closest to (`SendChildren`). An [`SLeftChild`] says which home they left, and they come back to it with
  the first parent who's out.

A world overrides two functions for what the police do, and nothing's seen by anybody else and nobody's locked up in one that doesn't:

* `FindWitness`: somebody else who's near enough to have seen it.
* `FindCell`: a free place to hold them. If there's none, whoever's caught pays a fine.

A third, `GetComing`, says how many minutes an officer would take to get somewhere. The one who'd be there soonest is sent.
If they're badly hurt on the way it's for somebody else (`HandBack`). They walk unless a world has something faster for them.

### Weapons

`PersonWeapons.cpp` is the weapons people own, and what they do with them. A weapon is a thing like any other: its terms
([`CPersonBelongings::GetTerms`]) say which [`EWeapon`] it is, if any. [`CPersonWeapons::Find`] gives the worst that somebody has of their own, which is always with them.
Nobody who isn't grown ever has one.

- A robber shows theirs, and more people hand over what they have. Somebody who's robbed may show or use theirs too.
- In a fight, whoever has the worse weapon of the two may draw it ([`CPersonFights::DrawIn`]). Mostly the other runs once it's shown (`Threaten`).
- [`CPersonWeapons::Shoot`] and [`CPersonWeapons::Use`] are the two ways of using one. The table of `SWeaponTerms` says how far each reaches, how often it
  hits and how often it kills, near and from further off. A shotgun is deadly near by. An automatic hits several at once.
- `Wound` is the one way in which somebody's hurt by another. It never touches anybody who isn't grown, a medic, whoever's
  helping somebody, or whoever's at prayer or a farewell (`MayBeAttacked`).
- What's seen becomes a case like any other: [`CK_Gun`], [`CK_Wounding`] or [`CK_Killing`].
- Those near a shot run or get down ([`PTA_GetDown`]), and some of those who hear it from further off run (`HearShot`). A
  child gets down where they are, and so does whoever has a child with them, so that nobody loses anybody.

A world says whether something solid's in the way (`IsShotClear`), how far off a shot's heard (`GetHeardFar`), who can't do
anything about it (`MayTakeFright`), and what marks it leaves (`LeaveMarks`). It's told of every shot (`Fired`).

`GetInHand` is what can be seen in somebody's hand: a robber's weapon while they rob somebody, and what anybody else has drawn.
Whoever draws one stands there with it for a moment ([`PTA_Aim`]), whether it's a gun, a knife or a length of pipe.

#### The law, and what the police carry

`PersonStandOffs.cpp` is what happens when the police come for somebody who's armed. Having a gun out only becomes a case if
somebody sees it and tells. Whoever's caught loses what they have (`TakeWeapons`). A shopkeeper who shot somebody robbing
them has [`CK_Defence`] instead, which is a fine and the loss of the gun. `IsRegistered` says whether the police know whose a
gun is without anybody telling.

- An officer has a taser for near by, rubber bullets for further off ([`PTA_Stunned`]) and a pistol, which is only used on
  whoever shoots at them (`Resists`).
- Whoever has a shotgun or an automatic and sees them coming holds out ([`PTA_HoldOut`]). The officer keeps back
  ([`PTA_KeepBack`]) and everybody else is kept away. The case has this in `uiStand`, one of [`EStandOff`].
- An enforcer is whoever has a post in [`PDR_Enforcer`]. `FindEnforcer` finds the one who's there soonest, and they walk up to
  whoever holds out ([`PTA_Enforce`]). Then they give up, or are shot. An enforcer is only brought down by an automatic that's
  been held on them for some minutes (`IsArmoured`).
- With no enforcer on duty they get away (`GetAway`). The police come again some hours later, a few times over. By then
  they may be asleep, and nobody holds out from their bed.
- Whoever has badly hurt or killed somebody, or had a gun out, is looked for from further off and for a day. If they're in
  hospital they're waited for (`IsWaitedFor`).

### Gangs

`PersonGangs.cpp` is who's in a gang. An [`SGang`] has a kind ([`EGangKind`]), a leader, a colour and some money. [`CPersonGangs::Add`]
makes one with nobody in it. Once a day [`CPersonGangs::Pass`] finds each that has too few one more member
([`CPersonGangs::FindRecruit`], [`CPersonGangs::MayJoin`]), so whoever dies, leaves or is in prison for long is replaced. It
also sees that there's a leader. Nobody who isn't grown is ever in one. Its members have a wage ([`CPersonGangs::Pay`]), and
the world finds the money for it ([`CPersonGangs::Fund`]).

#### Feuds

`PersonFeuds.cpp` is what two gangs have against each other, an [`SFeud`]: how heated it is, of 100, and how often they've
fought. When members of two rivals come face to face they stare, shove or fight (`FaceOff`), and each makes the next worse.
Others of both gangs who are there join in. After a fight both lie low for most of a day, and it cools a little every day.

A killing is owed for (`OweFor`). Within some days one or two of the gang go after whoever did it, or after another of theirs
([`CRM_Revenge`]). A world says who goes after whom ([`CPersonFeuds::FindRevenge`]) and what's won with a fight
([`CPersonFeuds::Won`]), such as a street.

#### Witnesses and detectives

`PersonInquiries.cpp` is about what isn't told. Whoever sees somebody of a gang do something mostly keeps quiet
(`IsKeptQuiet`). If it was a killing there's an [`SInquiry`], and a detective comes to the witness once a day for six days, or
telephones if it's far ([`PTA_AskRound`]). Each time they may say who it was, and then it's a case like any other.

A world says who asks (`FindDetective`), where the police come for what (`IsLawKept`), and which officers look away from whom
(`LooksAway`). An officer who's found out has [`CK_Bribe`].

### Jobs that several do together

`PersonJobs.cpp` is what one person couldn't do alone. An [`SJob`] has up to six hands, each with a part ([`EJobPart`]): who
leads, who covers people, who looks out and who drives. Its state is an [`EJobState`]:

| State | What they do |
| --- | --- |
| [`JS_Watched`] | One of them looks on for some hours a day ([`PTA_JobWatch`]). The rest are found on the day itself |
| [`JS_Gathers`] | They come from wherever they are, and wait near by until everybody's there |
| [`JS_GoesIn`] | They go in together ([`PTA_Job`]). Who looks out stays outside ([`PTA_JobOutside`]), and so does who drives ([`PTA_JobDrive`]) |
| [`JS_At`] | Everybody grown who's there stands still ([`PTA_HeldUp`]) until they have what they came for |
| [`JS_Away`] | They get away, in the car if there's one. Up to three go in it with whoever drives, and the others run |

Whoever's hurt or caught is out of it, and somebody else leads. If nobody can, it comes to nothing. Half of the money is the
gang's and the rest is shared out ([`CPersonJobs::Share`]).

After a home robbery ([`CRM_HomeRobbery`]) everybody grown who lives there sleeps badly for three weeks (`SleepsBadly`), and the
door's made stronger if they can pay for it. Some of those who live alone move. Children are never held up, and nothing's taken
from them.

A world's own [`CPersonJobs`] says these:

* [`CPersonJobs::Find`]: which job there is to do.
* [`CPersonJobs::FindJobCrew`]: who'd be in the crew.
* [`CPersonJobs::IsOn`]: whether it can still be done.
* [`CPersonJobs::OpenFor`]: how they get in.
* [`CPersonJobs::FindHeldUp`]: who's there.
* [`CPersonJobs::TakeFor`]: what's taken.
* [`CPersonJobs::StartCar`]: whether the car gets going.

It's told when they go in ([`CPersonJobs::GoesIn`]) and get away ([`CPersonJobs::IsAway`]).

### Badly hurt, and death

`PersonHurt.cpp` is somebody who can't do anything for themselves. Once a day, at a minute of their own, each person may
go down (`PassDanger`): one day in [`CPersonHurt::GetOneIn`], or for the old one day in
[`CPersonHurt::GetOldAgeOneIn`]. Both are 0 unless a world
says otherwise, so nobody's hurt in one that doesn't. `GoDown` does it at any time to anybody, but never to a baby.
Somebody old who's asleep doesn't wake up.

Each has an [`SHurt`]:

| State | What's happening | Ends when |
| --- | --- | --- |
| [`HS_Down`] | They lie there ([`PTA_LieHurt`]) | Somebody's with them, or they die: after two hours, or about an hour and a half if they were stabbed or shot |
| [`HS_Kept`] | Somebody keeps them alive ([`PTA_GiveAid`]) | They're fetched, or it's 8 hours later and they're over the worst |
| [`HS_Carried`] | They're on a stretcher ([`PTA_BeCarried`]) | They're put down |
| [`HS_Healing`] | They're in what heals them ([`PTA_BeHealed`]) | About 22 hours are past |
| [`HS_Dead`] | They haven't been fetched ([`PTA_BeDead`]) | They're fetched, or it's too late for that |
| [`HS_Leaving`] | They leave the town ([`PTA_LeaveTown`]) | They've gone |
| [`HS_Gone`] | Nobody has that number | Somebody new comes |

Whoever's near runs to a telephone ([`PTA_CallAmbulance`]), and after 10 minutes the call's made whether they've got there
or not. Then whoever's there soonest (`GetRunThere`) is sent: a medic, or one of the
police, who all know enough to keep somebody alive. A medic is whoever has a post that `IsMedicsPost` says is one, which is
one for [`PTA_StandReady`] unless the world has others too. They go from a meal or a toilet as well. While nobody needs them
they stroll near their post (`PAT_NearPost`), look about and sit down (`PAT_SeatNear`), as those who drive a taxi or an ambulance do. [`CPersonHurt::Fetch`] is for a world
that has something to fetch them with. In one that hasn't, they get up by themselves once the worst is over.

Being healed costs money. Their household owes it, and pays it off with a quarter of what it has each week.

Once somebody's died, an officer comes, covers them and stands by ([`PTA_StandBy`]). `PersonEstate.cpp` is what they leave.
Money, things and the home stay with whoever they live with. With nobody there it goes to their family, or else the world
has it ([`CPersonEstate::Forget`]). Children left with nobody grown move in with whoever they're closest to, or leave by train with an
officer. Everybody who's died is an [`SDead`], for good.

`PersonNewcomers.cpp` has somebody new come with each number 2 to 6 days after it's free, to live in an empty home. They've
a name, looks and a nature of their own, so there are as many people after a while as there were.

A world overrides these:

* [`CPersonHurt::CanGoDown`]: not while they're where nobody could come to them.
* [`CPersonHurt::GetCause`]: an [`EHurtBy`], from where they are and what they're at.
* `Stopped`: whatever they were on their way to is off.
* [`CPersonEstate::NameDead`]: what they were called, before the number's somebody else's.

### Sadness and grief

`PersonGrief.cpp` is what it does to those who are left. Each sadness is an [`SSorrow`]: who's sad, whom it's for, its
kind (an [`ESorrow`]) and how deep it is, of 255. It's a little less deep each day, and less again when somebody holds
them or brings them a meal. Once there's nothing left of it, it's forgotten.

`GrieveFor` gives everybody who knew somebody who has died theirs, by what they were to each other. A child's death is
the deepest and lasts longest. `GrieveParting` does it for a couple who part and for their children. How sad somebody is
altogether (`GetSadness`) is worked out once whenever it changes, so that asking costs nothing.

| When | What they do |
| --- | --- |
| As soon as they hear of it | Those who are near come and stand by whoever has died ([`PTA_Mourn`]) |
| Once a day for three days | Whoever they're closest to comes and holds them ([`PTA_Hold`], [`PTA_BeComforted`]) |
| For a week | They leave work (`LeaveToGrieve`) and stay at home (`StaysHome`), and nobody at work counts it against them |
| At night | They get up and sit in the dark ([`PTA_Grieve`]), and eat less |
| In the days after | A friend brings a meal ([`PTA_BringMeal`]), and they lay flowers where it was ([`PTA_LayFlowers`]) |
| 3 to 5 days later | They dress for the farewell ([`PTA_DressToMourn`]) and go to it ([`PTA_Farewell`]) |
| Each week, while they're sad | They go to where the dead rest ([`PTA_Remember`]) |

Somebody driven stays at home for two days and then goes back to work. One in four of those who are very sad drinks, and
one in four is angry with everybody. Two weeks after a child has died, one couple in four thinks much less of each other,
and may part over it.

One thing that was theirs is an [`SKeepsake`]. Whoever has it never pawns or lends it (`IsKeepsake`).

A world overrides these:

* `FindSpot`: where flowers are laid for somebody.
* `FindRest`: where the farewell is and where the dead rest. It returns false if there's no such place, and then there's no
  farewell.
* `MayComeTo`: whether somebody could get in to whoever has died.
