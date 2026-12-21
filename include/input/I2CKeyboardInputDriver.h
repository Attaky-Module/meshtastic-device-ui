#pragma once

#include "Arduino.h"
#include "Wire.h"
#include "input/InputDriver.h"
#include <list>
#include <memory>
#include <string>

class DeviceGUI;

class I2CKeyboardInputDriver : public InputDriver
{
  public:
    I2CKeyboardInputDriver(void);
    virtual void init(void) override;
    virtual void task_handler(void) override{};
    virtual void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) = 0;
    virtual ~I2CKeyboardInputDriver(void) {}

    struct KeyboardDefinition {
        I2CKeyboardInputDriver *driver; // Pointer to the driver instance
        std::string name;               // Name of the keyboard
        uint8_t address;                // I2C address of the keyboard
    };

    using KeyboardList = std::list<std::unique_ptr<KeyboardDefinition>>;
    static KeyboardList &getI2CKeyboardList(void) { return i2cKeyboardList; }

  protected:
    bool registerI2CKeyboard(I2CKeyboardInputDriver *driver, std::string name, uint8_t address);

  private:
    static void keyboard_read(lv_indev_t *indev, lv_indev_data_t *data);

    static KeyboardList i2cKeyboardList; // list of registered I2C keyboards
};

class TDeckKeyboardInputDriver : public I2CKeyboardInputDriver
{
  public:
    TDeckKeyboardInputDriver(uint8_t address);
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~TDeckKeyboardInputDriver(void) {}
};

class TCA8418KeyboardInputDriver : public I2CKeyboardInputDriver
{
  public:
    TCA8418KeyboardInputDriver(uint8_t address);
    void init(void) override;
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~TCA8418KeyboardInputDriver(void) {}
};

class TLoraPagerKeyboardInputDriver : public TCA8418KeyboardInputDriver
{
  public:
    TLoraPagerKeyboardInputDriver(uint8_t address);
    void init(void) override;
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~TLoraPagerKeyboardInputDriver(void) {}
};

class TDeckProKeyboardInputDriver : public TCA8418KeyboardInputDriver
{
  public:
    TDeckProKeyboardInputDriver(uint8_t address);
    void init(void) override;
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~TDeckProKeyboardInputDriver(void) {}
};

class BBQ10KeyboardInputDriver : public I2CKeyboardInputDriver
{
  public:
    BBQ10KeyboardInputDriver(uint8_t address);
    void init(void) override;
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~BBQ10KeyboardInputDriver(void) {}
};

class CardKBInputDriver : public I2CKeyboardInputDriver
{
  public:
    CardKBInputDriver(uint8_t address, TwoWire &wire_ = Wire);
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~CardKBInputDriver(void) {}

  private:
    TwoWire &wire;
};

class MPR121KeyboardInputDriver : public I2CKeyboardInputDriver
{
  public:
    MPR121KeyboardInputDriver(uint8_t address);
    void init(void) override;
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~MPR121KeyboardInputDriver(void) {}
};

// ATK-MeshCombo-V1 host I/O: D-pad (and shoulder keys, when wired) aggregated
// on AW9523B @ 0x59. Always-active — D-pad UX expects polling regardless of
// focus. Host I2C bus reset + 0x58/0x59 chip init also happens here (shared
// via a static-once guard with the keyboard subclass below).
class ATKMeshComboHostInputDriver : public I2CKeyboardInputDriver
{
  public:
    ATKMeshComboHostInputDriver(uint8_t address, DeviceGUI *screenControl = nullptr);
    void init(void) override;
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~ATKMeshComboHostInputDriver(void) {}

  private:
    void samplePowerButton(bool down, uint32_t now);
    DeviceGUI *screenControl;
    bool powerBaselineHigh = false;
    bool powerWasDown = false;
    bool powerTargetLock = false;
    uint32_t powerPressMs = 0;
};

// ATK-MeshCombo-V1 detachable bottom keyboard: 5x5 matrix split across two
// AW9523B chips @ 0x5A (left) / 0x5B (right). Optional — only instantiated
// when the scanner probe at 0x5A succeeds (= keyboard attached). Matrix scan
// is focus-gated: only runs when LVGL has a textarea focused.
class ATKMeshComboKeyboardInputDriver : public I2CKeyboardInputDriver
{
  public:
    ATKMeshComboKeyboardInputDriver(uint8_t address);
    void init(void) override;
    void readKeyboard(uint8_t address, lv_indev_t *indev, lv_indev_data_t *data) override;
    virtual ~ATKMeshComboKeyboardInputDriver(void) {}
};
