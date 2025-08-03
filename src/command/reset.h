#pragma once

enum class reboot_mode
{
    runtime = 0,
    bootloader
};

struct __attribute__((packed)) reset_command
{
    reboot_mode mode;
    bool write;
};