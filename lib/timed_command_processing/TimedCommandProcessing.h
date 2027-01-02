// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

/*
    This is the "controller" as in MVC.
        - currently it has batch logic but there is not really strong reason to split into a different module
*/

#pragma once
#include <inttypes.h>
#include "MessageDecoder.h"

void CommandProcessing_init(void);
void CommandProcessing_batch_dispatch(const Message_t *message, uint32_t now); // route the message
void CommandProcessing_update_joycon_state(uint32_t now);
