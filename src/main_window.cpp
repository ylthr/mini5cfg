#include <QMessageBox>
#include <QDoubleValidator>
#include <QDebug>
#include <QLineEdit>

#include "main_window.h"
#include "ui_main_window.h"
#include "calibrate_wizard.h"
#include "reconnect_dialog.h"

main_window::main_window(hid_context* hid):
    _hid { hid }, _ui { new Ui::main_window }
{
    _ui->setupUi(this);

    auto* validator = new QDoubleValidator(0.0, 1.0, 2, this);
    validator->setNotation(QDoubleValidator::StandardNotation);
    _ui->line_edit->setValidator(validator);
}

main_window::~main_window()
    { delete _ui; }

auto main_window::refresh_calibration_data() -> void
{
    auto const result = _hid->get_btn_calibration();
    auto static prompt = std::once_flag {};

    if (!result)
    {
        QMessageBox::warning
            (this, "Error", "Failed to retrieve calibration data.");

        return;
    }

    std::call_once(prompt, [&]
    {
        auto constexpr is_zero = [] (auto value) { return value == 0; };
        auto const empty = std::all_of(result->up.begin(), result->up.end(), is_zero)
                        && std::all_of(result->down.begin(), result->down.end(), is_zero);

        if (empty)
        {
            auto const reply = QMessageBox::question
                (this, "Calibration", "Perform first time calibration?");

            if (reply == QMessageBox::Yes)
                on_recalibrate_button_clicked();
        }
    });

    // store
    _calibration = *result;

    // refresh current calibration values
    on_button_selector_currentIndexChanged
        (_ui->button_selector->currentIndex());
}

auto main_window::on_device_disconnected() -> void
{
    auto const lock = std::unique_lock
        { _auto_close, std::try_to_lock };

    if (!lock.owns_lock())
        return;

    close();
}

auto main_window::on_input_report(const USB_InputReport_USBemani_t& report) const -> void
{
    //qDebug() << _hid->get_actuation_point(convertedValue, convertedValue - 5);
    auto constexpr framerate = 60;
    auto constexpr frametime = std::chrono::milliseconds { 1000 / framerate };

    auto const now = std::chrono::steady_clock::now();
    auto static last = std::chrono::steady_clock::now();

    if (now - last < frametime)
        return;

    last = now;

    for (auto i = 0; i < USB_ANALOGS_ACTIVE; ++i)
    {
        auto const alpha = report.analog[i];
        _ui->input_display->set_button_color(i, { 0, 255, 0, alpha });
    }

    _ui->input_display->set_turntable_value(report.encoder[0]);
    _ui->input_display->update();

    if (_ui->action_tabs->currentWidget() == _ui->buttons_tab)
    {
        auto const active = _ui->button_selector->currentIndex();
        auto const value = report.analog[active] * 100 / 255;

        _ui->button_state->setValue(value);
    }
}

auto main_window::on_button_selector_currentIndexChanged(int index) const -> void
{
    _ui->button_calibration_up->setValue(_calibration.up[index]);
    _ui->button_calibration_down->setValue(_calibration.down[index]);
}

auto main_window::on_recalibrate_button_clicked() -> void
{
    auto wizard = calibrate_wizard { this, _hid };

    wizard.set_selected_buttons
        (1 << _ui->button_selector->currentIndex());

    // just before the wizard commits settings, inhibit auto-close on disconnect
    // so that we can reconnect to the device after calibration...
    connect(&wizard, &calibrate_wizard::on_calibration_complete,
            this, [&] { _auto_close.lock(); });

    auto const path = _hid->serial();

    if (wizard.exec() != QDialog::Accepted)
        return;

    // controller should be disconnected at this point, but just to be sure...
    _hid->stop();
    _auto_close.unlock();

    auto reconnect = reconnect_dialog { this, _hid, path };

    if (reconnect.exec() != QDialog::Accepted)
    {
        close();
        return;
    }

    // If we reach this point, HID context is valid again, so refresh the
    // calibration values with the new ones we just set.
    refresh_calibration_data();
}

auto main_window::showEvent(QShowEvent* event) -> void
{
    _hid->start();

    refresh_calibration_data();

    connect(_hid, &hid_context::on_input_report,
            this, &main_window::on_input_report);

    connect(_hid, &hid_context::on_device_disconnected,
            this, &main_window::on_device_disconnected);

    connect(_ui->input_display, &controller_widget::on_button_clicked,
        [&] (auto i)
    {
        if (_ui->action_tabs->currentIndex() != 0)
            return;

        if (!_ui->buttons_tab->isEnabled())
            return;

        _ui->button_selector->setCurrentIndex(i);
    });
}

auto main_window::on_apply_actuation_point_button_clicked() -> void
{
    auto value = _ui->line_edit->text().toDouble();
    std::uint8_t convertedValue = static_cast<std::uint8_t>(255 * value);

    auto result = _hid->set_actuation_point(convertedValue, convertedValue - 5);

    if (!result) {
        qDebug() << "something went wrong";
        return;
    }

    qDebug() << "actuation point configured";
}
