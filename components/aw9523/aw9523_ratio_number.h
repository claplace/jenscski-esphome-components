#pragma once

#include "aw9523.h"
#include "esphome/components/number/number.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"

namespace esphome
{
    namespace aw9523
    {

        class AW9523RatioNumber : public number::Number, public Component
        {
        public:
            void set_parent(AW9523Component *parent) { this->parent_ = parent; }
            // initial_value_ is a percentage from 0 to 100.
            void set_initial_value(float initial_value) { this->initial_value_ = initial_value; }
            void set_restore_value(bool restore_value) { this->restore_value_ = restore_value; }

            void setup() override;
            void dump_config() override;
            float get_setup_priority() const override { return setup_priority::HARDWARE; }

        protected:
            void control(float value) override;

            AW9523Component *parent_{nullptr};
            float initial_value_{100.0f};
            bool restore_value_{true};
            ESPPreferenceObject pref_;
        };

    } // namespace aw9523
} // namespace esphome
