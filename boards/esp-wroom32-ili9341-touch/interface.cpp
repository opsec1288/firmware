// =====================================================================================
//  boards/esp-wroom32-ili9341-touch/interface.cpp
//
//  ESP32 DevKitC (WROOM-32) + 2.4"/2.8" ILI9341 240x320 SPI TFT with XPT2046 resistive
//  touch (generic 4-pin SPI modules wired with dupont jumpers). See connections.md.
//
//  Inputs: XPT2046 touch on the display SPI bus + the dev kit BOOT button (GPIO0).
//  Everything else (SD, CC1101, NRF24, GPS, I2C, ...) is on bruceConfigPins defaults
//  and can be re-mapped at runtime from Config > Set Device pins.
// =====================================================================================

#include "CYD28_TouchscreenR.h"
#include "core/powerSave.h"
#include "core/utils.h"
#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/buttons.h"
#include "hal/inputs/touch.h"
#include <Arduino.h>
#include <interface.h>

#define BOOT_BTN 0
#define XPT2046_CS CYD28_TouchR_CS

extern CYD28_TouchR touch; // defined by hal/inputs/touch.cpp

static DeviceButtons buttonsCfg() { return DeviceButtons{BOOT_BTN}; }

// The XPT2046 reports landscape (rotation 1) coordinates; the calibration (NVS "touch_cal")
// takes care of how it is physically mounted
static DeviceTouch touchCfg() {
    DeviceTouch cfg;
    // rotation:        0      1      2      3
    const bool swapXY[4] = {true, false, true, false};
    const bool mirrorX[4] = {true, false, false, true};
    const bool mirrorY[4] = {false, false, true, true};
    for (int i = 0; i < 4; i++) {
        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];
    }
    return cfg;
}

/***************************************************************************************
** Function name: _setup_gpio()
** Location: main.cpp
** Description:   initial setup for the device
***************************************************************************************/
void _setup_gpio() {
    bruceConfigPins.i2c_bus = {(gpio_num_t)21, (gpio_num_t)22};   // sda, scl (PN532, etc.)
    bruceConfigPins.irTx = 2;
    bruceConfigPins.irRx = 34;  // input-only pin, perfect for an IR receiver
    bruceConfigPins.rfTx = 2;
    bruceConfigPins.rfRx = 34;
    bruceConfigPins.rotation = 1;
    bruceConfigPins.uart_bus = {(gpio_num_t)3, (gpio_num_t)1};    // rx, tx (Flipper serial / CH9329)
    bruceConfigPins.gps_bus = {(gpio_num_t)26, (gpio_num_t)25};  // rx, tx (NEO-6M)
    bruceConfigPins.badusb_bus = {(gpio_num_t)3, (gpio_num_t)1}; // rx, tx (CH9329)
    // Board's default/generic SPI bus (used by drivers without their own bus, e.g. RC522-SPI)
    bruceConfigPins.outer_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)15};
    // No dedicated PN532 pins on this board; PN532_bus shares the same slot as outer_bus
    bruceConfigPins.PN532_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)15};
    // CC1101/NRF24/SDCARD share the main SPI bus (sck=18, miso=19, mosi=23)
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)14,
        (gpio_num_t)27, GPIO_NUM_NC
    }; // sck,miso,mosi,cs,gdo0,gdo2
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)14, (gpio_num_t)27
    }; // sck,miso,mosi,cs(ss),ce
    bruceConfigPins.SDCARD_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)13
    }; // sck,miso,mosi,cs

    hal_buttons_init(buttonsCfg(), 1);

    // Park every chip select on the shared SPI bus HIGH before the display comes up
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);
    pinMode(XPT2046_CS, OUTPUT);
    digitalWrite(XPT2046_CS, HIGH);
    pinMode(bruceConfigPins.CC1101_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.CC1101_bus.cs, HIGH);
    pinMode(bruceConfigPins.NRF24_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    pinMode(bruceConfigPins.SDCARD_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.SDCARD_bus.cs, HIGH);
}

/***************************************************************************************
** Function name: _post_setup_gpio()
** Location: main.cpp
** Description:   second stage gpio setup to make a few functions work
***************************************************************************************/
void _post_setup_gpio() {
    // Brightness control must be initialized after tft
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);
    // Touch shares the display SPI bus, so it can only start once the TFT is up
    if (!hal_touch_init(touchCfg(), 0, true)) Serial.println("Touch IC not Started");
    else Serial.println("Touch IC Started");
}

/*********************************************************************
** Function: setBrightness
** location: settings.cpp
** set brightness value
**********************************************************************/
void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

/*********************************************************************
** Function: InputHandler
** Handles the variables PrevPress, NextPress, SelPress, AnyKeyPress and EscPress
**********************************************************************/
void InputHandler(void) {
    static unsigned long tm = 0;
    checkPowerSaveTime();
    if (millis() - tm > 200 || LongPress) {
        BruceTouchPoint t;
        if (hal_touch_read(touchCfg(), t)) {
            tm = millis();
            hal_touch_apply(t);
        }
    }
    hal_buttons_poll_1(buttonsCfg());
}
