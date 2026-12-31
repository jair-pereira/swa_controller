// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

#include "TimedCommandProcessing.h"
#include "cobs.h"

#define ENCODED_SIZE (sizeof(Message_t) + 1) // 8 (message) +1 (cobs)

static uint8_t encoded[ENCODED_SIZE];
static uint8_t length = 0;

MessageStatus_t CommandProcessing_feed(uint8_t byte, Message_t *message){
    MessageStatus_t status = MESSAGE_WAIT;

    // accumulate encoded frame bytes until proper size to decode
    if(byte != 0x00){ // COBS messages always end with a 0
        if(length < ENCODED_SIZE)
            encoded[length++] = byte;
        if(length <= ENCODED_SIZE)
            length++; // expected length=ENCODED_SIZE-1, otherwise too long
    }
    // decode
    else if(length > 0x00){ // and byte == 0x00
        status = MESSAGE_BAD;

        if(length == ENCODED_SIZE){ // if proper size, decode
            cobs_decode_result result = cobs_decode(message, sizeof(Message_t), encoded, ENCODED_SIZE);
            if(result.status == COBS_DECODE_OK && result.out_len == sizeof(Message_t)){
                status = MESSAGE_READY;
            }
        }
        length = 0; // reset counter (and if not proper size, drop it)
    }

    return status;
}
