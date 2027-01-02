// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

/*
[MODE][TARGET][VALUE][TIME_MS]
    COBS (zero ends the message)
     LSB-first
*/

#pragma once
#include <inttypes.h>
#include "TimedCommand.h"

typedef enum{
    LIVE_CMD    = 1,
    BATCH_CMD   = 2,
    BATCH_START = 3,
    BATCH_CLEAR = 4,
} Mode_t;

typedef struct{
    uint8_t mode;
    TimedCommand_t command;
} Message_t;

uint8_t MessageDecoder_process(uint8_t byte, Message_t *message); //1: message decoded, 0: error
