#pragma once
#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct Console Console;
typedef struct ConsoleBuffer ConsoleBuffer;

typedef struct ConsoleSize
{
    uint16_t width;
    uint16_t height;
} ConsoleSize;

typedef enum ConsoleKey
{
    ConsoleKeyCharacter,
    ConsoleKeyEnter,
    ConsoleKeyEscape,
    ConsoleKeyBackspace,
    ConsoleKeyDelete,
    ConsoleKeyLeft,
    ConsoleKeyRight,
    ConsoleKeyUp,
    ConsoleKeyDown,
    ConsoleKeyHome,
    ConsoleKeyEnd,
    ConsoleKeyTab,
} ConsoleKey;

typedef struct ConsoleKeyEvent
{
    ConsoleKey key;
    char character;
    bool ctrl;
    bool alt;
    bool shift;
} ConsoleKeyEvent;

typedef enum ConsoleMouseAction
{
    ConsoleMouseActionMoved,
    ConsoleMouseActionScrolled,
} ConsoleMouseAction;

typedef enum ConsoleMouseButtonState
{
    ConsoleMouseButtonNone = 0,
    ConsoleMouseButtonPressed = 1,
    ConsoleMouseButtonReleased = 2,
    ConsoleMouseButtonHeld = 3,
} ConsoleMouseButtonState;

typedef struct ConsoleMouseState
{
    ConsoleMouseButtonState left : 2;
    ConsoleMouseButtonState middle : 2;
    ConsoleMouseButtonState right : 2;
} ConsoleMouseState;

typedef struct ConsoleMouseEvent
{
    ConsoleMouseAction action;
    uint16_t row;
    uint16_t column;
    int16_t wheel_delta;
    ConsoleMouseState state;
} ConsoleMouseEvent;

typedef enum ConsoleEventType
{
    ConsoleEventKey,
    ConsoleEventMouse,
    ConsoleEventResize,
} ConsoleEventType;

typedef struct ConsoleEvent
{
    ConsoleEventType type;
    union
    {
        ConsoleKeyEvent key;
        ConsoleMouseEvent mouse;
        ConsoleSize size;
    };
} ConsoleEvent;

typedef enum ConsoleColor
{
    ConsoleColorReset,
    ConsoleColorBlack,
    ConsoleColorBlue,
    ConsoleColorGreen,
    ConsoleColorCyan,
    ConsoleColorRed,
    ConsoleColorMagenta,
    ConsoleColorYellow,
    ConsoleColorWhite,
    ConsoleColorBrightBlack,
    ConsoleColorBrightBlue,
    ConsoleColorBrightGreen,
    ConsoleColorBrightCyan,
    ConsoleColorBrightRed,
    ConsoleColorBrightMagenta,
    ConsoleColorBrightYellow,
    ConsoleColorBrightWhite,
} ConsoleColor;

Console* console_create();
void console_destroy( Console* console );

bool console_initialize( Console* console );

// NULL identifies the console's primary screen buffer.
ConsoleBuffer* console_create_buffer( Console* console );
bool console_destroy_buffer( Console* console, ConsoleBuffer* buffer );
bool console_activate_buffer( Console* console, ConsoleBuffer* buffer );

bool console_get_size( Console* console, ConsoleSize* size );
bool console_clear( Console* console, ConsoleBuffer* buffer );
bool console_move_cursor( Console* console, ConsoleBuffer* buffer, uint16_t row, uint16_t column );
bool console_write( Console* console, ConsoleBuffer* buffer, const char* text, size_t length );
bool console_set_foreground( Console* console, ConsoleBuffer* buffer, ConsoleColor color );

bool console_set_cursor_visible( Console* console, ConsoleBuffer* buffer, bool visible );
bool console_poll_event( Console* console, ConsoleEvent* event );

#endif // CONSOLE_H
