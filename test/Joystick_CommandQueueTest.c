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
         - (2026 May) Implemented timed commands
         - (2026 May) Implemented circular queue for RX
         - (2026 December) Implemented timed commands queue 

    * Copyright (C) 2026  Jair Pereira Junior
    * SPDX-License-Identifier: GPL-3.0-or-later 
 */

#include "Timer1.h"
#include "CircularQueue.h"
#include "TimedCommandQueue.h"
#include "../Joystick.h"

uint16_t command_btn = SWITCH_RELEASE;
uint8_t command_lx   = STICK_CENTER, command_ly = STICK_CENTER;
uint8_t command_rx   = STICK_CENTER, command_ry = STICK_CENTER;
uint8_t command_hat  = HAT_CENTER;

#define CMD_SIZE 128
#define BUFFER_SIZE 128
static TimedCommand_t mycmds[CMD_SIZE];
static uint8_t buffer_data[BUFFER_SIZE];

static void CircularQueue_push2bytes(CircularQueue_t *my_queue, uint16_t value){
    CircularQueue_push(my_queue, (value >> 8) & 0xFF);
    CircularQueue_push(my_queue,  value       & 0xFF);
}

static void CircularQueue_push4bytes(CircularQueue_t *my_queue, uint32_t value){
    CircularQueue_push(my_queue, (value >> 24) & 0xFF);
    CircularQueue_push(my_queue, (value >> 16) & 0xFF);
    CircularQueue_push(my_queue, (value >> 8)  & 0xFF);
    CircularQueue_push(my_queue,  value        & 0xFF);
}

static void Mock_command(CircularQueue_t *my_queue, uint8_t target, uint16_t value, uint32_t time_ms){
    CircularQueue_push(my_queue, target);
    CircularQueue_push2bytes(my_queue, value);
    CircularQueue_push4bytes(my_queue, time_ms);
}

static void Mock_right_left(CircularQueue_t *my_queue){
    Mock_command(my_queue, HAT,    HAT_RIGHT,      300);
    Mock_command(my_queue, HAT,    HAT_CENTER,     360);
    Mock_command(my_queue, HAT,    HAT_LEFT,       500);
    Mock_command(my_queue, HAT,    HAT_CENTER,     560);
}

static void ISR_RX_Mock(CircularQueue_t *my_queue){
    Mock_command(my_queue, Button, SWITCH_HOME,    140);
    Mock_command(my_queue, Button, SWITCH_RELEASE, 200);
    Mock_right_left(my_queue);
}

static uint8_t Serial_parse(CircularQueue_t *my_queue, TimedCommand_t *command){
    uint8_t p0, p1, p2, p3;

    // guard
    if(!CircularQueue_pop(my_queue, &p0)) 
        return 0; //note: breaking the sucess pattern

    // target
    command->target  = p0;

    // value
    CircularQueue_pop(my_queue, &p1);
    CircularQueue_pop(my_queue, &p0);
    command->value   = ((uint16_t)p1 << 8)  | (uint16_t)p0;
        
    // time
    CircularQueue_pop(my_queue, &p3);
    CircularQueue_pop(my_queue, &p2);
    CircularQueue_pop(my_queue, &p1);
    CircularQueue_pop(my_queue, &p0);
    command->time_ms = ((uint32_t)p3 << 24) | ((uint32_t)p2 << 16) | ((uint32_t)p1 << 8) | (uint32_t)p0;

    return 1;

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
    TimedCommand_t command; // temporary 
    CircularQueue_init(&my_queue, buffer_data, BUFFER_SIZE);
    CommandQueue_init(&cmd_queue, mycmds, CMD_SIZE);
    ISR_RX_Mock(&my_queue);
    Timer1_init();

    start_time = Timer1_get_ms();
    // Once that's done, we'll enter an infinite loop.
    for (;;)
    {
        if(Serial_parse(&my_queue, &command)){
            CommandQueue_push(&cmd_queue, &command);
        }
        UpdateState(&cmd_queue, start_time);
        if(CommandQueue_is_empty(&cmd_queue)){ // reset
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
