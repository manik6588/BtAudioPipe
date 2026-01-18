#pragma once

// Must be defined BEFORE windows.h
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

// Winsock must come before windows.h
#include <winsock2.h>
#include <ws2bth.h>

// Core Windows headers
#include <windows.h>

// Bluetooth APIs (AFTER windows.h)
#include <bluetoothapis.h>

// Required library
#pragma comment(lib, "Bthprops.lib")
