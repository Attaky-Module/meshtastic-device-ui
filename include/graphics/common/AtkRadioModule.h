#pragma once

#include <stdint.h>

// Radio module identification and measured TX output for ATK-MeshCombo. The
// functions are implemented by the firmware (src/mesh/AtkRadioModule.cpp);
// keep the values below in step with it.
enum AtkRadioModulePath : uint8_t {
    ATK_RADIO_PATH_UNKNOWN = 0,
    ATK_RADIO_PATH_JUNIOR = 1, // Ra-01SH
    ATK_RADIO_PATH_PAGER = 2,  // E22-900M
};

enum AtkPagerVariant : uint8_t {
    ATK_PAGER_UNCONFIRMED = 0,
    ATK_PAGER_22DBM = 1,
    ATK_PAGER_1W = 2,
};

#if defined(ATK_RADIO_AUTODETECT)
extern "C" {
uint8_t atkRadioModulePath(void);
uint8_t atkPagerVariantGet(void);
bool atkPagerVariantSet(uint8_t variant);
int8_t atkMaxDrive(uint8_t pagerVariant); // highest lora.tx_power the radio will use
}
#else
inline uint8_t atkRadioModulePath(void)
{
    return ATK_RADIO_PATH_UNKNOWN;
}
inline uint8_t atkPagerVariantGet(void)
{
    return ATK_PAGER_UNCONFIRMED;
}
inline bool atkPagerVariantSet(uint8_t)
{
    return false;
}
inline int8_t atkMaxDrive(uint8_t)
{
    return 22;
}
#endif

struct AtkTxPowerPoint {
    int8_t drive;  // lora.tx_power written to the radio
    int8_t dbm;    // conducted output, rounded to whole dBm
    bool listed;   // offered in the picker: one drive per distinct output
};

// Pager 1W output for every drive the SX1262 accepts, highest first. Bench
// measurements of the module, the drives between them interpolated.
// Drive 0 is missing because lora.tx_power 0 means Auto. Drive 22 reads 30.5.
static const AtkTxPowerPoint atkPager1WPoints[] = {
    {22, 30, true},  {21, 30, false}, {20, 30, false}, {19, 30, false}, {18, 29, true},  {17, 28, true},  {16, 27, false},
    {15, 27, true},  {14, 27, false}, {13, 26, false}, {12, 26, false}, {11, 26, false}, {10, 26, true},  {9, 21, true},
    {8, 18, true},   {7, 18, false},  {6, 17, true},   {5, 16, true},   {4, 16, false},  {3, 16, false},  {2, 12, true},
    {1, 11, true},   {-1, 9, true},   {-2, 8, true},   {-3, 7, true},   {-4, 6, true},   {-5, 5, true},   {-6, 4, true},
    {-7, 3, true},   {-8, 2, false},  {-9, 2, true},
};

// What the radio uses for a stored lora.tx_power. Auto stays Auto: the limit can
// be below 0, so a plain minimum would turn it into a fixed drive.
inline int atkEffectiveDrive(int txPower, uint8_t pagerVariant)
{
    const int limit = atkMaxDrive(pagerVariant);
    return txPower == 0 || txPower < limit ? txPower : limit;
}

inline const AtkTxPowerPoint *atkFindPager1WPoint(int drive)
{
    for (const auto &point : atkPager1WPoints)
        if (point.drive == drive)
            return &point;
    return nullptr;
}

// Drive to write for a listed point. When the active drive already gives the
// same output, keep it, so OK without a new pick changes nothing.
inline int atkPager1WOptionDrive(const AtkTxPowerPoint &point, int currentDrive)
{
    const AtkTxPowerPoint *current = atkFindPager1WPoint(currentDrive);
    return current && current->dbm == point.dbm ? currentDrive : point.drive;
}
