// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

#include "TimedCommandQueue.h"
#include <inttypes.h>

void CommandQueue_init(CommandQueue_t *cq, TimedCommand_t *data, uint8_t max_size){
    cq->data = data;
    cq->max_size  = max_size;
    cq->write_idx = 0;
    cq->read_idx  = 0;
}

uint8_t CommandQueue_push(CommandQueue_t *cq, const TimedCommand_t *command){
    uint8_t success = 0;

    uint8_t next = CommandQueue_next_idx(cq->write_idx, cq->max_size);

    if(next != cq->read_idx){ // full when next_write==read
        cq->data[cq->write_idx] = *command;
        cq->write_idx = next;
        success = 1;
    }

    return success;
}

TimedCommand_t *CommandQueue_peek(CommandQueue_t *cq){
    if(cq->read_idx == cq->write_idx) // empty
        return 0; 
    return &cq->data[cq->read_idx];
}

void CommandQueue_drop(CommandQueue_t *cq){
    if(!CommandQueue_is_empty(cq)){
        // *data = cq->data[cq->read_idx];
        cq->read_idx = CommandQueue_next_idx(cq->read_idx, cq->max_size);
    }
}

void CommandQueue_clear(CommandQueue_t *cq){
    cq->read_idx = cq->write_idx;
}
