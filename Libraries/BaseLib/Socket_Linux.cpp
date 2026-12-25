/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifdef LINUX_GNU
#include <string.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include "Logger.h"
#include "LinuxError.h"
#include "Chars.h"
#include "Socket.h"
#include "Socket_Linux.h"


static_assert(sizeof(int) <= SOCKET_HANDLE_SIZE, "SOCKET_HANDLE_SIZE is too small for a socket descriptor.");


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int& SocketHandle(uint8* puiSocket)
{
	return *(int*)puiSocket;
}


//////////////////////////////////////////////////////////////////////////
//
// Otherwise a program started while it is open keeps it: a port stays
// listened on after this process has ended, by one that never answers.
//
//////////////////////////////////////////////////////////////////////////
void SetSocketNotInherited(int iSocket)
{
	fcntl(iSocket, F_SETFD, FD_CLOEXEC);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSocket::Init(int iPort)
{
	mszPortNumber.Init();
	mszPortNumber.Append(iPort);
	SocketHandle(maSocket) = INVALID_SOCKET_DESCRIPTOR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSocket::Kill(void)
{
	Close();
	mszPortNumber.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSocket::Close(void)
{
	int		iSocket;

	iSocket = SocketHandle(maSocket);
	if (iSocket != INVALID_SOCKET_DESCRIPTOR)
	{
		close(iSocket);
		SocketHandle(maSocket) = INVALID_SOCKET_DESCRIPTOR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSocket::IsOpen(void)
{
	return SocketHandle(maSocket) != INVALID_SOCKET_DESCRIPTOR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CSocket::Receive(void* pvBuffer, int iBufferLength)
{
	ssize_t		iResult;

	do
	{
		iResult = recv(SocketHandle(maSocket), pvBuffer, iBufferLength, 0);
	}
	while ((iResult < 0) && (errno == EINTR));
	if (iResult < 0)
	{
		gcLogger.Error2(__METHOD__, " recv failed [", LastSocketErrorToString(), "].", NULL);
		return SOCKET_RESULT_ERROR;
	}
	else
	{
		return (int)iResult;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CSocket::Send(void* pvBuffer, int iBufferLength)
{
	ssize_t		iSendResult;

	//MSG_NOSIGNAL stops a closed connection raising SIGPIPE (which kills the process) instead of returning an error like Windows.
	do
	{
		iSendResult = send(SocketHandle(maSocket), pvBuffer, iBufferLength, MSG_NOSIGNAL);
	}
	while ((iSendResult < 0) && (errno == EINTR));
	if (iSendResult < 0)
	{
		gcLogger.Error2(__METHOD__, " send failed [", LastSocketErrorToString(), "].", NULL);
		return SOCKET_RESULT_ERROR;
	}
	else
	{
		return (int)iSendResult;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//
// Moves past what a recv or send did.  False ends the transfer: an error, or
// a recv's 0, the other end closing the connection.  A signal in the middle
// is neither, and is tried again.
//
//////////////////////////////////////////////////////////////////////////
static bool StepOverTransferred(ssize_t iResult, uint8** ppuiBuffer, int* piLength)
{
	if (iResult > 0)
	{
		*ppuiBuffer += iResult;
		*piLength -= (int)iResult;
		return true;
	}
	return (iResult < 0) && (errno == EINTR);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSocket::ReceiveAll(void* pvBuffer, int iLength)
{
	ssize_t		iResult;
	uint8*		pucBuffer;

	pucBuffer = (uint8*)pvBuffer;
	while (iLength > 0)
	{
		iResult = recv(SocketHandle(maSocket), pucBuffer, iLength, 0);
		if (!StepOverTransferred(iResult, &pucBuffer, &iLength))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSocket::SendAll(void* pvBuffer, int iLength)
{
	ssize_t		iResult;
	uint8*		pucBuffer;

	pucBuffer = (uint8*)pvBuffer;
	while (iLength > 0)
	{
		iResult = send(SocketHandle(maSocket), pucBuffer, iLength, MSG_NOSIGNAL);
		if (!StepOverTransferred(iResult, &pucBuffer, &iLength))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What has arrived, up to iBufferLength bytes of it, without waiting.
// False if the other end has closed the connection or it has failed.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: recv and send, whose buffers and ends differ (nothing received is the other end closed).
bool CSocket::ReceiveNow(void* pvBuffer, int iBufferLength, int* piReceived)
{
	ssize_t		iResult;

	*piReceived = 0;
	do
	{
		iResult = recv(SocketHandle(maSocket), pvBuffer, iBufferLength, MSG_DONTWAIT);
	}
	while ((iResult < 0) && (errno == EINTR));
	if (iResult > 0)
	{
		*piReceived = (int)iResult;
		return true;
	}
	return (iResult < 0) && ((errno == EAGAIN) || (errno == EWOULDBLOCK));
}


//////////////////////////////////////////////////////////////////////////
//
// What the system has room for, without waiting.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: see ReceiveNow.
bool CSocket::SendNow(const void* pvBuffer, int iLength, int* piSent)
{
	ssize_t		iResult;

	*piSent = 0;
	do
	{
		iResult = send(SocketHandle(maSocket), pvBuffer, iLength, MSG_NOSIGNAL | MSG_DONTWAIT);
	}
	while ((iResult < 0) && (errno == EINTR));
	if (iResult >= 0)
	{
		*piSent = (int)iResult;
		return true;
	}
	return (errno == EAGAIN) || (errno == EWOULDBLOCK);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSocket::SetNoDelay(bool bNoDelay)
{
	int		iNoDelay;

	iNoDelay = bNoDelay ? 1 : 0;
	return setsockopt(SocketHandle(maSocket), IPPROTO_TCP, TCP_NODELAY, &iNoDelay, sizeof(iNoDelay)) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CSocket::WaitForData(int iTimeoutMilliseconds)
{
	struct pollfd	sPoll;
	int				iResult;

	sPoll.fd = SocketHandle(maSocket);
	sPoll.events = POLLIN;
	sPoll.revents = 0;
	do
	{
		iResult = poll(&sPoll, 1, iTimeoutMilliseconds);
	}
	while ((iResult < 0) && (errno == EINTR));

	if (iResult > 0)
	{
		return SOCKET_WAIT_READY;
	}
	else if (iResult == 0)
	{
		return SOCKET_WAIT_TIMEOUT;
	}
	else
	{
		return SOCKET_WAIT_ERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* LastSocketErrorToString(void)
{
	return LinuxErrorCodeToString(errno);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SocketsInit(void)
{
	//Linux sockets need no initialisation.
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SocketsKill(void)
{
}


#endif // LINUX_GNU
