//
//  sdf_helpers.hpp
//  gui
//
//  Created by Taanish Reja on 8/24/25.
//

#pragma once
#include <cmath>
#include "gui/platform/macos/metal_imports.hpp"
#include "gui/layout/style.hpp"

float rounded_rect_sdf(simd_float2 pt, simd_float2 halfExtent, const style::CornerRadii& radii);
