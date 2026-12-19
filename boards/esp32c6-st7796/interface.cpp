// =====================================================================================
//  boards/esp32c6-st7796/interface.cpp
//
//  ESP32-C6 dev kit + ST7796S 480x320 SPI TFT with XPT2046 resistive touch
//  (Hosyond / MSP4021-style 4.0" module). See connections.md for the wiring.
//
//  Inputs: XPT2046 touch on the display SPI bus + the dev kit BOOT button (GPIO9).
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

#define BOOT_BTN 9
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
    bruceConfigPins.i2c_bus = {(gpio_num_t)23, (gpio_num_t)22};   // sda, scl (PN532, etc.)
    bruceConfigPins.irTx = 0;
    bruceConfigPins.irRx = 3;
    bruceConfigPins.rfTx = 0;
    bruceConfigPins.rfRx = 3;
    bruceConfigPins.rotation = 1;
    bruceConfigPins.uart_bus = {(gpio_num_t)2, (gpio_num_t)3};   // rx, tx (Flipper serial / CH9329)
    bruceConfigPins.gps_bus = {(gpio_num_t)6, (gpio_num_t)7};    // rx, tx (NEO-6M)
    bruceConfigPins.badusb_bus = {(gpio_num_t)2, (gpio_num_t)3}; // rx, tx (CH9329)
    // Board's default/generic SPI bus (used by drivers without their own bus, e.g. RC522-SPI)
    bruceConfigPins.outer_bus = {(gpio_num_t)21, (gpio_num_t)20, (gpio_num_t)19, (gpio_num_t)10};
    // CC1101/NRF24/SDCARD/W5500 share the main SPI bus (sck=21, miso=20, mosi=19)
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)21, (gpio_num_t)20, (gpio_num_t)19, (gpio_num_t)10,
        (gpio_num_t)11, GPIO_NUM_NC
    }; // sck,miso,mosi,cs,gdo0,gdo2
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)21, (gpio_num_t)20, (gpio_num_t)19, (gpio_num_t)10, (gpio_num_t)11
    }; // sck,miso,mosi,cs(ss),ce
    bruceConfigPins.SDCARD_bus = {
        (gpio_num_t)21, (gpio_num_t)20, (gpio_num_t)19, (gpio_num_t)15
    }; // sck,miso,mosi,cs
#if !defined(LITE_VERSION)
    bruceConfigPins.W5500_bus = {
        (gpio_num_t)21, (gpio_num_t)20, (gpio_num_t)19, (gpio_num_t)10, (gpio_num_t)11, GPIO_NUM_NC
    }; // sck,miso,mosi,cs,int,rst
#endif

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
#if !defined(LITE_VERSION)
    pinMode(bruceConfigPins.W5500_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.W5500_bus.cs, HIGH);
#endif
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
