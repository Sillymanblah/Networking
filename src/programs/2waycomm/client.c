#include "client.h"
#include "shared.h"
#include "default.h"

#include <string.h>
#include <malloc.h>
#include <threads.h>

bool verify_server( Socket* socket, const Name* user, Name* their_name, const Password* password )
{
	Block verification_block = SERVER_BLOCK;
	VerificationHeader ours = { .block = CLIENT_BLOCK };
	VerificationHeader theirs;

	memcpy( &( ours.name ), user, sizeof( Name ) );

	if ( !socket_verified_send( socket, &ours, sizeof( ours ) ) ) return false;

	if ( !socket_verified_receive( socket, &theirs, sizeof( theirs ) ) ) return false;

	if ( memcmp( theirs.block, verification_block, sizeof( Block ) ) != 0 ) return false;

	memcpy( their_name, &( theirs.name ), sizeof( Name ) );

	char response;

	if ( !socket_verified_receive( socket, &response, VERIFICATION_FOLLOW_UP_LENGTH ) ) return false;

	if ( response == VERIFICATION_PASSWORD_REQUIRED )
	{
		Password typed_password;

		if ( !password )
		{
			printf( "Server requires a password and none was provided, please input the password: " );
			gets_s( typed_password, sizeof( Password ) );

			password = &typed_password;
		}

		if ( !socket_verified_send( socket, password, strlen( *password ) + 1 ) ) return false;

		if ( !socket_verified_receive( socket, &response, VERIFICATION_FOLLOW_UP_LENGTH ) ) return false;
	}

	return response == VERIFICATION_SUCCESS;
}

typedef struct ChatMessage
{
	size_t length;
	UserMessage* message;
} ChatMessage;

define_list( ChatMessage )

static ChatMessageList message_history = empty_ll();
static mtx_t lock;

typedef struct MessageBuilder
{
	char* buffer;
	size_t length;
	size_t size;
} MessageBuilder;

static MessageBuilder current_message;

#define MESSAGE_SIZE_INCREMENT 100

int inbound_handler( Socket* socket )
{
	Packet data;
	while ( socket_receive_packet( socket, &data ) );
	{
		ChatMessage message = { .length = data.length, .message = (UserMessage*)( data.data ) };

		ll_append_data( &message_history, &message );
	}

	return 0;
}

void user_handler( Socket* socket )
{
	current_message.size = MESSAGE_SIZE_INCREMENT;
	current_message.buffer = malloc( current_message.size );

	do
	{
		char next;
		while ( ( next = getchar() ) != '\n' )
		{
			if ( current_message.length == current_message.size )
			{
				char* new_buffer = realloc( current_message.buffer, current_message.size += MESSAGE_SIZE_INCREMENT );

				if ( !new_buffer )
				{
					puts( "Program ran out of memory!" );
					free( current_message.buffer );
					return;
				}

				current_message.buffer = new_buffer;
			}

			current_message.buffer[ current_message.length++ ] = next;
		}

		if ( !socket_verified_send( socket, current_message.buffer, current_message.length ) )
		{
			puts( "Failed to send a message to the server..." );
			free( current_message.buffer );
			return;
		}

		current_message.length = 0;
	}
	while ( true );

	// free( current_message.buffer );
}

void handle_communication( Socket* socket, const Name* room )
{
	thrd_t listener;

	printf( "Room: \"%s\"", *room );

	thrd_create( &listener, inbound_handler, socket );

	user_handler( socket );
}

Result client( const char* host, const char* port, const char* name, const char* password )
{
	Name user;
	Password server_password;
	char* retrieved_host;

	if ( !get_name( "username", &user, name ) )
	{
		puts( "No name given for the user, cancelling..." );
		return ResultBadArg;
	}

	if ( !host )
	{
		puts( "No hostname was provided, please type in the name or address of the server you wish to connect to." );

		size_t count = 0;
		size_t cap = 20;
		retrieved_host = malloc( cap );
		if ( !retrieved_host )
		{
			puts( "Ran out of memory while trying to retrieve hostname from user." );
			return ResultOutOfMemory;
		}

		char c;
		while ( ( c = getchar() ) != '\n' && c != EOF )
		{
			retrieved_host[ count++ ] = c;
			if ( count == cap )
			{
				cap *= 2;
				char* new_buffer = realloc( retrieved_host, cap );
				if ( !new_buffer )
				{
					free( retrieved_host );
					puts( "Ran out of memory while trying to retrieve hostname from user." );
					return ResultOutOfMemory;
				}
				retrieved_host = new_buffer;
			}
		}
	}
	else retrieved_host = NULL;

	if ( !port ) port = DEFAULT_PORT_STRING;

	SocketAddressList addresses = socket_address_query( SOCKET_TYPE, host, port );

	if ( addresses.count == 0 )
	{
		free( retrieved_host );
		puts( "Unable to find any host with the given address." );
		return ResultBadArg;
	}

	Socket* socket = get_socket();
	if ( !socket )
	{
		free( retrieved_host );
		destroy_ll( &addresses );
		puts( "Unable to open a socket on this machine to connect to the server." );
		return ResultFailure;
	}

	Name room;

	for ( SocketAddressNode* current = addresses.head; current; current = current->next )
	{
		if ( socket_connect( socket, &( current->data ) ) && verify_server( socket, &user, &room, copy_password( &server_password, password ) ) )
		{
			handle_communication( socket, &room );

			free( retrieved_host );
			socket_close( socket );
			destroy_ll( &addresses );
			return ResultSuccess;
		}
	}

	free( retrieved_host );
	socket_close( socket );
	destroy_ll( &addresses );
	puts( "No host at the provided address was a session we could join." );
	return ResultFailure;
}
