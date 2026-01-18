#pragma once
#include <vector>
#include <string>
#include <bluetoothapis.h>

struct BtDevice {
    ULONGLONG address;
    std::wstring name;
};

std::vector<BtDevice> discoverBluetoothDevices();
