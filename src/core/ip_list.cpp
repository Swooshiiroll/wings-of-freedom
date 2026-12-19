#include "core/ip_list.hpp"

#include <algorithm>
#include <cstddef>

namespace wof {

bool ip_ok(std::string_view text) noexcept {
    int parts = 0;
    std::size_t i = 0;
    while (i <= text.size()) {
        std::size_t digits = 0;
        int value = 0;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9' && digits < 4) {
            value = value * 10 + (text[i] - '0');
            ++digits;
            ++i;
        }
        if (digits == 0 || digits > 3 || value > 255 || (digits > 1 && text[i - digits] == '0')) {
            return false;
        }
        ++parts;
        if (i == text.size()) {
            break;
        }
        if (text[i] != '.' || parts == 4) {
            return false;
        }
        ++i;
    }
    return parts == 4;
}

bool add_entry(std::vector<IpEntry>& list, IpEntry e) {
    if (!ip_ok(e.ip) || std::any_of(list.begin(), list.end(), [&e](const IpEntry& had) {
            return had.ip == e.ip && had.key == e.key;
        })) {
        return false;
    }
    list.push_back(std::move(e));
    return true;
}

std::optional<RefuseReason> list_refuses(const IpList& lists, bool whitelist, const PublicKey& key,
                                         std::string_view ip, bool own) noexcept {
    for (const IpEntry& b : lists.bans) {
        if ((b.key && *b.key == key) || (!own && b.ip == ip)) {
            return RefuseReason::Banned;
        }
    }
    if (whitelist && !own &&
        std::none_of(lists.allowed.begin(), lists.allowed.end(),
                     [ip](const IpEntry& a) { return a.ip == ip; })) {
        return RefuseReason::NotListed;
    }
    return std::nullopt;
}

bool status_answered(const IpList& lists, bool whitelist, std::string_view ip, bool own) noexcept {
    if (own) {
        return true;
    }
    const auto listed = [ip](const IpEntry& e) { return e.ip == ip; };
    if (std::any_of(lists.bans.begin(), lists.bans.end(), listed)) {
        return false;
    }
    return !whitelist || std::any_of(lists.allowed.begin(), lists.allowed.end(), listed);
}

int ping_step(int ms, int dir) noexcept {
    if (dir > 0) {
        for (const int s : kPingSteps) {
            if (s > ms) {
                return s;
            }
        }
        return kPingSteps.back();
    }
    for (auto it = kPingSteps.rbegin(); it != kPingSteps.rend(); ++it) {
        if (*it < ms) {
            return *it;
        }
    }
    return kPingSteps.front();
}

int judged_ping(std::span<const int> samples) {
    if (samples.empty()) {
        return -1;
    }
    std::vector<int> sorted(samples.begin(), samples.end());
    std::sort(sorted.begin(), sorted.end());
    return sorted[sorted.size() / 2];
}

bool ping_over(std::span<const int> samples, int limit_ms) {
    return limit_ms > 0 && !samples.empty() && judged_ping(samples) - kPingFrameMs > limit_ms;
}

} // namespace wof
