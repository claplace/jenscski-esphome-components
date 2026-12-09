#pragma once

#include "esphome/components/aw9523/aw9523.h"
#include "esphome/components/output/float_output.h"

namespace esphome
{
    namespace aw9523
    {

        class AW9523Component;

        class AW9523FloatOutputChannel : public output::FloatOutput, public Component
        {
        public:
            void set_parent(AW9523Component *parent)
            {
                this->parent_ = parent;
                this->parent_->add_channel(this);
            }
            void set_pin(uint8_t pin) { pin_ = pin; }
            void set_max_current(float max_current) { this->max_current_ = max_current; }
            void setup() override;
            void dump_config() override;
            float get_setup_priority() const override { return setup_priority::HARDWARE; }

            float get_requested_level() const { return this->requested_level_; }
            float get_channel_max_current() const { return this->max_current_; }
            uint8_t get_pin() const { return this->pin_; }
            bool is_current_ready() const { return this->current_ready_; }
            bool has_last_duty() const { return this->has_last_duty_; }
            uint8_t get_last_duty() const { return this->last_duty_; }
            void set_last_duty(uint8_t duty)
            {
                this->last_duty_ = duty;
                this->has_last_duty_ = true;
            }
            // global_scale is max_ratio * budget ratio, both in 0..1.
            uint8_t duty_for(float global_scale) const;

        protected:
            void write_state(float state) override;

            AW9523Component *parent_;
            uint8_t pin_;
            float max_current_;
            // Channel current / chip max current. Applied when the duty byte is
            // computed, so the limit does not depend on FloatOutput::max_power_.
            float current_scale_{1.0f};
            float requested_level_{0};
            bool current_ready_{false};
            bool has_last_duty_{false};
            uint8_t last_duty_{0};
        };

    } // namespace aw9523
} // namespace esphome
