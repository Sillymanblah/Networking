#include "console.h"
#include "console_internal.h"

#include <stdlib.h>

struct Console
{
    ConsolePlatform* platform;
    bool initialized;
};

Console* console_create()
{
    Console* console = calloc( 1, sizeof( *console ) );
    if ( !console ) return NULL;

    console->platform = console_platform_create();
    if ( !console->platform )
    {
        free( console );
        return NULL;
    }

    return console;
}

void console_destroy( Console* console )
{
    if ( !console ) return;

    if ( console->initialized ) console_platform_shutdown( console->platform );
    console_platform_destroy( console->platform );
    free( console );
}

bool console_initialize( Console* console )
{
    if ( !console ) return false;
    if ( console->initialized ) return true;

    if ( !console_platform_initialize( console->platform ) ) return false;
    console->initialized = true;
    return true;
}

ConsoleBuffer* console_create_buffer( Console* console )
{
    return console && console->initialized
        ? console_platform_create_buffer( console->platform )
        : NULL;
}

bool console_destroy_buffer( Console* console, ConsoleBuffer* buffer )
{
    return console && buffer && console->initialized
        && console_platform_destroy_buffer( console->platform, buffer );
}

bool console_activate_buffer( Console* console, ConsoleBuffer* buffer )
{
    return console && console->initialized
        && console_platform_activate_buffer( console->platform, buffer );
}

bool console_get_size( Console* console, ConsoleSize* size )
{
    return console && size && console->initialized
        && console_platform_get_size( console->platform, size );
}

bool console_clear( Console* console, ConsoleBuffer* buffer )
{
    return console && console->initialized
        && console_platform_clear( console->platform, buffer );
}

bool console_move_cursor( Console* console, ConsoleBuffer* buffer, uint16_t row, uint16_t column )
{
    return console && console->initialized
        && console_platform_move_cursor( console->platform, buffer, row, column );
}

bool console_write( Console* console, ConsoleBuffer* buffer, const char* text, size_t length )
{
    return console && text && console->initialized
        && console_platform_write( console->platform, buffer, text, length );
}

bool console_set_foreground( Console* console, ConsoleBuffer* buffer, ConsoleColor color )
{
    return console && console->initialized
        && console_platform_set_foreground( console->platform, buffer, color );
}

bool console_set_cursor_visible( Console* console, ConsoleBuffer* buffer, bool visible )
{
    return console && console->initialized
        && console_platform_set_cursor_visible( console->platform, buffer, visible );
}

bool console_poll_event( Console* console, ConsoleEvent* event )
{
    return console && event && console->initialized
        && console_platform_poll_event( console->platform, event );
}
