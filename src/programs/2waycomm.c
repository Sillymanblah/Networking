#include "host.h"
#include "client.h"

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <malloc.h>

#define STRINGIFY( value ) #value
#define TO_STRING( macro ) STRINGIFY( macro )
#define DEFAULT_PORT 17595
#define DEFAULT_PORT_STRING TO_STRING( DEFAULT_PORT )

typedef enum Return
{
	ReturnSuccess = 0,
	ReturnInvalidArg = -1,
	ReturnUnimplemented = -2,
	ReturnOutOfMemory = -3,
	ReturnArgTooLarge = -4,
	ReturnRequestedExit = -5,
	ReturnUnknownArg = -6,
} Return;

typedef enum CommandType
{
	CommandHelp,
	CommandHost,
	CommandConnect,
	CommandCount,
	CommandNone = -1,
	CommandExit = -2,
} CommandType;

typedef struct String
{
	const char* data;
	size_t length;
} String;

#define STRING_LENGTH( cstr ) ( sizeof( cstr ) - 1 )
#define assign_string( cstr ) { .data = cstr, .length = STRING_LENGTH( cstr ) }

typedef struct Command
{
	const String name;
	const String description;
} Command;

const Command commands[ CommandCount ] =
{
	{
		.name = assign_string( "help" ),
		.description = assign_string( "Shows the program's usage or a specified command's usage." ),
	},
	{
		.name = assign_string( "host" ),
		.description = assign_string( "Host a session on the local device." ),
	},
	{
		.name = assign_string( "connect" ),
		.description = assign_string( "Connect to another host device to communicate." ),
	},
};

const Command* get_command( CommandType command )
{
	if ( command >= 0 && command < CommandCount ) return commands + command;
	else return NULL;
}

CommandType get_command_type( const char* arg )
{
	for ( size_t index = 0; index < CommandCount; ++index )
	{
		if ( strcmp( arg, commands[ index ].name.data ) == 0 ) return index;
	}

	if ( strcmp( arg, "exit" ) == 0 ) return CommandExit;
	else return CommandNone;
}

void foreach_command( void ( *command_function )( size_t index, const Command* command ) )
{
	for ( size_t index = 0; index < CommandCount; ++index )
		command_function( index, commands + index );
}

int print_description_line( const char* description, size_t length )
{
	const int max_description_line = 50;
	const int end = ( length < max_description_line ) ? (int)length : max_description_line;

	int last = -1;
	int index = 0;

	while ( index < end )
	{
		if ( isspace( description[ index ] ) )
		{
			int start = last + 1;
			int count = index - start;
			if ( count ) printf( " %0.*s", count, description + start );

			last = index;
			if ( description[ index ] == '\n' ) break;
		}

		++index;
	}

	if ( (size_t)( index ) == length )
	{
		int start = last + 1;
		int count = index - start;
		if ( count ) printf( " %0.*s", count, description + start );

		last = index;
	}

	putchar( '\n' );

	return last;
}

void print_arg_help( const char* arg, const String description )
{
	printf( "  %-15.15s -", arg );

	String remaining = description;
	while ( remaining.length > 0 )
	{
		int printed = print_description_line( remaining.data, remaining.length );
		remaining.length -= printed;
		remaining.data += printed;

		if ( remaining.length ) printf( "                   " );
	}
}

void print_command_help( size_t index, const Command* command )
{
	print_arg_help( command->name.data, command->description );
}

void list_command_name( size_t index, const Command* command )
{
	if ( index == CommandCount - 1 ) printf( "and " );
	printf( command->name.data );
	if ( index != CommandCount - 1 ) printf( ", " );
}

void usage( const char* executable, CommandType command )
{
	if ( executable && CommandExit )
	{
		puts( "The command \"exit\" is not valid unless in an interactive session." );
		command = CommandNone;
	}

	if ( executable ) printf( "Usage: \"%s ", executable );
	else printf( "Usage: \"" );

	switch ( command )
	{
		case CommandNone:
		{
			printf( "[<command> [<args ...>]]\"\n\n" );
			puts( "Opens a 2-way communcation between a host and client. If no command is given, this program launches interactively allowing multiple sessions back-to-back. You may optionally also specify `--help` after any command to get the help screen for it." );
			puts( "Commands:" );
			foreach_command( print_command_help );
			putchar( '\n' );
			break;
		}

		case CommandHelp:
		{
			printf( "help [<command>]\"\n\n" );
			puts( "Prints a generic help screen or a help screen for the command given." );
			printf( "There are currently %d commands available:\n", CommandCount );
			foreach_command( list_command_name );
			putchar( '\n' );
			break;
		}

		case CommandHost:
		{
			printf( "host [<flags ...>]\"\n\n" );
			puts( "Opens a host session for the communcation on this device for another device to \"connect\" to." );
			puts( "Flags:" );
			print_arg_help( "--name,-n", (String)assign_string( "Sets your user name. If not specified, you will be prompted to type in a name." ) );
			print_arg_help( "--room,-r", (String)assign_string( "Sets the name of the server's room. If not specified, you will be prompted to type in a name." ) );
			print_arg_help( "--port,-p", (String)assign_string( "Selects the port to bind to. If not specified, the default port (" DEFAULT_PORT_STRING ") will be used." ) );
			print_arg_help( "--password", (String)assign_string( "Specifies the password clients must use to connect. If none is specified, clients can connect without a password." ) );
			// print_arg_help( "--external,-e", "Specifies to bind only to the device's external address." );
			break;
		}

		case CommandConnect:
		{
			printf( "connect [<flags ...>]\"\n\n" );
			puts( "Opens a host session for the communcation on this device for another device to \"connect\" to." );
			puts( "Flags:" );
			print_arg_help( "--name,-n", (String)assign_string( "Sets your user name. If not specified, you will be prompted to type in a name." ) );
			print_arg_help( "--server,-s,", (String)assign_string( "Specifies the server address to connect to. If not specified you will be prompted to input one." ) );
			print_arg_help( "--port,-p", (String)assign_string( "Specifies the host port to connect to. If not specified, the default port (" DEFAULT_PORT_STRING ") will be used." ) );
			print_arg_help( "--password", (String)assign_string( "Specifies the password to use when connecting. If none is specified and the server requires one, you will be prompted to type it in." ) );
			break;
		}

		case CommandExit:
		{
			printf( "exit\"\n\n" );
			puts( "Closes the current interactive session and the program." );
			break;
		}
	}
}

Return cli_handler( const char* progname, int argc, const char* argv[] )
{
	#define prog_usage( command ) usage( progname, command )

	const char* command_str = argv[ 0 ];
	switch ( get_command_type( command_str ) )
	{
		case CommandHelp:
		{
			CommandType command_help;
			Return value;
			if ( argc == 1 )
			{
				command_help = CommandNone;
				value = ReturnSuccess;
			}
			else
			{
				command_str = argv[ 1 ];
				command_help = get_command_type( command_str );
				if ( command_help == CommandNone )
				{
					printf( "Unknown command \"%s\", showing general help...\n", command_str );
					value = ReturnInvalidArg;
				}
				else value = ReturnSuccess;
			}

			prog_usage( command_help );
			return value;
		}

		// case CommandHost:
		// {
		// 	host();
		// }

		// case CommandConnect:
		// {
		// 	client();
		// }

		case CommandExit:
		{
			return ReturnRequestedExit;
		}

		case CommandNone:
		{
			printf( "Unknown command given: \"%s\"...\n\n", command_str );
			prog_usage( CommandNone );
			return ReturnUnknownArg;
		}

		default:
		{
			printf( "Unimplemented command \"%s\"...\n\n", command_str );
			prog_usage( CommandNone );
			return ReturnUnimplemented;
		}
	}

	#undef prog_usage
}

typedef struct CommandLine
{
	Return result;
	int argc;
	const char** argv;
} CommandLine;

#define COMMAND_LINE_ERROR( error ) { .result = error, .argc = 0, .argv = NULL }
#define COMMAND_LINE( count, args ) { .result = ReturnSuccess, .argc = count, .argv = args }

void do_cleanup_command_line( int count, char** args )
{
	for ( size_t index = 0; index < count; ++index )
		free( args[ index ] );

	free( args );
}

CommandLine get_command_line()
{
	char buffer[ 100 ];

	printf( "> " );

	int count = 0;
	int capacity = 4;
	char** args = calloc( capacity, sizeof( *args ) );

	char* fill_start = buffer;
	while ( fill_start )
	{
		buffer[ sizeof( buffer ) - 1 ] = '\1';
		fgets( fill_start, sizeof( buffer ), stdin );

		char* current = fill_start;
		char* start = buffer;
		char* end = buffer + sizeof( buffer );
		while ( current < end )
		{
			char value = *current;

			if ( isspace( value ) )
			{
				ptrdiff_t length = current - start;
				if ( length )
				{
					if ( count == capacity )
					{
						char** new_args = realloc( args, ( capacity *= 2 ) * sizeof( *args ) );
						if ( !new_args )
						{
							do_cleanup_command_line( count, args );
							return (CommandLine)COMMAND_LINE_ERROR( ReturnOutOfMemory );
						}

						args = new_args;
					}

					*current = '\0';
					char* new_arg = strdup( start );
					if ( !new_arg )
					{
						do_cleanup_command_line( count, args );
						return (CommandLine)COMMAND_LINE_ERROR( ReturnOutOfMemory );
					}

					args[ count++ ] = new_arg;
				}

				if ( value == '\n' )
				{
					current = end - 1;
					fill_start = NULL;
				}

				start = current + 1;
			}

			++current;
		}

		if ( start != end )
		{
			if ( start == buffer ) return (CommandLine)COMMAND_LINE_ERROR( ReturnArgTooLarge );

			ptrdiff_t count = end - start;
			memmove( buffer, start, count );
			fill_start = buffer + count;
		}
	}

	return (CommandLine)COMMAND_LINE( count, args );
}

cleanup_command_line( CommandLine cl )
{
	do_cleanup_command_line( cl.argc, cl.argv );
}

Return session()
{
	Return result;

	do
	{
		CommandLine args = get_command_line();
		
		switch ( args.result )
		{
			case ReturnOutOfMemory:
			{
				puts( "Program ran out of memory!" );
				return ReturnOutOfMemory;
			}

			case ReturnArgTooLarge:
			{
				puts( "A command line arg passed in was larger than the max size the buffer can handle." );
				continue;
			}
		}
		
		result = cli_handler( NULL, args.argc, args.argv );
		
		cleanup_command_line( args );
	}
	while ( result != ReturnRequestedExit );

	puts( "User requested to exit...\nShutting down...\n" );

	return ReturnSuccess;
}

int main( int argc, const char* argv[] )
{
	return ( argc > 1 ) ? cli_handler( argv[ 0 ], argc - 1, argv + 1 ) : session();
}