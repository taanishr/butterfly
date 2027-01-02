#pragma once

struct ResolvedMargins {
    float top, right, bottom, left;

    bool operator==(const ResolvedMargins&) const = default;
};
