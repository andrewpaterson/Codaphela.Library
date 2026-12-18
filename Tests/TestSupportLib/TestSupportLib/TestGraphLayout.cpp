#include "SupportLib/GraphLayout.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// No two of the graph's nodes overlap, with at least the node gap between
// nodes of a layer.
//
//////////////////////////////////////////////////////////////////////////
static void AssertGraphLayoutApart(CGraphLayout* pcLayout, int32 iGap)
{
	size		i;
	size		j;
	SInt32Vec2	sA;
	SInt32Vec2	sB;
	SInt32Vec2	sSizeA;
	SInt32Vec2	sSizeB;
	bool		bApart;

	for (i = 0; i < pcLayout->NumNodes(); i++)
	{
		for (j = i + 1; j < pcLayout->NumNodes(); j++)
		{
			sA = pcLayout->GetPosition(i);
			sB = pcLayout->GetPosition(j);
			sSizeA = pcLayout->GetSize(i);
			sSizeB = pcLayout->GetSize(j);
			bApart = (sA.x + sSizeA.x + iGap <= sB.x) || (sB.x + sSizeB.x + iGap <= sA.x) || (sA.y + sSizeA.y + iGap <= sB.y) || (sB.y + sSizeB.y + iGap <= sA.y);
			AssertTrue(bApart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A chain of three, left to right: a layer each, in a line across, the
// layer gap between them; each edge from one's right side to the next's
// left.
//
//////////////////////////////////////////////////////////////////////////
void TestGraphLayoutChain(void)
{
	CGraphLayout	cLayout;
	SInt32Vec2		sPoint;

	cLayout.Init();
	cLayout.SetGaps(30, 10);
	cLayout.AddNode(100, 40);
	cLayout.AddNode(60, 20);
	cLayout.AddNode(100, 40);
	cLayout.AddEdge(0, 1);
	cLayout.AddEdge(1, 2);
	cLayout.Layout();

	AssertInt(0, cLayout.GetLayer(0));
	AssertInt(1, cLayout.GetLayer(1));
	AssertInt(2, cLayout.GetLayer(2));
	AssertSize(3, cLayout.NumLayers());
	AssertInt(0, cLayout.GetPosition(0).x);
	AssertInt(130, cLayout.GetPosition(1).x);
	AssertInt(220, cLayout.GetPosition(2).x);
	AssertInt(0, cLayout.GetPosition(0).y);
	AssertInt(10, cLayout.GetPosition(1).y);
	AssertInt(0, cLayout.GetPosition(2).y);
	AssertInt(320, cLayout.GetLayoutSize().x);
	AssertInt(40, cLayout.GetLayoutSize().y);
	AssertSize(0, cLayout.CountCrossings());

	AssertSize(2, cLayout.NumEdgePoints(0));
	sPoint = cLayout.GetEdgePoint(0, 0);
	AssertInt(100, sPoint.x);
	AssertInt(20, sPoint.y);
	sPoint = cLayout.GetEdgePoint(0, 1);
	AssertInt(130, sPoint.x);
	AssertInt(20, sPoint.y);

	//Laid out again, the same.
	cLayout.Layout();
	AssertInt(130, cLayout.GetPosition(1).x);
	AssertSize(2, cLayout.NumEdgePoints(1));

	//Each other direction.
	cLayout.SetDirection(GD_RightToLeft);
	cLayout.Layout();
	AssertInt(220, cLayout.GetPosition(0).x);
	AssertInt(130, cLayout.GetPosition(1).x);
	AssertInt(0, cLayout.GetPosition(2).x);
	AssertInt(220, cLayout.GetEdgePoint(0, 0).x);
	AssertInt(190, cLayout.GetEdgePoint(0, 1).x);

	cLayout.SetDirection(GD_TopToBottom);
	cLayout.Layout();
	AssertInt(0, cLayout.GetPosition(0).y);
	AssertInt(70, cLayout.GetPosition(1).y);
	AssertInt(120, cLayout.GetPosition(2).y);
	AssertInt(20, cLayout.GetPosition(1).x);
	AssertInt(100, cLayout.GetLayoutSize().x);
	AssertInt(160, cLayout.GetLayoutSize().y);
	AssertInt(50, cLayout.GetEdgePoint(0, 0).x);
	AssertInt(40, cLayout.GetEdgePoint(0, 0).y);

	cLayout.SetDirection(GD_BottomToTop);
	cLayout.Layout();
	AssertInt(120, cLayout.GetPosition(0).y);
	AssertInt(0, cLayout.GetPosition(2).y);

	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One node to three and the three to one: the three stacked across their
// layer without overlapping, the ends level with the middle one, nothing
// crossing.
//
//////////////////////////////////////////////////////////////////////////
void TestGraphLayoutFan(void)
{
	CGraphLayout	cLayout;
	size			i;

	cLayout.Init();
	cLayout.SetGaps(40, 20);
	cLayout.AddNode(80, 30);
	for (i = 0; i < 3; i++)
	{
		cLayout.AddNode(80, 30);
	}
	cLayout.AddNode(80, 30);
	for (i = 1; i <= 3; i++)
	{
		cLayout.AddEdge(0, i);
		cLayout.AddEdge(i, 4);
	}
	cLayout.Layout();

	AssertInt(0, cLayout.GetLayer(0));
	AssertInt(1, cLayout.GetLayer(2));
	AssertInt(2, cLayout.GetLayer(4));
	AssertSize(0, cLayout.CountCrossings());
	AssertGraphLayoutApart(&cLayout, 20);
	AssertInt(cLayout.GetPosition(2).y, cLayout.GetPosition(0).y);
	AssertInt(cLayout.GetPosition(2).y, cLayout.GetPosition(4).y);
	AssertInt(130, cLayout.GetLayoutSize().y);

	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Edges laid out crossing in the order they were added are uncrossed.
//
//////////////////////////////////////////////////////////////////////////
void TestGraphLayoutUncross(void)
{
	CGraphLayout	cLayout;

	cLayout.Init();
	cLayout.AddNode(50, 20);  //0 a
	cLayout.AddNode(50, 20);  //1 b
	cLayout.AddNode(50, 20);  //2 c, b's
	cLayout.AddNode(50, 20);  //3 d, a's
	cLayout.AddEdge(0, 3);
	cLayout.AddEdge(1, 2);
	cLayout.Layout();
	AssertSize(0, cLayout.CountCrossings());
	AssertTrue((cLayout.GetOrder(0) < cLayout.GetOrder(1)) == (cLayout.GetOrder(3) < cLayout.GetOrder(2)));
	AssertGraphLayoutApart(&cLayout, 20);
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A cycle: the edge back to its start is reversed, so the nodes still
// make three layers, and its line goes from its from node to its to node.
// An edge to itself has no line.
//
//////////////////////////////////////////////////////////////////////////
void TestGraphLayoutCycle(void)
{
	CGraphLayout	cLayout;
	SInt32Vec2		sFirst;
	SInt32Vec2		sLast;

	cLayout.Init();
	cLayout.SetGaps(40, 20);
	cLayout.AddNode(50, 20);
	cLayout.AddNode(50, 20);
	cLayout.AddNode(50, 20);
	cLayout.AddEdge(0, 1);
	cLayout.AddEdge(1, 2);
	cLayout.AddEdge(2, 0);
	cLayout.AddEdge(1, 1);
	cLayout.Layout();

	AssertFalse(cLayout.IsReversed(0));
	AssertFalse(cLayout.IsReversed(1));
	AssertTrue(cLayout.IsReversed(2));
	AssertFalse(cLayout.IsReversed(3));
	AssertInt(0, cLayout.GetLayer(0));
	AssertInt(1, cLayout.GetLayer(1));
	AssertInt(2, cLayout.GetLayer(2));
	AssertSize(0, cLayout.NumEdgePoints(3));

	//The reversed edge crosses the middle layer straight, a point either side of it, from the last node's left to the
	//first's right.
	AssertSize(4, cLayout.NumEdgePoints(2));
	AssertInt(cLayout.GetEdgePoint(2, 1).y, cLayout.GetEdgePoint(2, 2).y);
	AssertInt(50, cLayout.GetEdgePoint(2, 1).x - cLayout.GetEdgePoint(2, 2).x);
	sFirst = cLayout.GetEdgePoint(2, 0);
	sLast = cLayout.GetEdgePoint(2, 3);
	AssertInt(cLayout.GetPosition(2).x, sFirst.x);
	AssertInt(cLayout.GetPosition(0).x + 50, sLast.x);
	AssertGraphLayoutApart(&cLayout, 10);
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From the sources a source sits just before the nearest node it feeds,
// a node alone in the first layer, and a sink after the node that feeds
// it; from the sinks every sink is in the last layer, and a node alone.
//
//////////////////////////////////////////////////////////////////////////
void TestGraphLayoutRanking(void)
{
	CGraphLayout	cLayout;

	cLayout.Init();
	cLayout.AddNode(50, 20);  //0 out
	cLayout.AddNode(50, 20);  //1 near
	cLayout.AddNode(50, 20);  //2 middle
	cLayout.AddNode(50, 20);  //3 far
	cLayout.AddNode(50, 20);  //4 alone
	cLayout.AddNode(50, 20);  //5 a sink beside far
	cLayout.AddEdge(1, 0);
	cLayout.AddEdge(2, 0);
	cLayout.AddEdge(3, 2);
	cLayout.AddEdge(3, 5);
	cLayout.Layout();
	AssertInt(2, cLayout.GetLayer(0));
	AssertInt(1, cLayout.GetLayer(1));
	AssertInt(1, cLayout.GetLayer(2));
	AssertInt(0, cLayout.GetLayer(3));
	AssertInt(0, cLayout.GetLayer(4));
	AssertInt(1, cLayout.GetLayer(5));

	cLayout.SetRanking(GR_FromSinks);
	cLayout.Layout();
	AssertInt(2, cLayout.GetLayer(0));
	AssertInt(1, cLayout.GetLayer(1));
	AssertInt(1, cLayout.GetLayer(2));
	AssertInt(0, cLayout.GetLayer(3));
	AssertInt(2, cLayout.GetLayer(4));
	AssertInt(2, cLayout.GetLayer(5));
	AssertSize(2, cLayout.NumEdgePoints(1));
	AssertSize(4, cLayout.NumEdgePoints(3));
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The compiler page's flowchart (compiler/index.md): sixteen nodes, two
// back ends side by side, hand written sources joining at the assemblers
// and a library at the linker.  Nothing crosses or overlaps; the sources
// sit beside what they feed, so no edge is long.
//
//////////////////////////////////////////////////////////////////////////
void TestGraphLayoutCompiler(void)
{
	CGraphLayout	cLayout;
	size			i;
	size			uiEdge;

	enum { src, pp, parse, gen, fe, opt, be816, be64, asm816, asm64, hand, obj, lib, link, out, NUM };
	static const int32	aiHeights[NUM] = { 2, 1, 2, 4, 2, 2, 2, 2, 2, 2, 1, 1, 2, 1, 2 };
	static const int32	aiEdges[][2] = { { src, pp }, { pp, parse }, { parse, gen }, { gen, fe }, { fe, opt }, { opt, be816 }, { opt, be64 },
										 { be816, asm816 }, { be64, asm64 }, { hand, asm816 }, { hand, asm64 }, { asm816, obj }, { asm64, obj },
										 { lib, link }, { obj, link }, { link, out } };

	cLayout.Init();
	cLayout.SetGaps(40, 16);
	for (i = 0; i < NUM; i++)
	{
		cLayout.AddNode(120, 12 + 16 * aiHeights[i]);
	}
	uiEdge = 0;
	for (i = 0; i < sizeof(aiEdges) / sizeof(aiEdges[0]); i++)
	{
		uiEdge = cLayout.AddEdge(aiEdges[i][0], aiEdges[i][1]);
	}
	AssertSize(15, cLayout.NumEdges() - 1);
	cLayout.Layout();

	AssertSize(0, cLayout.CountCrossings());
	AssertGraphLayoutApart(&cLayout, 16);
	AssertInt(9, cLayout.GetLayer(link));
	AssertInt(10, cLayout.GetLayer(out));
	AssertInt(cLayout.GetLayer(be816), cLayout.GetLayer(be64));
	AssertInt(cLayout.GetLayer(asm816), cLayout.GetLayer(asm64));

	//The sources beside what they feed: the hand written sources beside the back ends, the library beside the objects.
	AssertInt(6, cLayout.GetLayer(hand));
	AssertInt(8, cLayout.GetLayer(lib));
	AssertInt(0, cLayout.GetLayer(src));
	AssertTrue(cLayout.GetOrder(be816) < cLayout.GetOrder(hand));
	AssertTrue(cLayout.GetOrder(hand) < cLayout.GetOrder(be64));
	for (i = 0; i < cLayout.NumEdges(); i++)
	{
		AssertSize(2, cLayout.NumEdgePoints(i));
	}
	AssertInt(cLayout.GetPosition(out).x, cLayout.GetEdgePoint(uiEdge, 1).x);
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestGraphLayout(void)
{
	BeginTests();

	TestGraphLayoutChain();
	TestGraphLayoutFan();
	TestGraphLayoutUncross();
	TestGraphLayoutCycle();
	TestGraphLayoutRanking();
	TestGraphLayoutCompiler();

	TestStatistics();
}

