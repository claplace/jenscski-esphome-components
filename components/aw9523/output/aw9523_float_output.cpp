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
            // set_level() has already applied inversion. Keep the logical level.
            if (this->is_inverted())
                state = 1.0f - state;
            this->requested_level_ = clamp(state, 0.0f, 1.0f);
            if (this->current_ready_)
                this->parent_->update_led_currents();
        }

        uint8_t AW9523FloatOutputChannel::duty_for(float global_scale) const
        {
            float level = this->requested_level_ * this->current_scale_ * global_scale;
            if (this->is_inverted())
                level = 1.0f - level;
            level = clamp(level, 0.0f, 1.0f);

            float duty = roundf(level * 255.0f);
            if (duty < 0.0f)
                duty = 0.0f;
            else if (duty > 255.0f)
                duty = 255.0f;
            return static_cast<uint8_t>(duty);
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
            this->current_ready_ = true;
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
