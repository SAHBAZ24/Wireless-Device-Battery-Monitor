#pragma once
#include "devices.h"
#include <map>
#include <tuple>
#include <utility>
namespace identity {
class Resolver {
    // Current-poll evidence only: a reused receiver slot must not inherit a historical unit ID.
    std::map<std::wstring, std::wstring> observedLinks_;

    static bool HasUnitId(const std::wstring& key) { return key.rfind(L"logi:unit:", 0) == 0; }
    static auto Quality(const DeviceStatus& status) {
        return std::make_tuple(status.connected, !status.asleep, status.percent >= 0,
                               status.charging || status.full, status.via == L"USB / Bluetooth");
    }
public:
    std::vector<DeviceStatus> Normalize(std::vector<DeviceStatus> input) {
        observedLinks_.clear();
        // Keep endpoint evidence even when another link wins display priority.
        for (auto& status : input) {
            if (status.transportKey.empty()) continue;
            if (!HasUnitId(status.key)) status.key = status.transportKey;
            observedLinks_[status.transportKey] = status.key;
        }
        std::vector<DeviceStatus> output;
        std::map<std::wstring, size_t> positions;
        for (auto& status : input) {
            auto inserted = positions.emplace(status.key, output.size());
            if (inserted.second) output.push_back(std::move(status));
            else if (Quality(status) > Quality(output[inserted.first->second]))
                output[inserted.first->second] = std::move(status);
        }
        return output;
    }
    bool Replaced(const DeviceStatus& cached, const std::vector<DeviceStatus>& current) const {
        if (cached.transportKey.empty()) return false;
        auto link = observedLinks_.find(cached.transportKey);
        if (link == observedLinks_.end() || link->second == cached.key) return false;
        for (const auto& status : current) if (status.key == link->second) return true;
        return false;
    }
};
}
