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
#ifndef __SOCKET_LINUX_H__
#define __SOCKET_LINUX_H__
#include "PrimitiveTypes.h"


#define INVALID_SOCKET_DESCRIPTOR	-1


//A socket's descriptor in its handle's bytes (CSocket's maSocket).  Defined in Socket_Linux.cpp.
int&	SocketHandle(uint8* puiSocket);

//A program this one starts doesn't get the socket (CListenSocket's: a port listened on, and the connections it takes).
void	SetSocketNotInherited(int iSocket);


#endif // __SOCKET_LINUX_H__

