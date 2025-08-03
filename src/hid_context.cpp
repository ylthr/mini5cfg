#include <QMessageBox>
#include "hid_context.h"

hid_context::hid_context(QObject* parent):
    QThread { parent }, _device { nullptr }, _running { false }
{
    if (hid_init() == -1)
    {
        auto const error = std::wstring { hid_error(nullptr) };
        auto const message = std::string { error.begin(), error.end() };

        throw std::runtime_error {
            QString("Failed to initialize HID: %1")
                .arg(message).toStdString()
        };
    }
}

hid_context::~hid_context()
{
    stop();
    hid_exit();
}

auto hid_context::list() const -> std::vector<device_info>
{
    auto result = std::vector<device_info> {};
    auto const devices = hid_enumerate(0x0, 0x0);

    for (auto const* device = devices; device != nullptr; device = device->next)
    {
        result.emplace_back(device_info
        {
            .path          = device->path,
            .serial        = device->serial_number,
            .product       = device->product_string,
            .manufacturer  = device->manufacturer_string,
            .usage         = device->usage,
            .usage_page    = device->usage_page,
            .vendor_id     = device->vendor_id,
            .product_id    = device->product_id,
        });
    }

    hid_free_enumeration(devices);
    return result;
}

auto hid_context::open(QWidget* parent, const std::wstring& serial, const bool silent) -> bool
{
    if (_device)
        return false;

    // enumerate to convert serial into a path
    auto const path = serial_to_path(serial);

    if (path.empty())
    {
        if (!silent)
            QMessageBox::critical(parent, "Error", "Device not found.");

        return false;
    }

    _device = hid_open_path(path.c_str());

    if (!_device)
    {
        if (!silent)
            QMessageBox::critical(parent, "Error", "Failed to open device.");

        return false;
    }

    auto const response = get_version(); // todo: actually check this

    if (!response)
    {
        if (!silent)
            QMessageBox::critical(parent, "Error", "Failed to get device version.");

        stop();

        return false;
    }

    _serial = serial;
    _running = true;

    return true;
}

auto hid_context::stop() -> void
{
    if (!_running)
        return;

    _running = false;

    wait();

    if (!_device)
        return;

    hid_close(_device);

    _serial.clear();
    _device = nullptr;

    emit on_device_disconnected();
}

auto hid_context::serial() const -> std::wstring
    { return _serial; }

auto hid_context::run() -> void
{
    auto buffer = std::array<std::uint8_t, 64> {};

    while (_running)
    {
        auto const size = hid_read(_device, buffer.data(), buffer.size());

        if (size > 0)
        {
            if (buffer.front() != ReportID_Input)
                continue;

            auto const source = reinterpret_cast
                <USB_InputReport_USBemani_t*>(buffer.data() + 1);

            emit on_input_report(*source);
        }
        else if (size < 0)
        {
            return stop();
        }
    }
}

auto hid_context::serial_to_path(const std::wstring& serial) const -> std::string
{
    for (auto const& device: list())
    {
        if (device.serial == serial)
            return device.path;
    }

    return {};
}

auto hid_context::command(const command_id type, const command_data& data) const
    -> std::optional<command_response>
{
    if (!_device)
        return std::nullopt;

    auto buffer = std::array<std::uint8_t, 64>
        { ReportID_Command, type };

    std::copy(data.begin(), data.end(), buffer.begin() + 2);

    auto size = hid_send_feature_report(_device, buffer.data(), buffer.size());

    if (size < 0)
        return std::nullopt;

    // Reuse the request buffer for the response.
    std::fill(buffer.begin() + 1, buffer.end(), 0);

    size = hid_get_feature_report(_device, buffer.data(), buffer.size());

    if (size < 0)
        return std::nullopt;

    if (buffer[0] != ReportID_Command)
        return std::nullopt;

    if (buffer[1] != CommandResponseStatus_Success)
        return std::nullopt;

    auto result = command_response
        { .status = static_cast<CommandResponseStatus_t>(buffer[1]) };

    std::copy(buffer.begin() + 2, buffer.begin() + size, result.data.begin());

    return result;
}