#pragma once
#ifndef CONSOLE_INTERNAL_H
#define CONSOLE_INTERNAL_H

#include "console.h"

typedef struct ConsolePlatform ConsolePlatform;

ConsolePlatform* console_platform_create();
void console_platform_destroy( ConsolePlatform* platform );
bool console_platform_initialize( ConsolePlatform* platform );
void console_platform_shutdown( ConsolePlatform* platform );

ConsoleBuffer* console_platform_create_buffer( ConsolePlatform* platform );
bool console_platform_destroy_buffer( ConsolePlatform* platform, ConsoleBuffer* buffer );
bool console_platform_activate_buffer( ConsolePlatform* platform, ConsoleBuffer* buffer );

bool console_platform_get_size( ConsolePlatform* platform, ConsoleSize* size );
bool console_platform_clear( ConsolePlatform* platform, ConsoleBuffer* buffer );
bool console_platform_move_cursor( ConsolePlatform* platform, ConsoleBuffer* buffer, uint16_t row, uint16_t column );
bool console_platform_write( ConsolePlatform* platform, ConsoleBuffer* buffer, const char* text, size_t length );
bool console_platform_set_foreground( ConsolePlatform* platform, ConsoleBuffer* buffer, ConsoleColor color );
bool console_platform_set_cursor_visible( ConsolePlatform* platform, ConsoleBuffer* buffer, bool visible );
bool console_platform_poll_event( ConsolePlatform* platform, ConsoleEvent* event );

#endif // CONSOLE_INTERNAL_H
