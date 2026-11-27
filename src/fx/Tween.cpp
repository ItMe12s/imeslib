#include "fx/Tween.hpp"

#include "fx/Registry.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Easing
    constexpr float backOvershoot = 1.70158f;
    constexpr float elasticCycles = 6.5f;

    static float bounceOut(float t) {
        constexpr float n = 7.5625f;
        constexpr float d = 2.75f;
        auto curve = [&](float offset, float floor) {
            auto x = t - offset / d;
            return n * x * x + floor;
        };
        if (t < 1.f / d) return n * t * t;
        if (t < 2.f / d) return curve(1.5f, 0.75f);
        if (t < 2.5f / d) return curve(2.25f, 0.9375f);
        return curve(2.625f, 0.984375f);
    }

    static float exp2Scaled(float t) {
        return std::exp2(10.f * (t - 1.f));
    }

    static float easeIn(float t, vfx::EasingStyle style) {
        constexpr auto pi = std::numbers::pi_v<float>;
        switch (style) {
            case vfx::EasingStyle::Linear: return t;
            case vfx::EasingStyle::Sine: return 1.f - std::cos(t * pi / 2.f);
            case vfx::EasingStyle::Quad: return t * t;
            case vfx::EasingStyle::Cubic: return t * t * t;
            case vfx::EasingStyle::Quart: return std::pow(t, 4.f);
            case vfx::EasingStyle::Quint: return std::pow(t, 5.f);
            case vfx::EasingStyle::Exponential: return t == 0.f ? 0.f : exp2Scaled(t);
            case vfx::EasingStyle::Circular: return 1.f - std::sqrt(1.f - t * t);
            case vfx::EasingStyle::Back: return t * t * ((backOvershoot + 1.f) * t - backOvershoot);
            case vfx::EasingStyle::Elastic:
                if (t == 0.f || t == 1.f) return t;
                return exp2Scaled(t) * std::cos(elasticCycles * pi * (1.f - t));
            case vfx::EasingStyle::Bounce: return 1.f - bounceOut(1.f - t);
        }
        return t;
    }

    static float ease(float t, vfx::EasingStyle style, vfx::EasingDirection direction) {
        switch (direction) {
            case vfx::EasingDirection::In: return easeIn(t, style);
            case vfx::EasingDirection::Out: return 1.f - easeIn(1.f - t, style);
            case vfx::EasingDirection::InOut:
                if (t < 0.5f) return easeIn(2.f * t, style) / 2.f;
                return 1.f - easeIn(2.f * (1.f - t), style) / 2.f;
        }
        return t;
    }

    // Lerp
    static std::optional<vfx::Value> lerp(vfx::Value const& a, vfx::Value const& b, float t) {
        if (a.index() != b.index()) return std::nullopt;
        return std::visit(
            [&](auto const& x) -> std::optional<vfx::Value> {
                using T = std::decay_t<decltype(x)>;
                auto const& y = std::get<T>(b);
                if constexpr (std::is_same_v<T, float>) {
                    return vfx::Value(std::lerp(x, y, t));
                }
                else if constexpr (std::is_same_v<T, CCPoint>) {
                    return vfx::Value(CCPoint{std::lerp(x.x, y.x, t), std::lerp(x.y, y.y, t)});
                }
                else if constexpr (
                    std::is_same_v<T, std::array<float, 3>> || std::is_same_v<T, std::array<float, 4>>
                ) {
                    T out;
                    for (size_t i = 0; i < out.size(); i++)
                        out[i] = std::lerp(x[i], y[i], t);
                    return vfx::Value(out);
                }
                else if constexpr (std::is_same_v<T, ccColor4F>) {
                    return vfx::Value(
                        ccColor4F{
                            std::lerp(x.r, y.r, t),
                            std::lerp(x.g, y.g, t),
                            std::lerp(x.b, y.b, t),
                            std::lerp(x.a, y.a, t)
                        }
                    );
                }
                else if constexpr (std::is_same_v<T, std::vector<float>>) {
                    if (x.size() != y.size()) return std::nullopt;
                    std::vector<float> out(x.size());
                    for (size_t i = 0; i < x.size(); i++)
                        out[i] = std::lerp(x[i], y[i], t);
                    return vfx::Value(std::move(out));
                }
                else {
                    return std::nullopt;
                }
            },
            a
        );
    }

    // Tweens
    std::optional<Tween> makeTween(vfx::Value& current, vfx::Value to, vfx::TweenInfo info) {
        info.time = std::max(info.time, 0.f);
        info.delay = std::max(info.delay, 0.f);
        if (info.time > 0.f || info.delay > 0.f) return Tween{current, std::move(to), info};
        if (!info.reverses) current = std::move(to);
        return std::nullopt;
    }

    void startTween(Slot& slot, uint32_t index, vfx::Value to, vfx::TweenInfo info) {
        auto& [key, current] = slot.params[index - 1];
        if (!lerp(current, to, 0.f)) {
            warnOnce(slot, current.index() == to.index() ? "cannot tween" : "type mismatch on", key);
            return;
        }
        if (auto tween = makeTween(current, std::move(to), info))
            slot.tweens[index] = std::move(*tween);
        else slot.tweens.erase(index);
    }

    bool stepTween(Tween& tween, vfx::Value& target, float delta) {
        auto& info = tween.info;
        tween.elapsed += delta;
        auto cycle = info.delay + info.time * (info.reverses ? 2.f : 1.f);
        auto const& end = info.reverses ? tween.from : tween.to;
        if (info.repeatCount < 0) {
            if (tween.elapsed >= cycle)
                tween.elapsed = cycle + std::fmod(tween.elapsed - cycle, cycle);
        }
        else if (tween.elapsed >= cycle * (static_cast<float>(info.repeatCount) + 1.f)) {
            target = end;
            return true;
        }
        auto local = std::fmod(tween.elapsed, cycle) - info.delay;
        if (local < 0.f) {
            target = tween.elapsed < cycle ? tween.from : end;
        }
        else {
            auto alpha =
                local < info.time ? local / info.time : 1.f - (local - info.time) / info.time;
            target = *lerp(tween.from, tween.to, ease(alpha, info.style, info.direction));
        }
        return false;
    }

    void stepTweens(Slot& slot) {
        for (auto it = slot.tweens.begin(); it != slot.tweens.end();) {
            auto& [index, tween] = *it;
            auto& target = slot.params[index - 1].second;
            if (stepTween(tween, target, slot.delta)) it = slot.tweens.erase(it);
            else ++it;
        }
    }
} // namespace imeslib
