#pragma once

#include <stdint.h>

#define FW_VERSION_MAJOR 0
#define FW_VERSION_MINOR 1
#define FW_VERSION_PATCH 0

#define FW_VERSION_STRING "0.1.0"
#define FW_BUILD_DATE     __DATE__
#define FW_BUILD_TIME     __TIME__

/** 16-bit USB device release number, major.minor packed as BCD (0x0100 = 1.0.0). */
#define FW_USB_BCD_DEVICE 0x0100
