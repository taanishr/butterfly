#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

inline const std::string Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";
inline const std::string ArialBold = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";
inline const std::string AvenirNext = "/System/Library/Fonts/Supplemental/Avenir Next.ttc";
inline const std::string DINAlternateBold = "/System/Library/Fonts/Supplemental/DIN Alternate Bold.ttf";
inline const std::string Helvetica = "/System/Library/Fonts/Helvetica.ttc";
inline const std::string Menlo = "/System/Library/Fonts/Menlo.ttc";
inline const std::string SFMono = "/System/Library/Fonts/SFNSMono.ttf";

struct FontMap {
    std::unordered_map<std::string, uint32_t> ids{{Arial, 0}};
    std::vector<std::string> paths{Arial};

    uint32_t id(const std::string& path) {
        auto [entry, inserted] = ids.try_emplace(path, static_cast<uint32_t>(paths.size()));
        if (inserted) {
            paths.push_back(path);
        }
        return entry->second;
    }
};
