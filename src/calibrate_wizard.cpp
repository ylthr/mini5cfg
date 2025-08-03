#include <QMessageBox>
#include "calibrate_wizard.h"
#include "ui_calibrate_wizard.h"

namespace detail
{
    //
    // Number of samples to collect when calibrating the 'down' button values.
    //
    auto constexpr sample_count = 200;

    //
    // Required difference between reference and current ADC values to trigger
    // a button press when calibrating the 'down' button values.
    //
    auto constexpr trigger_threshold = 200;

    //
    // How long to wait after the button is pressed before starting to collect
    // samples. Gives the user some time to stabilize the button press.
    //
    auto constexpr warmup_duration = std::chrono::milliseconds { 500 };
}

calibrate_wizard::calibrate_wizard(QWidget* parent, hid_context* hid):
    QWizard { parent }, _hid { hid }, _ui { new Ui::calibrate_wizard }
{
    _ui->setupUi(this);

    if (QApplication::platformName() == "cocoa")
        setWizardStyle(MacStyle);

    // Request raw ADC data from the controller on a one-shot timer.
    // The timer is restarted every time we successfully receive new data.
    connect(&_adc_poll_timer, &QTimer::timeout, this, [this]
    {
        if (_done)
            return;

        auto const result = _hid->get_btn_adc_raw();

        if (!result && !_done)
        {
            QMessageBox::critical(this, "Error",
                "Failed to retrieve button ADC raw data.");

            return reject();
        }

        emit on_btn_adc_read(*result);
        _adc_poll_timer.start(10);
    });

    _adc_poll_timer.setSingleShot(true);
    _adc_poll_timer.start();
}

calibrate_wizard::~calibrate_wizard()
    { delete _ui; }

auto calibrate_wizard::set_selected_buttons
    (const std::uint16_t buttons) const -> void
{
    for (auto i = 0; i < _ui->select_btn_list->count(); ++i)
    {
        auto const state = (buttons & 1 << i) != 0;

        _ui->select_btn_list->item(i)->setCheckState
            (state ? Qt::Checked : Qt::Unchecked);
    }
}
auto calibrate_wizard::on_calibrate_wizard_currentIdChanged(const int) const -> void
{
    if (currentPage() == _ui->down_calibrate_page)
        return down_calibrate_page_init();
    if (currentPage() == _ui->up_calibrate_page)
        return up_calibrate_page_init();
}

auto calibrate_wizard::on_select_btn_all_clicked() const -> void
{
    for (auto i = 0; i < _ui->select_btn_list->count(); ++i)
        _ui->select_btn_list->item(i)->setCheckState(Qt::Checked);
}

/*
 * Restrict advancing to next page until at least one button is selected.
 */
auto calibrate_wizard::on_select_btn_list_itemChanged(QListWidgetItem*) const -> void
{
    auto count = 0;

    for (auto i = 0; i < _ui->select_btn_list->count(); ++i)
        if (_ui->select_btn_list->item(i)->checkState() == Qt::Checked)
            ++count;

    _ui->select_page->complete = count > 0;
    _ui->select_page->completeChanged();
}

auto calibrate_wizard::on_btn_adc_read(const btn_adc& adc) -> void
{
    if (currentPage() == _ui->down_calibrate_page)
        return down_calibrate_page_tick(adc);
    if (currentPage() == _ui->up_calibrate_page)
        return up_calibrate_page_tick(adc);
}

auto calibrate_wizard::down_calibrate_page_init() const -> void
{
    auto const page = _ui->down_calibrate_page;
    auto const table = _ui->down_calibrate_value_display;

    page->setCommitPage(true);
    page->samples.reserve(detail::sample_count);

    page->index = 0;
    page->buttons.clear();

    for (auto i = 0; i < _ui->select_btn_list->count(); ++i)
    {
        auto const item = _ui->select_btn_list->item(i);

        if (item->checkState() == Qt::Checked)
            page->buttons.push_back(static_cast<std::uint8_t>(i));
    }

    _ui->down_calibrate_current_label->setText
        (_ui->select_btn_list->item(page->buttons.front())->text());

    table->clear();

    if (this->wizardStyle() == MacStyle)
    {
        table->header()->setSectionResizeMode
            (QHeaderView::ResizeToContents);
    }
    else
    {
        table->setColumnWidth(0, 200);
        table->setColumnWidth(1, 75);
        table->setColumnWidth(2, 75);
        table->setColumnWidth(3, 75);
        table->setColumnWidth(4, 75);
    }

    // Loop through the list of buttons from the previous page
    for (auto const& button: page->buttons)
    {
        auto const row = new QTreeWidgetItem { table };

        row->setText(0, _ui->select_btn_list->item(button)->text());
        row->setText(1, "-");
        row->setText(2, "-");
        row->setText(3, "-");
        row->setText(4, "-");

        // if this is the first one, make it bold
        if (button == page->buttons.front())
        {
            auto font = row->font(0);
            font.setBold(true);
            row->setFont(0, font);
        }

        row->setData(0, Qt::UserRole, button);

        table->addTopLevelItem(row);
    }
}

auto calibrate_wizard::down_calibrate_page_tick(const btn_adc& adc) -> void
{
    using state_type = calibrate_wizard_down::state;
    using timer_type = std::chrono::steady_clock;

    //
    // Store the initial values on the first call.
    //
    // We ask the user to release all buttons before advancing to this page, so
    // these values should see a sharp increase or decrease when each button is
    // pressed. This is used to automatically start collecting samples for each
    // button without requiring the user to press a button first.
    //
    if (!_adc_reference)
        _adc_reference = adc;

    auto const page = _ui->down_calibrate_page;
    auto const table = _ui->down_calibrate_value_display;

    // Always update the current values in the table...
    for (auto i = 0; i < page->buttons.size(); ++i)
    {
        if (auto const row = table->topLevelItem(i))
        {
            auto const button_index = page->buttons.at(i);
            row->setText(1, QString::number(adc.at(button_index)));
        }
    }

    //
    // Switch from 'Idle' to 'Warmup' when a button press is detected.
    //
    auto const index = page->buttons.at(page->index);
    auto const initial = _adc_reference->at(index);
    auto const current = adc.at(index);
    auto const down = std::abs(current - initial) > detail::trigger_threshold;

    //
    // Light up the active button.
    //
    _hid->set_btn_rgb(page->index, { 0, 255, 0 });

    if (page->active_state == state_type::idle && down)
    {
        page->active_state = state_type::warmup;
        page->warmup_start = timer_type::now();

        _ui->down_calibrate_status->setText("Do not release the button.");
    }

    //
    // After the warmup duration, switch from 'Warmup' to 'Measuring'.
    //
    if (page->active_state == state_type::warmup)
    {
        if (timer_type::now() - page->warmup_start < detail::warmup_duration)
            return;

        page->active_state = state_type::measuring;
        _ui->down_calibrate_status->setText
            ("Do not release the button. Sampling in progress...");
    }

    //
    // Record ADC samples, then move on to the next button.
    //
    if (page->active_state == state_type::measuring)
    {
        page->samples.push_back(adc.at(index));

        _ui->down_calibrate_progress->setValue
            (page->samples.size() * 100 / detail::sample_count);

        auto const up = _adc_reference->at(page->index);
        auto const row = table->topLevelItem(page->index);

        auto const [min, max] = std::minmax_element
            (page->samples.begin(), page->samples.end());

        if (!page->samples.empty())
        {
            row->setText(2, QString::number(*min));
            row->setText(3, QString::number(*max));
        }

        // If we still have more samples to collect, just return.
        if (page->samples.size() < detail::sample_count)
            return;

        // Use the furthest value from the reference ADC value
        auto const value = std::abs(up - *min)
                         > std::abs(up - *max) ? *min: *max;

        page->values.push_back(value);

        // Update the final column for this row.
        row->setText(4, QString::number(value));

        auto font = row->font(4);
        font.setBold(true);
        row->setFont(4, font);

        // If this was the last button to calibrate, mark the page as complete.
        // This will allow the user to advance to the next page.
        if (page->index + 1 >= page->buttons.size())
        {
            page->active_state = state_type::complete;

            _ui->down_calibrate_page->complete = true;
            _ui->down_calibrate_page->completeChanged();
            _ui->down_calibrate_status->setText("Calibration complete!");

            return;
        }

        // Otherwise, prepare to calibrate the next button.
        page->index++;
        page->samples.clear();
        page->active_state = state_type::idle;

        _ui->down_calibrate_current_label->setText
            (_ui->select_btn_list->item(page->buttons.at(page->index))->text());
        _ui->down_calibrate_status->setText("Waiting for the button to be held...");
        _ui->down_calibrate_progress->setValue(0);

        for (auto i = 0; i < table->topLevelItemCount(); ++i)
        {
            auto const row = table->topLevelItem(i);
            auto font = row->font(0);
            font.setBold(i == page->index);
            row->setFont(0, font);
        }
    }
}

auto calibrate_wizard::up_calibrate_page_init() const -> void
{
    auto const table = _ui->up_calibrate_value_display;

    table->clear();

    if (this->wizardStyle() == MacStyle)
    {
        table->header()->setSectionResizeMode
            (QHeaderView::ResizeToContents);
    }
    else
    {
        table->setColumnWidth(0, 200);
        table->setColumnWidth(1, 75);
        table->setColumnWidth(2, 75);
        table->setColumnWidth(3, 75);
        table->setColumnWidth(4, 75);
    }

    for (auto i = 0; i < _ui->select_btn_list->count(); ++i)
    {
        auto const item = _ui->select_btn_list->item(i);

        if (item->checkState() != Qt::Checked)
            continue;

        auto const row = new QTreeWidgetItem { table };

        row->setText(0, item->text());
        row->setText(1, "-");
        row->setText(2, "-");
        row->setText(3, "-");
        row->setText(4, "-");

        row->setData(0, Qt::UserRole, i);

        table->addTopLevelItem(row);
    }
}

auto calibrate_wizard::on_up_calibrate_button_clicked() const -> void
{
    _ui->up_calibrate_page->current = calibrate_wizard_up::state::measuring;
    _ui->up_calibrate_page->start = std::chrono::steady_clock::now();
    _ui->up_calibrate_status->setText("Calibration in progress. Do not press any buttons.");
    _ui->up_calibrate_button->setEnabled(false);
}

auto calibrate_wizard::up_calibrate_page_tick(const btn_adc& adc) const -> void
{
    using state_type = calibrate_wizard_up::state;

    auto const page = _ui->up_calibrate_page;
    auto const table = _ui->up_calibrate_value_display;

    // Update the cells for this row.
    for (auto i = 0; i < table->topLevelItemCount(); ++i)
    {
        auto const row = table->topLevelItem(i);
        auto const index = row->data(0, Qt::UserRole).toUInt();

        row->setText(1, QString::number(adc.at(index)));

        if (page->samples[index].empty())
            continue;

        auto const [min, max] = std::minmax_element
            (page->samples[index].begin(), page->samples[index].end());

        row->setText(2, QString::number(*min));
        row->setText(3, QString::number(*max));
    }

    if (page->current != state_type::measuring)
        return;

    // Copy ADC values
    for (auto i = 0; i < USB_ANALOGS_ACTIVE; ++i)
        page->samples[i].push_back(adc.at(i));

    // Update progress bar
    auto const count = page->samples.front().size();

    _ui->up_calibrate_progress->setValue
        (static_cast<std::int32_t>(count) * 100 / detail::sample_count);

    // Are we finished?
    if (count < detail::sample_count)
        return;

    for (auto i = 0; i < table->topLevelItemCount(); ++i)
    {
        auto const up = _ui->up_calibrate_page;
        auto const down = _ui->down_calibrate_page;

        auto const row = table->topLevelItem(i);
        auto const index = row->data(0, Qt::UserRole).toUInt();

        auto const [up_min, up_max] = std::minmax_element
            (up->samples[index].begin(), up->samples[index].end());

        auto const down_value = down->values.at(i);
        auto const up_value = down_value > *up_min ? *up_max: *up_min;

        row->setText(4, QString::number(up_value));
    }

    // All done. Unlock the Finish button.
    page->current = state_type::complete;

    _ui->up_calibrate_status->setText("Calibration complete!");
    _ui->up_calibrate_progress->setValue(100);

    page->complete = true;
    page->completeChanged();
}

auto calibrate_wizard::on_calibrate_wizard_accepted() -> void
{
    auto const table = _ui->up_calibrate_value_display;

    for (auto i = 0; i < table->topLevelItemCount(); ++i)
    {
        auto const row = table->topLevelItem(i);
        auto const index = row->data(0, Qt::UserRole).toUInt();

        auto const down_value = _ui->down_calibrate_page->values.at(i);
        auto const up_value = row->text(4).toUInt();

        _hid->set_btn_calibration(index, up_value, down_value);
    }

    emit on_calibration_complete();

    _done = true; // stops timer from refiring/erroring
    _hid->reset(reboot_mode::runtime, true); // reset and write to flash
}
