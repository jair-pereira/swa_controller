// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <inttypes.h>

typedef struct{
    uint8_t *data;    // stores bytes
    uint8_t max_size; // the actual max size is 128 due to the modulo hack (todo: search possible solutions if bottleneck)
    volatile uint8_t write_idx;
    volatile uint8_t read_idx;
} CircularQueue_t;

void CircularQueue_init(CircularQueue_t *cq, uint8_t *data, uint8_t max_size);
uint8_t CircularQueue_push(CircularQueue_t *cq, uint8_t data);
uint8_t CircularQueue_pop(CircularQueue_t *cq, uint8_t *data);

static inline uint8_t CircularQueue_next_idx(uint8_t current_idx, uint8_t max_size){
    // a little hack to avoid modulo operation (max_size must be 2^n)
    return (uint8_t)((current_idx + 1) & (max_size - 1));
}

static inline uint8_t CircularQueue_is_empty(CircularQueue_t *cq){
  return cq->read_idx==cq->write_idx;
}

static inline uint8_t CircularQueue_is_full(CircularQueue_t *cq){
  return cq->read_idx == CircularQueue_next_idx(cq->write_idx, cq->max_size);
}
