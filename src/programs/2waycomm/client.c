#include "client.h"
#include "shared.h"

#include <string.h>

bool verify_server( Socket* socket, const Name* name, Name* their_name, const Password* password )
{
	Block verification_block = SERVER_BLOCK;
	VerificationHeader ours = { .block = CLIENT_BLOCK };
	VerificationHeader theirs;

	memcpy( &( ours.name ), name, sizeof( Name ) );

	if ( !verified_send( socket, &ours, sizeof( ours ) ) ) return false;

	if ( !verified_receive( socket, &theirs, sizeof( theirs ) ) ) return false;

	if ( memcmp( theirs.block, verification_block, sizeof( Block ) ) != 0 ) return false;

	memcpy( their_name, &( theirs.name ), sizeof( Name ) );

	char response;

	if ( !verified_receive( socket, &response, VERIFICATION_FOLLOW_UP_LENGTH ) || response == VERIFICATION_FAILED ) return false;

	if ( response == VERIFICATION_PASSWORD_REQUIRED )
	{
		Password typed_password;

		if ( !password )
		{
			printf( "Server requires a password and none was provided, please input the password: " );
			gets_s( typed_password, sizeof( Password ) );

			password = &typed_password;
		}

		if ( !verified_send( socket, password, strlen( password ) ) ) return false;

		if ( !verified_receive( socket, &response, VERIFICATION_FOLLOW_UP_LENGTH ) ) return false;
	}

	return response == VERIFICATION_SUCCESS;
}

void user_handler();
void inbound_handler();
void outbound_handler();

void handle_communication( Socket* socket, const Name* room )
{

}

Result client( const char* host, const char* port, const Name* name, const Password* password )
{
	Socket* socket = get_socket();

	SocketAddressList addresses = socket_address_query( SOCKET_TYPE, host, port );

	if ( addresses.count == 0 )
	{
		puts( "Unable to find any host with the given address." );
		return ResultBadArg;
	}

	Name room;

	for ( SocketAddressNode* current = addresses.head; current; current = current->next )
	{
		if ( socket_connect( socket, &( current->data ) ) && verify_server( socket, name, &room, password ) )
		{
			handle_communication( socket, room );
			return ResultSuccess;
		}
	}

	puts( "No host at the provided address was a session we could join." );
	return ResultFailure;
}
