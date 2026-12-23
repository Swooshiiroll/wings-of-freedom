#include "core/hit_voice.hpp"

#include <algorithm>
#include <cstddef>

namespace wof {

void HitVoice::start(const HitTables* tables, const GunSoundParams& p, HitBody body,
                     bool wide) noexcept {
    tables_ = tables;
    wide_ = wide;
    ceased_ = false;
    body_ = body;
    wait_count_ = 0;
    head_count_ = 0;
    now_ = 0;
    last_ = -kSampleRate;
    pace_ = kUnity;
    src_ = 0;
    frac_ = 0;
    left_.fill(0);
    right_.fill(0);
    gun_ = p;
    clear_tail();
    quiet_ = kGunTailSamples;
    hits_ = 0;
    landed_ = 0;
    cut_ = 0;
    dropped_ = 0;
}

void HitVoice::clear_tail() noexcept {
    shared_.set(body_ == HitBody::Air ? kGunAir : kGunBody,
                body_ == HitBody::Airframe ? kHitBodyLiftCdb : 0);
    limiter_.set(gun_);
    right_delay_.fill(0);
}

void HitVoice::hit(const HitShot& h) noexcept {
    if (ceased_ || tables_ == nullptr ||
        tables_->find(h.calibre, h.surface, h.variant) == nullptr) {
        return;
    }
    ++hits_;
    if (wait_count_ == kMaxHitsWaiting) {
        ++dropped_;
        return;
    }
    // When it's due, and after the one before it; but no later than kMaxHitLate for that.
    const std::int64_t due = now_ + std::clamp(h.delay, 0, kSampleRate);
    const std::int64_t at =
        std::clamp<std::int64_t>(last_ + std::max(0, h.gap), due, due + kMaxHitLate);
    last_ = std::max(last_, at);
    // In the order they land.
    int k = wait_count_++;
    for (; k > 0 && wait_[static_cast<std::size_t>(k - 1)].at > at; --k) {
        wait_[static_cast<std::size_t>(k)] = wait_[static_cast<std::size_t>(k - 1)];
    }
    wait_[static_cast<std::size_t>(k)] = {h, at};
}

void HitVoice::cease() noexcept {
    ceased_ = true;
    wait_count_ = 0;
}

void HitVoice::heard(std::int32_t pace) noexcept {
    pace_ = std::clamp(pace, kMinGunPace, kMaxGunPace);
}

HitVoiceStats HitVoice::stats() const noexcept {
    return {hits_, landed_, cut_, dropped_, limiter_.lowest_q24()};
}

void HitVoice::land(const Waiting& w) noexcept {
    const HitTables::Sound* sound = tables_->find(w.hit.calibre, w.hit.surface, w.hit.variant);
    if (sound == nullptr) {
        return;
    }
    // Where in the stream's own samples: the first read from then on, past those already ahead.
    const std::int64_t from =
        src_ + ((frac_ + std::int64_t{pace_} * (w.at - now_) + 0xffff) >> 16) + kAhead;
    // Past kMaxHitHeads sounding there (not fading already, nor played out by then), the oldest
    // starts to fade.
    int sounding = 0;
    Head* oldest = nullptr;
    for (int i = 0; i < head_count_; ++i) {
        Head& h = heads_[static_cast<std::size_t>(i)];
        if (h.gone == kNever && h.from + h.shot.length > from) {
            ++sounding;
            oldest = oldest == nullptr ? &h : oldest;
        }
    }
    if (head_count_ == kHeads) {
        ++dropped_; // more than one each quarter of a millisecond: none is asked for so close
        return;
    }
    if (sounding >= kMaxHitHeads && oldest != nullptr) {
        oldest->gone = from + kHitFadeSamples;
        ++cut_;
    }
    Head& h = heads_[static_cast<std::size_t>(head_count_++)];
    h = Head{};
    h.from = from;
    h.shot = {tables_->at(*sound), 0, sound->length, kUnity};
    h.left = std::clamp(w.hit.gain, 0, kMaxHitGain);
    h.right = h.left;
    if (wide_ && w.hit.pan != 0) {
        // Equal power, over a hit in the middle's: a side at 1.41 with the other silent.
        const std::int64_t share = std::int64_t{std::clamp(w.hit.pan, -kUnity, kUnity)} + kUnity;
        const auto phase = static_cast<std::uint32_t>(share << 13u); // a quarter turn across
        constexpr std::int64_t kRoot2 = 92'682;                      // Q16
        const std::int64_t gain = h.left;
        const std::int64_t l = ((sine_q31(phase + (1u << 30u)) >> 15) * kRoot2) >> 16;
        const std::int64_t r = ((sine_q31(phase) >> 15) * kRoot2) >> 16;
        h.left = static_cast<std::int32_t>((gain * l) >> 16);
        h.right = static_cast<std::int32_t>((gain * r) >> 16);
    }
    ++landed_;
}

void HitVoice::add_heads(int have, int n) noexcept {
    const std::int64_t at = src_ + have;
    std::int32_t* left = left_.data() + have;
    std::int32_t* right = right_.data() + have;
    int kept = 0;
    for (int k = 0; k < head_count_; ++k) {
        Head& h = heads_[static_cast<std::size_t>(k)];
        h.shot.pos_q16 = (at - h.from) * kUnity;
        if (h.gone == kNever && !wide_ && h.left == kUnity) {
            add_shot(h.shot, kUnity, left, n); // as its table has it
        } else {
            std::fill_n(one_.begin(), n, 0);
            add_shot(h.shot, kUnity, one_.data(), n);
            if (h.gone != kNever) {
                // Fading away, in a straight line over its last kHitFadeSamples.
                for (int i = 0; i < n; ++i) {
                    const std::int64_t to_go =
                        std::clamp<std::int64_t>(h.gone - (at + i), 0, kHitFadeSamples);
                    std::int32_t& x = one_[static_cast<std::size_t>(i)];
                    x = static_cast<std::int32_t>(x * to_go / kHitFadeSamples);
                }
            }
            // (14 bits of each gain: a 16-bit sample at most 2.83 loud stays within 32)
            static_assert(std::int64_t{kMaxHitGain} * 3 / 2 * 32768 < (std::int64_t{1} << 33));
            const std::int32_t* one = one_.data();
            const std::int32_t l = h.left >> 2;
            for (int i = 0; i < n; ++i) {
                left[i] += (one[i] * l) >> 14;
            }
            if (wide_) {
                const std::int32_t r = h.right >> 2;
                for (int i = 0; i < n; ++i) {
                    right[i] += (one[i] * r) >> 14;
                }
            }
        }
        if (h.from + h.shot.length > at + n && h.gone > at + n) {
            heads_[static_cast<std::size_t>(kept++)] = h;
        }
    }
    head_count_ = kept;
}

void HitVoice::render(std::int16_t* left, std::int16_t* right, int count) noexcept {
    while (count > 0) {
        const int n = std::min(count, kGunBlock);
        const std::int64_t end = now_ + n;
        // The hits landing in this block.
        int due = 0;
        while (due < wait_count_ && wait_[static_cast<std::size_t>(due)].at < end) {
            land(wait_[static_cast<std::size_t>(due++)]);
        }
        std::copy(wait_.begin() + due, wait_.begin() + wait_count_, wait_.begin());
        wait_count_ -= due;

        // Enough of the stream's own samples for the block.
        const auto read =
            static_cast<int>((frac_ + std::int64_t{pace_} * n) >> 16); // what it moves on by
        std::fill_n(left_.begin() + kAhead, read, 0);
        std::fill_n(right_.begin() + kAhead, read, 0);
        if (head_count_ > 0) {
            add_heads(kAhead, read);
        }

        for (int i = 0; i < n; ++i) {
            const auto at = static_cast<std::size_t>(frac_ >> 16u);
            const auto part = static_cast<std::int64_t>(frac_ & 0xffffu);
            frac_ += static_cast<std::uint32_t>(pace_);
            const auto between = [&](const std::array<std::int32_t, kMostAhead>& s) {
                return part == 0 ? s[at]
                                 : s[at] + static_cast<std::int32_t>(
                                               ((std::int64_t{s[at + 1]} - s[at]) * part) >> 16);
            };
            std::int32_t l = between(left_);
            std::int32_t r = wide_ ? between(right_) : 0;
            if (l != 0 || r != 0) {
                quiet_ = 0;
            } else if (quiet_ >= kGunTailSamples) {
                // Rung out: nothing until the next hit, which finds it as it started.
                if (quiet_++ == kGunTailSamples) {
                    clear_tail();
                }
                left[i] = 0;
                if (wide_) {
                    right[i] = 0;
                }
                continue;
            } else {
                ++quiet_;
            }
            if (body_ != HitBody::None) {
                // One airframe (or the air), rung by both sides together and heard on both.
                const std::int32_t ring = shared_.next(wide_ ? (l + r) / 2 : l);
                l += ring;
                r += ring;
            }
            if (wide_) {
                right[i] = limiter_.next_pair(l, r, right_delay_);
                left[i] = static_cast<std::int16_t>(l);
            } else {
                left[i] = limiter_.next(l);
            }
        }
        // What's been read past goes.
        std::copy_n(left_.begin() + read, kAhead, left_.begin());
        std::copy_n(right_.begin() + read, kAhead, right_.begin());
        src_ += read;
        frac_ &= 0xffffu;
        now_ = end;
        left += n;
        right = right != nullptr ? right + n : nullptr;
        count -= n;
    }
}

} // namespace wof
