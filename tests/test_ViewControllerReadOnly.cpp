#include "graphics/common/MeshtasticView.h"
#include "graphics/common/ViewController.h"
#include "meshtastic/admin.pb.h"
#include <PortduinoFS.h>
#include <doctest/doctest.h>
#include <string.h>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace
{
constexpr uint32_t ownNode = 0x11223344;
constexpr uint32_t peer = 0x55667788;
constexpr uint32_t broadcast = 0xffffffff;

class FakeClient : public IClientBase
{
  public:
    std::vector<meshtastic_ToRadio> sent;

    void init(void) override {}
    bool connect(void) override { return true; }
    bool disconnect(void) override { return true; }
    bool isConnected(void) override { return true; }
    bool isStandalone(void) override { return false; }
    bool send(meshtastic_ToRadio &&to) override
    {
        sent.push_back(to);
        return true;
    }
    meshtastic_FromRadio receive(void) override { return meshtastic_FromRadio_init_zero; }
    void setNotifyCallback(NotifyCallback) override {}
};

struct Text {
    uint32_t to;
    uint8_t ch;
    uint32_t time;
    std::string text;
};

class FakeView : public MeshtasticView
{
  public:
    explicit FakeView(ViewController *controller) : MeshtasticView(nullptr, nullptr, controller) {}
    ~FakeView() { inputdriver = nullptr; } // the shared instance must survive this view

    int blocked = 0;
    int received = 0;
    int incoming = 0;
    int positions = 0;
    int positionResponses = 0;
    int completed = 0;
    uint32_t bluetoothId = 0;
    std::vector<Text> sentTexts;
    std::vector<Text> restored;

    void notifyReadOnlyBlocked(void) override { blocked++; }
    void sentMessage(uint32_t to, uint8_t ch, uint32_t time, const char *text) override
    {
        sentTexts.push_back({to, ch, time, text});
    }
    void packetReceived(const meshtastic_MeshPacket &) override { received++; }
    void newMessage(uint32_t, uint32_t, uint8_t, const char *, uint32_t &, bool) override { incoming++; }
    void restoreMessage(const LogMessage &msg) override
    {
        restored.push_back({msg.to, msg.ch, (uint32_t)msg.time, std::string((const char *)msg.bytes, msg.length())});
    }
    void updatePosition(uint32_t, int32_t, int32_t, int32_t, uint32_t, uint32_t) override { positions++; }
    void handlePositionResponse(uint32_t, uint32_t, int32_t, float, bool) override { positionResponses++; }
    void updateBluetoothConfig(const meshtastic_Config_BluetoothConfig &, uint32_t id) override { bluetoothId = id; }
    void configCompleted(void) override { completed++; }
};

class TestController : public ViewController
{
  public:
    using ViewController::beginRestoreTextMessages;
    using ViewController::handleFromRadio;
    using ViewController::packetReceived;
    using ViewController::requestConfig;
    using ViewController::restoreTextMessages;

    FakeClient fake;
    FakeView screen{this};

    TestController()
    {
        static bool mounted = [] {
            mkdir("/tmp/device-ui-tests", 0700);
            portduinoVFS->mountpoint("/tmp/device-ui-tests");
            return true;
        }();
        (void)mounted;
        init(&screen, &fake);
        removeTextMessages(0, 0, 0);
    }
    void setNodeNum(uint32_t num) { myNodeNum = num; }

    std::vector<Text> readLog(void)
    {
        log.init();
        screen.restored.clear();
        messagesRestored = false;
        while (!messagesRestored)
            restoreTextMessages();
        return screen.restored;
    }
};

meshtastic_MeshPacket textPacket(uint32_t from, uint32_t to, const char *text, uint8_t ch = 0)
{
    meshtastic_MeshPacket p = meshtastic_MeshPacket_init_zero;
    p.from = from;
    p.to = to;
    p.channel = ch;
    p.rx_time = 1700000000;
    p.which_payload_variant = meshtastic_MeshPacket_decoded_tag;
    p.decoded.portnum = meshtastic_PortNum_TEXT_MESSAGE_APP;
    p.decoded.payload.size = strlen(text);
    memcpy(p.decoded.payload.bytes, text, p.decoded.payload.size);
    return p;
}

void makeReadOnly(TestController &c)
{
    c.setNodeNum(ownNode);
    c.setReadOnly(true);
    c.beginRestoreTextMessages(); // the sync has finished
}
} // namespace

TEST_CASE("read-only ViewController sends nothing that changes the node")
{
    TestController c;
    makeReadOnly(c);

    const meshtastic_User user = meshtastic_User_init_zero;
    meshtastic_Channel channel = meshtastic_Channel_init_zero;
    const std::vector<std::function<void()>> attempts = {
        [&] { CHECK_FALSE(c.sendTextMessage(peer, 0, 3, 0, 1, false, "hi")); },
        [&] { CHECK_FALSE(c.requestPosition(peer, 0, 2)); },
        [&] { c.traceRoute(peer, 0, 3, 3); },
        [&] { CHECK_FALSE(c.sendConfig(user)); },
        [&] { CHECK_FALSE(c.sendConfig(channel)); },
        [&] { CHECK_FALSE(c.sendConfig(meshtastic_Config_LoRaConfig{})); },
        [&] { CHECK_FALSE(c.sendConfig(meshtastic_Config_NetworkConfig{})); },
        [&] { CHECK_FALSE(c.sendConfig(meshtastic_Config_DisplayConfig{})); },
        [&] { CHECK_FALSE(c.sendConfig(meshtastic_ModuleConfig_MQTTConfig{})); },
        [&] { CHECK_FALSE(c.sendConfig("ringtone")); },
        [&] { CHECK_FALSE(c.sendConfig(meshtastic_Position{})); },
        [&] { CHECK_FALSE(c.requestReset(true)); },
        [&] { CHECK_FALSE(c.requestRebootOTA(5)); },
    };
    int expected = 0;
    for (const auto &attempt : attempts) {
        attempt();
        expected++;
        CAPTURE(expected);
        CHECK(c.fake.sent.empty());
        CHECK(c.screen.blocked == expected);
    }
    CHECK(c.readLog().empty());

    c.sendPing();
    CHECK(c.fake.sent.empty());
    CHECK(c.screen.blocked == expected); // the detector pings on its own
}

TEST_CASE("read-only ViewController keeps the screen's own requests working")
{
    TestController c;
    c.setReadOnly(true);

    // before the node number is known
    c.sendHeartbeat();
    c.requestConfig();
    CHECK(c.fake.sent.size() == 2);

    c.setNodeNum(ownNode);
    c.requestDeviceUIConfig();
    c.requestDeviceConnectionStatus();
    c.storeUIConfig(meshtastic_DeviceUIConfig{});
    CHECK(c.requestReboot(5));
    CHECK(c.requestShutdown(5));
    CHECK(c.sendConfig(meshtastic_Config_BluetoothConfig{}));
    CHECK(c.fake.sent.size() == 8);
    CHECK(c.screen.blocked == 0);
}

TEST_CASE("ViewController sends as before while not read-only")
{
    TestController c;
    c.setNodeNum(ownNode);
    CHECK(c.sendTextMessage(peer, 0, 3, 1700000000, 1, false, "hi"));
    CHECK(c.requestPosition(peer, 0, 2));
    c.sendPing();
    CHECK(c.fake.sent.size() == 3);
    CHECK(c.screen.blocked == 0);
    CHECK(c.readLog().size() == 1);
}

TEST_CASE("read-only ViewController shows texts the phone sent")
{
    TestController c;
    makeReadOnly(c);

    CHECK(c.packetReceived(textPacket(ownNode, peer, "to a node nobody knows", 2)));
    REQUIRE(c.screen.sentTexts.size() == 1);
    CHECK(c.screen.sentTexts[0].to == peer);
    CHECK(c.screen.sentTexts[0].ch == 2);
    CHECK(c.screen.sentTexts[0].time == 1700000000);
    CHECK(c.screen.sentTexts[0].text == "to a node nobody knows");
    // none of what a received message does
    CHECK(c.screen.received == 0);
    CHECK(c.screen.incoming == 0);

    const std::vector<Text> stored = c.readLog();
    REQUIRE(stored.size() == 1);
    CHECK(stored[0].to == peer);
    CHECK(stored[0].text == "to a node nobody knows");

    c.packetReceived(textPacket(peer, ownNode, "a reply"));
    CHECK(c.screen.sentTexts.size() == 1);
    CHECK(c.screen.incoming == 1);
}

TEST_CASE("read-only ViewController checks the bounds of a sent text")
{
    TestController c;
    makeReadOnly(c);

    CHECK_FALSE(c.packetReceived(textPacket(ownNode, broadcast, "channel out of range", c_max_channels)));

    meshtastic_MeshPacket p = textPacket(ownNode, broadcast, "");
    memset(p.decoded.payload.bytes, 'x', sizeof(p.decoded.payload.bytes));
    p.decoded.payload.size = messagePayloadSize;
    CHECK_FALSE(c.packetReceived(p));
    CHECK(c.screen.sentTexts.empty());
    CHECK(c.screen.incoming == 0);
    CHECK(c.readLog().empty());

    p.decoded.payload.size = messagePayloadSize - 1;
    CHECK(c.packetReceived(p));
    p.decoded.payload.size = 4; // no terminator behind the text
    CHECK(c.packetReceived(p));
    p.decoded.payload.size = 0;
    CHECK(c.packetReceived(p));
    REQUIRE(c.screen.sentTexts.size() == 3);
    CHECK(c.screen.sentTexts[0].text == std::string(messagePayloadSize - 1, 'x'));
    CHECK(c.screen.sentTexts[1].text == "xxxx");
    CHECK(c.screen.sentTexts[2].text == "");
}

TEST_CASE("a sent text that arrives during the sync is shown once, by the history")
{
    TestController c;
    c.setNodeNum(ownNode);
    c.setReadOnly(true);

    CHECK(c.packetReceived(textPacket(ownNode, peer, "early")));
    CHECK(c.screen.sentTexts.empty());

    c.beginRestoreTextMessages();
    const std::vector<Text> stored = c.readLog();
    REQUIRE(stored.size() == 1);
    CHECK(stored[0].text == "early");
}

TEST_CASE("a position addressed to the own node answers a scan only outside read-only")
{
    TestController c;
    c.setNodeNum(ownNode);
    meshtastic_MeshPacket p = textPacket(peer, ownNode, "");
    p.decoded.portnum = meshtastic_PortNum_POSITION_APP;

    c.packetReceived(p);
    CHECK(c.screen.positionResponses == 1);
    CHECK(c.screen.positions == 0);

    c.setReadOnly(true);
    c.packetReceived(p);
    CHECK(c.screen.positionResponses == 1);
    CHECK(c.screen.positions == 1);
}

#ifdef MUI_BT_READONLY
namespace
{
meshtastic_FromRadio fromRadio(pb_size_t variant, uint32_t id = 1)
{
    meshtastic_FromRadio from = meshtastic_FromRadio_init_zero;
    from.which_payload_variant = variant;
    from.id = id;
    return from;
}

meshtastic_FromRadio bluetoothConfig(bool enabled, uint32_t id = 1)
{
    meshtastic_FromRadio from = fromRadio(meshtastic_FromRadio_config_tag, id);
    from.config.which_payload_variant = meshtastic_Config_bluetooth_tag;
    from.config.payload_variant.bluetooth.enabled = enabled;
    return from;
}

void sync(TestController &c, bool bluetooth, bool wifi)
{
    meshtastic_FromRadio from = fromRadio(meshtastic_FromRadio_my_info_tag);
    from.my_info.my_node_num = ownNode;
    c.handleFromRadio(from);
    c.handleFromRadio(fromRadio(meshtastic_FromRadio_deviceuiConfig_tag));

    from = fromRadio(meshtastic_FromRadio_config_tag);
    from.config.which_payload_variant = meshtastic_Config_network_tag;
    from.config.payload_variant.network.wifi_enabled = wifi;
    if (wifi)
        strcpy(from.config.payload_variant.network.wifi_ssid, "home");
    c.handleFromRadio(from);
    c.handleFromRadio(bluetoothConfig(bluetooth, 7));
    c.handleFromRadio(fromRadio(meshtastic_FromRadio_config_complete_id_tag));
}
} // namespace

TEST_CASE("the early bluetooth config lets the screen turn Bluetooth off before my_info")
{
    TestController c;
    c.handleFromRadio(bluetoothConfig(true, ownNode));
    CHECK(c.isReadOnly());
    CHECK(c.screen.bluetoothId == ownNode);

    CHECK(c.sendConfig(meshtastic_Config_BluetoothConfig{}));
    REQUIRE(c.fake.sent.size() == 1);
    CHECK(c.fake.sent[0].packet.to == ownNode);
    CHECK(c.screen.blocked == 0);
}

TEST_CASE("the sync decides whether the screen is read-only")
{
    SUBCASE("Bluetooth on")
    {
        TestController c;
        c.handleFromRadio(bluetoothConfig(true, ownNode));
        sync(c, true, false);
        CHECK(c.isReadOnly());
        CHECK(c.screen.completed == 1);
        CHECK(c.screen.blocked == 0);
    }
    SUBCASE("Bluetooth off")
    {
        TestController c;
        sync(c, false, false);
        CHECK_FALSE(c.isReadOnly());
        CHECK(c.screen.completed == 1);
        CHECK(c.requestPosition(peer, 0, 1));
    }
    SUBCASE("Bluetooth on but Wi-Fi usable")
    {
        TestController c;
        sync(c, true, true);
        CHECK_FALSE(c.isReadOnly());
        CHECK(c.screen.completed == 1);
    }
}

TEST_CASE("a bluetooth config fetched by the screen updates read-only too")
{
    TestController c;
    sync(c, false, false);

    meshtastic_AdminMessage admin = meshtastic_AdminMessage_init_zero;
    admin.which_payload_variant = meshtastic_AdminMessage_get_config_response_tag;
    admin.get_config_response.which_payload_variant = meshtastic_Config_bluetooth_tag;
    admin.get_config_response.payload_variant.bluetooth.enabled = true;
    meshtastic_MeshPacket p = textPacket(ownNode, ownNode, "");
    p.decoded.portnum = meshtastic_PortNum_ADMIN_APP;
    p.decoded.payload.size =
        pb_encode_to_bytes(p.decoded.payload.bytes, sizeof(p.decoded.payload.bytes), &meshtastic_AdminMessage_msg, &admin);
    c.packetReceived(p);
    CHECK(c.isReadOnly());
}
#endif
