#include "input/I2CKeyboardScanner.h"
#include "input/I2CKeyboardInputDriver.h"

#include "util/ILog.h"
#include <Wire.h>

enum KeyboardAddresses {
    SCAN_TDECK_KB_ADDR = 0x55, // also BQ27720
    SCAN_TCA8418_KB_ADDR = 0x34,
    SCAN_CARDKB_ADDR = 0x5F,
    SCAN_BBQ10_KB_ADDR = 0x1F,
    SCAN_MPR121_KB_ADDR = 0x5A, // also DRV2605 / ATK detachable keyboard left half
    SCAN_ATK_HOST_ADDR = 0x59   // ATK-MeshCombo-V1 host I/O aggregator (D-pad)
};

I2CKeyboardScanner::I2CKeyboardScanner(DeviceGUI *screenControl) : screenControl(screenControl) {}

I2CKeyboardInputDriver *I2CKeyboardScanner::scan(void)
{
    I2CKeyboardInputDriver *driver = nullptr;
#ifndef ARCH_PORTDUINO
#if defined(ATK_MESHCOMBO_V1)
    // ATK board: the I2C peripheral can be left stuck mid-transaction by the
    // boot-time bus scan; resetting before our probe loop ensures NACKs
    // genuinely mean "chip absent" rather than "bus hung". 400kHz matches
    // the FT6336U touch controller already on the same bus.
    Wire.end();
    delay(10);
    Wire.begin(2, 1, 400000);
#endif
    uint8_t i2cKeyboards[] = {SCAN_TDECK_KB_ADDR, SCAN_TCA8418_KB_ADDR, SCAN_CARDKB_ADDR, SCAN_BBQ10_KB_ADDR,
                              SCAN_MPR121_KB_ADDR, SCAN_ATK_HOST_ADDR};
    ILOG_DEBUG("I2CKeyboardScanner scanning...");
    for (uint8_t i = 0; i < sizeof(i2cKeyboards); i++) {
        uint8_t address = i2cKeyboards[i];
        Wire.beginTransmission(address);
        if (Wire.endTransmission() == 0) {
            switch (address) {
#if defined T_DECK
            case SCAN_TDECK_KB_ADDR:
                driver = new TDeckKeyboardInputDriver(address);
                break;
#endif
            case SCAN_TCA8418_KB_ADDR:
#if defined(T_LORA_PAGER)
                driver = new TLoraPagerKeyboardInputDriver(address);
#elif defined(T_DECK_PRO)
                driver = new TDeckProKeyboardInputDriver(address);
#else
                // TODO: driver = new TCA8418KeyboardInputDriver(address);
#endif
                break;
            case SCAN_CARDKB_ADDR:
                driver = new CardKBInputDriver(address);
                break;
            case SCAN_BBQ10_KB_ADDR:
                driver = new BBQ10KeyboardInputDriver(address);
                break;
            case SCAN_MPR121_KB_ADDR:
#if defined(ATK_MESHCOMBO_V1)
                // Same address as MPR121 — on ATK boards this is the left half
                // of the detachable bottom keyboard. Probe success here means
                // the keyboard module is attached.
                driver = new ATKMeshComboKeyboardInputDriver(address);
#else
                // TODO: resolve conflict with DRV2605
                // driver = new MPR121KeyboardInputDriver(address);
#endif
                break;
#if defined(ATK_MESHCOMBO_V1)
            case SCAN_ATK_HOST_ADDR:
                driver = new ATKMeshComboHostInputDriver(address, screenControl);
                break;
#endif
            default:
                break;
            }
        }
    }
    if (I2CKeyboardInputDriver::getI2CKeyboardList().empty()) {
        ILOG_DEBUG("No I2C keyboards found");
    }
#endif
    return driver;
}
