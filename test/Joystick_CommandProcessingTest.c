/*
Nintendo Switch Fightstick - Proof-of-Concept

Based on the LUFA library's Low-Level Joystick Demo
    (C) Dean Camera
Based on the HORI's Pokken Tournament Pro Pad design
    (C) HORI

This project implements a modified version of HORI's Pokken Tournament Pro Pad
USB descriptors to allow for the creation of custom controllers for the
Nintendo Switch. This also works to a limited degree on the PS3.

Since System Update v3.0.0, the Nintendo Switch recognizes the Pokken
Tournament Pro Pad as a Pro Controller. Physical design limitations prevent
the Pokken Controller from functioning at the same level as the Pro
Controller. However, by default most of the descriptors are there, with the
exception of Home and Capture. Descriptor modification allows us to unlock
these buttons for our use.
*/

/** \file
 *
 *  Main source file for the Joystick demo. This file contains the main tasks of the demo and
 *  is responsible for the initial application hardware configuration.
 */

 /*
    * This modified version of Joystick.c is under GPL-3.0 or later
        Major Changes:
         - (2026 May)      Implemented timed commands
         - (2026 May)      Implemented circular queue for RX
         - (2026 December) Implemented timed commands queue 
         - (2027 January)  Implemented timed commands decoding (cobs)

    * Copyright (C) 2026  Jair Pereira Junior
    * SPDX-License-Identifier: GPL-3.0-or-later 
 */

#include "Timer1.h"
#include "CircularQueue.h"
#include "TimedCommandQueue.h"
#include "TimedCommandProcessing.h"
#include "../Joystick.h"

uint16_t command_btn = SWITCH_RELEASE;
uint8_t command_lx   = STICK_CENTER, command_ly = STICK_CENTER;
uint8_t command_rx   = STICK_CENTER, command_ry = STICK_CENTER;
uint8_t command_hat  = HAT_CENTER;

#define CMD_SIZE 128
#define BUFFER_SIZE 128
static TimedCommand_t mycmds[CMD_SIZE];
static uint8_t buffer_data[BUFFER_SIZE];

static const uint8_t right_left[] = { // message from python cobs
    0x04, 0x02, 0x05, 0x02, 0x03, 0x2C, 0x01, 0x01, 0x01, 0x00, // HAT_RIGHT  at 300
    0x04, 0x02, 0x05, 0x08, 0x03, 0x68, 0x01, 0x01, 0x01, 0x00, // HAT_CENTER at 360
    0x04, 0x02, 0x05, 0x06, 0x03, 0xF4, 0x01, 0x01, 0x01, 0x00, // HAT_LEFT   at 500
    0x04, 0x02, 0x05, 0x08, 0x03, 0x30, 0x02, 0x01, 0x01, 0x00, // HAT_CENTER at 560
};

static void Mock_right_left(CircularQueue_t *my_queue){
    for(uint8_t i = 0; i < sizeof(right_left); i++){
        CircularQueue_push(my_queue, right_left[i]);
    }
}

static void UpdateState(CommandQueue_t *cmds, uint32_t start_time){
    TimedCommand_t *command = CommandQueue_peek(cmds);

    if(command && command->time_ms <= Timer1_get_ms() - start_time){
        switch(command->target){
            case Button:
                command_btn = command->value;
                break;
            case HAT:
                command_hat = (uint8_t)command->value;
                break;
        }
        CommandQueue_drop(cmds);
    }
}

// Main entry point.
int main(void) {
    sei();

    // We'll start by performing hardware and peripheral setup.
    SetupHardware();
    // We'll then enable global interrupts for our use.
    GlobalInterruptEnable();

    // Timer test
    uint32_t start_time;
    CircularQueue_t my_queue;
    CommandQueue_t cmd_queue;
    uint8_t byte;
    Message_t message; // holds a temporary message
    CircularQueue_init(&my_queue, buffer_data, BUFFER_SIZE);
    CommandQueue_init(&cmd_queue, mycmds, CMD_SIZE);
    Timer1_init();

    start_time = Timer1_get_ms();
    // Once that's done, we'll enter an infinite loop.
    for (;;)
    {
        if(CircularQueue_pop(&my_queue, &byte)){
            if(CommandProcessing_feed(byte, &message) == MESSAGE_READY && message.mode == BATCH_CMD){
                CommandQueue_push(&cmd_queue, &message.command);
            }
        }

        UpdateState(&cmd_queue, start_time);

        // loop commands
        if(CommandQueue_is_empty(&cmd_queue) && CircularQueue_is_empty(&my_queue)){
            Mock_right_left(&my_queue);
            start_time = Timer1_get_ms();
        }

        // We need to run our task to process and deliver data for our IN and OUT endpoints.
        HID_Task();
        // We also need to run the main USB management task.
        USB_USBTask();
    }
}

// Configures hardware and peripherals, such as the USB peripherals.
void SetupHardware(void) {
    // We need to disable watchdog if enabled by bootloader/fuses.
    MCUSR &= ~(1 << WDRF);
    wdt_disable();

    // We need to disable clock division before initializing the USB hardware.
    clock_prescale_set(clock_div_1);
    // We can then initialize our hardware and peripherals, including the USB stack.

    // The USB stack should be initialized last.
    USB_Init();
}

// Fired to indicate that the device is enumerating.
void EVENT_USB_Device_Connect(void) {
    // We can indicate that we're enumerating here (via status LEDs, sound, etc.).
}

// Fired to indicate that the device is no longer connected to a host.
void EVENT_USB_Device_Disconnect(void) {
    // We can indicate that our device is not ready (via status LEDs, sound, etc.).
}

// Fired when the host set the current configuration of the USB device after enumeration.
void EVENT_USB_Device_ConfigurationChanged(void) {
    bool ConfigSuccess = true;

    // We setup the HID report endpoints.
    ConfigSuccess &= Endpoint_ConfigureEndpoint(JOYSTICK_OUT_EPADDR, EP_TYPE_INTERRUPT, JOYSTICK_EPSIZE, 1);
    ConfigSuccess &= Endpoint_ConfigureEndpoint(JOYSTICK_IN_EPADDR, EP_TYPE_INTERRUPT, JOYSTICK_EPSIZE, 1);

    // We can read ConfigSuccess to indicate a success or failure at this point.
}

// Process control requests sent to the device from the USB host.
void EVENT_USB_Device_ControlRequest(void) {
    // We can handle two control requests: a GetReport and a SetReport.
    switch (USB_ControlRequest.bRequest)
    {
        // GetReport is a request for data from the device.
        case HID_REQ_GetReport:
            if (USB_ControlRequest.bmRequestType == (REQDIR_DEVICETOHOST | REQTYPE_CLASS | REQREC_INTERFACE))
            {
                // We'll create an empty report.
                USB_JoystickReport_Input_t JoystickInputData;
                // We'll then populate this report with what we want to send to the host.
                GetNextReport(&JoystickInputData);
                // Since this is a control endpoint, we need to clear up the SETUP packet on this endpoint.
                Endpoint_ClearSETUP();
                // Once populated, we can output this data to the host. We do this by first writing the data to the control stream.
                Endpoint_Write_Control_Stream_LE(&JoystickInputData, sizeof(JoystickInputData));
                // We then acknowledge an OUT packet on this endpoint.
                Endpoint_ClearOUT();
            }

            break;
        case HID_REQ_SetReport:
            if (USB_ControlRequest.bmRequestType == (REQDIR_HOSTTODEVICE | REQTYPE_CLASS | REQREC_INTERFACE))
            {
                // We'll create a place to store our data received from the host.
                USB_JoystickReport_Output_t JoystickOutputData;
                // Since this is a control endpoint, we need to clear up the SETUP packet on this endpoint.
                Endpoint_ClearSETUP();
                // With our report available, we read data from the control stream.
                Endpoint_Read_Control_Stream_LE(&JoystickOutputData, sizeof(JoystickOutputData));
                // We then send an IN packet on this endpoint.
                Endpoint_ClearIN();
            }

            break;
    }
}

// Process and deliver data from IN and OUT endpoints.
void HID_Task(void) {
    // If the device isn't connected and properly configured, we can't do anything here.
    if (USB_DeviceState != DEVICE_STATE_Configured)
      return;

    // We'll start with the OUT endpoint.
    Endpoint_SelectEndpoint(JOYSTICK_OUT_EPADDR);
    // We'll check to see if we received something on the OUT endpoint.
    if (Endpoint_IsOUTReceived())
    {
        // If we did, and the packet has data, we'll react to it.
        if (Endpoint_IsReadWriteAllowed())
        {
            // We'll create a place to store our data received from the host.
            USB_JoystickReport_Output_t JoystickOutputData;
            // We'll then take in that data, setting it up in our storage.
            Endpoint_Read_Stream_LE(&JoystickOutputData, sizeof(JoystickOutputData), NULL);
            // At this point, we can react to this data.
            // However, since we're not doing anything with this data, we abandon it.
        }
        // Regardless of whether we reacted to the data, we acknowledge an OUT packet on this endpoint.
        Endpoint_ClearOUT();
    }

    // We'll then move on to the IN endpoint.
    Endpoint_SelectEndpoint(JOYSTICK_IN_EPADDR);
    // We first check to see if the host is ready to accept data.
    if (Endpoint_IsINReady())
    {
        // We'll create an empty report.
        USB_JoystickReport_Input_t JoystickInputData;
        // We'll then populate this report with what we want to send to the host.
        GetNextReport(&JoystickInputData);
        // Once populated, we can output this data to the host. We do this by first writing the data to the control stream.
        Endpoint_Write_Stream_LE(&JoystickInputData, sizeof(JoystickInputData), NULL);
        // We then send an IN packet on this endpoint.
        Endpoint_ClearIN();

        /* Clear the report data afterwards */
        // memset(&JoystickInputData, 0, sizeof(JoystickInputData));
    }
}

// Prepare the next report for the host.
void GetNextReport(USB_JoystickReport_Input_t* const ReportData) {
    /* Clear the report contents */
    memset(ReportData, 0, sizeof(USB_JoystickReport_Input_t));
    
    ReportData->LX = command_lx;
    ReportData->LY = command_ly;
    ReportData->RX = command_rx;
    ReportData->RY = command_ry;
    ReportData->HAT = command_hat;
    ReportData->Button = command_btn;
    
}
