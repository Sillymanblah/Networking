#include "console_internal.h"

#include <stdlib.h>
#include <windows.h>

struct ConsoleBuffer
{
    HANDLE handle;
};

struct ConsolePlatform
{
    HANDLE primary;
    HANDLE input;
    DWORD input_mode;
    DWORD output_mode;
    bool previous_left;
    bool previous_middle;
    bool previous_right;
};

ConsolePlatform* console_platform_create()
{
    return calloc( 1, sizeof( ConsolePlatform ) );
}

void console_platform_destroy( ConsolePlatform* platform )
{
    free( platform );
}

bool console_platform_initialize( ConsolePlatform* platform )
{
    if ( !platform ) return false;

    platform->primary = GetStdHandle( STD_OUTPUT_HANDLE );
    platform->input = GetStdHandle( STD_INPUT_HANDLE );

    if ( platform->primary == INVALID_HANDLE_VALUE || platform->input == INVALID_HANDLE_VALUE )
        return false;

    GetConsoleMode( platform->input, &platform->input_mode );
    GetConsoleMode( platform->primary, &platform->output_mode );

    SetConsoleMode( platform->input,
        ( platform->input_mode | ENABLE_WINDOW_INPUT | ENABLE_MOUSE_INPUT )
        & ~( ENABLE_PROCESSED_INPUT | ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_QUICK_EDIT_MODE ) );
    SetConsoleMode( platform->primary,
        platform->output_mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING );

    return true;
}

void console_platform_shutdown( ConsolePlatform* platform )
{
    if ( !platform ) return;

    if ( platform->primary != INVALID_HANDLE_VALUE )
    {
        SetConsoleActiveScreenBuffer( platform->primary );
        SetConsoleMode( platform->input, platform->input_mode );
        SetConsoleMode( platform->primary, platform->output_mode );
    }
}

ConsoleBuffer* console_platform_create_buffer( ConsolePlatform* platform )
{
    ConsoleBuffer* buffer = calloc( 1, sizeof( *buffer ) );
    if ( !buffer ) return NULL;

    buffer->handle = CreateConsoleScreenBuffer(
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        CONSOLE_TEXTMODE_BUFFER,
        NULL );

    if ( buffer->handle == INVALID_HANDLE_VALUE )
    {
        free( buffer );
        return NULL;
    }

    return buffer;
}

bool console_platform_destroy_buffer( ConsolePlatform* platform, ConsoleBuffer* buffer )
{
    if ( !buffer ) return false;
    bool closed = buffer->handle == INVALID_HANDLE_VALUE || CloseHandle( buffer->handle ) != 0;
    free( buffer );
    return closed;
}

static HANDLE console_platform_handle( ConsolePlatform* platform, ConsoleBuffer* buffer )
{
    if ( buffer ) return buffer->handle;
    return platform ? platform->primary : INVALID_HANDLE_VALUE;
}

bool console_platform_activate_buffer( ConsolePlatform* platform, ConsoleBuffer* buffer )
{
    HANDLE handle = console_platform_handle( platform, buffer );
    return handle != INVALID_HANDLE_VALUE && SetConsoleActiveScreenBuffer( handle ) != 0;
}

bool console_platform_get_size( ConsolePlatform* platform, ConsoleSize* size )
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    HANDLE handle = console_platform_handle( platform, NULL );
    if ( !GetConsoleScreenBufferInfo( handle, &info ) ) return false;

    size->width = (uint16_t)( info.srWindow.Right - info.srWindow.Left + 1 );
    size->height = (uint16_t)( info.srWindow.Bottom - info.srWindow.Top + 1 );
    return true;
}

bool console_platform_clear( ConsolePlatform* platform, ConsoleBuffer* buffer )
{
    HANDLE handle = console_platform_handle( platform, buffer );
    CONSOLE_SCREEN_BUFFER_INFO info;
    if ( !GetConsoleScreenBufferInfo( handle, &info ) ) return false;

    DWORD cells = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
    DWORD written;
    COORD origin = { 0, 0 };

    if ( !FillConsoleOutputCharacterA( handle, ' ', cells, origin, &written ) ) return false;
    if ( !FillConsoleOutputAttribute( handle, info.wAttributes, cells, origin, &written ) ) return false;
    return SetConsoleCursorPosition( handle, origin ) != 0;
}

bool console_platform_move_cursor( ConsolePlatform* platform, ConsoleBuffer* buffer, uint16_t row, uint16_t column )
{
    HANDLE handle = console_platform_handle( platform, buffer );
    COORD position = { (SHORT)column, (SHORT)row };
    return SetConsoleCursorPosition( handle, position ) != 0;
}

bool console_platform_write( ConsolePlatform* platform, ConsoleBuffer* buffer, const char* text, size_t length )
{
    HANDLE handle = console_platform_handle( platform, buffer );
    if ( length == 0 ) return true;

    int wide_length = MultiByteToWideChar( CP_UTF8, 0, text, (int)length, NULL, 0 );
    if ( wide_length <= 0 ) return false;

    wchar_t* wide = calloc( (size_t)wide_length, sizeof( *wide ) );
    if ( !wide ) return false;

    wide_length = MultiByteToWideChar( CP_UTF8, 0, text, (int)length, wide, wide_length );
    DWORD written;
    bool result = WriteConsoleW( handle, wide, (DWORD)wide_length, &written, NULL ) != 0;
    free( wide );
    return result;
}

bool console_platform_set_foreground( ConsolePlatform* platform, ConsoleBuffer* buffer, ConsoleColor color )
{
    HANDLE handle = console_platform_handle( platform, buffer );
    CONSOLE_SCREEN_BUFFER_INFO info;
    if ( !GetConsoleScreenBufferInfo( handle, &info ) ) return false;

    WORD attributes = info.wAttributes
        & ~( FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY );

    switch ( color )
    {
        case ConsoleColorBlue: attributes |= FOREGROUND_BLUE; break;
        case ConsoleColorGreen: attributes |= FOREGROUND_GREEN; break;
        case ConsoleColorCyan: attributes |= FOREGROUND_GREEN | FOREGROUND_BLUE; break;
        case ConsoleColorRed: attributes |= FOREGROUND_RED; break;
        case ConsoleColorMagenta: attributes |= FOREGROUND_RED | FOREGROUND_BLUE; break;
        case ConsoleColorYellow: attributes |= FOREGROUND_RED | FOREGROUND_GREEN; break;
        case ConsoleColorBrightBlack: attributes |= FOREGROUND_INTENSITY; break;
        case ConsoleColorBrightBlue: attributes |= FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case ConsoleColorBrightGreen: attributes |= FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
        case ConsoleColorBrightCyan: attributes |= FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case ConsoleColorBrightRed: attributes |= FOREGROUND_RED | FOREGROUND_INTENSITY; break;
        case ConsoleColorBrightMagenta: attributes |= FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case ConsoleColorBrightYellow: attributes |= FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
        case ConsoleColorBrightWhite:
        case ConsoleColorReset:
        case ConsoleColorWhite:
            attributes |= FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
            if ( color == ConsoleColorBrightWhite ) attributes |= FOREGROUND_INTENSITY;
            break;
        case ConsoleColorBlack:
        default:
            break;
    }

    return SetConsoleTextAttribute( handle, attributes ) != 0;
}

bool console_platform_set_cursor_visible( ConsolePlatform* platform, ConsoleBuffer* buffer, bool visible )
{
    HANDLE handle = console_platform_handle( platform, buffer );
    CONSOLE_CURSOR_INFO info;
    if ( !GetConsoleCursorInfo( handle, &info ) ) return false;

    info.bVisible = visible ? TRUE : FALSE;
    return SetConsoleCursorInfo( handle, &info ) != 0;
}

bool console_platform_poll_event( ConsolePlatform* platform, ConsoleEvent* event )
{
    DWORD available;
    if ( !GetNumberOfConsoleInputEvents( platform->input, &available ) ) return false;

    while ( available-- )
    {
        INPUT_RECORD record;
        DWORD read;
        if ( !ReadConsoleInputW( platform->input, &record, 1, &read ) || read == 0 ) return false;

        if ( record.EventType == WINDOW_BUFFER_SIZE_EVENT )
        {
            event->type = ConsoleEventResize;
            event->size.width = (uint16_t)record.Event.WindowBufferSizeEvent.dwSize.X;
            event->size.height = (uint16_t)record.Event.WindowBufferSizeEvent.dwSize.Y;
            return true;
        }

        if ( record.EventType == MOUSE_EVENT )
        {
            MOUSE_EVENT_RECORD* mouse = &record.Event.MouseEvent;

            bool left = ( mouse->dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED ) != 0;
            bool middle = ( mouse->dwButtonState & FROM_LEFT_2ND_BUTTON_PRESSED ) != 0;
            bool right = ( mouse->dwButtonState & RIGHTMOST_BUTTON_PRESSED ) != 0;

            ConsoleMouseState state = { 0 };

            state.left = ( ConsoleMouseButtonState )(
                ( (unsigned)platform->previous_left << 1 ) | (unsigned)left );
            state.middle = ( ConsoleMouseButtonState )(
                ( (unsigned)platform->previous_middle << 1 ) | (unsigned)middle );
            state.right = ( ConsoleMouseButtonState )(
                ( (unsigned)platform->previous_right << 1 ) | (unsigned)right );

            platform->previous_left = left;
            platform->previous_middle = middle;
            platform->previous_right = right;

            event->type = ConsoleEventMouse;
            event->mouse.row = (uint16_t)mouse->dwMousePosition.Y;
            event->mouse.column = (uint16_t)mouse->dwMousePosition.X;
            event->mouse.wheel_delta = 0;
            event->mouse.state = state;

            if ( mouse->dwEventFlags == MOUSE_MOVED )
                event->mouse.action = ConsoleMouseActionMoved;
            else if ( mouse->dwEventFlags == MOUSE_WHEELED )
            {
                event->mouse.action = ConsoleMouseActionScrolled;
                event->mouse.wheel_delta = (int16_t)( (short)HIWORD( mouse->dwButtonState ) );
            }
            else
                event->mouse.action = ConsoleMouseActionMoved;

            return true;
        }

        if ( record.EventType != KEY_EVENT || !record.Event.KeyEvent.bKeyDown ) continue;

        KEY_EVENT_RECORD* key = &record.Event.KeyEvent;
        event->type = ConsoleEventKey;
        event->key.ctrl = ( key->dwControlKeyState & ( LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED ) ) != 0;
        event->key.alt = ( key->dwControlKeyState & ( LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED ) ) != 0;
        event->key.shift = ( key->dwControlKeyState & SHIFT_PRESSED ) != 0;
        event->key.character = 0;

        switch ( key->wVirtualKeyCode )
        {
            case VK_RETURN: event->key.key = ConsoleKeyEnter; return true;
            case VK_ESCAPE: event->key.key = ConsoleKeyEscape; return true;
            case VK_BACK: event->key.key = ConsoleKeyBackspace; return true;
            case VK_DELETE: event->key.key = ConsoleKeyDelete; return true;
            case VK_LEFT: event->key.key = ConsoleKeyLeft; return true;
            case VK_RIGHT: event->key.key = ConsoleKeyRight; return true;
            case VK_UP: event->key.key = ConsoleKeyUp; return true;
            case VK_DOWN: event->key.key = ConsoleKeyDown; return true;
            case VK_HOME: event->key.key = ConsoleKeyHome; return true;
            case VK_END: event->key.key = ConsoleKeyEnd; return true;
            case VK_TAB: event->key.key = ConsoleKeyTab; return true;
            default:
                event->key.key = ConsoleKeyCharacter;
                if ( key->uChar.UnicodeChar >= 32 && key->uChar.UnicodeChar <= 126 )
                    event->key.character = (char)key->uChar.UnicodeChar;
                else if ( key->uChar.UnicodeChar == '\t' )
                    event->key.key = ConsoleKeyTab;
                return true;
        }
    }

    return false;
}
