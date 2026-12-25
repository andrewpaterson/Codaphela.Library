## [`CListenSocket`]

A TCP socket that waits for connections on a port.  It binds a listening socket to the port and takes the
connections that come in, in one of two ways:

- Listen accepts one connection into the listen socket itself, which is a [`CSocket`], and stops listening: a server
  for one client, which then sends and receives through the same object.  Nothing uses this way.
- Accept accepts a connection into another [`CSocket`] and goes on listening, so it can be called again for the next.
  It gives up if none comes in the time given.  The HCP65 emulator's debugger and ThreadLib's [`CNetworkConnection`]
  use this.

Init binds one address, `127.0.0.1` for this machine alone, and is listening when it returns, so a connection made
before Accept is called waits its turn.  An address of NULL binds every address the machine has, so the port is open
to the network.  A port of 0 lets the system choose a free one, and GetPort says which.

It is IPv4 only.  On Linux the port is bound with `#!text SO_REUSEADDR`, so a port used a moment ago can be bound
again; Windows allows that without it.  Init and Kill aren't virtual: they are this class's own.

A program this one starts gets neither the listening socket nor a connection Accept took.  If it did, the port would
stay listened on after this program ended, for as long as the other ran, and nothing would answer what connected.

### [`CListenSocket::maListenSocket`]

The system's listening socket, bound to the port: a file descriptor on Linux, a `#!text SOCKET` on Windows.  Bind
sets it, and CloseListenSocket closes it and sets it to none.  The connection Listen accepts is the other one,
[`CSocket::maSocket`].

### [`CListenSocket::mbListening`]

Whether Listen has accepted a connection into this socket.  Bind clears it and Listen sets it.  Kill reads it: it
shuts down the sending side of that connection before closing it.

### [`CListenSocket::mbAccepting`]

Whether the system has been told to listen on the listening socket.  StartListening sets it, so that it asks only
once; Bind clears it.

### [`CListenSocket::Init`]

Initialises the socket, binds its listening socket to the address and port (Bind) and starts listening
(StartListening).

When it fails the port's text has still been initialised: Kill frees it, and is safe to call.

- `szAddress`: the address to listen on, as text, for example `127.0.0.1` for the loopback network; NULL for every
  address of the machine, which opens the port to the network.
- `iPort`: the port; 0 for one of the system's choosing.
- Returns: false, with an error logged, if the address can't be looked up, the port can't be bound (it is in use,
  say), or the system won't listen.

### [`CListenSocket::Kill`]

Closes the listening socket.  If Listen accepted a connection that is still open, it shuts down its sending side,
so the other end reads to the end of what was sent, and then closes it and frees the port's text
([`CSocket::Kill`]).  Connections given to other sockets by Accept are theirs to close.

### [`CListenSocket::Listen`]

Waits for one connection and accepts it into this socket, then closes the listening socket.  It waits as long as it
takes: there is no timeout.  Afterwards this object is the connection: use Send and Receive on it.  GetPort returns 0
from then on, and Listen and Accept fail, as nothing is bound any more.  Nothing calls it, and no test covers it.

- Returns: false, with an error logged, if the system won't listen or the accept fails; the listening socket is
  closed then too.

### [`CListenSocket::Accept`]

Waits up to iTimeoutMilliseconds for a connection, accepts it into pcConnection, and keeps listening for more.  A
connection that came in before the call is accepted at once.

- `pcConnection`: the socket to give the connection to.  It must be initialised and not open: the connection it has
  isn't closed, only replaced.
- `iTimeoutMilliseconds`: how long to wait for a connection; 0 only looks; [`SOCKET_WAIT_FOREVER`] (-1), or any other
  negative time, waits until one comes.
- Returns: false if no connection comes in time or the wait itself fails, which log nothing; false with an error logged
  if the listening socket isn't bound (after Listen, or a failed Init) or the system's listen or accept fails.

### [`CListenSocket::GetPort`]

Asks the system which port the listening socket is bound to, which is how a caller that asked for port 0 learns
the port it got.

- Returns: the port; 0 if the listening socket is closed or was never bound.

### [`CListenSocket::Bind`]

Initialises the socket ([`CSocket::Init`]), with no connection and not listening, then makes the listening socket
and binds it to the address and port.  Init calls it.

- `szAddress`: the address to bind; NULL for every address of the machine.
- Returns: false, with an error logged, if the address can't be looked up or the socket can't be made or bound.

### [`CListenSocket::StartListening`]

Tells the system to listen on the listening socket, with the longest queue of waiting connections the system
allows, unless it has been told already.

- Returns: false, with an error logged, if the system refuses.

### [`CListenSocket::CloseListenSocket`]

Closes the listening socket if it is open: connections that haven't been accepted are refused from then on.
Connections already accepted aren't touched.
