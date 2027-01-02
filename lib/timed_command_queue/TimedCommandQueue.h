// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

/* 
Follow similar design to CircularQueue adapted to store TimedCommands
    - pop replaced by peek and drop since we need to peek at the command to decide what to do
*/ 

#pragma once
#include <inttypes.h>
#include "TimedCommand.h"

typedef struct{
    TimedCommand_t *data;
    uint8_t max_size; // must be 2^n, max size: 128
    uint8_t write_idx;
    uint8_t read_idx;
} CommandQueue_t;

void CommandQueue_init(CommandQueue_t *cq, TimedCommand_t *data, uint8_t max_size);
uint8_t CommandQueue_push(CommandQueue_t *cq, const TimedCommand_t *command);
TimedCommand_t *CommandQueue_peek(CommandQueue_t *cq);   // 0 when empty
void CommandQueue_drop(CommandQueue_t *cq);
void CommandQueue_clear(CommandQueue_t *cq);

static inline uint8_t CommandQueue_next_idx(uint8_t current_idx, uint8_t max_size){
    return (uint8_t)((current_idx + 1) & (max_size - 1));
}

static inline uint8_t CommandQueue_is_empty(CommandQueue_t *cq){
    return cq->read_idx==cq->write_idx;
}

static inline uint8_t CommandQueue_is_full(CommandQueue_t *cq){
    return cq->read_idx == CommandQueue_next_idx(cq->write_idx, cq->max_size);
}

static inline uint8_t CommandQueue_count(CommandQueue_t *cq){
    return (uint8_t)((cq->write_idx - cq->read_idx) & (cq->max_size - 1));
}
