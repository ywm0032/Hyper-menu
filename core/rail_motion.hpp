#pragma once

#include <algorithm>
#include <cmath>

namespace hypermenu {
inline int wrapRail(int n, int count) {
    return count > 0 ? ((n % count) + count) % count : 0;
}

inline int signedRailDelta(int from, int to, int count) {
    const int d = wrapRail(to - from, count);
    return d <= count / 2 ? d : d - count;
}

inline int swipeDirection(float dx, float dy, float seconds) {
    if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(seconds) ||
        std::abs(dx) <= std::abs(dy) * 1.2f) return 0;
    const float speed = std::abs(dx) / std::max(.03f, seconds);
    if (std::abs(dx) < 24.f && (std::abs(dx) < 10.f || speed < 180.f)) return 0;
    return dx < 0 ? 1 : -1;
}

// Unwrapped positions are in card pitches. Only the view wraps, so switching
// direction near 3 <-> 0 never teleports a card that is still on screen.
class RailMotion {
public:
    static constexpr int count = 4;

    int selected() const { return wrapRail(target, count); }
    bool moving() const { return settling; }
    float position() const { return pos; }
    float offset(int index) const {
        const float d = static_cast<float>(index) - pos;
        return d - count * std::floor(d / count + .5f);
    }

    void jump(int index) {
        target = wrapRail(index, count);
        pos = static_cast<float>(target);
        velocity = 0;
        settling = false;
    }

    void step(int direction, bool reduced) {
        if (!direction) return;
        // Accept repeat taps without accumulating a long queue of stale input.
        const int base = static_cast<int>(std::round(pos));
        const int next = direction > 0
            ? std::min(base + 2, target < pos ? static_cast<int>(std::floor(pos)) + 1 : target + 1)
            : std::max(base - 2, target > pos ? static_cast<int>(std::ceil(pos)) - 1 : target - 1);
        settle(next, reduced);
    }

    void select(int index, bool reduced) {
        const int base = static_cast<int>(std::round(pos));
        settle(base + signedRailDelta(base, index, count), reduced);
    }

    // A touch can interrupt a snap. Preserve the exact pose until the finger
    // moves. A tap during motion resumes the snap, never a stale switch hit.
    void hold() {
        start = pos;
        velocity = 0;
        settling = false;
    }
    void resume(bool reduced) { settle(target, reduced); }

    void drag(float dx, float pitch, bool reduced) {
        if (!reduced && std::isfinite(dx) && pitch > 0)
            pos = start - std::clamp(dx / pitch, -32.f, 32.f);
    }

    void release(float dx, float dy, float seconds, float pitch, bool reduced) {
        const int direction = swipeDirection(dx, dy, seconds);
        if (!direction || !(pitch > 0)) {
            resume(reduced);
            return;
        }
        const float end = start - std::clamp(dx / pitch, -32.f, 32.f);
        // Reversing a snap lands on the previous centre. A second flick in
        // the same direction advances again, even before the first one ends.
        const int nearest = static_cast<int>(std::round(end));
        const int next = direction > 0
            ? std::max(nearest, target > start ? target + 1 : static_cast<int>(std::floor(start)) + 1)
            : std::min(nearest, target < start ? target - 1 : static_cast<int>(std::ceil(start)) - 1);
        settle(next, reduced);
    }

    // Exact critically damped spring solution. Independent of frame rate,
    // retains velocity on repeat taps and stops updating once at rest.
    bool advance(float dt) {
        if (!settling || !(dt > 0) || !std::isfinite(dt)) return false;
        constexpr float rate = 29.f;
        dt = std::min(dt, .5f);
        const float distance = pos - target;
        const float decay = std::exp(-rate * dt);
        const float impulse = (velocity + rate * distance) * dt;
        const float next = (distance + impulse) * decay;
        velocity = (velocity - rate * impulse) * decay;
        pos = target + next;
        if (std::abs(next) < .00065f || next * distance <= 0) jump(target);
        return true;
    }

private:
    void settle(int next, bool reduced) {
        target = next;
        if (reduced || std::abs(pos - target) < .00065f) {
            jump(target);
            return;
        }
        if (velocity * (target - pos) < 0) velocity = 0;
        settling = true;
    }

    int target = 0;
    float pos = 0, start = 0, velocity = 0;
    bool settling = false;
};
}
