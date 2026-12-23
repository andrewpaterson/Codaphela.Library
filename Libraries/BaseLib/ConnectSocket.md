## [`CConnectSocket`]

A TCP connection made to a server by name and port.  It is a [`CSocket`] with the server's name: Init keeps the
name and port, Connect makes the connection, and from then on it is used as any CSocket is (Send, Receive, Close).
ThreadLib's [`CNetworkConnection`] holds one for either end of its connection: the end that connects calls Connect,
and the end that listens has [`CListenSocket::Accept`] fill it.

Init and Kill aren't virtual: they are this class's own, and call [`CSocket`]'s.

### [`CConnectSocket::mszServer`]

The server's name or address as text, which Connect looks up.  Init copies it and Kill frees it.

### [`CConnectSocket::Init`]

Initialises the socket with the server and port to connect to, and no connection.  Nothing is looked up or
connected until Connect.

- `szServer`: the server's name (`localhost`, a host name) or its address as text, IPv4 or IPv6; it is copied.
- `iPort`: the server's port.

### [`CConnectSocket::Kill`]

Frees the server's name, closes the connection if there is one, and frees the port's text ([`CSocket::Kill`]).

### [`CConnectSocket::Connect`]

Connects to the server.  It asks the system for the name's addresses, of either family, and tries each in turn
until one answers; the first that does is the connection.  It waits as long as the system does for each: there is
no timeout of its own.

It doesn't close a connection the socket already has: call Close first, or the old connection's socket is lost
without being closed.  If the system can't make a socket for one of the addresses, it stops there and fails
without trying the rest.

- Returns: false, with an error logged that names the server, the port and the last address's failure, if the name
  can't be looked up or no address answers.
