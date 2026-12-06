#pragma once
#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdbool.h>
#include <stddef.h>

#define DISPLAY_MAX_MESSAGE_LENGTH 500
#define DISPLAY_NAME_LENGTH 32

typedef struct Display Display;

typedef enum DisplayAction
{
    DisplayActionNone,
    DisplayActionSend,
    DisplayActionExit,
} DisplayAction;

typedef struct DisplayEvent
{
    DisplayAction action;
    const char* message;
    size_t message_length;
} DisplayEvent;

Display* display_create();
void display_destroy( Display* display );

bool display_initialize( Display* display );
bool display_join_room( Display* display, const char* room );
bool display_add_message( Display* display, const char* user,
    const char* message, size_t message_length );

bool display_poll_event( Display* display, DisplayEvent* event );

#endif // DISPLAY_H
