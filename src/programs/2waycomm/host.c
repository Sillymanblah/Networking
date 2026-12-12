#include "host.h"
#include "shared.h"
#include "default.h"

#include <stdlib.h>
#include <string.h>
#include <threads.h>

static const Name system_messenger = "SYSTEM";

bool verify_client( Socket* socket, const Name* room_name, Name* their_name, const Password* password )
{
	static const Block verification_block = CLIENT_BLOCK;
	VerificationHeader ours = { .block = SERVER_BLOCK };
	VerificationHeader theirs;

	bool verified = true;

	if ( !socket_verified_receive( socket, &theirs, sizeof( theirs ) ) ) verified = false;

	if ( memcmp( theirs.block, verification_block, sizeof( Block ) ) != 0 ) verified = false;

	memcpy( &( ours.name ), room_name, sizeof( Name ) );

	if ( !socket_verified_send( socket, &ours, sizeof( ours ) ) ) verified = false;

	memcpy( their_name, &( theirs.name ), sizeof( Name ) );

	char response = verified ? ( password ? VERIFICATION_PASSWORD_REQUIRED : VERIFICATION_SUCCESS ) : VERIFICATION_FAILED;

	if ( !socket_verified_send( socket, &response, VERIFICATION_FOLLOW_UP_LENGTH ) ) verified = false;

	if ( verified && password )
	{
		Password sent_password;
		socket_receive( socket, &sent_password, sizeof( Password ) );

		if ( strcmp( sent_password, *password ) != 0 ) verified = false;

		response = verified ? VERIFICATION_SUCCESS : VERIFICATION_FAILED;

		if ( !socket_verified_send( socket, &response, VERIFICATION_FOLLOW_UP_LENGTH ) ) verified = false;
	}

	return verified;
}

typedef struct QueuedMessage
{
	size_t message_length;
	UserMessage* message;
} QueuedMessage;

define_named_list( Message, QueuedMessage )

typedef struct Client
{
	Name user;
	Socket* socket;
} Client;

define_list( Client )

static mtx_t queue_lock;
static cnd_t awaiter;
static MessageList message_queue = empty_ll();

static mtx_t client_lock;
static ClientList clients = empty_ll();
static volatile bool done = false;
static FILE* log_file;

void host_log( const char* format, ... )
{
	va_list args;
	va_start( args, format );

	struct tm current_time;
	time_t now = time( NULL );
	localtime_s( &current_time, &now );

	fprintf( log_file, "[%4.4d-%2.2d-%2.2d %2.2d:%2.2d:%2.2d] ", current_time.tm_year + 1900, current_time.tm_mon + 1, current_time.tm_mday, current_time.tm_hour, current_time.tm_min, current_time.tm_sec );
	vfprintf( log_file, format, args );
	fputc( '\n', log_file );
	fflush( log_file );

	va_end( args );
}

void distribute( QueuedMessage message )
{
	while ( mtx_lock( &client_lock ) != thrd_success );

	size_t send_size = ( sizeof( UserMessage ) + message.message_length );

	for ( ClientNode* client = clients.head; client != NULL; client = client->next )
	{
		if ( !socket_verified_send( client->data.socket, message.message, send_size ) )
			host_log( "Failed to send message to user `%s`: \"%0.*s\"", client->data.user, message.message_length, message.message->message );
	}

	while ( mtx_unlock( &client_lock ) != thrd_success );
}

int distributor( void* unused )
{
	while ( mtx_lock( &queue_lock ) != thrd_success );

	while ( true )
	{
		while ( message_queue.count == 0 ) cnd_wait( &awaiter, &queue_lock );

		QueuedMessage* message_ptr = ll_at( &message_queue, 0 );
		QueuedMessage message = *message_ptr;
		ll_remove_first( &message_queue );

		while ( mtx_unlock( &queue_lock ) != thrd_success );

		distribute( message );
		free( message.message );

		while ( mtx_lock( &queue_lock ) != thrd_success );
	}
}

void push_message( const Name* user, const char* message, uint32_t length )
{
	QueuedMessage sendable;
	UserMessage* buffer;

	sendable.message_length = length;
	sendable.message = buffer = malloc( sizeof( UserMessage ) + length );

	if ( !buffer )
	{
		host_log( "Host failed to allocate memory to store the message, dropping message: \"%0.*s\".", sendable.message_length, message );
		return;
	}

	while ( mtx_lock( &queue_lock ) != thrd_success );

	if ( !ll_append_data( &message_queue, &sendable ) )
	{
		host_log( "Host failed to allocate memory in the message queue to store the message, dropping message: \"%0.*s\".", sendable.message_length, message );
		free( sendable.message );
		return;
	}

	cnd_signal( &awaiter );

	memcpy( buffer->user, user, sizeof( Name ) );
	memcpy( buffer->message, message, length );

	while ( mtx_unlock( &queue_lock ) != thrd_success );
}

int client_listen( Socket* socket, const Name* user )
{
	while ( true )
	{
		Packet message;

		if ( !socket_receive_packet( socket, &message ) ) return 1;

		push_message( user, message.data, (uint32_t) message.length );
	}

	return 0;
}

int client_listener( const Client* client )
{
	int result = client_listen( client->socket, &( client->user ) );

	/// Unregister the client from the list of listeners.
	while ( mtx_lock( &client_lock ) != thrd_success );

	socket_close( client->socket );

	for ( ClientNode* client_iter = clients.head; client_iter != NULL; client_iter = client_iter->next )
	{
		if ( client == &( client_iter->data ) )
		{
			ll_remove_node( &clients, client_iter );
			break;
		}
	}

	while ( mtx_unlock( &client_lock ) != thrd_success );

	return result;
}

void handle_client( Socket* socket, const Name* user )
{
	/// Register the new client to the list of listeners.
	while ( mtx_lock( &client_lock ) != thrd_success );

	Client client = { .socket = socket };
	memcpy( &( client.user ), user, sizeof( Name ) );

	if ( !ll_append_data( &clients, &client ) )
	{
		host_log( "Failed to add the user `%s` to the list of clients due to a memory shortage.", user );
		socket_close( socket );
		return;
	}

	/// Note: This is safe because the nodes are stable even if the list isn't, but we have to grab it now while we know where it is.
	Client* client_ptr = &( clients.tail->data );

	while ( mtx_unlock( &client_lock ) != thrd_success );

	/// Send a notification of a new user in chat.
	char new_user_message[ sizeof( Name ) + 40 ]; 

	size_t length = sprintf( new_user_message, "The user \"%s\" has joined the chat!", user );

	push_message( &system_messenger, new_user_message, (uint32_t) length );

	/// Start the listener in a thread.
	thrd_t client_thread;

	/// Note: This is also safe, because the data will only be torn down by that thread's end of life.
	thrd_create( &client_thread, client_listener, client_ptr );
}

Result host( const char* port_str, const char* room, const char* name, const char* password )
{
	Name room_name;
	Name user_name;
	Password server_password;
	uint16_t port;

	if ( !get_name( "username", &user_name, name ) )
	{
		puts( "No name given for the user, cancelling..." );
		return ResultBadArg;
	}

	if ( !get_name( "room name", &room_name, room ) )
	{
		puts( "No name given for the room, cancelling..." );
		return ResultBadArg;
	}

	if ( port_str )
	{
		char* end;
		uint64_t port_store = strtol( port_str, &end, 10 );
		if ( *end != '\0' || port_store > USHRT_MAX )
		{
			puts( "Invalid port provided to \"host\"" );
			return ResultBadArg;
		}

		port = (uint16_t) port_store;
	}
	else port = DEFAULT_PORT;

	Socket* socket = get_socket();
	SocketAddress address = MAKE_ADDRESS( 0, 0, 0, 0, (uint16_t)port );

	if ( !socket_bind( socket, &address ) )
	{
		puts( "Unable to bind to an address with that port." );
		socket_close( socket );
		return ResultFailure;
	}

	if ( !socket_listen( socket, 3 ) )
	{
		puts( "Failed to listen on the bound socket." );
		socket_close( socket );
		return ResultFailure;
	}

	if ( mtx_init( &queue_lock, mtx_plain ) != thrd_success )
	{
		puts( "Failed to initialize locks for message queue." );
		socket_close( socket );
		return ResultFailure;
	}

	if ( mtx_init( &client_lock, mtx_plain ) != thrd_success )
	{
		mtx_destroy( &queue_lock );
		puts( "Failed to initialize locks for message queue." );
		socket_close( socket );
		return ResultFailure;
	}

	switch ( cnd_init( &awaiter ) )
	{
		case thrd_nomem:
			puts( "Failed to initialize awaiter for message queue due to a memory shortage." );
			mtx_destroy( &queue_lock );
			mtx_destroy( &client_lock );
			socket_close( socket );
			return ResultOutOfMemory;

		case thrd_success:
			break;

		default:
			puts( "Failed to initialize awaiter for message queue." );
			mtx_destroy( &queue_lock );
			mtx_destroy( &client_lock );
			socket_close( socket );
			return ResultFailure;
	}

	log_file = fopen( "host.log", "a" );
	if ( !log_file )
	{
		puts( "Failed to start the distributor thread." );
		mtx_destroy( &queue_lock );
		mtx_destroy( &client_lock );
		socket_close( socket );
		return ResultFailure;
	}

	thrd_t distro_thread;
	if ( thrd_create( &distro_thread, distributor, NULL ) != thrd_success ) 
	{
		puts( "Failed to start the distributor thread." );
		mtx_destroy( &queue_lock );
		mtx_destroy( &client_lock );
		socket_close( socket );
		return ResultFailure;
	}

	while ( !done )
	{
		Socket* client = socket_accept( socket );
		if ( !client ) continue;

		Name user;
		if ( verify_client( client, &room_name, &user, copy_password( &server_password, password ) ) ) handle_client( client, &user );
		else socket_close( client );
	}

	puts( "Awaiting distributor thread shutdown..." );
	if ( thrd_join( distro_thread, NULL ) != thrd_success )
		puts( "Failed to join thread of execution... Stray thread may still be running in the background!" );

	mtx_destroy( &queue_lock );
	mtx_destroy( &client_lock );
	cnd_destroy( &awaiter );
	socket_close( socket );
	return ResultSuccess;
}
