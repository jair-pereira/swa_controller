// SPDX-FileCopyrightText: 2026 Jair Pereira Junior
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Joycon.h"

#define NEUTRAL { \
    .Button = SWITCH_RELEASE, \
    .HAT    = HAT_CENTER, \
    .LX     = STICK_CENTER, .LY = STICK_CENTER, \
    .RX     = STICK_CENTER, .RY = STICK_CENTER, \
}

static USB_JoystickReport_Input_t state = NEUTRAL;

void Joycon_set_input(uint8_t target, uint16_t value){
    switch(target){
        case Button: state.Button = value;          break;
        case LX:     state.LX     = (uint8_t)value; break;
        case LY:     state.LY     = (uint8_t)value; break;
        case RX:     state.RX     = (uint8_t)value; break;
        case RY:     state.RY     = (uint8_t)value; break;
        case HAT:    state.HAT    = (uint8_t)value; break;
        default:     Joycon_release();              break;
    }
}

void Joycon_release(void){
    state = (USB_JoystickReport_Input_t)NEUTRAL;
}

const USB_JoystickReport_Input_t *Joycon_get_state(void){
    return &state;
}
