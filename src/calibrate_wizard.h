#pragma once

#include <QTimer>
#include <QWizard>
#include <QListWidgetItem>
#include "hid_context.h"

namespace Ui
    { class calibrate_wizard; }

class calibrate_wizard final: public QWizard
{
    Q_OBJECT

    enum page_index
    {
        select_page = 0,
        down_calibrate_page,
        up_calibrate_page,
        review_page
    };

    public:
        calibrate_wizard(QWidget* parent, hid_context* hid);
        ~calibrate_wizard() override;

        auto set_selected_buttons(std::uint16_t buttons) const -> void;

    signals:
        auto on_calibration_complete() -> void;

    private slots:
        auto on_calibrate_wizard_currentIdChanged(int) const -> void;
        auto on_select_btn_all_clicked() const -> void;
        auto on_select_btn_list_itemChanged(QListWidgetItem*) const -> void;
        auto on_btn_adc_read(const btn_adc& adc) -> void;
        auto on_up_calibrate_button_clicked() const -> void;
        auto on_calibrate_wizard_accepted() -> void;

    private:
        auto down_calibrate_page_init() const -> void;
        auto down_calibrate_page_tick(const btn_adc& adc) -> void;
        auto up_calibrate_page_init() const -> void;
        auto up_calibrate_page_tick(const btn_adc& adc) const -> void;

        bool _done {};
        hid_context* _hid;
        QTimer _adc_poll_timer;
        std::optional<btn_adc> _adc_reference;
        Ui::calibrate_wizard* _ui;
};

/**
 * Helper for wizard pages that start in an incomplete state.
 */
struct completable_page: QWizardPage
{
    [[nodiscard]] auto isComplete() const -> bool override
        { return complete; }

    bool complete {};
};

/**
 * Represents the state for the 'Select Analog Buttons' wizard page.
 */
struct calibrate_wizard_select final: completable_page {};

/**
 * Represents the state for the 'Calibrate Down Values' wizard page.
 */
struct calibrate_wizard_down final: completable_page
{
    enum class state
        { idle, warmup, measuring, complete };

    std::uint8_t index {};
    state active_state { state::idle };
    std::vector<std::uint8_t> buttons {};
    std::vector<std::uint16_t> values {};
    std::vector<std::uint16_t> samples {};
    std::chrono::time_point<std::chrono::steady_clock> warmup_start {};
};

/**
 * Represents the state for the 'Calibrate Up Values' wizard page.
 */
struct calibrate_wizard_up final: completable_page
{
    enum class state
        { idle, measuring, complete };

    state current { state::idle };
    std::chrono::time_point<std::chrono::steady_clock> start {};
    std::array<std::vector<std::uint16_t>, ANALOG_CHANNELS_ACTIVE> samples {};
};
