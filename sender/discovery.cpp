#include "win_platform.h"
#include "discovery.h"
#include "logger.h"

std::vector<BtDevice> discoverBluetoothDevices()
{
    LOG_ENTER();

    std::vector<BtDevice> devices;

    BLUETOOTH_DEVICE_SEARCH_PARAMS search{};
    search.dwSize = sizeof(search);
    search.fReturnAuthenticated = TRUE;
    search.fReturnRemembered = TRUE;
    search.fReturnUnknown = FALSE;
    search.fReturnConnected = TRUE;
    search.hRadio = nullptr;
    search.cTimeoutMultiplier = 2;

    BLUETOOTH_DEVICE_INFO info{};
    info.dwSize = sizeof(info);

    HBLUETOOTH_DEVICE_FIND hFind =
        BluetoothFindFirstDevice(&search, &info);

    if (!hFind) {
        LOG(LogLevel::LOG_WARN, "No Bluetooth devices found");
        LOG_EXIT();
        return devices;
    }

    int index = 0;

    do {
        BtDevice d{};
        d.address = info.Address.ullLong;
        d.name = info.szName;

        LOG(LogLevel::LOG_INFO,
            "[" << index << "] "
            << std::string(d.name.begin(), d.name.end())
            << " addr=0x" << std::hex << d.address << std::dec);

        devices.push_back(d);
        index++;

    } while (BluetoothFindNextDevice(hFind, &info));

    BluetoothFindDeviceClose(hFind);

    LOG(LogLevel::LOG_INFO, "Bluetooth discovery complete, count=" << devices.size());
    LOG_EXIT();
    return devices;
}
