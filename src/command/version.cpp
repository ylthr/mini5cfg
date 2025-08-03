#include "version.h"
#include "hid_context.h"

namespace detail
{
    auto constexpr static id = 0x00;
    auto constexpr static magic = 0x1337CAFE;

    struct __attribute__((packed)) response
    {
        std::uint32_t magic;
        std::uint8_t major;
        std::uint8_t minor;
        std::uint8_t patch;
    };
}

auto hid_context::get_version() -> std::optional<version_response>
{
    auto const response = command(detail::id);

    if (!response)
        return std::nullopt;

    auto const version = reinterpret_cast
        <const version_response*>(response->data.data());

    if (version->magic != detail::magic)
        return std::nullopt;

    return *version;
}