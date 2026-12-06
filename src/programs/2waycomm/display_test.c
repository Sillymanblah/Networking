#include "display.h"

#include <stdio.h>
#include <windows.h>

int main( )
{
    Display* display = display_create( );
    if ( !display || !display_initialize( display ) )
    {
        puts( "Failed to initialize display." );
        if ( display ) display_destroy( display );
        return 1;
    }

    if ( !display_join_room( display, "demo" ) )
    {
        display_destroy( display );
        return 1;
    }

    display_add_message( display, "alice", "hello", 5 );
    display_add_message( display, "bob", "welcome", 7 );

    bool running = true;
    while ( running )
    {
        DisplayEvent event;
        if ( display_poll_event( display, &event ) )
        {
            if ( event.action == DisplayActionSend )
            {
                display_add_message( display, "you", event.message,
                    event.message_length );
            }
            else if ( event.action == DisplayActionExit )
            {
                running = false;
            }
        }

        Sleep( 10 );
    }

    display_destroy( display );
    puts( "Display test exited." );
    return 0;
}