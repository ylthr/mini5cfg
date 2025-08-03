#include "reset.h"
#include "hid_context.h"

namespace detail
    { auto constexpr static id = 0xFF; }

auto hid_context::reset(const reboot_mode mode, const bool write) const -> void
{
    auto data = std::array<std::uint8_t, 62> {};

    // first byte is the mode to reboot into
    data[0] = static_cast<std::uint8_t>(mode);

    // second byte determines whether to write to flash if rebooting to runtime
    data[1] = static_cast<std::uint8_t>(write);

    command(detail::id, data);
}