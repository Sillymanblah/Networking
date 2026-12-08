#include "2waycomm/host.h"
#include "2waycomm/client.h"
#include "2waycomm/default.h"

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <malloc.h>
#include <stdbool.h>

typedef enum Return
{
	ReturnSuccess = 0,
	ReturnInvalidArg = -1,
	ReturnUnimplemented = -2,
	ReturnOutOfMemory = -3,
	ReturnInputError = -4,
	ReturnRequestedExit = -5,
	ReturnUnknownArg = -6,
	ReturnDuplicateArg = -7,
	ReturnFailure = -8,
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
			puts( "Connects to another host session at the given address with the given username." );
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

bool set_arg( const char** out, const char* flag_arg, size_t flag_len, const char* arg )
{
	if ( *out )
	{
		printf( "Duplicate flag found for \"%0.*s\"\n", (int)flag_len, flag_arg );
		return false;
	}

	*out = arg;

	return true;
}

bool get_arg( const char** out, const char* flag_arg, const char* flag, size_t flag_len, const char* arg )
{
	if ( strncmp( flag_arg + 2, flag, flag_len ) != 0 )
		return true;

	return set_arg( out, flag_arg, flag_len, arg );
}

Return result_to_return( Result result )
{
	switch ( result )
	{
		case ResultBadArg: return ReturnInvalidArg;
		case ResultOutOfMemory: return ReturnOutOfMemory;
		case ResultSuccess: return ReturnSuccess;
		case ResultFailure: return ReturnFailure;
		default: return ReturnFailure;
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

		case CommandHost:
		{
			char* port_str = NULL;
			char* room_name = NULL;
			char* user_name = NULL;
			char* password = NULL;

			for ( size_t arg_index = 1; arg_index < argc; ++ arg_index )
			{
				const char* arg = argv[ arg_index ];

				if ( arg[ 0 ] != '-' )
				{
					printf( "Invalid arg passed to command: \"%s\"", arg );
					puts( "The \"host\" command only takes args via flags." );
					prog_usage( CommandHost );
					return ReturnInvalidArg;
				}

				if ( arg[ 1 ] == '-' )
				{
					const char* start = arg + 2;
					const char* end = strchr( start, '=' );
					size_t length = end ? end - start : strlen( start );
					const char* next = end && *( ++end ) != '\0' ? end : argv[ ++arg_index ];

					switch ( length )
					{
						case 4:
						{
							if ( !get_arg( &port_str, arg, "port", 4, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}
							if ( !get_arg( &room_name, arg, "room", 4, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}
							if ( !get_arg( &user_name, arg, "name", 4, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
						case 8:
						{
							if ( !get_arg( &password, arg, "password", 8, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
					}
				}
				else if ( arg[ 2 ] != '\0' && arg[ 2 ] != '=' )
				{
					printf( "Invalid arg passed to command: \"%s\"", arg );
					puts( "A shorthand flag must be in the form: \"-{c}\"." );
					prog_usage( CommandHost );
					return ReturnInvalidArg;
				}
				else
				{
					const char* next = arg[ 2 ] == '=' && arg[ 3 ] != '\0' ? arg + 3 : argv[ ++arg_index ];
					switch ( arg[ 1 ] )
					{
						case 'p':
						{
							if ( !set_arg( &port_str, arg, 2, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
						case 'r':
						{
							if ( !set_arg( &room_name, arg, 2, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
						case 'n':
						{
							if ( !set_arg( &user_name, arg, 2, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
					}
				}
			}

			return result_to_return( host( port_str, room_name, user_name, password ) );
		}

		case CommandConnect:
		{
			char* port_str = NULL;
			char* server = NULL;
			char* user_name = NULL;
			char* password = NULL;

			for ( size_t arg_index = 1; arg_index < argc; ++ arg_index )
			{
				const char* arg = argv[ arg_index ];

				if ( arg[ 0 ] != '-' )
				{
					printf( "Invalid arg passed to command: \"%s\"", arg );
					puts( "The \"host\" command only takes args via flags." );
					prog_usage( CommandHost );
					return ReturnInvalidArg;
				}

				if ( arg[ 1 ] == '-' )
				{
					const char* start = arg + 2;
					const char* end = strchr( start, '=' );
					size_t length = end ? end - start : strlen( start );
					const char* next = end && *( ++end ) != '\0' ? end : argv[ ++arg_index ];

					switch ( length )
					{
						case 4:
						{
							if ( !get_arg( &port_str, arg, "port", 4, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}
							if ( !get_arg( &user_name, arg, "name", 4, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
						case 6:
						{
							if ( !get_arg( &server, arg, "server", 6, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
						case 8:
						{
							if ( !get_arg( &password, arg, "password", 8, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
					}
				}
				else if ( arg[ 2 ] != '\0' && arg[ 2 ] != '=' )
				{
					printf( "Invalid arg passed to command: \"%s\"", arg );
					puts( "A shorthand flag must be in the form: \"-{c}\"." );
					prog_usage( CommandHost );
					return ReturnInvalidArg;
				}
				else
				{
					const char* next = arg[ 2 ] == '=' && arg[ 3 ] != '\0' ? arg + 3 : argv[ ++arg_index ];
					switch ( arg[ 1 ] )
					{
						case 'p':
						{
							if ( !set_arg( &port_str, arg, 2, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
						case 's':
						{
							if ( !set_arg( &server, arg, 2, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
						case 'n':
						{
							if ( !set_arg( &user_name, arg, 2, next ) )
							{
								prog_usage( CommandHost );
								return ReturnDuplicateArg;
							}

							break;
						}
					}
				}
			}

			return result_to_return( client( server, port_str, user_name, password ) );
		}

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

bool expand_arg( char** arg, size_t* length, const char* start, size_t count )
{
	size_t new_length = *length + count;
	char* arg_buffer = ( *arg ) ? realloc( *arg, new_length + 1 ) : malloc( new_length + 1 );
	if ( !arg_buffer )
	{
		free( *arg );
		return false;
	}

	memcpy( arg_buffer + *length, start, count );
	arg_buffer[ new_length ] = '\0';

	*arg = arg_buffer;
	*length = new_length;
	return true;
}

CommandLine get_command_line()
{
	size_t length = 0;
	size_t buff_size = 100;
	char* line = malloc( buff_size );
	if ( !line )
		return (CommandLine) COMMAND_LINE_ERROR( ReturnOutOfMemory );

	printf( "> " );

	char* current = line;
	do
	{
		if ( !fgets( current, (int)( buff_size - length ), stdin ) )
			return (CommandLine) COMMAND_LINE_ERROR( ReturnInputError );

		size_t read = strlen( current );
		length += read;
		current += length;

		if ( buff_size == length + 1 )
		{
			buff_size += 100;
			char* new_buffer = realloc( line, buff_size );
			if ( !new_buffer )
			{
				/// Clear the line.
				gets_s( current, 1 );
				free( line );
				return (CommandLine) COMMAND_LINE_ERROR( ReturnOutOfMemory );
			}
			line = new_buffer;
		}
	}
	while ( *( current - 1 ) != '\n' );

	int count = 0;
	int capacity = 4;
	char** args = calloc( capacity, sizeof( char* ) );
	if ( !args )
	{
		free( line );
		return (CommandLine) COMMAND_LINE_ERROR( ReturnOutOfMemory );
	}

	char* arg = NULL;
	size_t arg_length = 0;

	bool expand = false;
	bool arg_ready = false;
	bool quoted = false;
	bool escaped = false;
	const char* start = line;
	char* iter = line;
	const char* const end = line + length;
	while ( iter < end )
	{
		if ( escaped )
		{
			switch ( *iter )
			{
				case 'b':  arg[ arg_length - 1 ] = '\b'; break;
				case 'a':  arg[ arg_length - 1 ] = '\a'; break;
				case 'f':  arg[ arg_length - 1 ] = '\f'; break;
				case 'n':  arg[ arg_length - 1 ] = '\n'; break;
				case 'r':  arg[ arg_length - 1 ] = '\r'; break;
				case 't':  arg[ arg_length - 1 ] = '\t'; break;
				case 'v':  arg[ arg_length - 1 ] = '\v'; break;
				case '\\': arg[ arg_length - 1 ] = '\\'; break;
				case '\'': arg[ arg_length - 1 ] = '\''; break;
				case '"':  arg[ arg_length - 1 ] = '\"'; break;
				case '?':  arg[ arg_length - 1 ] = '\?'; break;

				case '0':
				{
					free( line );
					do_cleanup_command_line( count, args );
					puts( "The null character escape sequence (\"\\0\") is not supported on the command line due to undesirable side-effects." );
					return (CommandLine) COMMAND_LINE_ERROR( ReturnInvalidArg );
				}

				default:
				{
					free( line );
					do_cleanup_command_line( count, args );
					printf( "Unrecognized escape character sequence: \"\\%c\"", *iter );
					return (CommandLine) COMMAND_LINE_ERROR( ReturnInvalidArg );
				}
			}

			start = iter + 1;
			escaped = false;
		}
		else
		{
			switch ( *iter )
			{
				case '"':
				{
					quoted = !quoted;
					expand = true;
					arg_ready = true;

					break;
				}

				case '\\':
				{
					expand = true;
					escaped = true;

					break;
				}

				case ' ':
				case '\n':
				case '\t':
				case '\v':
				case '\r':
				{
					if ( !quoted )
					{
						expand = true;
						arg_ready = true;
					}

					break;
				}
			}
		}

		if ( expand )
		{
			size_t expand_len = iter - start + escaped;
			if ( expand_len && !expand_arg( &arg, &arg_length, start, expand_len ) )
			{
				free( line );
				do_cleanup_command_line( count, args );
				return (CommandLine) COMMAND_LINE_ERROR( ReturnOutOfMemory );
			}

			start = iter + 1;
			expand = false;
		}

		if ( arg_ready )
		{
			if ( arg )
			{
				if ( count == capacity )
				{
					char** new_args = realloc( args, ( capacity *= 2 ) * sizeof( char* ) );
					if ( !new_args )
					{
						do_cleanup_command_line( count, args );
						free( line );
						return (CommandLine) COMMAND_LINE_ERROR( ReturnOutOfMemory );
					}
				}

				args[ count++ ] = arg;
				arg = NULL;
				arg_length = 0;
			}

			arg_ready = false;
		}

		++iter;
	}

	free( line );
	return (CommandLine) COMMAND_LINE( count, args );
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

			case ReturnInputError:
			{
				puts( "Ran into trouble when trying to parse the command due to an error with the input stream." );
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