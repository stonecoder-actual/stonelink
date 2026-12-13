#pragma once

namespace hc33 {
constexpr int sdClock = 15, sdMiso = 16, sdMosi = 11, sdSelect = 10;
// Reserved for future native USB host support. Do not drive these at boot.
// GPIO20 also connects to camera PWDN in Heltec's variant.
constexpr int usbDm = 19, usbDp = 20;
// Candidate only. Confirm V2 header availability and isolation before wiring.
constexpr int vbusEnable = 1;
}
