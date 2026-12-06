#include "display.h"
#include <console.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DISPLAY_HISTORY_CAPACITY 256

typedef struct DisplayMessage
{
    char user[DISPLAY_NAME_LENGTH];
    char text[DISPLAY_MAX_MESSAGE_LENGTH];
    size_t text_length;
} DisplayMessage;

typedef enum DisplayScreen
{
    DisplayScreenChat,
    DisplayScreenControl,
} DisplayScreen;

struct Display
{
    Console* console;
    ConsoleBuffer* chat;
    ConsoleBuffer* controls;
    DisplayScreen screen;

    char room[128];
    char typing[DISPLAY_MAX_MESSAGE_LENGTH];
    size_t typing_length;
    size_t cursor;

    DisplayMessage history[DISPLAY_HISTORY_CAPACITY];
    size_t history_count;
};

static size_t trim_range( const char* text, size_t length,
    size_t* start, size_t* end )
{
    size_t first = 0;
    while ( first < length && isspace((unsigned char)text[first]) ) ++first;

    size_t last = length;
    while ( last > first && isspace((unsigned char)text[last - 1]) ) --last;

    *start = first;
    *end = last;
    return last > first ? last - first : 0;
}

static void render_chat( Display* display )
{
    ConsoleSize size;
    if ( !console_get_size(display->console, &size) )
        size = (ConsoleSize){ .width = 80, .height = 25 };

    console_clear(display->console, display->chat);
    console_set_foreground(display->console, display->chat, ConsoleColorBrightCyan);
    console_move_cursor(display->console, display->chat, 0, 0);

    char room_line[160];
    snprintf(room_line, sizeof(room_line), "now chatting in %s", display->room);
    console_write(display->console, display->chat, room_line, strlen(room_line));

    size_t visible_start = 0;
    size_t available = size.height > 5 ? size.height - 5 : 1;
    if ( display->history_count > available ) visible_start = display->history_count - available;

    console_set_foreground(display->console, display->chat, ConsoleColorBrightWhite);
    for ( size_t index = visible_start; index < display->history_count; ++index )
    {
        DisplayMessage* message = &display->history[index];
        char line[DISPLAY_MAX_MESSAGE_LENGTH + DISPLAY_NAME_LENGTH + 3];
        int length = snprintf(line, sizeof(line), "%s: %s", message->user, message->text);
        if ( length > 0 )
        {
            console_move_cursor(display->console, display->chat,
                (uint16_t)(2 + index - visible_start), 0);
            console_write(display->console, display->chat, line, (size_t)length);
        }
    }

    console_move_cursor(display->console, display->chat,
        size.height - 2, 0);
    console_set_foreground(display->console, display->chat, ConsoleColorYellow);
    console_write(display->console, display->chat, "typing:", 7);

    console_move_cursor(display->console, display->chat,
        size.height - 1, 0);
    console_set_foreground(display->console, display->chat, ConsoleColorReset);
    console_write(display->console, display->chat,
        display->typing, display->typing_length);

    console_move_cursor(display->console, display->chat,
        size.height - 1, (uint16_t)(display->cursor + 0));
}

static void render_controls( Display* display )
{
    ConsoleSize size;
    if ( !console_get_size(display->console, &size) )
        size = (ConsoleSize){ .width = 80, .height = 25 };

    console_clear(display->console, display->controls);
    console_move_cursor(display->console, display->controls, 1, 2);
    console_set_foreground(display->console, display->controls, ConsoleColorBrightWhite);
    console_write(display->console, display->controls, "Chat Controls", 13);

    console_move_cursor(display->console, display->controls, 3, 4);
    console_write(display->console, display->controls, "ESC - Return to chat", 20);
    console_move_cursor(display->console, display->controls, 4, 4);
    console_write(display->console, display->controls, "X   - Exit", 10);

    console_move_cursor(display->console, display->controls,
        size.height > 2 ? size.height - 2 : 2, 2);
}

Display* display_create()
{
    Display* display = calloc(1, sizeof(*display));
    if ( !display ) return NULL;

    display->console = console_create();
    if ( !display->console )
    {
        free(display);
        return NULL;
    }

    return display;
}

void display_destroy( Display* display )
{
    if ( !display ) return;

    if ( display->chat ) console_destroy_buffer(display->console, display->chat);
    if ( display->controls ) console_destroy_buffer(display->console, display->controls);

    console_destroy(display->console);
    free(display);
}

bool display_initialize( Display* display )
{
    if ( !display || !console_initialize(display->console) ) return false;

    display->chat = console_create_buffer(display->console);
    display->controls = console_create_buffer(display->console);
    if ( !display->chat || !display->controls ) return false;

    display->screen = DisplayScreenChat;
    console_activate_buffer(display->console, display->chat);
    console_set_cursor_visible(display->console, display->chat, true);
    render_chat(display);
    return true;
}

bool display_join_room( Display* display, const char* room )
{
    if ( !display || !room ) return false;

    snprintf(display->room, sizeof(display->room), "%s", room);
    display->history_count = 0;
    display->typing_length = 0;
    display->cursor = 0;

    render_chat(display);
    return true;
}

bool display_add_message( Display* display, const char* user,
    const char* message, size_t message_length)
{
    if ( !display || !user || !message ) return false;
    if ( message_length > DISPLAY_MAX_MESSAGE_LENGTH ) message_length = DISPLAY_MAX_MESSAGE_LENGTH;

    if ( display->history_count == DISPLAY_HISTORY_CAPACITY )
    {
        memmove(display->history, display->history + 1,
            (DISPLAY_HISTORY_CAPACITY - 1) * sizeof(display->history[0]));
        --display->history_count;
    }

    DisplayMessage* stored = &display->history[display->history_count++];
    snprintf(stored->user, sizeof(stored->user), "%s", user);
    memcpy(stored->text, message, message_length);
    stored->text[message_length] = '\0';
    stored->text_length = message_length;

    if ( display->screen == DisplayScreenChat ) render_chat(display);
    return true;
}

bool display_poll_event( Display* display, DisplayEvent* event )
{
    if ( !display || !event ) return false;

    ConsoleEvent console_event;
    if ( !console_poll_event(display->console, &console_event) ) return false;

    event->action = DisplayActionNone;
    event->message = NULL;
    event->message_length = 0;

    if ( console_event.type == ConsoleEventResize )
    {
        if ( display->screen == DisplayScreenChat ) render_chat(display);
        else render_controls(display);
        return false;
    }

    if ( console_event.type != ConsoleEventKey ) return false;

    ConsoleKeyEvent* key = &console_event.key;

    if ( key->key == ConsoleKeyEscape )
    {
        if ( display->screen == DisplayScreenChat )
        {
            display->screen = DisplayScreenControl;
            console_activate_buffer(display->console, display->controls);
            render_controls(display);
        }
        else
        {
            display->screen = DisplayScreenChat;
            console_activate_buffer(display->console, display->chat);
            render_chat(display);
        }
        return false;
    }

    if ( display->screen == DisplayScreenControl )
    {
        if ( key->key == ConsoleKeyCharacter
            && ( key->character == 'x' || key->character == 'X' ) )
        {
            event->action = DisplayActionExit;
            return true;
        }
        return false;
    }

    if ( key->ctrl && key->character == 'c' )
    {
        event->action = DisplayActionExit;
        return true;
    }

    if ( key->key == ConsoleKeyCharacter && display->typing_length < DISPLAY_MAX_MESSAGE_LENGTH )
    {
        memmove(display->typing + display->cursor + 1,
            display->typing + display->cursor,
            display->typing_length - display->cursor);
        display->typing[display->cursor++] = key->character;
        ++display->typing_length;
        display->typing[display->typing_length] = '\0';
        render_chat(display);
        return false;
    }

    if ( key->key == ConsoleKeyBackspace && display->cursor > 0 )
    {
        --display->cursor;
        memmove(display->typing + display->cursor,
            display->typing + display->cursor + 1,
            display->typing_length - display->cursor);
        --display->typing_length;
        display->typing[display->typing_length] = '\0';
        render_chat(display);
        return false;
    }

    if ( key->key == ConsoleKeyDelete && display->cursor < display->typing_length )
    {
        memmove(display->typing + display->cursor,
            display->typing + display->cursor + 1,
            display->typing_length - display->cursor);
        --display->typing_length;
        display->typing[display->typing_length] = '\0';
        render_chat(display);
        return false;
    }

    if ( key->key == ConsoleKeyLeft && display->cursor > 0 )
    {
        --display->cursor;
        render_chat(display);
        return false;
    }

    if ( key->key == ConsoleKeyRight && display->cursor < display->typing_length )
    {
        ++display->cursor;
        render_chat(display);
        return false;
    }

    if ( key->key == ConsoleKeyEnter )
    {
        size_t start;
        size_t end;
        size_t length = trim_range(display->typing, display->typing_length,
            &start, &end);

        if ( length > 0 )
        {
            event->action = DisplayActionSend;
            event->message = display->typing + start;
            event->message_length = length;
        }

        display->typing_length = 0;
        display->cursor = 0;
        display->typing[0] = '\0';
        render_chat(display);

        return event->action == DisplayActionSend;
    }

    return false;
}

