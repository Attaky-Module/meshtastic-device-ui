#include "graphics/common/ReadOnlyPolicy.h"
#include "mesh-pb-constants.h"
#include "meshtastic/admin.pb.h"
#include <doctest/doctest.h>
#include <string.h>

namespace
{
constexpr uint32_t ownNode = 0x11223344;
constexpr uint32_t otherNode = 0x55667788;

meshtastic_ToRadio toRadio(pb_size_t variant)
{
    meshtastic_ToRadio msg = meshtastic_ToRadio_init_zero;
    msg.which_payload_variant = variant;
    return msg;
}

meshtastic_ToRadio packet(uint32_t to, meshtastic_PortNum port)
{
    meshtastic_ToRadio msg = toRadio(meshtastic_ToRadio_packet_tag);
    msg.packet.to = to;
    msg.packet.which_payload_variant = meshtastic_MeshPacket_decoded_tag;
    msg.packet.decoded.portnum = port;
    return msg;
}

meshtastic_AdminMessage admin(pb_size_t variant)
{
    meshtastic_AdminMessage msg = meshtastic_AdminMessage_init_zero;
    msg.which_payload_variant = variant;
    return msg;
}

meshtastic_ToRadio adminPacket(const meshtastic_AdminMessage &msg, uint32_t to = ownNode)
{
    meshtastic_ToRadio result = packet(to, meshtastic_PortNum_ADMIN_APP);
    auto &payload = result.packet.decoded.payload;
    payload.size = pb_encode_to_bytes(payload.bytes, sizeof(payload.bytes), &meshtastic_AdminMessage_msg, &msg);
    return result;
}

meshtastic_ToRadio setConfig(pb_size_t variant)
{
    meshtastic_AdminMessage msg = admin(meshtastic_AdminMessage_set_config_tag);
    msg.set_config.which_payload_variant = variant;
    return adminPacket(msg);
}

bool allowed(const meshtastic_ToRadio &msg)
{
    return ReadOnlyPolicy::allows(msg, ownNode);
}
} // namespace

TEST_CASE("ReadOnlyPolicy is active only when Bluetooth actually runs")
{
    meshtastic_Config_BluetoothConfig bt = meshtastic_Config_BluetoothConfig_init_zero;
    meshtastic_Config_NetworkConfig net = meshtastic_Config_NetworkConfig_init_zero;

    CHECK_FALSE(ReadOnlyPolicy::active(bt, net));

    bt.enabled = true;
    CHECK(ReadOnlyPolicy::active(bt, net));

    net.wifi_enabled = true;
    CHECK(ReadOnlyPolicy::active(bt, net)); // Wi-Fi without an SSID never starts

    strcpy(net.wifi_ssid, "home");
    CHECK_FALSE(ReadOnlyPolicy::active(bt, net));

    bt.enabled = false;
    CHECK_FALSE(ReadOnlyPolicy::active(bt, net));

    bt.enabled = true;
    net.wifi_enabled = false;
    CHECK(ReadOnlyPolicy::active(bt, net)); // a stored SSID alone does not count
}

TEST_CASE("ReadOnlyPolicy allows session housekeeping")
{
    meshtastic_ToRadio msg = toRadio(meshtastic_ToRadio_want_config_id_tag);
    msg.want_config_id = 42;
    CHECK(allowed(msg));

    msg = toRadio(meshtastic_ToRadio_disconnect_tag);
    msg.disconnect = true;
    CHECK(allowed(msg));

    msg = toRadio(meshtastic_ToRadio_heartbeat_tag);
    CHECK(allowed(msg));
    msg.heartbeat.nonce = 2;
    CHECK(allowed(msg));
}

TEST_CASE("ReadOnlyPolicy allows local admin that only reads or affects the screen")
{
    const pb_size_t variants[] = {
        meshtastic_AdminMessage_get_config_request_tag,
        meshtastic_AdminMessage_get_module_config_request_tag,
        meshtastic_AdminMessage_get_ringtone_request_tag,
        meshtastic_AdminMessage_get_ui_config_request_tag,
        meshtastic_AdminMessage_get_device_connection_status_request_tag,
        meshtastic_AdminMessage_store_ui_config_tag,
        meshtastic_AdminMessage_reboot_seconds_tag,
        meshtastic_AdminMessage_shutdown_seconds_tag,
    };
    for (pb_size_t variant : variants) {
        CAPTURE(variant);
        CHECK(allowed(adminPacket(admin(variant))));
    }
    CHECK(allowed(setConfig(meshtastic_Config_bluetooth_tag)));
}

TEST_CASE("ReadOnlyPolicy refuses mesh traffic")
{
    CHECK_FALSE(allowed(packet(otherNode, meshtastic_PortNum_TEXT_MESSAGE_APP)));
    CHECK_FALSE(allowed(packet(ownNode, meshtastic_PortNum_TEXT_MESSAGE_APP)));
    CHECK_FALSE(allowed(packet(otherNode, meshtastic_PortNum_TRACEROUTE_APP)));
    CHECK_FALSE(allowed(packet(otherNode, meshtastic_PortNum_POSITION_APP)));

    meshtastic_ToRadio ping = toRadio(meshtastic_ToRadio_heartbeat_tag);
    ping.heartbeat.nonce = 1;
    CHECK_FALSE(allowed(ping));
}

TEST_CASE("ReadOnlyPolicy refuses admin that changes the node")
{
    CHECK_FALSE(allowed(setConfig(meshtastic_Config_lora_tag)));
    CHECK_FALSE(allowed(setConfig(meshtastic_Config_network_tag)));
    CHECK_FALSE(allowed(setConfig(meshtastic_Config_security_tag)));

    const pb_size_t variants[] = {
        meshtastic_AdminMessage_set_owner_tag,
        meshtastic_AdminMessage_set_channel_tag,
        meshtastic_AdminMessage_set_module_config_tag,
        meshtastic_AdminMessage_factory_reset_device_tag,
        meshtastic_AdminMessage_factory_reset_config_tag,
        meshtastic_AdminMessage_nodedb_reset_tag,
    };
    for (pb_size_t variant : variants) {
        CAPTURE(variant);
        CHECK_FALSE(allowed(adminPacket(admin(variant))));
    }
}

TEST_CASE("ReadOnlyPolicy refuses admin that is not addressed to the own node")
{
    const meshtastic_AdminMessage request = admin(meshtastic_AdminMessage_get_config_request_tag);
    CHECK_FALSE(allowed(adminPacket(request, otherNode)));
    CHECK_FALSE(allowed(adminPacket(request, 0xffffffff)));
    // the own node number is not known yet
    CHECK_FALSE(ReadOnlyPolicy::allows(adminPacket(request, 0), 0));
}

TEST_CASE("ReadOnlyPolicy refuses what it cannot read")
{
    meshtastic_ToRadio msg = packet(ownNode, meshtastic_PortNum_ADMIN_APP);
    CHECK_FALSE(allowed(msg)); // empty admin message

    msg.packet.decoded.payload.size = 3;
    memset(msg.packet.decoded.payload.bytes, 0xff, 3);
    CHECK_FALSE(allowed(msg));

    msg = adminPacket(admin(meshtastic_AdminMessage_get_ui_config_request_tag));
    msg.packet.decoded.payload.size = sizeof(msg.packet.decoded.payload.bytes) + 1;
    CHECK_FALSE(allowed(msg));

    msg = adminPacket(admin(meshtastic_AdminMessage_get_ui_config_request_tag));
    msg.packet.which_payload_variant = meshtastic_MeshPacket_encrypted_tag;
    CHECK_FALSE(allowed(msg));

    CHECK_FALSE(allowed(toRadio(0)));
    CHECK_FALSE(allowed(toRadio(meshtastic_ToRadio_xmodemPacket_tag)));
    CHECK_FALSE(allowed(toRadio(meshtastic_ToRadio_mqttClientProxyMessage_tag)));
}

TEST_CASE("ReadOnlyPolicy keeps a usable fixed PIN")
{
    meshtastic_Config_BluetoothConfig bt = meshtastic_Config_BluetoothConfig_init_zero;
    bt.mode = meshtastic_Config_BluetoothConfig_PairingMode_FIXED_PIN;

    const uint32_t kept[] = {100000, 123455, 123457, 999999};
    for (uint32_t pin : kept) {
        CAPTURE(pin);
        bt.fixed_pin = pin;
        CHECK_FALSE(ReadOnlyPolicy::needsNewPin(bt));
    }

    const uint32_t replaced[] = {0, 99999, 123456, 1000000};
    for (uint32_t pin : replaced) {
        CAPTURE(pin);
        bt.fixed_pin = pin;
        CHECK(ReadOnlyPolicy::needsNewPin(bt));
    }

    bt.fixed_pin = 654321;
    bt.mode = meshtastic_Config_BluetoothConfig_PairingMode_RANDOM_PIN;
    CHECK(ReadOnlyPolicy::needsNewPin(bt));
    bt.mode = meshtastic_Config_BluetoothConfig_PairingMode_NO_PIN;
    CHECK(ReadOnlyPolicy::needsNewPin(bt));
}
