#include "console.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>

int main()
{
    Console* console = console_create();
    if ( !console || !console_initialize( console ) )
    {
        puts( "Failed to initialize console." );
        if ( console ) console_destroy( console );
        return 1;
    }

    ConsoleBuffer* first = console_create_buffer( console );
    ConsoleBuffer* second = console_create_buffer( console );
    if ( !first || !second )
    {
        puts( "Failed to create console buffers." );
        if ( first ) console_destroy_buffer( console, first );
        if ( second ) console_destroy_buffer( console, second );
        console_destroy( console );
        return 1;
    }

    ConsoleSize size;
    console_get_size( console, &size );

    ConsoleBuffer* active = first;
    console_activate_buffer( console, active );
    console_clear( console, active );
    console_set_cursor_visible( console, active, true );
    console_set_foreground( console, active, ConsoleColorBrightCyan );
    console_move_cursor( console, active, 0, 0 );
    console_write( console, active, "Console API test", 16 );

    console_set_foreground( console, active, ConsoleColorReset );
    console_move_cursor( console, active, 2, 0 );
    console_write( console, active, "ESC exits; 1 and 2 switch buffers.", 34 );

    char status[128] = "Waiting for input";
    bool running = true;

    while ( running )
    {
        ConsoleEvent event;
        if ( console_poll_event( console, &event ) )
        {
            if ( event.type == ConsoleEventKey )
            {
                ConsoleKeyEvent* key = &event.key;

                if ( key->key == ConsoleKeyEscape
                    || ( key->ctrl && key->character == 'c' ) )
                {
                    running = false;
                }
                else if ( key->key == ConsoleKeyCharacter
                    && key->character == '1' )
                {
                    active = first;
                    console_activate_buffer( console, active );
                    snprintf( status, sizeof( status ), "Active buffer: 1" );
                }
                else if ( key->key == ConsoleKeyCharacter
                    && key->character == '2' )
                {
                    active = second;
                    console_activate_buffer( console, active );
                    console_clear( console, active );
                    console_set_foreground( console, active, ConsoleColorBrightYellow );
                    console_move_cursor( console, active, 0, 0 );
                    console_write( console, active, "Second buffer", 13 );
                    snprintf( status, sizeof( status ), "Active buffer: 2" );
                }
            }
            else if ( event.type == ConsoleEventMouse )
            {
                ConsoleMouseEvent* mouse = &event.mouse;
                snprintf( status, sizeof( status ),
                    "Mouse: row=%u col=%u action=%d wheel=%d left=%d middle=%d right=%d",
                    mouse->row, mouse->column, mouse->action, mouse->wheel_delta,
                    mouse->state.left, mouse->state.middle, mouse->state.right );
            }
            else if ( event.type == ConsoleEventResize )
            {
                size = event.size;
                snprintf( status, sizeof( status ), "Resize: %ux%u", size.width, size.height );
            }

            console_move_cursor( console, active,
                size.height > 2 ? size.height - 2 : 2, 0 );
            console_set_foreground( console, active, ConsoleColorYellow );
            console_write( console, active, status, strlen( status ) );
        }

        Sleep( 0 );
    }

    console_activate_buffer( console, NULL );
    console_set_cursor_visible( console, NULL, true );
    console_destroy_buffer( console, first );
    console_destroy_buffer( console, second );
    console_destroy( console );

    puts( "Console test exited." );
    return 0;
}
