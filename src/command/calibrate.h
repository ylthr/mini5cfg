#pragma once

#include <array>
#include "usbemani.h"

using btn_adc = std::array<std::uint16_t, ANALOG_CHANNELS_ACTIVE>;

struct btn_calibration
{
    btn_adc up;
    btn_adc down;
};