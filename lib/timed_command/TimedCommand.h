// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <inttypes.h>

typedef struct{
    uint8_t target;
    uint16_t value;
    uint32_t time_ms;
} TimedCommand_t;
