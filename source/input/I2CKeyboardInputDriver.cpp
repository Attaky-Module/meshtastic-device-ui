
#include "input/I2CKeyboardInputDriver.h"
#include "util/ILog.h"
#include <Arduino.h>
#include <Wire.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp32-hal-i2c.h>
#endif

#if defined(ATK_MESHCOMBO_V1)
#include "graphics/DeviceGUI.h"
#endif

#include "indev/lv_indev_private.h"
#include "lvgl_private.h" // lv_group_t internals + lv_ll for active-screen focus stepping

I2CKeyboardInputDriver::KeyboardList I2CKeyboardInputDriver::i2cKeyboardList;

I2CKeyboardInputDriver::I2CKeyboardInputDriver(void) {}

void I2CKeyboardInputDriver::init(void)
{
    keyboard = lv_indev_create();
    lv_indev_set_type(keyboard, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(keyboard, keyboard_read);

    if (!inputGroup) {
        inputGroup = lv_group_create();
        lv_group_set_default(inputGroup);
    }
    lv_indev_set_group(keyboard, inputGroup);
}

bool I2CKeyboardInputDriver::registerI2CKeyboard(I2CKeyboardInputDriver *driver, std::string name, uint8_t address)
{
    auto keyboardDef = std::unique_ptr<KeyboardDefinition>(new KeyboardDefinition{driver, name, address});
    i2cKeyboardList.push_back(std::move(keyboardDef));
    ILOG_INFO("Registered I2C keyboard: %s at address 0x%02X", name.c_str(), address);
    return true;
}

void I2CKeyboardInputDriver::keyboard_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    // Read from all registered keyboards
    for (auto &keyboardDef : i2cKeyboardList) {
        keyboardDef->driver->readKeyboard(keyboardDef->address, indev, data);
        if (data->state == LV_INDEV_STATE_PRESSED) {
            // If any keyboard reports a key press, we stop reading further
            return;
        }
    }
}

// ---------- TDeckKeyboardInputDriver Implementation ----------

TDeckKeyboardInputDriver::TDeckKeyboardInputDriver(uint8_t address)
{
    registerI2CKeyboard(this, "T-Deck Keyboard", address);
}

/******************************************************************
    LV_KEY_NEXT: Focus on the next object
    LV_KEY_PREV: Focus on the previous object
    LV_KEY_ENTER: Triggers LV_EVENT_PRESSED, LV_EVENT_CLICKED, or LV_EVENT_LONG_PRESSED etc. events
    LV_KEY_UP: Increase value or move upwards
    LV_KEY_DOWN: Decrease value or move downwards
    LV_KEY_RIGHT: Increase value or move to the right
    LV_KEY_LEFT: Decrease value or move to the left
    LV_KEY_ESC: Close or exit (E.g. close a Drop down list)
    LV_KEY_DEL: Delete (E.g. a character on the right in a Text area)
    LV_KEY_BACKSPACE: Delete a character on the left (E.g. in a Text area)
    LV_KEY_HOME: Go to the beginning/top (E.g. in a Text area)
    LV_KEY_END: Go to the end (E.g. in a Text area)

    LV_KEY_UP        = 17,  // 0x11
    LV_KEY_DOWN      = 18,  // 0x12
    LV_KEY_RIGHT     = 19,  // 0x13
    LV_KEY_LEFT      = 20,  // 0x14
    LV_KEY_ESC       = 27,  // 0x1B
    LV_KEY_DEL       = 127, // 0x7F
    LV_KEY_BACKSPACE = 8,   // 0x08
    LV_KEY_ENTER     = 10,  // 0x0A, '\n'
    LV_KEY_NEXT      = 9,   // 0x09, '\t'
    LV_KEY_PREV      = 11,  // 0x0B, '
    LV_KEY_HOME      = 2,   // 0x02, STX
    LV_KEY_END       = 3,   // 0x03, ETX
*******************************************************************/

void TDeckKeyboardInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    char keyValue = 0;
    uint8_t bytes = Wire.requestFrom(address, 1);
    if (Wire.available() > 0 && bytes > 0) {
        keyValue = Wire.read();
        // ignore empty reads and keycode 224(E0, shift-0 on T-Deck) which causes internal issues
        if (keyValue != (char)0x00 && keyValue != (char)0xE0) {
            data->state = LV_INDEV_STATE_PRESSED;
            ILOG_DEBUG("key press value: %d", (int)keyValue);

            switch (keyValue) {
            case 0x0D:
                keyValue = LV_KEY_ENTER;
                break;
            default:
                break;
            }
        } else {
            data->state = LV_INDEV_STATE_RELEASED;
        }
    }
    data->key = (uint32_t)keyValue;
}

// ---------- TCA8418KeyboardInputDriver Implementation ----------

TCA8418KeyboardInputDriver::TCA8418KeyboardInputDriver(uint8_t address)
{
    registerI2CKeyboard(this, "TCA8418 Keyboard", address);
}

void TCA8418KeyboardInputDriver::init(void)
{
    // Additional initialization for TCA8418 if needed
    I2CKeyboardInputDriver::init();
}

void TCA8418KeyboardInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    // TODO
    char keyValue = 0;
    data->state = LV_INDEV_STATE_RELEASED;
    data->key = (uint32_t)keyValue;
}

// ---------- TLoraPagerKeyboardInputDriver Implementation ----------

TLoraPagerKeyboardInputDriver::TLoraPagerKeyboardInputDriver(uint8_t address) : TCA8418KeyboardInputDriver(address)
{
    registerI2CKeyboard(this, "TLora Pager Keyboard", address);
}

void TLoraPagerKeyboardInputDriver::init(void)
{
    // Additional initialization for TLora-Pager if needed
    TCA8418KeyboardInputDriver::init();
}

void TLoraPagerKeyboardInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    // TODO
    char keyValue = 0;
    data->state = LV_INDEV_STATE_RELEASED;
    data->key = (uint32_t)keyValue;
}

// ---------- TDeckProKeyboardInputDriver Implementation ----------

TDeckProKeyboardInputDriver::TDeckProKeyboardInputDriver(uint8_t address) : TCA8418KeyboardInputDriver(address)
{
    registerI2CKeyboard(this, "T-Deck Pro Keyboard", address);
}

void TDeckProKeyboardInputDriver::init(void)
{
    // Additional initialization for TLora-Pager if needed
    TCA8418KeyboardInputDriver::init();
}

void TDeckProKeyboardInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    // TODO
    char keyValue = 0;
    data->state = LV_INDEV_STATE_RELEASED;
    data->key = (uint32_t)keyValue;
}

// ---------- BBQ10KeyboardInputDriver Implementation ----------

BBQ10KeyboardInputDriver::BBQ10KeyboardInputDriver(uint8_t address)
{
    registerI2CKeyboard(this, "BBQ10 Keyboard", address);
}

void BBQ10KeyboardInputDriver::init(void)
{
    I2CKeyboardInputDriver::init();
    // Additional initialization for BBQ10 if needed
}

void BBQ10KeyboardInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    char keyValue = 0;
    uint8_t bytes = Wire.requestFrom(address, 1);
    if (Wire.available() > 0 && bytes > 0) {
        keyValue = Wire.read();
        // ignore empty reads and keycode 224(E0, shift-0 on T-Deck) which causes internal issues
        if (keyValue != (char)0x00 && keyValue != (char)0xE0) {
            data->state = LV_INDEV_STATE_PRESSED;
            ILOG_DEBUG("key press value: %d", (int)keyValue);

            switch (keyValue) {
            case 0x0D:
                keyValue = LV_KEY_ENTER;
                break;
            default:
                break;
            }
        } else {
            data->state = LV_INDEV_STATE_RELEASED;
        }
    }
    data->key = (uint32_t)keyValue;
}

// ---------- CardKBInputDriver Implementation ----------

CardKBInputDriver::CardKBInputDriver(uint8_t address, TwoWire &wire_) : wire(wire_)
{
    registerI2CKeyboard(this, "Card Keyboard", address);
}

void CardKBInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    char keyValue = 0;
    wire.requestFrom(address, 1);
    if (wire.available() > 0) {
        keyValue = wire.read();
        // ignore empty reads and keycode 224 which causes internal issues
        if (keyValue != (char)0x00 && keyValue != (char)0xE0) {
            data->state = LV_INDEV_STATE_PRESSED;
            ILOG_DEBUG("key press value: %d", (int)keyValue);

            switch (keyValue) {
            case 0x0D:
                keyValue = LV_KEY_ENTER;
                break;
            case 0xB4:
                keyValue = LV_KEY_LEFT;
                break;
            case 0xB5:
                keyValue = LV_KEY_UP;
                break;
            case 0xB6:
                keyValue = LV_KEY_DOWN;
                break;
            case 0xB7:
                keyValue = LV_KEY_RIGHT;
                break;
            case 0x99: // Fn+UP
                keyValue = LV_KEY_HOME;
                break;
            case 0xA4: // Fn+DOWN
                keyValue = LV_KEY_END;
                break;
            case 0x8B: // Fn+BS
                keyValue = LV_KEY_DEL;
                break;
            case 0x8C: // Fn+TAB
                keyValue = LV_KEY_PREV;
                break;
            case 0xA3: // Fn+ENTER
                // simulate a long press on Fn+ENTER (see indev_keypad_proc() in indev.c)
                indev->wait_until_release = 0;
                indev->pr_timestamp = lv_tick_get() - indev->long_press_time - 1;
                indev->long_pr_sent = 0;
                indev->keypad.last_state = LV_INDEV_STATE_PRESSED;
                indev->keypad.last_key = LV_KEY_ENTER;
                keyValue = LV_KEY_ENTER;
                break;
            default:
                break;
            }
        } else {
            data->state = LV_INDEV_STATE_RELEASED;
        }
    }
    data->key = (uint32_t)keyValue;
}

// ---------- MPR121KeyboardInputDriver Implementation ----------

MPR121KeyboardInputDriver::MPR121KeyboardInputDriver(uint8_t address)
{
    registerI2CKeyboard(this, "MPR121 Keyboard", address);
}

void MPR121KeyboardInputDriver::init(void)
{
    I2CKeyboardInputDriver::init();
    // Additional initialization for MPR121 if needed
}

void MPR121KeyboardInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    // TODO
    char keyValue = 0;
    data->state = LV_INDEV_STATE_RELEASED;
    data->key = (uint32_t)keyValue;
}

// ---------- ATKMeshCombo Host + Keyboard Implementation ----------
//
// ATK-MeshCombo-V1 splits I/O across four AW9523B chips on the same I2C bus:
//   0x58  INT aggregator (host-side, INT lines from keypad / touch / batt)
//   0x59  D-pad + (future) shoulder keys + RGB LED control (host-side)
//   0x5A  left  half of detachable 5x5 keyboard (P1[0..4]=ROW, P0[0..4]=COL)
//   0x5B  right half of detachable 5x5 keyboard (same pin layout)
// 0x58 / 0x59 are always present; 0x5A / 0x5B only when the bottom keyboard
// module is attached.

namespace {

constexpr uint8_t ATK_KEYPADS         = 2;
constexpr uint8_t ATK_MATRIX_ROWS     = 5;
constexpr uint8_t ATK_MATRIX_COLS     = 5;
constexpr uint8_t ATK_KEY_LEFT_ADDR   = 0x5A;
constexpr uint8_t ATK_KEY_RIGHT_ADDR  = 0x5B;
constexpr uint8_t ATK_INT_AGG_ADDR    = 0x58;
constexpr uint8_t ATK_HOST_ADDR       = 0x59;

uint16_t atk_key_char_maps[ATK_KEYPADS][ATK_MATRIX_ROWS][ATK_MATRIX_COLS] = {
    [0] = {
        {'1', '2', '3', '4', '5'},
        {'q', 'w', 'e', 'r', 't'},
        {'a', 's', 'd', 'f', 'g'},
        { 0,  'z', 'x', 'c', 'v'},
        { 0,   0,   0,  ',', ' '},
    },
    [1] = {
        {'6', '7', '8', '9', '0'},
        {'y', 'u', 'i', 'o', 'p'},
        {'h', 'j', 'k', 'l', LV_KEY_BACKSPACE},
        {'b', 'n', 'm',  0,  LV_KEY_ENTER},
        {' ', 0x2e, 0,   0,   0},
    },
};

bool atk_keys[ATK_KEYPADS][ATK_MATRIX_ROWS][ATK_MATRIX_COLS];
bool atk_last_value[ATK_KEYPADS][ATK_MATRIX_ROWS][ATK_MATRIX_COLS];
bool atk_changed_value[ATK_KEYPADS][ATK_MATRIX_ROWS][ATK_MATRIX_COLS];
bool atk_keyboard_status[ATK_KEYPADS];
bool atk_hardware_initialized = false;

void aw9523_set_port_level(uint8_t address, uint8_t data)
{
    Wire.beginTransmission(address);
    Wire.write(0x03);
    Wire.write(data);
    Wire.endTransmission();
}

// Returns the number of bytes read, 0 on failure.
uint8_t aw9523_read_reg(uint8_t address, uint8_t reg, uint8_t *out, uint8_t length)
{
    size_t got = 0;
#if defined(ARDUINO_ARCH_ESP32)
    // Not through Wire's receive buffer: another task reading the bus changes its
    // counters mid-read. This reads into out under the bus lock (Wire is port 0).
    if (i2cWriteReadNonStop(0, address, &reg, 1, out, length, Wire.getTimeOut(), &got) != ESP_OK)
        return 0;
#else
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.endTransmission();
    delayMicroseconds(50);
    Wire.requestFrom(address, length);
    while (got < length && Wire.available() > 0)
        out[got++] = Wire.read();
#endif
    return got;
}

void atk_init_aggregator(uint8_t addr)
{
    // SW reset clears any state latched during the boot-time I2C scan.
    Wire.beginTransmission(addr); Wire.write(0x7f); Wire.write(0x00); Wire.endTransmission();
    delay(2);
    // GPIO mode on both ports (not LED constant-current mode).
    Wire.beginTransmission(addr); Wire.write(0x12); Wire.write(0xff); Wire.endTransmission();
    Wire.beginTransmission(addr); Wire.write(0x13); Wire.write(0xff); Wire.endTransmission();
    // All pins INPUT — aggregator chips read peripheral INT lines / D-pad
    // buttons. Leaving them in POR OUTPUT-LOW state previously drove 0x59
    // D-pad reads to all-LOW = phantom UP/PREV/NEXT/HOME presses.
    Wire.beginTransmission(addr); Wire.write(0x04); Wire.write(0xff); Wire.endTransmission();
    // Host 0x59 exception: P14 is the vibra-motor output driven by the
    // firmware's external-notification path — keep it an OUTPUT instead of
    // clobbering the config to all-input.
    Wire.beginTransmission(addr); Wire.write(0x05); Wire.write(addr == ATK_HOST_ADDR ? 0xef : 0xff); Wire.endTransmission();
    if (addr == ATK_HOST_ADDR) {
        // Re-apply motor idle-off: the soft reset above wiped the latch.
        Wire.beginTransmission(addr); Wire.write(0x03); Wire.write(0x00); Wire.endTransmission();
    }
}

void atk_init_keyboard_chip(uint8_t addr)
{
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0) {
        // chip not present — left half attached without right half is unusual
        // but harmless; the missing half simply never sees keys pressed.
        return;
    }
    atk_keyboard_status[(addr == ATK_KEY_LEFT_ADDR) ? 0 : 1] = true;
    // SW reset
    Wire.beginTransmission(addr); Wire.write(0x7f); Wire.write(0x00); Wire.endTransmission();
    delay(2);
    // GPMD P1 = GPIO mode (not LED).
    Wire.beginTransmission(addr); Wire.write(0x12); Wire.write(0xff); Wire.endTransmission();
    // DIR P0 = INPUT (column sense, externally pulled HIGH).
    Wire.beginTransmission(addr); Wire.write(0x04); Wire.write(0xff); Wire.endTransmission();
    // DIR P1 = OUTPUT (row drive on P1[0..4], RGB LED on P1[5..7]).
    Wire.beginTransmission(addr); Wire.write(0x05); Wire.write(0x00); Wire.endTransmission();
    // Idle pattern: all rows + LED bits HIGH.
    aw9523_set_port_level(addr, 0xe0);
}

// Hardware init shared by host + keyboard subclass init() entry points. The
// upstream pattern (DeviceGUI only calls init() on the last driver returned
// by the scanner) means we cannot rely on each subclass's init() running;
// the static-once guard ensures whichever runs first does the full setup.
void atk_init_hardware(void)
{
    if (atk_hardware_initialized) return;
    pinMode(4, INPUT);  // CTRL_INT (0x58 INTN aggregated)
    atk_init_aggregator(ATK_INT_AGG_ADDR);
    atk_init_aggregator(ATK_HOST_ADDR);
    atk_keyboard_status[0] = false;
    atk_keyboard_status[1] = false;
    atk_init_keyboard_chip(ATK_KEY_LEFT_ADDR);
    atk_init_keyboard_chip(ATK_KEY_RIGHT_ADDR);
    atk_hardware_initialized = true;
}

void atk_scan_keys(uint8_t dev_address)
{
    const uint8_t z = (dev_address == ATK_KEY_LEFT_ADDR) ? 0 : 1;
    if (!atk_keyboard_status[z]) return;
    const uint8_t row_drive[] = {0xfe, 0xfd, 0xfb, 0xf7, 0xef};
    for (uint8_t i = 0; i < ATK_MATRIX_ROWS; i++) {
        aw9523_set_port_level(dev_address, row_drive[i]);
        delayMicroseconds(200);
        uint8_t val = 0xff;
        if (aw9523_read_reg(dev_address, 0x00, &val, 1) != 1) {
            // Keep the last state, so a held key is not typed again when reads recover.
            for (uint8_t j = 0; j < ATK_MATRIX_COLS; j++)
                atk_changed_value[z][i][j] = false;
            continue;
        }
        for (uint8_t j = 0; j < ATK_MATRIX_COLS; j++) {
            const bool pressed = ((val >> j) & 0x01) == 0;
            atk_changed_value[z][i][j] = (atk_last_value[z][i][j] != pressed);
            atk_keys[z][i][j] = pressed;
            atk_last_value[z][i][j] = pressed;
        }
    }
}

void atk_clear_keys(void)
{
    for (uint8_t z = 0; z < ATK_KEYPADS; z++)
        for (uint8_t i = 0; i < ATK_MATRIX_ROWS; i++)
            for (uint8_t j = 0; j < ATK_MATRIX_COLS; j++) {
                atk_changed_value[z][i][j] = atk_last_value[z][i][j];
                atk_keys[z][i][j] = false;
                atk_last_value[z][i][j] = false;
            }
}

bool atk_is_printable(uint8_t pad, uint8_t row, uint8_t col)
{
    return atk_key_char_maps[pad][row][col] != 0;
}

bool atk_key_pressed(uint8_t pad, uint8_t row, uint8_t col)
{
    return atk_changed_value[pad][row][col] && atk_keys[pad][row][col];
}

bool atk_key_active(uint8_t pad, uint8_t row, uint8_t col)
{
    return atk_keys[pad][row][col];
}

// ---- D-pad focus navigation ----
//
// LVGL keypads only move focus with LV_KEY_NEXT / LV_KEY_PREV; arrow keys are
// delivered to the focused widget, which ignores them unless it is a slider,
// open dropdown, text area, ... So on a plain button the D-pad did nothing.
// The host driver therefore turns arrows into focus steps unless the focused
// widget uses that arrow itself.
//
// lv_group_focus_next/prev cannot be used directly: device-ui keeps the
// widgets of every screen (main, blank/screen-saver, lock, boot) in one
// default group, and LVGL only skips HIDDEN widgets, not widgets on screens
// that are not loaded. Stepping is done here, restricted to the active screen.

constexpr uint32_t ATK_NAV_REPEAT_DELAY_MS = 400;
constexpr uint32_t ATK_NAV_REPEAT_PERIOD_MS = 150;

bool atk_is_focusable_on_screen(lv_obj_t *obj, lv_obj_t *screen)
{
    if (!obj || lv_obj_get_screen(obj) != screen) return false;
    if (lv_obj_has_state(obj, LV_STATE_DISABLED)) return false;
    for (lv_obj_t *o = obj; o; o = lv_obj_get_parent(o))
        if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return false;
    return true;
}

// Move focus one step forward/backward within the active screen (wrapping).
void atk_focus_step(lv_group_t *group, bool forward)
{
    if (!group) return;
    lv_ll_t *ll = &group->obj_ll;
    lv_obj_t *screen = lv_screen_active();
    lv_obj_t **start = group->obj_focus;
    lv_obj_t **it = start;
    const uint32_t count = lv_group_get_obj_count(group);
    for (uint32_t n = 0; n < count; n++) {
        if (it) it = (lv_obj_t **)(forward ? lv_ll_get_next(ll, it) : lv_ll_get_prev(ll, it));
        if (!it) it = (lv_obj_t **)(forward ? lv_ll_get_head(ll) : lv_ll_get_tail(ll));
        if (!it || it == start) return;
        if (atk_is_focusable_on_screen(*it, screen)) {
            lv_group_focus_obj(*it);
            // generated rows strip LV_OBJ_FLAG_SCROLL_ON_FOCUS, so reveal the
            // row ourselves or keyboard focus moves below the visible fold
            lv_obj_scroll_to_view_recursive(*it, LV_ANIM_OFF);
            return;
        }
    }
}

// Does the focused widget use this arrow key itself?
bool atk_widget_takes_arrow(lv_obj_t *obj, uint32_t key)
{
    if (!obj) return false;
    const bool horizontal = (key == LV_KEY_LEFT || key == LV_KEY_RIGHT);
#if LV_USE_DROPDOWN
    if (lv_obj_check_type(obj, &lv_dropdown_class)) return lv_dropdown_is_open(obj);
#endif
#if LV_USE_SLIDER
    if (lv_obj_check_type(obj, &lv_slider_class)) return horizontal;
#endif
#if LV_USE_ARC
    if (lv_obj_check_type(obj, &lv_arc_class)) return horizontal;
#endif
#if LV_USE_TEXTAREA
    if (lv_obj_check_type(obj, &lv_textarea_class)) return horizontal; // cursor
#endif
#if LV_USE_BUTTONMATRIX
    // includes the on-screen lv_keyboard; the shoulder keys still leave it
    if (lv_obj_has_class(obj, &lv_buttonmatrix_class)) return true;
#endif
    return false;
}

// The screen-saver / blank-screen button (marked by the view with
// LV_OBJ_FLAG_USER_1) unlocks on CLICK: any key must act as ENTER there.
bool atk_is_wake_target(lv_obj_t *obj)
{
    return obj && lv_obj_has_flag(obj, LV_OBJ_FLAG_USER_1);
}

}  // namespace

ATKMeshComboHostInputDriver::ATKMeshComboHostInputDriver(uint8_t address, DeviceGUI *screenControl) : screenControl(screenControl)
{
    registerI2CKeyboard(this, "ATK-MeshCombo Host", address);
}

void ATKMeshComboHostInputDriver::init(void)
{
    I2CKeyboardInputDriver::init();
    atk_init_hardware();
}

#if defined(ATK_MESHCOMBO_V1)
void ATKMeshComboHostInputDriver::samplePowerButton(bool down, uint32_t now)
{
    if (!screenControl)
        return;
    if (!powerBaselineHigh) {
        // A successful released sample is required after startup or an I2C read failure.
        powerBaselineHigh = !down;
        powerWasDown = false;
        return;
    }
    if (down == powerWasDown)
        return;

    powerWasDown = down;
    if (down) {
        powerPressMs = now;
        powerTargetLock = !screenControl->isScreenLocked();
    } else {
        const uint32_t held = now - powerPressMs;
        if (held >= 50 && held < 800)
            screenControl->requestScreenLock(powerTargetLock);
    }
}
#endif

void ATKMeshComboHostInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    // 0x59 P0 layout (all bits active-low; always polled regardless of focus):
    //   P00 DOWN, P01 LEFT, P02 SELECT, P03 RIGHT, P04 UP   D-pad
    //   P05 BTN_L1, P06 BTN_R2                              shoulder keys
    //     -> mapped to LV_KEY_PREV / LV_KEY_NEXT for tab-style focus navigation
    //   P07 POWER_BTN: short press controls the display, long press belongs to the PMIC.
    data->state = LV_INDEV_STATE_RELEASED;
    uint8_t raw = 0xff;
    if (aw9523_read_reg(address, 0x00, &raw, 1) != 1) {
        powerBaselineHigh = false;
        return;
    }
#if defined(ATK_MESHCOMBO_V1)
    samplePowerButton((raw & 0x80) == 0, lv_tick_get());
#endif
    uint32_t key = 0;
    if      (!((raw >> 0) & 1)) key = LV_KEY_DOWN;
    else if (!((raw >> 1) & 1)) key = LV_KEY_LEFT;
    else if (!((raw >> 2) & 1)) key = LV_KEY_ENTER;
    else if (!((raw >> 3) & 1)) key = LV_KEY_RIGHT;
    else if (!((raw >> 4) & 1)) key = LV_KEY_UP;
    else if (!((raw >> 5) & 1)) key = LV_KEY_PREV;
    else if (!((raw >> 6) & 1)) key = LV_KEY_NEXT;

    static uint32_t nav_key = 0;     // arrow/shoulder key currently held as a focus step
    static uint32_t nav_next_ms = 0; // next auto-repeat step
    lv_group_t *group = lv_indev_get_group(indev);
    lv_obj_t *focused = group ? lv_group_get_focused(group) : nullptr;

    if (key && atk_is_wake_target(focused)) {
        key = LV_KEY_ENTER; // screen off / blanked: any D-pad key wakes the UI
    } else if (key == LV_KEY_NEXT || key == LV_KEY_PREV ||
               ((key == LV_KEY_UP || key == LV_KEY_DOWN || key == LV_KEY_LEFT || key == LV_KEY_RIGHT) &&
                !atk_widget_takes_arrow(focused, key))) {
        const bool forward = (key == LV_KEY_NEXT || key == LV_KEY_DOWN || key == LV_KEY_RIGHT);
        const uint32_t now = lv_tick_get();
        if (key != nav_key) {
            nav_key = key;
            nav_next_ms = now + ATK_NAV_REPEAT_DELAY_MS;
            atk_focus_step(group, forward);
        } else if ((int32_t)(now - nav_next_ms) >= 0) {
            nav_next_ms = now + ATK_NAV_REPEAT_PERIOD_MS;
            atk_focus_step(group, forward);
        }
        // Consumed here: report no key to LVGL, but count it as user activity
        // so the screen timeout restarts.
        lv_display_trigger_activity(NULL);
        return;
    }
    nav_key = 0;

    if (key) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->key = key;
    }
}

ATKMeshComboKeyboardInputDriver::ATKMeshComboKeyboardInputDriver(uint8_t address)
{
    registerI2CKeyboard(this, "ATK-MeshCombo Keyboard", address);
}

void ATKMeshComboKeyboardInputDriver::init(void)
{
    I2CKeyboardInputDriver::init();
    atk_init_hardware();
}

void ATKMeshComboKeyboardInputDriver::readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data)
{
    data->state = LV_INDEV_STATE_RELEASED;

    // Only scan the 5x5 matrix when LVGL has a textarea focused. On other
    // screens the matrix is irrelevant and skipping it keeps the bus idle.
    bool textarea_focused = false;
    if (inputGroup) {
        lv_obj_t *focused = lv_group_get_focused(inputGroup);
        textarea_focused = focused && lv_obj_check_type(focused, &lv_textarea_class);
    }
    if (!textarea_focused) {
        // Nothing to type into. On the screen-saver / blank screen any key
        // still has to wake the UI: cheap presence probe (all rows driven
        // low, read the columns) and report it as ENTER on the wake button.
        // Elsewhere keys are ignored, as before.
        static bool wake_key_down = false;
        lv_obj_t *focused = inputGroup ? lv_group_get_focused(inputGroup) : nullptr;
        bool any_key = false;
        if (atk_is_wake_target(focused) || wake_key_down) {
            const uint8_t addrs[2] = {ATK_KEY_LEFT_ADDR, ATK_KEY_RIGHT_ADDR};
            for (uint8_t k = 0; k < 2 && !any_key; k++) {
                if (!atk_keyboard_status[k]) continue;
                aw9523_set_port_level(addrs[k], 0xE0);
                delayMicroseconds(200);
                uint8_t v = 0xFF;
                if (aw9523_read_reg(addrs[k], 0x00, &v, 1) == 1 && (v & 0x1F) != 0x1F) any_key = true;
            }
        }
        atk_clear_keys();
        if (any_key && (atk_is_wake_target(focused) || wake_key_down)) {
            // keep reporting until release so the CLICK lands on the same widget
            wake_key_down = true;
            data->key = LV_KEY_ENTER;
            data->state = LV_INDEV_STATE_PRESSED;
        } else {
            wake_key_down = false;
        }
        return;
    }

    // Adaptive presence-test: after IDLE_THRESHOLD consecutive idle frames,
    // switch to a 1-write/1-read-per-chip cheap probe; any key seen there
    // returns to full scan immediately so the press is identified on the
    // same call.
    static bool presence_mode = false;
    static uint16_t idle_count = 0;
    constexpr uint16_t IDLE_THRESHOLD = 90;

    bool need_full_scan = true;
    if (presence_mode) {
        bool any_key = false;
        const uint8_t addrs[2] = {ATK_KEY_LEFT_ADDR, ATK_KEY_RIGHT_ADDR};
        for (uint8_t k = 0; k < 2; k++) {
            if (!atk_keyboard_status[k]) continue;
            aw9523_set_port_level(addrs[k], 0xE0);
            delayMicroseconds(200);
            uint8_t v = 0xFF;
            if (aw9523_read_reg(addrs[k], 0x00, &v, 1) == 1 && v != 0xFF) { any_key = true; break; }
        }
        if (any_key) {
            presence_mode = false;
            idle_count = 0;
        } else {
            need_full_scan = false;
        }
    }
    if (need_full_scan) {
        atk_scan_keys(ATK_KEY_LEFT_ADDR);
        atk_scan_keys(ATK_KEY_RIGHT_ADDR);
        bool any_pressed = false;
        for (uint8_t z = 0; z < ATK_KEYPADS && !any_pressed; z++)
            for (uint8_t i = 0; i < ATK_MATRIX_ROWS && !any_pressed; i++)
                for (uint8_t j = 0; j < ATK_MATRIX_COLS && !any_pressed; j++)
                    if (atk_keys[z][i][j]) any_pressed = true;
        if (any_pressed) {
            idle_count = 0;
        } else if (++idle_count >= IDLE_THRESHOLD) {
            presence_mode = true;
        }
    }

    // Translate matrix state into an LVGL key. Modifier rows are at (0,3,0)
    // shift, (0,4,*) language/tab/alt, (1,4,2..4) record/symbol/reserve —
    // matching the Phase 1 driver's behavior.
    static uint32_t last_key = 0;
    char keyValue = 0;
    for (uint8_t z = 0; z < ATK_KEYPADS; z++) {
        for (uint8_t i = 0; i < ATK_MATRIX_ROWS; i++) {
            for (uint8_t j = 0; j < ATK_MATRIX_COLS; j++) {
                if (!atk_key_pressed(z, i, j) || !atk_is_printable(z, i, j)) continue;
                const char ch = (char)atk_key_char_maps[z][i][j];
                if (atk_key_active(0, 3, 0) && ch >= 'a' && ch <= 'z') {
                    keyValue = ch - 32;  // shift held: upper-case
                } else if (atk_key_pressed(0, 3, 0)) {        // shift
                } else if (atk_key_pressed(0, 4, 0)) {        // language
                } else if (atk_key_pressed(0, 4, 1)) {        // tab
                } else if (atk_key_pressed(0, 4, 2)) {        // alt
                } else if (atk_key_pressed(1, 4, 2)) {        // record
                } else if (atk_key_pressed(1, 4, 3)) {        // symbol
                } else if (atk_key_pressed(1, 4, 4)) {        // reserve
                } else {
                    keyValue = ch;
                }
                data->state = LV_INDEV_STATE_PRESSED;
                break;
            }
        }
    }
    // Always populate data->key so release events carry the right key —
    // LVGL otherwise sees stale key data on the release callback and may
    // mis-route the release to a different focused widget.
    if (keyValue != 0) {
        last_key = (uint32_t)keyValue;
    }
    data->key = last_key;
}
