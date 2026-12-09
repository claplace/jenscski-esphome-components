#include "aw9523_float_output.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome
{
    namespace aw9523
    {

        static const char *const TAG = "aw9523_float_channel";

        void AW9523FloatOutputChannel::write_state(float state)
        {
            // set_level() has already applied inversion. Scale the logical level
            // first, then reapply inversion, matching the old max_power_ order.
            if (this->is_inverted())
                state = 1.0f - state;
            state *= this->current_scale_;
            if (this->is_inverted())
                state = 1.0f - state;
            state = clamp(state, 0.0f, 1.0f);

            const float duty_rounded = roundf(state * 0xff);
            auto duty = static_cast<uint8_t>(duty_rounded);

            this->parent_->set_pin_value(this->pin_, duty);
        }

        void AW9523FloatOutputChannel::setup()
        {
            const float chip_max = this->parent_->get_max_current();
            if (chip_max > 0.0f && this->max_current_ > chip_max)
            {
                ESP_LOGW(TAG, "Configured current %.2fmA is exceeding global max current %.2fmA",
                         this->max_current_, chip_max);
                this->max_current_ = chip_max;
            }

            this->current_scale_ = chip_max > 0.0f ? this->max_current_ / chip_max : 0.0f;

            this->parent_->led_driver(this->pin_);
            this->turn_off();
        }

        void AW9523FloatOutputChannel::dump_config()
        {
            ESP_LOGCONFIG(TAG, "AW9523 PWM:");
            ESP_LOGCONFIG(TAG, "  Pin: %d", this->pin_);
            ESP_LOGCONFIG(TAG, "  Max current: %.2f mA", this->max_current_);
            LOG_FLOAT_OUTPUT(this);
        }

    } // namespace aw9523
} // namespace esphome
