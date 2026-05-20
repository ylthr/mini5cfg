#pragma once

#include <QMainWindow>
#include "hid_context.h"

namespace Ui
    { class main_window; }

class main_window final: public QMainWindow
{
    Q_OBJECT

    public:
        explicit main_window(hid_context* hid);
        ~main_window() override;

        auto refresh_calibration_data() -> void;

    private slots:
        auto on_device_disconnected() -> void;
        auto on_input_report(const USB_InputReport_USBemani_t& report) const -> void;
        auto on_button_selector_currentIndexChanged(int index) const -> void;
        auto on_recalibrate_button_clicked() -> void;
        auto on_apply_actuation_point_button_clicked() -> void;


    protected:
        auto showEvent(QShowEvent* event) -> void override;

    private:
        hid_context* _hid;
        Ui::main_window* _ui;
        std::mutex _auto_close;
        btn_calibration _calibration;
};
