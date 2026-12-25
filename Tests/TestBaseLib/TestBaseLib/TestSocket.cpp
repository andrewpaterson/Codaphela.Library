#ifdef LINUX_GNU
#include <fcntl.h>
#endif
#include <stdlib.h>
#include "BaseLib/ConnectSocket.h"
#include "BaseLib/ListenSocket.h"
#ifdef LINUX_GNU
#include "BaseLib/Socket_Linux.h"
#endif
#include "TestLib/Assert.h"


#define SOCKET_TEST_WAIT	5000		//Milliseconds for something that is coming.
#define SOCKET_TEST_FILL	(256 KB)	//Sent at a time to a connection that isn't read.


//////////////////////////////////////////////////////////////////////////
//
// A connection between two sockets of this process, on a port the system
// chooses.
//
//////////////////////////////////////////////////////////////////////////
static void ConnectTestSockets(CListenSocket* pcListen, CConnectSocket* pcClient, CSocket* pcServer)
{
	AssertTrue(pcListen->Init("127.0.0.1", 0));
	AssertTrue(pcListen->GetPort() > 0);

	//Nothing has connected: not waited for.
	pcServer->Init(0);
	AssertFalse(pcListen->Accept(pcServer, 0));
	AssertFalse(pcServer->IsOpen());

	pcClient->Init("127.0.0.1", pcListen->GetPort());
	AssertTrue(pcClient->Connect());
	AssertTrue(pcListen->Accept(pcServer, SOCKET_TEST_WAIT));
	AssertTrue(pcServer->IsOpen());
}


//////////////////////////////////////////////////////////////////////////
//
// ReceiveNow gives what has come and says nothing has when nothing has,
// without waiting; what came before the other end closed is still given,
// and only then is the connection said to be closed.
//
//////////////////////////////////////////////////////////////////////////
void TestSocketReceiveNow(void)
{
	CListenSocket	cListen;
	CConnectSocket	cClient;
	CSocket			cServer;
	char			szHello[] = "Hello";
	char			szDest[16];
	int				iReceived;

	ConnectTestSockets(&cListen, &cClient, &cServer);
	iReceived = -1;
	AssertTrue(cServer.ReceiveNow(szDest, sizeof(szDest), &iReceived));
	AssertInt(0, iReceived);

	AssertTrue(cClient.SendAll(szHello, 6));
	AssertInt(SOCKET_WAIT_READY, cServer.WaitForData(SOCKET_TEST_WAIT));
	AssertTrue(cServer.ReceiveNow(szDest, 2, &iReceived));
	AssertInt(2, iReceived);
	AssertTrue(cServer.ReceiveNow(&szDest[2], sizeof(szDest) - 2, &iReceived));
	AssertInt(4, iReceived);
	AssertString("Hello", szDest);
	AssertTrue(cServer.ReceiveNow(szDest, sizeof(szDest), &iReceived));
	AssertInt(0, iReceived);

	//The calls that wait still do after one that doesn't.
	AssertInt(SOCKET_WAIT_TIMEOUT, cServer.WaitForData(0));
	AssertTrue(cClient.SendAll(szHello, 6));
	AssertTrue(cServer.ReceiveAll(szDest, 6));

	AssertTrue(cClient.SendAll(szHello, 6));
	cClient.Close();
	AssertInt(SOCKET_WAIT_READY, cServer.WaitForData(SOCKET_TEST_WAIT));
	AssertTrue(cServer.ReceiveNow(szDest, sizeof(szDest), &iReceived));
	AssertInt(6, iReceived);
	AssertInt(SOCKET_WAIT_READY, cServer.WaitForData(SOCKET_TEST_WAIT));
	AssertFalse(cServer.ReceiveNow(szDest, sizeof(szDest), &iReceived));
	AssertInt(0, iReceived);

	cServer.Kill();
	cClient.Kill();
	cListen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// SendNow to a connection nothing reads fills what the system holds and
// then says there is no room, without waiting; there is room again once
// some is read, and every byte arrives in order.
//
//////////////////////////////////////////////////////////////////////////
void TestSocketSendNow(void)
{
	CListenSocket	cListen;
	CConnectSocket	cClient;
	CSocket			cServer;
	uint8*			pauiFill;
	uint8*			pauiDest;
	int				iSent;
	int				iReceived;
	int64			iTotalSent;
	int64			iTotalReceived;
	int64			iWrong;
	int				i;

	ConnectTestSockets(&cListen, &cClient, &cServer);
	pauiFill = (uint8*)malloc(SOCKET_TEST_FILL);
	pauiDest = (uint8*)malloc(SOCKET_TEST_FILL);

	//Each byte is its place in all that was sent, so what is sent starts where the last stopped.
	iTotalSent = 0;
	for (;;)
	{
		for (i = 0; i < SOCKET_TEST_FILL; i++)
		{
			pauiFill[i] = (uint8)((iTotalSent + i) % 251);
		}
		AssertTrue(cServer.SendNow(pauiFill, SOCKET_TEST_FILL, &iSent));
		if (iSent == 0)
		{
			break;
		}
		iTotalSent += iSent;
	}
	AssertTrue(iTotalSent > 0);

	iTotalReceived = 0;
	iWrong = 0;
	while ((iTotalReceived < iTotalSent) && (cClient.WaitForData(SOCKET_TEST_WAIT) == SOCKET_WAIT_READY) && cClient.ReceiveNow(pauiDest, SOCKET_TEST_FILL, &iReceived))
	{
		for (i = 0; i < iReceived; i++)
		{
			iWrong += (pauiDest[i] != (uint8)((iTotalReceived + i) % 251)) ? 1 : 0;
		}
		iTotalReceived += iReceived;
	}
	AssertLong(iTotalSent, iTotalReceived);
	AssertLong(0, iWrong);
	AssertTrue(cServer.SendNow("More", 5, &iSent));
	AssertInt(5, iSent);

	free(pauiDest);
	free(pauiFill);
	cServer.Kill();
	cClient.Kill();
	cListen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A send to a connection that has gone fails, and doesn't end the process.
// The first can be taken before the system knows.
//
//////////////////////////////////////////////////////////////////////////
void TestSocketSendNowClosed(void)
{
	CListenSocket	cListen;
	CConnectSocket	cClient;
	CSocket			cServer;
	int				iSent;
	int				i;
	bool			bSent;

	ConnectTestSockets(&cListen, &cClient, &cServer);
	cClient.Close();
	AssertInt(SOCKET_WAIT_READY, cServer.WaitForData(SOCKET_TEST_WAIT));
	bSent = true;
	for (i = 0; bSent && (i < 100); i++)
	{
		bSent = cServer.SendNow("Hello", 6, &iSent);
		cServer.WaitForData(20);
	}
	AssertFalse(bSent);
	AssertInt(0, iSent);

	cServer.Kill();
	cClient.Kill();
	cListen.Kill();
}


#ifdef LINUX_GNU
//////////////////////////////////////////////////////////////////////////
//
// The descriptor of the port it listens on.
//
//////////////////////////////////////////////////////////////////////////
class CTestListenSocket : public CListenSocket
{
public:
	int GetDescriptor(void) { return SocketHandle(maListenSocket); }
};
#endif // LINUX_GNU


//////////////////////////////////////////////////////////////////////////
//
// A program started while a port is listened on gets neither it nor
// either end of a connection it took.
//
//////////////////////////////////////////////////////////////////////////
void TestSocketNotInherited(void)
{
#ifdef LINUX_GNU
	CTestListenSocket	cListen;
	CConnectSocket		cClient;
	CSocket				cServer;

	ConnectTestSockets(&cListen, &cClient, &cServer);
	AssertInt(FD_CLOEXEC, fcntl(cListen.GetDescriptor(), F_GETFD) & FD_CLOEXEC);
	AssertInt(FD_CLOEXEC, fcntl(SocketHandle(cServer.maSocket), F_GETFD) & FD_CLOEXEC);
	AssertInt(FD_CLOEXEC, fcntl(SocketHandle(cClient.maSocket), F_GETFD) & FD_CLOEXEC);

	cServer.Kill();
	cClient.Kill();
	cListen.Kill();
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
// Listen makes its socket the connection it takes, stops listening, and a
// program started then doesn't get the connection.  The client connects
// first, to a port an Accept that didn't wait has begun listening on, so
// Listen has nothing to wait for.
//
//////////////////////////////////////////////////////////////////////////
void TestSocketListen(void)
{
	CListenSocket	cListen;
	CConnectSocket	cClient;
	CSocket			cNone;
	char			szHello[] = "Hello";
	char			szDest[6];

	AssertTrue(cListen.Init("127.0.0.1", 0));
	cNone.Init(0);
	AssertFalse(cListen.Accept(&cNone, 0));
	cClient.Init("127.0.0.1", cListen.GetPort());
	AssertTrue(cClient.Connect());

	AssertTrue(cListen.Listen());
	AssertTrue(cListen.IsOpen());
	AssertInt(0, cListen.GetPort());
#ifdef LINUX_GNU
	AssertInt(FD_CLOEXEC, fcntl(SocketHandle(cListen.maSocket), F_GETFD) & FD_CLOEXEC);
#endif // LINUX_GNU

	AssertTrue(cClient.SendAll(szHello, 6));
	AssertTrue(cListen.ReceiveAll(szDest, 6));
	AssertString("Hello", szDest);

	cNone.Kill();
	cClient.Kill();
	cListen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSocket(void)
{
	BeginTests();
	AssertTrue(SocketsInit());

	TestSocketReceiveNow();
	TestSocketSendNow();
	TestSocketSendNowClosed();
	TestSocketNotInherited();
	TestSocketListen();

	SocketsKill();
	TestStatistics();
}

