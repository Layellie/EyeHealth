#pragma once
#include <QString>

// Finds out whether some program is using the microphone or camera right now. Windows keeps this
// list for its privacy indicator; reading it does not touch the devices themselves.
namespace WinMeetingDetector {

// Name of one such program, or an empty string.
QString activeApp();

}
