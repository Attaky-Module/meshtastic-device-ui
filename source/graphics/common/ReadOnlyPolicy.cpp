#include "graphics/common/ReadOnlyPolicy.h"
#include "mesh-pb-constants.h"
#include "meshtastic/admin.pb.h"

namespace
{
bool allowsAdmin(const meshtastic_Data &data)
{
    if (data.payload.size > sizeof(data.payload.bytes))
        return false;

    meshtastic_AdminMessage admin = meshtastic_AdminMessage_init_zero;
    if (!pb_decode_from_bytes(data.payload.bytes, data.payload.size, &meshtastic_AdminMessage_msg, &admin))
        return false;

    switch (admin.which_payload_variant) {
    case meshtastic_AdminMessage_get_config_request_tag:
    case meshtastic_AdminMessage_get_module_config_request_tag:
    case meshtastic_AdminMessage_get_ringtone_request_tag:
    case meshtastic_AdminMessage_get_ui_config_request_tag:
    case meshtastic_AdminMessage_get_device_connection_status_request_tag:
    case meshtastic_AdminMessage_store_ui_config_tag:
    case meshtastic_AdminMessage_reboot_seconds_tag:
    case meshtastic_AdminMessage_shutdown_seconds_tag:
        return true;
    case meshtastic_AdminMessage_set_config_tag:
        // the way out of Bluetooth mode
        return admin.set_config.which_payload_variant == meshtastic_Config_bluetooth_tag;
    default:
        return false;
    }
}
} // namespace

namespace ReadOnlyPolicy
{
bool active(const meshtastic_Config_BluetoothConfig &bt, const meshtastic_Config_NetworkConfig &net)
{
    // the firmware does not start Bluetooth while Wi-Fi is usable
    return bt.enabled && !(net.wifi_enabled && net.wifi_ssid[0]);
}

bool allows(const meshtastic_ToRadio &msg, uint32_t ownNode)
{
    switch (msg.which_payload_variant) {
    case meshtastic_ToRadio_want_config_id_tag:
    case meshtastic_ToRadio_disconnect_tag:
        return true;
    case meshtastic_ToRadio_heartbeat_tag:
        // nonce 1 makes the node announce itself on the mesh
        return msg.heartbeat.nonce != 1;
    case meshtastic_ToRadio_packet_tag:
        return ownNode != 0 && msg.packet.to == ownNode &&
               msg.packet.which_payload_variant == meshtastic_MeshPacket_decoded_tag &&
               msg.packet.decoded.portnum == meshtastic_PortNum_ADMIN_APP && allowsAdmin(msg.packet.decoded);
    default:
        return false;
    }
}

bool needsNewPin(const meshtastic_Config_BluetoothConfig &bt)
{
    // 123456 is the well known factory default
    return bt.mode != meshtastic_Config_BluetoothConfig_PairingMode_FIXED_PIN || bt.fixed_pin < 100000 || bt.fixed_pin > 999999 ||
           bt.fixed_pin == 123456;
}
} // namespace ReadOnlyPolicy
