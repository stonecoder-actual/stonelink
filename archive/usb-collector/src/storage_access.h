#pragma once
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
bool storage_access_init(void);
bool storage_access_take(TickType_t timeout);
void storage_access_give(void);
// Accessed only while the gate is held. HTTP must not stall manual power prompts.
void storage_access_collection_active(bool active);
bool storage_access_background_allowed(void);
