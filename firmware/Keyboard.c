#include <avr/io.h>
#include <avr/wdt.h>
#include <avr/power.h>
#include <util/atomic.h>
#include <LUFA/Drivers/USB/USB.h>
#include "Descriptors.h"
#include "config.h"
#include "repeater.h"

static uint8_t previous_report[sizeof(USB_KeyboardReport_Data_t)];
static USB_ClassInfo_HID_Device_t hid = {
    .Config = {
        .InterfaceNumber = INTERFACE_ID_Keyboard,
        .ReportINEndpoint = {
            .Address = KEYBOARD_EPADDR, .Size = KEYBOARD_EPSIZE, .Banks = 1
        },
        .PrevReportINBuffer = previous_report,
        .PrevReportINBufferSize = sizeof previous_report
    }
};

static volatile uint32_t ticks;
static volatile bool configured;
static volatile bool restart = true;
static bool active, in_poll, neutral_pending;
static Repeater repeater;

static uint32_t clock_ms(void) {
    uint32_t result;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { result = ticks; }
    return result;
}

int main(void) {
    MCUSR &= ~(1 << WDRF);
    wdt_disable();
    clock_prescale_set(clock_div_1);
    /* Free-running timer provides variation in USB enumeration timing. */
    TCCR1B = (1 << CS10);
    USB_Init();
    GlobalInterruptEnable();
    for (;;) {
        USB_USBTask();
        if (!configured || USB_DeviceState != DEVICE_STATE_Configured) {
            continue;
        }
        if (restart || !active) {
            ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { restart = false; }
            uint32_t now = clock_ms();
            if (!active) {
                uint32_t seed = ((uint32_t)TCNT1 << 16) ^ now ^ 0x91e10da5UL;
                repeater_init(&repeater, REPEAT_TEXT, INTERVAL_MINUTES * 60000UL,
                              JITTER_SECONDS * 1000UL, now, seed);
                active = true;
            } else {
                repeater_usb_resume(&repeater, now);
            }
            neutral_pending = true;
        }
        in_poll = true;
        HID_Device_USBTask(&hid);
        in_poll = false;
    }
}

void EVENT_USB_Device_ConfigurationChanged(void) {
    configured = HID_Device_ConfigureEndpoints(&hid);
    restart = true;
    USB_Device_EnableSOFEvents();
}
void EVENT_USB_Device_Disconnect(void) {
    configured = false;
    restart = true;
}
void EVENT_USB_Device_Reset(void) {
    configured = false;
    restart = true;
}
void EVENT_USB_Device_Suspend(void) { restart = true; }
void EVENT_USB_Device_ControlRequest(void) {
    HID_Device_ProcessControlRequest(&hid);
}
void EVENT_USB_Device_StartOfFrame(void) {
    ++ticks;
    HID_Device_MillisecondElapsed(&hid);
}

bool CALLBACK_HID_Device_CreateHIDReport(
    USB_ClassInfo_HID_Device_t *const interface, uint8_t *const report_id,
    const uint8_t report_type, void *data, uint16_t *const size) {
    (void)interface; (void)report_id; (void)report_type;
    USB_KeyboardReport_Data_t *report = data;
    *report = (USB_KeyboardReport_Data_t){0};
    *size = sizeof *report;
    if (!active || restart || !configured) return false;
    if (neutral_pending) {
        if (in_poll) { neutral_pending = false; return true; }
        return false;
    }
    /* Control GET_REPORT reads state but must not advance the sequence. */
    bool changed = in_poll && repeater_step(&repeater, clock_ms());
    report->Modifier = repeater.report.modifier;
    report->KeyCode[0] = repeater.report.key;
    return changed;
}

void CALLBACK_HID_Device_ProcessHIDReport(
    USB_ClassInfo_HID_Device_t *const interface, const uint8_t report_id,
    const uint8_t report_type, const void *data, const uint16_t size) {
    (void)interface; (void)report_id; (void)report_type; (void)data; (void)size;
}
