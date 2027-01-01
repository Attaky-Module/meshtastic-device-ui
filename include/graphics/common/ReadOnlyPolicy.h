#pragma once

#include "meshtastic/config.pb.h"
#include "meshtastic/mesh.pb.h"
#include <stdint.h>

/**
 * @brief rules for the view-only screen shown while a phone owns the node over Bluetooth
 */
namespace ReadOnlyPolicy
{
bool active(const meshtastic_Config_BluetoothConfig &bt, const meshtastic_Config_NetworkConfig &net);
bool allows(const meshtastic_ToRadio &msg, uint32_t ownNode);
bool needsNewPin(const meshtastic_Config_BluetoothConfig &bt);
} // namespace ReadOnlyPolicy
