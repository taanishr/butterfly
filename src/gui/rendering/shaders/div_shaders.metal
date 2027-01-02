//
//  shell_shaders.metal
//  gui
//
//  Created by Taanish Reja on 8/20/25.
//

#include <metal_stdlib>
#include "common.metal"

using namespace metal;

struct DivVertexIn {
    float2 position [[attribute(0)]];
    unsigned int atom_id [[attribute(1)]];
};

struct DivVertexOut {
    float4 position [[position]];
    float4 worldPosition;
    float2 screenPosition;
    uint instance_id [[flat]];
};

struct DivUniforms {
    float4 color;
    CornerRadii cornerRadius;
    BorderUniform border;
    ShadowUniform shadow;
    float opacity;
};

struct DivGeometry {
    simd_float2 rectCenter;
    simd_float2 halfExtent;
    simd_float2 quadMin;
    simd_float2 quadMax;
    CornerRadii cornerRadius;
    float4 borderWidths;
    uint numClips;
    float3x3 transform;
};

vertex DivVertexOut vertex_div(
   DivVertexIn in [[stage_in]],
   uint instance_id [[instance_id]],
   constant float2* offsets [[buffer(1)]],
   constant FrameInfo* frameInfo [[buffer(2)]],
   constant DivGeometry* geometry [[buffer(3)]]
)
{
    DivVertexOut out;

    DivGeometry g = geometry[instance_id];

    float2 position = mix(g.quadMin, g.quadMax, in.position) + offsets[instance_id];

    float2 screenPosition = (g.transform * float3(position, 1.0)).xy;

    float2 adjustedPosition = to_ndc(screenPosition, frameInfo->width, frameInfo->height);
    out.position = float4(adjustedPosition, 0.0, 1.0);
    out.worldPosition = float4(position, 0.0, 1.0);
    out.screenPosition = screenPosition;
    out.instance_id = instance_id;
    return out;
}

constant bool kOpaqueFlat [[function_constant(0)]];
constant bool kHasClips [[function_constant(1)]];
constant bool kFullEffects [[function_constant(2)]];

fragment float4 fragment_div(
    DivVertexOut in [[stage_in]],
    constant DivUniforms* uniforms [[buffer(0)]],
    constant ClipUniform* clips [[buffer(1)]],
    constant DivGeometry* geometry [[buffer(2)]]
)
{
    if (kOpaqueFlat) {
        return float4(uniforms->color.rgb, 1.0);
    }

    DivGeometry g = geometry[in.instance_id];

    if (kHasClips && g.numClips > 0 && outside_clips(in.screenPosition, clips, g.numClips)) {
        discard_fragment();
    }

    float2 localPosition = in.worldPosition.xy - g.rectCenter;
    float d = rounded_rect_sdf(localPosition, g.halfExtent, g.cornerRadius);

    float px = fwidth(d);
    float outerMask = clamp(0.5 - d/px, 0.0, 1.0);

    float innerMask = outerMask;
    float borderMask = 0.0;
    if (any(g.borderWidths > 0.0)) {
        float innerD = inset_rounded_rect_sdf(localPosition, g.halfExtent, g.cornerRadius, g.borderWidths);
        innerMask = clamp(0.5 - innerD/px, 0.0, 1.0);
        float ringMask = clamp(outerMask - innerMask, 0.0, 1.0);
        if (kFullEffects) {
            BorderUniform border = uniforms->border;
            border.widths = g.borderWidths;
            float borderD = border_pattern(localPosition, g.halfExtent, g.cornerRadius, border);
            borderMask = ringMask * clamp(0.5 - borderD/px, 0.0, 1.0);
        } else {
            borderMask = ringMask;
        }
    }

    half fillMask = half(outerMask);
    half4 fillColor = half4(uniforms->color);
    half3 premulFill = fillColor.rgb * fillColor.a;
    half fillAlpha = fillColor.a;

    half3 premulInset = premulFill * fillMask;
    half insetOverFillAlpha = fillAlpha * fillMask;
    half3 premulOuter = half3(0.0h);
    half outerAlpha = 0.0h;

    if (kFullEffects) {
        ShadowUniform shadow = uniforms->shadow;
        if (shadow.color.a > 0.0) {
            if (shadow.inset == 0) {
                float outerCoverage = shadow_coverage(localPosition - shadow.offset, g.halfExtent,
                                                      g.cornerRadius, shadow.sigma, shadow.spread, float4(0.0));
                half outerShadowMask = half(outerCoverage * (1.0 - outerMask));
                outerAlpha = half(shadow.color.a) * outerShadowMask;
                premulOuter = half3(shadow.color.rgb) * outerAlpha;
            } else {
                float innerCoverage = shadow_coverage(localPosition - shadow.offset, g.halfExtent,
                                                      g.cornerRadius, shadow.sigma, -shadow.spread,
                                                      g.borderWidths);
                half insetShadowMask = half((1.0 - innerCoverage) * innerMask);
                half insetAlpha = half(shadow.color.a) * insetShadowMask;
                premulInset = (half3(shadow.color.rgb) * insetAlpha + premulFill * (1.0h - insetAlpha)) * fillMask;
                insetOverFillAlpha = (insetAlpha + fillAlpha * (1.0h - insetAlpha)) * fillMask;
            }
        }
    }

    half4 borderColor = half4(uniforms->border.color);
    half borderAlpha = borderColor.a * half(borderMask);
    half3 premulBorder = borderColor.rgb * borderAlpha;

    half alpha = borderAlpha + insetOverFillAlpha * (1.0h - borderAlpha) + outerAlpha;
    half3 rgb = premulBorder + premulInset * (1.0h - borderAlpha) + premulOuter;

    half opacity = half(uniforms->opacity);
    return float4(float3(rgb * opacity), float(alpha * opacity));
}
