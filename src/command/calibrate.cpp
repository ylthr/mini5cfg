#include "calibrate.h"
#include "hid_context.h"

namespace detail
{
    auto constexpr static id_get = 0x01;
    auto constexpr static id_set = 0x02;
    auto constexpr static actuation_point_get = 0x03;
    auto constexpr static actuation_point_set = 0x04;

    enum class type: std::uint8_t
        { up, down, raw };

    struct __attribute__((packed)) request
        { type type; };

    struct __attribute__((packed)) response
        { std::array<std::uint16_t, ANALOG_CHANNELS_ACTIVE> values; };
}

auto hid_context::get_btn_adc_raw() const -> std::optional<btn_adc>
{
    auto const response = command(detail::id_get,
        { static_cast<std::uint8_t>(detail::type::raw) });

    if (!response)
        return std::nullopt;

    auto result = btn_adc {};

    auto const raw = reinterpret_cast<const std::uint16_t*>
        (response->data.data());

    std::copy_n(raw, USB_ANALOGS_ACTIVE, result.begin());

    return result;
}

auto hid_context::get_btn_calibration() const -> std::optional<btn_calibration>
{
    auto const up_response = command(detail::id_get,
        { static_cast<std::uint8_t>(detail::type::up) });
    auto const down_response = command(detail::id_get,
        { static_cast<std::uint8_t>(detail::type::down) });

    if (!up_response || !down_response)
        return std::nullopt;

    auto result = btn_calibration {};

    auto const up = reinterpret_cast<const std::uint16_t*>
        (up_response->data.data());

    auto const down = reinterpret_cast<const std::uint16_t*>
        (down_response->data.data());

    std::copy_n(up, USB_ANALOGS_ACTIVE, result.up.begin());
    std::copy_n(down, USB_ANALOGS_ACTIVE, result.down.begin());

    return result;
}

auto hid_context::set_btn_calibration(const std::uint8_t button,
    const std::uint16_t up, const std::uint16_t down) const -> bool
{
    auto data = std::array<std::uint8_t, 62> {};

    // first byte is the button
    data[0] = static_cast<std::uint8_t>(button);

    // next two bytes are the up and down values
    data[1] = static_cast<std::uint8_t>(up & 0xFF);
    data[2] = static_cast<std::uint8_t>(up >> 8 & 0xFF);

    data[3] = static_cast<std::uint8_t>(down & 0xFF);
    data[4] = static_cast<std::uint8_t>(down >> 8 & 0xFF);

    auto const response = command(detail::id_set, data);

    if (!response)
        return false;

    return static_cast<std::uint8_t>(response->status) == 0x00; // success enum
}

auto hid_context::set_actuation_point(std::uint8_t press, std::uint8_t release) const -> bool
{
    auto data = std::array<std::uint8_t, 62> {};

    data[0] = press;
    data[1] = release;

    auto const response = command(detail::actuation_point_set, data);

    if (!response)
        return false;

    return true;
}

auto hid_context::get_actuation_point() const -> int
{
    return 0;
    /*
    auto const response = command(detail::actuation_point_get, { });

    if (!response)
        return -1; 
    */
}

auto hid_context::set_btn_rgb(const std::uint8_t button, const QColor color) const -> bool
{
    using rgb_led = std::array<std::uint8_t, 3>;

    // 3 bytes per button, 11 buttons + turntable
    struct lights_report
    {
        std::uint8_t report;
        rgb_led buttons[11];
        rgb_led turntable;
    };

    auto leds = lights_report { .report = 0x02 };
    auto const buffer = reinterpret_cast<std::uint8_t*>(&leds);

    leds.buttons[button][0] = color.red();
    leds.buttons[button][1] = color.green();
    leds.buttons[button][2] = color.blue();

    return hid_write(_device, buffer, sizeof(leds)) > 0;
}
