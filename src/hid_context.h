#pragma once

#include <QColor>
#include <QThread>
#include <hidapi.h>

#include "command/reset.h"
#include "command/version.h"
#include "command/calibrate.h"

class hid_context final: public QThread
{
    Q_OBJECT

    using command_id = std::uint8_t;
    using command_data = std::array<std::uint8_t, USB_CMD_REPORT_SIZE - 2>;

    struct command_response
    {
        CommandResponseStatus_t status;
        std::array<std::uint8_t, 62> data;
    };

    struct device_info
    {
        std::string path;
        std::wstring serial;
        std::wstring product;
        std::wstring manufacturer;
        std::uint16_t usage;
        std::uint16_t usage_page;
        std::uint16_t vendor_id;
        std::uint16_t product_id;
    };

    public:
        explicit hid_context(QObject* parent = nullptr);
        ~hid_context() override;

        auto list() const -> std::vector<device_info>;
        auto open(QWidget* parent, const std::wstring& serial, bool silent = false) -> bool;

        auto stop() -> void;
        auto serial() const -> std::wstring;

        auto get_version() -> std::optional<version_response>;
        auto get_btn_adc_raw() const -> std::optional<btn_adc>;
        auto get_btn_calibration() const -> std::optional<btn_calibration>;
        auto set_btn_calibration(std::uint8_t button,
            std::uint16_t up, std::uint16_t down) const -> bool;
        auto get_actuation_point() const -> int;
        auto set_actuation_point(std::uint8_t press, std::uint8_t release) const -> bool;
        auto set_btn_rgb(std::uint8_t button, QColor color) const -> bool;
        auto reset(reboot_mode mode, bool write) const -> void;

    signals:
        auto on_input_report(const USB_InputReport_USBemani_t& report) -> void;
        auto on_device_disconnected() -> void;

    private:
        auto run() -> void override;
        auto serial_to_path(const std::wstring& serial) const -> std::string;
        auto command(command_id type, const command_data& data = {}) const
            -> std::optional<command_response>;

        hid_device* _device;
        std::wstring _serial;
        std::atomic_bool _running;
};
