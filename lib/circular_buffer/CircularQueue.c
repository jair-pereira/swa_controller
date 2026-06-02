/*
Implementation of a CircularQueue to store bytes
  - full when read==(write+1)
  - empty when read==write
    - to decide: we could simply overwrite older data
  - avoid modulo operation but requires size to be 2^n
    - for 1 byte, it makes the max size only 128 
    - to decide: would a simple overflow handle this properly?
  reference: making embedded systems elicia white page 203

Copyright (C) 2026  Jair Pereira Junior
SPDX-License-Identifier: GPL-3.0-or-later

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#include "CircularQueue.h"
#include <inttypes.h>
#include <util/atomic.h> 

void CircularQueue_init(CircularQueue_t *cq, uint8_t *data, uint8_t max_size){
  cq->data = data;
  cq->max_size  = max_size;
  cq->read_idx  = 0;
  cq->write_idx = 0;
}

uint8_t CircularQueue_push(CircularQueue_t *cq, uint8_t data){
  uint8_t success = 0;

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
    uint8_t next = CircularQueue_next_idx(cq->write_idx, cq->max_size);
    if(next != cq->read_idx){ // full when next_write==read
      cq->data[cq->write_idx] = data;
      cq->write_idx = next;
      success = 1;
    }
  }

  return success;
}

uint8_t CircularQueue_pop(CircularQueue_t *cq, uint8_t *data){
	uint8_t success = 0;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
		if(!CircularQueue_is_empty(cq)){
			*data = cq->data[cq->read_idx];
			cq->read_idx = CircularQueue_next_idx(cq->read_idx, cq->max_size);
			success = 1;
		}
	}

	return success;
}