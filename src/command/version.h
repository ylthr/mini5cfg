#pragma once

#include "usbemani.h"

struct version_response
{
    std::uint32_t magic;
    std::uint8_t major;
    std::uint8_t minor;
    std::uint8_t patch;
};