#pragma once

#include "GlobalNamespace/BeatmapKey.hpp"
#include <map>
#include <optional>
#include <variant>

#include "config-utils/shared/config-utils.hpp"

namespace JDFixer {
    struct Indicator {
        std::string id = "";
        std::string map = "";
        int idx = -1;
        bool which = 1;
    };

    struct Condition {
        int AndOr = 0;
        // 0: nps, 1: njs, 2: bpm
        int Type = 0;
        // 0: under, 1: over
        int Comparison = 0;
        float Value = 0;
        bool operator==(Condition const&) const = default;
    };

    struct LevelPreset {
        float MainValue = 0;
        bool UseDuration = false;
        bool OverrideNJS = false;
        float NJS = 0;
        bool Active = true;
        bool operator==(LevelPreset const&) const = default;
    };

    struct ConditionPreset {
        float Duration = 0.5;
        float Distance = 10;
        bool UseDuration = true;
        std::vector<Condition> Conditions = {Condition{}};
        bool SetToDefaults = false;
        bool DistanceBounds = false;
        float DistanceMin = 0;
        float DistanceMax = 0;
        bool OverrideNJS = false;
        float NJS = 18;
        bool operator==(ConditionPreset const&) const = default;
    };

    template <class T>
    using StringKeyedMap = std::map<std::string, T>;

    // a level preset saved either for the whole level (old format) or per characteristic + difficulty
    struct LevelPresetOptions {
        // the map is listed first so that json parsing tries it first, since a LevelPreset parse would accept any object with missing fields
        using Variant = std::variant<StringKeyedMap<LevelPreset>, LevelPreset>;
        Variant value = StringKeyedMap<LevelPreset>{};

        LevelPresetOptions() = default;
        LevelPresetOptions(StringKeyedMap<LevelPreset> const& v) : value(v) {}
        LevelPresetOptions(LevelPreset const& v) : value(v) {}

        template <class T>
        std::optional<T> GetValue() const {
            if (auto ptr = std::get_if<T>(&value))
                return *ptr;
            return std::nullopt;
        }
        template <class T>
        void SetValue(T const& v) {
            value = v;
        }
        bool operator==(LevelPresetOptions const&) const = default;
    };

    // gameplay menu config
    void GameplaySettings(UnityEngine::GameObject* gameObject, bool firstActivation);

    void UpdateLevel(GlobalNamespace::BeatmapKey beatmap, float speed);
    void UpdateNotesPerSecond(float nps);
    LevelPreset GetAppliedValues();
}

DECLARE_CONFIG(ModConfig) {
    CONFIG_VALUE(Disable, bool, "Disable Mod", false, "Whether to disable the mod entirely, allowing the base game settings to take effect");
    CONFIG_VALUE(Practice, bool, "Fix Practice NJS", true, "Makes practice mode NJS be unchanged by the speed modifier");
    CONFIG_VALUE(Decimals, int, "Decimal Precision", 2, "The decimal precision to use for distance, duration, and njs values");
    CONFIG_VALUE(
        Half,
        bool,
        "Half Values",
        true,
        "Whether to use half values for distance and duration, which correspond to the real note movements but may be less familiar"
    );

    CONFIG_VALUE(Duration, float, "Jump Duration", 0.5, "The jump duration to set the level to");
    CONFIG_VALUE(UseDuration, bool, "Slider Controls", true, "Whether the main slider controls distance or duration");
    CONFIG_VALUE(AutoDef, bool, "Set To Level Values", false, "Automatically resets the jump values to the level's when one is selected");
    CONFIG_VALUE(Distance, float, "Half Jump Distance", 18.0, "The half jump distance to set the level to");
    CONFIG_VALUE(BoundJD, bool, "Use Bounds", false, "Prevents calculated jump distance from being under or over configured bounds");
    CONFIG_VALUE(MinJD, float, "Min Jump Distance", 10.0, "The minimum half jump distance allowed");
    CONFIG_VALUE(MaxJD, float, "Max Jump Distance", 20.0, "The maximum half jump distance allowed");
    CONFIG_VALUE(UseNJS, bool, "Override NJS", false, "Overrides the note jump speed (disables score submission)");

    CONFIG_VALUE(NJS, float, "Note Jump Speed", 18.0, "The note jump speed to set the level to");
    CONFIG_VALUE(Presets, std::vector<JDFixer::ConditionPreset>, "Presets", {});

    // level id to characteristic ser. name + difficulty, ex. "Standard2" to preset
    // since I forgot to specify difficulty and characteristic originally, no char/diff applies to all
    // it's converted when loaded though to avoid conflicts
    CONFIG_VALUE(Levels, JDFixer::StringKeyedMap<JDFixer::LevelPresetOptions>, "Level Presets", {});
};

namespace rfl {
    template <>
    struct Reflector<JDFixer::LevelPresetOptions> {
        using ReflType = JDFixer::LevelPresetOptions::Variant;
        static JDFixer::LevelPresetOptions to(ReflType const& value) noexcept {
            JDFixer::LevelPresetOptions ret;
            ret.value = value;
            return ret;
        }
        static ReflType from(JDFixer::LevelPresetOptions const& value) { return value.value; }
    };
}
