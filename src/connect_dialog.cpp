#include "connect_dialog.h"
#include "ui_connect_dialog.h"

/**
 * Constants for filtering the HID device list.
 * May not be available on all platforms? Needs further testing...
 */
auto constexpr expected_hid_usage = 0x04;      // Generic Desktop
auto constexpr expected_hid_usage_page = 0x01; // Generic Desktop Controls

connect_dialog::connect_dialog(hid_context* hid):
    _filter { true }, _hid { hid }, _ui { new Ui::connect_dialog }
{
    _ui->setupUi(this);

    _ui->device_list->setColumnWidth(0, 90);  // Hardware IDs
    _ui->device_list->setColumnWidth(1, 150); // Manufacturer
}

connect_dialog::~connect_dialog()
    { delete _ui; }

/**
 * Populate device list when the dialog is shown.
 */
auto connect_dialog::showEvent(QShowEvent* event) -> void
    { _ui->refresh_button->click(); }

/**
 * Attempt to open the selected device.
 */
auto connect_dialog::on_open_button_clicked() -> void
{
    auto const serial = _ui->serial->text().toStdWString();

    if (_hid->open(this, serial))
        accept();
}

/**
 * Refresh the filtered HID device list.
 */
auto connect_dialog::on_refresh_button_clicked() const -> void
{
    _ui->device_list->clear();

    for (auto const& device: _hid->list())
    {
        if (_filter && device.usage != expected_hid_usage) continue;
        if (_filter && device.usage_page != expected_hid_usage_page) continue;

        auto const item = new QTreeWidgetItem { _ui->device_list };

        item->setText(0, QString { "%1:%2" }
            .arg(device.vendor_id, 4, 16, QChar('0'))
            .arg(device.product_id, 4, 16, QChar('0')));
        item->setText(1, QString::fromStdWString(device.manufacturer));
        item->setText(2, QString::fromStdWString(device.product));

        item->setData(0, Qt::UserRole, QString::fromStdString(device.path));
        item->setData(1, Qt::UserRole, QString::fromStdWString(device.serial));

        _ui->device_list->addTopLevelItem(item);
    }
}

/**
 * Update device information when the selection changes.
 */
auto connect_dialog::on_device_list_currentItemChanged
    (QTreeWidgetItem* item, QTreeWidgetItem*) const -> void
{
    if (item == nullptr)
    {
        _ui->open_button->setEnabled(false);
        _ui->device_path->clear();
        _ui->serial->clear();

        return;
    }

    auto const path = item->data(0, Qt::UserRole).toString();
    auto const serial = item->data(1, Qt::UserRole).toString();

    _ui->open_button->setEnabled(true);
    _ui->device_path->setText(path);
    _ui->serial->setText(serial);
}

/**
 * Simulate open button click on list double-click.
 */
auto connect_dialog::on_device_list_itemDoubleClicked
    (QTreeWidgetItem*, int) const -> void
{
    if (_ui->open_button->isEnabled())
        _ui->open_button->click();
}

/**
 * Toggle device filtering and refresh the list.
 */
auto connect_dialog::on_show_all_devices_checkStateChanged
    (const Qt::CheckState& state) -> void
{
    _filter = state == Qt::Unchecked;
    _ui->refresh_button->click();
}