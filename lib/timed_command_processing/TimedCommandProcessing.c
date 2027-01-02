// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

#include "TimedCommandProcessing.h"
#include "TimedCommandQueue.h"
#include "Joycon.h"

#define BATCH_SIZE 128 // must be 2^n, max size: 128 (holds 127 commands)

static TimedCommand_t data[BATCH_SIZE];
static CommandQueue_t batch;
static uint32_t       start_time;
static uint8_t        running;

void CommandProcessing_init(void){
    CommandQueue_init(&batch, data, BATCH_SIZE);
}

void CommandProcessing_batch_dispatch(const Message_t *message, uint32_t now){
    switch(message->mode){
        case BATCH_CMD:
            if(!running){
                CommandQueue_push(&batch, &message->command);
            }
            break;
        case BATCH_START:
            // value = number of commands in this batch
            if(!running && CommandQueue_count(&batch) == message->command.value){ // dont play if different than expected
                start_time = now;
                running = 1;
            }
            break;
        case BATCH_CLEAR:
            CommandQueue_clear(&batch);
            Joycon_release();
            running = 0;
            break;
    }
}

void CommandProcessing_update_joycon_state(uint32_t now){
    if(!running){
        return;
    }

    TimedCommand_t *command = CommandQueue_peek(&batch);
    if(!command){ // empty queue
        running = 0;
    } 
    else if(command->time_ms <= now - start_time){
        Joycon_set_input(command->target, command->value);
        CommandQueue_drop(&batch);
    }
}
