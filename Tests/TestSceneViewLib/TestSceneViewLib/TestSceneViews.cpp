#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "SceneViewLib/SceneViews.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTick.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TestSceneViewKeyboard.h"
#include "TestSceneViewBox.h"


#define TEST_SCENE_VIEWS_WIDTH	400
#define TEST_SCENE_VIEWS_HEIGHT	300
#define TEST_SCENE_VIEWS_FONT	".." _FS_ ".." _FS_ "TestWindowLib" _FS_ "TestWindowLib" _FS_ "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf"




class CTestSceneViewsTick : public CWindowTick
{
CONSTRUCTABLE(CTestSceneViewsTick);
DESTRUCTABLE(CTestSceneViewsTick);
public:
	void Init(void)
	{
		PreInit();
		CWindowTick::Init();
		PostInit();
	}

	void Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override
	{
	}
};


//What a view's last frame took, and when it was done, as a test has them.
class CTestSceneViewsDraw : public CSceneCanvasDraw
{
public:
	static void Set(Ptr<CSceneView> pView, float64 fMilliseconds, int64 iLastDrawn)
	{
		CSceneCanvasDraw*	pcDraw;

		pcDraw = &pView->GetDraw();
		pcDraw->*(&CTestSceneViewsDraw::mfDrawMilliseconds) = fMilliseconds;
		pcDraw->*(&CTestSceneViewsDraw::miLastDrawn) = iLastDrawn;
	}
};


//Counts the active view's changes.
struct STestSceneViewsActivated
{
	int32	iTimes;
	size	uiActive;

	void Activated(CSceneViews* pcViews)
	{
		iTimes++;
		uiActive = pcViews->GetActiveIndex();
	}
};


//Told of a view's left button.
struct STestSceneViewsLeft
{
	int32			iTimes;
	ESceneViewLeft	ePhase;

	void Told(CSceneView* pcView)
	{
		iTimes++;
		ePhase = pcView->GetLeft()->ePhase;
	}
};


//A window of four views of the box, drawn by the rasteriser, with a keyboard and a mouse.
struct STestSceneViews
{
	Ptr<CWinRefWindowFactory>	pFactory;
	Ptr<CWindow>				pWindow;
	Ptr<CWindowTheme>			pTheme;
	Ptr<CLabel>					pStatus;
	Ptr<CSceneViews>			pViews;
	Ptr<CWindowInputSource>		pInputSource;
	CTestSceneViewKeyboard		cKeyboard;
	CComponentInput				cInput;
	STestSceneViewsActivated	sActivated;

	void					Init(void);
	void					Kill(void);
	Ptr<CSceneCanvasDraw>	GetDraw(size uiView);
	void					PointAt(Ptr<CComponent> pComponent);
	void					Click(const char* szButton);
	void					RightClicked(CSceneView* pcView);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestSceneViews::Init(void)
{
	CPointer	pNull;

	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEWS_WIDTH, TEST_SCENE_VIEWS_HEIGHT, (char*)NULL);
	pWindow = OTMalloc<CWindow>("Scene Views", &pFactory, OTMalloc<CTestSceneViewsTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	ORoot()->Add(pWindow);
	pTheme = CJewelTheme::CreateDarkTheme(pWindow, ReadTrueTypeFont(TEST_SCENE_VIEWS_FONT, "Inter 13px", 13.0f, pWindow->GetColourOrder()));
	pStatus = OTMalloc<CLabel>(pWindow, pTheme->GetFont(), "");
	pViews = OTMalloc<CSceneViews>(pWindow, pTheme, &pStatus);
	pViews->GetViewed()->UseVulkan(false);
	pViews->GetViewed()->SetScene(TestSceneViewBox(), "Box");
	pWindow->SetContainer(pViews);
	pWindow->Layout();

	cKeyboard.Init();
	pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cKeyboard.mpcInput));
	cInput.Init(&pInputSource, &pWindow);
	cKeyboard.mpcComponentInput = &cInput;
	AssertTrue(cInput.AddKeyboard(cKeyboard.GetKeyboard()));
	AssertTrue(cInput.AddMouse(cKeyboard.GetMouse()));
	pWindow->SetComponentInput(&cInput);
	pWindow->SetCommands(OTMalloc<CCommandSet>());
	AssertTrue(pViews->AddCommands(pWindow->GetCommands()));
	AssertTrue(CSceneView::AddContexts(&cInput));
	AssertTrue(pWindow->GetCommands()->BindKeys(&cInput));
	pViews->GetActive()->FocusView();
	sActivated.iTimes = 0;
	sActivated.uiActive = SCENE_VIEWS_NUM;
	pViews->GetActivatedEvent()->Add(&sActivated, &STestSceneViewsActivated::Activated);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestSceneViews::Kill(void)
{
	pViews->GetActivatedEvent()->Remove(&sActivated);
	pWindow->SetComponentInput(NULL);
	pViews = NULL;
	pStatus = NULL;
	pTheme = NULL;
	ORoot()->Remove(pWindow);
	pWindow = NULL;
	cInput.Kill();
	pInputSource = NULL;
	cKeyboard.Kill();
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
}


Ptr<CSceneCanvasDraw> STestSceneViews::GetDraw(size uiView) { return pViews->GetView(uiView)->GetDraw(); }


void STestSceneViews::PointAt(Ptr<CComponent> pComponent)
{
	SInt32Vec2	sWhere;

	sWhere = pComponent->GetPosition();
	pWindow->PointerMoved(sWhere.x + pComponent->GetActualSize().x / 2, sWhere.y + pComponent->GetActualSize().y / 2);
}


void STestSceneViews::RightClicked(CSceneView* pcView) { pcView->OpenMenu(); }


void STestSceneViews::Click(const char* szButton)
{
	cKeyboard.PressButton(szButton);
	cKeyboard.ReleaseButton(szButton);
}


//////////////////////////////////////////////////////////////////////////
//
// The four are Max's, two by two, one scene's, their names over them, which
// follow what kind each is however it comes to be another.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsFour(void)
{
	STestSceneViews		s;
	const char*			aszNames[] = { "Top", "Front", "Left", "Perspective" };
	size				i;

	ObjectsInit();
	s.Init();
	AssertSize(SCENE_VIEWS_NUM, s.pViews->GetViewed()->NumViews());
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertString(aszNames[i], s.pViews->GetCaption(i)->GetText());
		AssertBool(i != SCENE_VIEWS_PERSPECTIVE, s.GetDraw(i)->GetView().IsNamed());
		AssertTrue(s.pViews->GetCaption(i)->GetActualSize().y >= s.pTheme->GetFont()->GetLineHeight());
		AssertTrue(s.pViews->GetCaption(i)->GetActualSize().x < s.pViews->GetView(i)->GetActualSize().x / 2);
		AssertTrue(s.pViews->GetCaption(i)->IsTransparent());
		AssertInt(6, s.pViews->GetCaption(i)->GetPosition().x - s.pViews->GetView(i)->GetPosition().x);
		AssertInt(4, s.pViews->GetCaption(i)->GetPosition().y - s.pViews->GetView(i)->GetPosition().y);
		AssertPointer(&s.pViews->GetViewed(), &s.GetDraw(i)->GetViewed());
		AssertTrue(s.pViews->GetView(i)->GetActualSize().x > TEST_SCENE_VIEWS_WIDTH / 3);
		AssertTrue(s.pViews->GetView(i)->GetActualSize().y > TEST_SCENE_VIEWS_HEIGHT / 3);
		AssertInt(s.pViews->GetView(i % 2)->GetPosition().x, s.pViews->GetView(i)->GetPosition().x);
		AssertInt(s.pViews->GetView((i / 2) * 2)->GetPosition().y, s.pViews->GetView(i)->GetPosition().y);
	}
	//Docking's gap is between them, with a frame either side of it.
	i = s.pTheme->GetMetric(TM_DockSashSize) + 2 * SCENE_VIEWS_FRAME;
	AssertInt((int32)i, s.pViews->GetView(1)->GetPosition().x - s.pViews->GetView(0)->GetPosition().x - s.pViews->GetView(0)->GetActualSize().x);
	AssertInt((int32)i, s.pViews->GetView(2)->GetPosition().y - s.pViews->GetView(0)->GetPosition().y - s.pViews->GetView(0)->GetActualSize().y);
	AssertPointer(&s.pViews->GetView(0), &s.pWindow->FindComponentAt(SCENE_VIEWS_FRAME, SCENE_VIEWS_FRAME)->GetParent());
	AssertTrue(s.pViews->GetView(1)->GetPosition().x > s.pViews->GetView(0)->GetPosition().x);
	AssertTrue(s.pViews->GetView(2)->GetPosition().y > s.pViews->GetView(0)->GetPosition().y);

	s.GetDraw(0)->Orbit(5, 5);
	AssertString("Orthographic", s.pViews->GetCaption(0)->GetText());
	s.GetDraw(1)->SetKind(TTK_Back);
	AssertString("Back", s.pViews->GetCaption(1)->GetText());
	s.GetDraw(2)->KeepView();
	s.GetDraw(2)->SetKind(TTK_Perspective);
	AssertString("Perspective", s.pViews->GetCaption(2)->GetText());
	AssertTrue(s.GetDraw(2)->UndoView());
	AssertString("Left", s.pViews->GetCaption(2)->GetText());
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Any button pressed in a view, or on its caption, makes it the active one
// before the view tells of the press.  The commands, the keys, the help
// and the status are then its.  Walking in one ends as it's left.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsActive(void)
{
	STestSceneViews	s;
	CChars			szHelp;
	CChars			szActiveHelp;

	ObjectsInit();
	s.Init();
	AssertSize(SCENE_VIEWS_PERSPECTIVE, s.pViews->GetActiveIndex());
	AssertTrue(StringCompare(s.pStatus->GetText(), "") != 0);

	s.PointAt(s.pViews->GetView(0));
	s.Click("Button 1");
	AssertInt(1, s.sActivated.iTimes);
	AssertSize(0, s.sActivated.uiActive);
	AssertPointer(&s.pViews->GetView(0), &s.pWindow->GetFocus()->GetFocussedComponent());
	s.Click("Button 1");
	AssertInt(1, s.sActivated.iTimes);
	s.PointAt(s.pViews->GetView(1));
	s.Click("Button 2");
	AssertSize(1, s.sActivated.uiActive);
	s.PointAt(s.pViews->GetView(2));
	s.Click("Button 3");
	AssertSize(2, s.sActivated.uiActive);
	s.PointAt(s.pViews->GetCaption(1));
	s.Click("Button 1");
	AssertSize(1, s.sActivated.uiActive);
	AssertFalse(s.pViews->GetCaption(1)->GetContextMenu()->IsOpen());
	AssertPointer(&s.pViews->GetView(1), &s.pWindow->GetFocus()->GetFocussedComponent());

	//Its menu, which only the right button opens, has the keys while it's open, and then the view.
	s.PointAt(s.pViews->GetCaption(0));
	s.Click("Button 2");
	AssertSize(0, s.sActivated.uiActive);
	AssertTrue(s.pViews->GetCaption(0)->GetContextMenu()->IsOpen());
	AssertTrue(s.pWindow->GetFocus()->GetFocussedComponent() != s.pViews->GetView(0));
	s.cKeyboard.Tap("Escape");
	AssertFalse(s.pViews->GetCaption(0)->GetContextMenu()->IsOpen());
	AssertPointer(&s.pViews->GetView(0), &s.pWindow->GetFocus()->GetFocussedComponent());
	AssertInt(5, s.sActivated.iTimes);

	//The keys act on it alone.
	s.cKeyboard.Tap("G");
	AssertTrue(s.GetDraw(0)->IsGridShown());
	AssertFalse(s.GetDraw(1)->IsGridShown());
	AssertTrue(s.pWindow->GetCommands()->Find("View.Grid")->IsChecked());
	AssertFalse(s.pWindow->GetCommands()->Find("Walk.Start")->IsEnabled());
	s.pViews->SetActive(1);
	AssertFalse(s.pWindow->GetCommands()->Find("View.Grid")->IsChecked());
	s.cKeyboard.Tap("T");
	AssertString("Top", s.pViews->GetCaption(1)->GetText());
	AssertSize(1, s.GetDraw(1)->NumViewUndos());
	AssertSize(0, s.GetDraw(0)->NumViewUndos());

	szHelp.Init();
	szActiveHelp.Init();
	s.pViews->GetView(0)->AppendHelp(&szHelp);
	s.pViews->GetActive()->AppendHelp(&szActiveHelp);
	AssertString(szHelp.Text(), szActiveHelp.Text());
	AssertTrue(szActiveHelp.Contains("Z fits"));
	szActiveHelp.Kill();
	szHelp.Kill();

	//Walking, in the view in perspective.
	s.pViews->SetActive(SCENE_VIEWS_PERSPECTIVE);
	AssertTrue(s.pWindow->GetCommands()->Find("Walk.Start")->IsEnabled());
	s.cKeyboard.Tap("Cursor Up");
	AssertTrue(s.pViews->GetActive()->IsWalking());
	AssertFalse(s.pViews->GetView(0)->IsWalking());
	s.PointAt(s.pViews->GetView(0));
	s.Click("Button 1");
	AssertFalse(s.pViews->GetView(SCENE_VIEWS_PERSPECTIVE)->IsWalking());
	AssertPointer(&s.pViews->GetView(0), &s.pWindow->GetFocus()->GetFocussedComponent());
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A double click on a view's caption has it fill the room, and another puts
// the others back.  The view isn't told of a press there, but the wheel and
// a drag that began in the view are the view's.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsCaption(void)
{
	STestSceneViews			s;
	STestSceneViewsLeft		sLeft;
	Ptr<CSceneViewCaption>	pCaption;
	float32					fDistance;

	ObjectsInit();
	s.Init();
	pCaption = s.pViews->GetCaption(1);
	sLeft.iTimes = 0;
	sLeft.ePhase = SVL_Cancelled;
	s.pViews->GetView(1)->GetLeftEvent()->Add(&sLeft, &STestSceneViewsLeft::Told);

	s.PointAt(pCaption);
	s.Click("Button 1");
	AssertFalse(s.pViews->IsOne());
	s.Click("Button 1");
	AssertTrue(s.pViews->IsOne());
	AssertSize(1, s.pViews->GetActiveIndex());
	AssertPointer(&s.pViews->GetView(1), &s.pWindow->GetFocus()->GetFocussedComponent());
	s.pWindow->Layout();

	//A third press soon after is the first of another, and two with the right button's between are no double click.
	s.PointAt(pCaption);
	s.Click("Button 1");
	AssertTrue(s.pViews->IsOne());
	s.Click("Button 2");
	s.cKeyboard.Tap("Escape");
	s.PointAt(pCaption);
	s.Click("Button 1");
	AssertTrue(s.pViews->IsOne());
	s.Click("Button 1");
	AssertFalse(s.pViews->IsOne());
	s.pWindow->Layout();
	AssertInt(0, sLeft.iTimes);

	s.PointAt(pCaption);
	fDistance = s.GetDraw(1)->GetView().fDistance;
	s.pWindow->GetFocus()->Command(CIC_WheelUp, true);
	AssertTrue(s.GetDraw(1)->GetView().fDistance < fDistance);

	s.PointAt(s.pViews->GetView(1));
	s.cKeyboard.PressButton("Button 1");
	AssertInt(1, sLeft.iTimes);
	AssertInt(SVL_Pressed, sLeft.ePhase);
	s.PointAt(pCaption);
	s.cKeyboard.ReleaseButton("Button 1");
	AssertInt(SVL_Released, sLeft.ePhase);

	//The middle button there is the view's, and the right one while it walks.
	s.Click("Button 3");
	AssertPointer(&s.pViews->GetView(1), &s.pWindow->GetFocus()->GetFocussedComponent());
	s.pViews->GetView(1)->GetLeftEvent()->Remove(&sLeft);
	pCaption = s.pViews->GetCaption(SCENE_VIEWS_PERSPECTIVE);
	s.pViews->SetActive(SCENE_VIEWS_PERSPECTIVE);
	s.cKeyboard.Tap("Cursor Up");
	s.PointAt(pCaption);
	s.Click("Button 2");
	AssertTrue(s.pViews->GetActive()->IsWalking());
	AssertFalse(pCaption->GetContextMenu()->IsOpen());
	pCaption = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A view's menu doesn't open as the right button goes down, as a caption's
// does, but when whoever is told of its being let go says so: at the pointer.
// The view has the keys again when it closes.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsMenu(void)
{
	STestSceneViews		s;
	Ptr<CSceneView>		pView;
	Ptr<CMenuContainer>	pMenu;
	SInt32Vec2			sMiddle;

	ObjectsInit();
	s.Init();
	s.pViews->SetActive(0);  //In the window's top left, so its menu has room.
	pView = s.pViews->GetActive();
	AssertFalse(pView->OpenMenu());
	pMenu = pView->CreateContextMenu(s.pTheme);
	pMenu->AddItem(s.pWindow->GetCommands()->Find("View.Grid"));
	s.PointAt(pView);
	s.Click("Button 2");
	AssertFalse(pMenu->IsOpen());
	pView->GetRightEvent()->Add(&s, &STestSceneViews::RightClicked);
	s.cKeyboard.PressButton("Button 2");
	AssertFalse(pMenu->IsOpen());
	s.cKeyboard.ReleaseButton("Button 2");
	AssertTrue(pMenu->IsOpen());
	sMiddle = pView->GetPosition();
	sMiddle.x += pView->GetActualSize().x / 2;
	sMiddle.y += pView->GetActualSize().y / 2;
	AssertTrue(abs(pMenu->GetPosition().x - sMiddle.x) < 10);  //Within its popup's border.
	AssertTrue(abs(pMenu->GetPosition().y - sMiddle.y) < 10);
	s.cKeyboard.Tap("Escape");
	AssertFalse(pMenu->IsOpen());
	AssertPointer(&pView, &s.pWindow->GetFocus()->GetFocussedComponent());

	pView->GetRightEvent()->Remove(&s);
	pMenu = NULL;
	pView = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Alt+W has the active view fill the room, wherever it is, and puts the
// others back as they were; Alt+Z is every view's Zoom Extents; one
// row's sash dragged is both rows'.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsLayout(void)
{
	STestSceneViews			s;
	Ptr<CSplitContainer>	pTop;
	Ptr<CSplitContainer>	pBottom;
	SInt32Vec2				asSizes[SCENE_VIEWS_NUM];
	SInt32Vec2				sSize;
	size					i;
	size					j;

	ObjectsInit();
	s.Init();
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		asSizes[i] = s.pViews->GetView(i)->GetActualSize();
	}
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		s.pViews->SetActive(i);
		s.pViews->GetActive()->FocusView();
		s.cKeyboard.With("Left Alt", "W");
		AssertTrue(s.pViews->IsOne());
		s.pWindow->Layout();
		for (j = 0; j < SCENE_VIEWS_NUM; j++)
		{
			sSize = s.pViews->GetView(j)->GetActualSize();
			AssertBool(i == j, sSize.x > TEST_SCENE_VIEWS_WIDTH - 10);
			AssertBool(i == j, sSize.y > TEST_SCENE_VIEWS_HEIGHT - 40);
		}
		s.cKeyboard.With("Left Alt", "W");
		AssertFalse(s.pViews->IsOne());
		s.pWindow->Layout();
		for (j = 0; j < SCENE_VIEWS_NUM; j++)
		{
			sSize = s.pViews->GetView(j)->GetActualSize();
			AssertInt(asSizes[j].x, sSize.x);
			AssertInt(asSizes[j].y, sSize.y);
		}
	}

	//Another made active while one fills the room fills it instead.
	s.pViews->SetOne(true);
	s.pViews->SetActive(0);
	s.pWindow->Layout();
	AssertTrue(s.pViews->GetView(0)->GetActualSize().x > TEST_SCENE_VIEWS_WIDTH - 10);
	s.pViews->SetOne(false);
	s.pWindow->Layout();

	s.cKeyboard.With("Left Alt", "Z");
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertSize(1, s.GetDraw(i)->NumViewUndos());
	}

	pTop = s.pViews->GetFirst();
	pBottom = s.pViews->GetSecond();
	pTop->SashMoved(40);
	s.pWindow->Layout();
	sSize = s.pViews->GetView(0)->GetActualSize();
	AssertTrue(sSize.x > asSizes[0].x + 35);  //A share is out of SPLIT_CONTAINER_WHOLE, so a pixel or so off.
	AssertInt(sSize.x, s.pViews->GetView(2)->GetActualSize().x);
	pBottom->SashMoved(-40);
	s.pWindow->Layout();
	AssertTrue(s.pViews->GetView(0)->GetActualSize().x < sSize.x - 35);
	AssertInt(s.pViews->GetView(1)->GetActualSize().x, s.pViews->GetView(3)->GetActualSize().x);
	pTop = NULL;
	pBottom = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The scene changed: the active view is drawn again at once and the others
// wait.  Quick ones are drawn together.  One that takes long waits until
// the active one is still, or it has waited its longest, and is drawn
// alone.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsTurns(void)
{
	STestSceneViews	s;
	int64			iNow;
	size			i;

	ObjectsInit();
	s.Init();
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertTrue(s.GetDraw(i)->Draw(s.pViews->GetView(i)));
	}

	iNow = GetDebugTickCount();
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		CTestSceneViewsDraw::Set(s.pViews->GetView(i), 5.0, iNow);
	}
	s.pViews->GetViewed()->SceneChanged(NULL);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertBool(i != SCENE_VIEWS_PERSPECTIVE, s.pViews->IsWaiting(i));
	}
	s.pViews->GiveTurnsAt(iNow);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertFalse(s.pViews->IsWaiting(i));
	}

	//Slow ones, with the active one drawn just now: none, then after a pause one a look.
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		CTestSceneViewsDraw::Set(s.pViews->GetView(i), 200.0, iNow);
	}
	s.pViews->GetViewed()->SceneChanged(NULL);
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_QUIET / 2);
	AssertTrue(s.pViews->IsWaiting(0) && s.pViews->IsWaiting(1) && s.pViews->IsWaiting(2));
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_QUIET);
	AssertTrue(!s.pViews->IsWaiting(0) && s.pViews->IsWaiting(1) && s.pViews->IsWaiting(2));
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_QUIET);
	AssertTrue(!s.pViews->IsWaiting(1) && s.pViews->IsWaiting(2));

	//The active one drawn all the while: the last has its turn once it has waited long enough.
	iNow = GetDebugTickCount();
	CTestSceneViewsDraw::Set(s.pViews->GetActive(), 40.0, iNow + SCENE_VIEWS_LONGEST);
	CTestSceneViewsDraw::Set(s.pViews->GetView(2), 40.0, iNow);
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_LONGEST / 2);
	AssertTrue(s.pViews->IsWaiting(2));
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_LONGEST);
	AssertFalse(s.pViews->IsWaiting(2));

	//One that takes very long waits longer.
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		CTestSceneViewsDraw::Set(s.pViews->GetView(i), 200.0, iNow + 200 * SCENE_VIEWS_SHARE);
	}
	iNow = GetDebugTickCount();
	s.pViews->GetViewed()->SceneChanged(NULL);
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_LONGEST);
	AssertTrue(s.pViews->IsWaiting(0) && s.pViews->IsWaiting(1) && s.pViews->IsWaiting(2));
	s.pViews->GiveTurnsAt(iNow + 200 * SCENE_VIEWS_SHARE + 50);
	AssertTrue(!s.pViews->IsWaiting(0) && s.pViews->IsWaiting(1) && s.pViews->IsWaiting(2));
	s.pViews->GiveTurnsAt(iNow + 200 * SCENE_VIEWS_SHARE + SCENE_VIEWS_QUIET);
	s.pViews->GiveTurnsAt(iNow + 200 * SCENE_VIEWS_SHARE + SCENE_VIEWS_QUIET);
	AssertFalse(s.pViews->IsWaiting(1) || s.pViews->IsWaiting(2));

	//Made active, or hidden, it doesn't wait.
	s.pViews->GetViewed()->SceneChanged(NULL);
	AssertTrue(s.pViews->IsWaiting(0));
	s.pViews->SetActive(0);
	AssertFalse(s.pViews->IsWaiting(0));
	s.pViews->SetOne(true);
	s.pViews->GiveTurnsAt(GetDebugTickCount() + SCENE_VIEWS_LONGEST);
	s.pViews->GetViewed()->SceneChanged(NULL);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertFalse(s.pViews->IsWaiting(i));
	}
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a view's pixels are a mesh's edges, the view drawn now.
//
//////////////////////////////////////////////////////////////////////////
static int TestSceneViewsEdges(STestSceneViews* ps, size uiView, uint32 uiColour)
{
	Ptr<CImage>	pImage;
	uint32*		puiPixels;
	size		i;
	int			iFound;

	ps->GetDraw(uiView)->Draw(ps->pViews->GetView(uiView));
	pImage = ps->GetDraw(uiView)->GetImage();
	puiPixels = (uint32*)pImage->GetData();
	iFound = 0;
	for (i = 0; i < (size)pImage->GetWidth() * pImage->GetHeight(); i++)
	{
		iFound += ((puiPixels[i] ^ uiColour) & 0xFFFFFF) == 0;
	}
	return iFound;
}


static uint32 TestSceneViewsColour(CInstanceMesh* pcInstanceMesh, void* pvData) { return *((uint32*)pvData); }


//////////////////////////////////////////////////////////////////////////
//
// F3 makes the active view a wireframe and back to what it was, lit or
// unlit; F4 draws edges over its faces, which a wireframe has no use for but
// keeps; each view its own, said by its caption and its commands' ticks.  A
// frame has them at once, in the colour asked for, and undoing a change of
// the view leaves them.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsShading(void)
{
	STestSceneViews		s;
	Ptr<CCommandSet>	pCommands;
	uint32				uiColour;
	int					iWire;

	ObjectsInit();
	s.Init();
	pCommands = s.pWindow->GetCommands();
	s.pViews->SetActive(1);
	AssertInt(0, TestSceneViewsEdges(&s, 1, RENDER_EDGE_COLOUR));
	AssertFalse(pCommands->Find("View.Wireframe")->IsChecked());
	AssertTrue(pCommands->Find("View.EdgedFaces")->IsEnabled());

	s.cKeyboard.Tap("F3");
	AssertInt(RSH_Wireframe, s.GetDraw(1)->GetShading());
	AssertInt(RSH_Shaded, s.GetDraw(0)->GetShading());
	AssertString("Front, Wireframe", s.pViews->GetCaption(1)->GetText());
	AssertString("Top", s.pViews->GetCaption(0)->GetText());
	AssertTrue(pCommands->Find("View.Wireframe")->IsChecked());
	AssertFalse(pCommands->Find("View.EdgedFaces")->IsEnabled());
	iWire = TestSceneViewsEdges(&s, 1, RENDER_EDGE_COLOUR);
	AssertTrue(iWire > 100);
	AssertInt(0, TestSceneViewsEdges(&s, 0, RENDER_EDGE_COLOUR));
	s.cKeyboard.Tap("F3");
	AssertInt(RSH_Shaded, s.GetDraw(1)->GetShading());
	AssertString("Front", s.pViews->GetCaption(1)->GetText());

	s.cKeyboard.Tap("F4");
	AssertTrue(s.GetDraw(1)->AreEdgesShown());
	AssertFalse(s.GetDraw(0)->AreEdgesShown());
	AssertTrue(pCommands->Find("View.EdgedFaces")->IsChecked());
	AssertString("Front, Edged Faces", s.pViews->GetCaption(1)->GetText());
	AssertTrue(TestSceneViewsEdges(&s, 1, RENDER_EDGE_COLOUR) > 100);
	uiColour = 0xFF20F010;
	s.GetDraw(1)->SetEdgeColour(TestSceneViewsColour, &uiColour);
	AssertInt(0, TestSceneViewsEdges(&s, 1, RENDER_EDGE_COLOUR));
	AssertTrue(TestSceneViewsEdges(&s, 1, uiColour) > 100);

	pCommands->Find("View.Unlit")->Run();
	AssertTrue(pCommands->Find("View.Unlit")->IsChecked());
	AssertString("Front, Unlit, Edged Faces", s.pViews->GetCaption(1)->GetText());
	s.cKeyboard.Tap("F3");
	AssertString("Front, Wireframe", s.pViews->GetCaption(1)->GetText());
	AssertFalse(pCommands->Find("View.Unlit")->IsChecked());
	s.cKeyboard.Tap("T");
	AssertString("Top, Wireframe", s.pViews->GetCaption(1)->GetText());
	s.cKeyboard.Tap("F3");
	AssertString("Top, Unlit, Edged Faces", s.pViews->GetCaption(1)->GetText());
	AssertTrue(s.GetDraw(1)->UndoView());
	AssertString("Front, Unlit, Edged Faces", s.pViews->GetCaption(1)->GetText());
	pCommands->Find("View.Unlit")->Run();
	s.cKeyboard.Tap("F4");
	AssertString("Front", s.pViews->GetCaption(1)->GetText());

	//The keys are the active view's.
	s.pViews->SetActive(0);
	AssertFalse(pCommands->Find("View.Wireframe")->IsChecked());
	s.cKeyboard.Tap("F3");
	AssertString("Top, Wireframe", s.pViews->GetCaption(0)->GetText());
	AssertInt(RSH_Shaded, s.GetDraw(1)->GetShading());
	pCommands = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViews(void)
{
	BeginTests();
	TestSceneViewsFour();
	TestSceneViewsActive();
	TestSceneViewsCaption();
	TestSceneViewsMenu();
	TestSceneViewsShading();
	TestSceneViewsLayout();
	TestSceneViewsTurns();
	TestStatistics();
}

