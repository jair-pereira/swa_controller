// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MessageDecoder.h"
#include "cobs.h"

#define ENCODED_SIZE (sizeof(Message_t) + 1) // 8 (message) +1 (cobs)

static uint8_t encoded[ENCODED_SIZE];
static uint8_t length = 0;

static uint8_t MessageDecoder_decode_frame(Message_t *message){
    uint8_t size = length;
    length = 0; // reset counter for the next frame

    // guard
    if(size != ENCODED_SIZE){
        return 0;
    }

    cobs_decode_result result = cobs_decode(message, sizeof(Message_t), encoded, ENCODED_SIZE);
    return result.status == COBS_DECODE_OK && result.out_len == sizeof(Message_t);
}

uint8_t MessageDecoder_process(uint8_t byte, Message_t *message){
    if(byte == 0x00){ // COBS messages always end with a 0
        return MessageDecoder_decode_frame(message);
    }

    // accumulate encoded frame bytes until end of message
    if(length < ENCODED_SIZE){
        encoded[length++] = byte;
    } 
    else if(length == ENCODED_SIZE){
        length++; // overflow: expected length=ENCODED_SIZE-1
    }
    return 0; // message not ready or error
}
