## [`CSocket`]

A TCP connection: sends and receives of bytes, those that wait and those that don't.  A plain CSocket doesn't make a
connection itself.  The two classes under it are the two ways of getting one: a [`CConnectSocket`] connects to a
server, and a [`CListenSocket`] waits for one to come in.  [`CListenSocket::Accept`] also fills a plain CSocket, or
the CSocket part of a CConnectSocket, with a connection it accepted, which is how ThreadLib's [`CNetworkConnection`]
is either end.

How it is driven: a program calls [`SocketsInit`] once before any socket and [`SocketsKill`] at its end (they start
and end Windows' sockets, and do nothing on Linux).  A socket is initialised with its port, gets its connection,
sends and receives, and is killed, which closes it.

Receive waits for bytes and Send for room.  WaitForData waits with a timeout for a Receive that wouldn't block.  A
thread that mustn't wait, such as one that draws a window, calls ReceiveNow and SendNow, which move only the bytes they
can at once.  Receive and Send move what the system will in one call and log an error when they fail;
ReceiveAll and SendAll go on until every byte has moved and log nothing.  A send on a connection the other end has
closed returns an error on both hosts: on Linux the signal that would end the program is turned off for the call
(`#!text MSG_NOSIGNAL`).  [`LastSocketErrorToString`] gives the system's words for the last failure on the thread.

The system's socket is kept in maSocket, so the header includes none of the system's.  The files are
`Socket_Linux.cpp` and `Socket_Windows.cpp`: sockets aren't built for the HCP65, and a program there that calls
one doesn't link.

What isn't done: nothing is encrypted and no one is asked who they are; lengths are `#!text int`s; there is no
receive with a timeout but WaitForData then Receive; and Close just closes, with no orderly shutdown first.

### [`CSocket::mszPortNumber`]

The port as decimal text, the form the system's address lookup takes.  Init sets it and Kill frees it.
[`CConnectSocket::Connect`] and [`CListenSocket::Bind`] read it; a socket filled by
[`CListenSocket::Accept`] never does.

### [`CSocket::maSocket`]

The system's socket for the connection: a file descriptor on Linux (-1 for none), a `#!text SOCKET` on Windows.
It is [`SOCKET_HANDLE_SIZE`] (8) bytes, checked against each system's type when its file is compiled.  Init sets it
to none; the derived classes set it when they get a connection, and Close sets it back to none.

### [`CSocket::Init`]

Initialises the socket with its port and no connection.

- `iPort`: the port, kept as text for a derived class to connect or bind to; a socket that will be given to
  [`CListenSocket::Accept`] can pass anything.

### [`CSocket::Kill`]

Closes the connection if there is one and frees the port's text.

### [`CSocket::Close`]

Closes the connection, if there is one: the other end's next receive finds it closed.  The socket can be given
another connection afterwards.  It doesn't free the port's text; Kill does.

### [`CSocket::IsOpen`]

Whether the socket has a connection of the system's.  It says nothing of the other end: a connection the other
end has closed stays open here until Close.

### [`CSocket::Receive`]

Receives up to iBufferLength bytes into pvBuffer, waiting until at least one has come.  It returns as soon as it
has some, which may be fewer than asked for.  A signal that interrupts the wait doesn't end it.

- Returns: how many bytes it received; 0 if the other end has closed the connection;
  [`SOCKET_RESULT_ERROR`] (-1), with an error logged, if the receive failed or the socket has no connection.

### [`CSocket::Send`]

Sends up to iBufferLength bytes from pvBuffer, waiting for room if the system has none.  It may send fewer than
asked for: SendAll sends them all.

- Returns: how many bytes it sent; [`SOCKET_RESULT_ERROR`] (-1), with an error logged, if the send failed, as it
  does once the other end has closed.

### [`CSocket::ReceiveAll`]

Receives exactly iLength bytes into pvBuffer, calling the system's receive until they have all come.  On Linux it
tries again when a signal interrupts it.  When it fails, some bytes may have been received and written to
pvBuffer; how many isn't said.  It logs nothing.

- Returns: false if the connection fails or the other end closes it before every byte has come.

### [`CSocket::SendAll`]

Sends exactly iLength bytes from pvBuffer, calling the system's send until they have all gone.  On Linux it tries
again when a signal interrupts it.  It logs nothing.

- Returns: false if the connection fails or is closed before every byte is sent.

### [`CSocket::ReceiveNow`]

Receives up to iBufferLength bytes that have arrived into pvBuffer, and doesn't wait for any.  What the other end sent
before it closed is received first, over as many calls as it takes, and the call after that returns false.  It logs
nothing.

On Windows, which has no way to ask for one call that doesn't wait, it makes the socket one that never does and puts
it back after, so another thread mustn't be using the socket.

- `piReceived`: set to how many bytes it received; 0 if none have arrived.
- Returns: false if the other end has closed the connection or it has failed.

### [`CSocket::SendNow`]

Sends as many of iLength bytes from pvBuffer as the system has room for, and doesn't wait for more room.  The caller
sends the rest later, from where it stopped, or gives up.  It logs nothing.  On Windows it changes how the socket waits
for the length of the call, as ReceiveNow does.

- `piSent`: set to how many bytes it sent; 0 if there is no room.
- Returns: false if the connection has failed, as it has once the other end has closed.

### [`CSocket::SetNoDelay`]

Sets whether small writes are sent at once (`#!text TCP_NODELAY`) or held back briefly to be joined with the next.
Code that sends short messages and waits for each one's answer turns the delay off, as
[`CNetworkConnection`] does.

- `bNoDelay`: true to send at once.
- Returns: false if the system refused, as it does for a socket with no connection.

### [`CSocket::WaitForData`]

Waits until a Receive wouldn't block, or the time runs out.  Ready doesn't mean bytes: it is also ready when the
other end has closed, and Receive then returns 0.

- `iTimeoutMilliseconds`: how long to wait; 0 only looks; [`SOCKET_WAIT_FOREVER`] (-1) waits until something
  happens.  Linux treats any negative time as for ever; the Windows code waits for ever only for -1 and passes
  another negative time on to the system as it is.
- Returns: [`SOCKET_WAIT_READY`] (1), [`SOCKET_WAIT_TIMEOUT`] (0) or [`SOCKET_WAIT_ERROR`] (-1).
