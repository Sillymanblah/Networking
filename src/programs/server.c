#include "shared.h"

#include <stdbool.h>
#include <string.h>
#include <stdio.h>

char buffer[ 10000 ];

int main()
{
	Socket* socket = socket_open( SocketTypeIPv4 );
	if ( !socket )
	{
		puts( "Failed to open a socket..." );
		return -1;
	}

	if ( !socket_bind( socket, &address ) )
	{
		socket_close( socket );
		puts( "Socket failed to bind to the address." );
		return -2;
	}

	if ( !socket_listen( socket, 3 ) )
	{
		socket_close( socket );
		puts( "Socket failed to listen on the address." );
		return -3;
	}

	bool done = false;
	while ( !done )
	{
		Socket* client = socket_accept( socket );
		if ( !client )
		{
			puts( "Socket `accept` function failed..." );
			continue;
		}

		size_t bytes = socket_receive( client, buffer, sizeof( buffer ) );

		printf( "Recieved \"%0.*s\" from the client, repeating it back...", (int) bytes, buffer );

		done = strcmp( buffer, "exit" ) == 0;

		if ( socket_send( client, buffer, bytes ) != bytes )
			puts( "Failed to send message back to client!" );

		if ( !socket_close( client ) )
		{
			puts( "Failed to close the socket; repeated failures will cause a memory overload!\nAborting..." );
			return -4;
		}
	}

	puts( "Recieved a shutdown command from a client...\nStopping server...\n" );

	return 0;
}