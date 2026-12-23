#include "properties.hpp"

namespace tree {
    using messages::Operand;

    void setProperty(RenderTree& tree, TreeNode& node, Property property, const std::vector<Operand>& operands) {
        switch (property) {
            case Property::Position: {
                apply<Property::Position>(tree, node, static_cast<Position>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::Display: {
                apply<Property::Display>(tree, node, static_cast<Display>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::Width: {
                apply<Property::Width>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::MinWidth: {
                apply<Property::MinWidth>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::MaxWidth: {
                apply<Property::MaxWidth>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::Height: {
                apply<Property::Height>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::MinHeight: {
                apply<Property::MinHeight>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::MaxHeight: {
                apply<Property::MaxHeight>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::AspectRatio: {
                apply<Property::AspectRatio>(
                    tree,
                    node,
                    static_cast<float>(std::get<double>(operands[0])),
                    static_cast<float>(std::get<double>(operands[1]))
                );
                break;
            }
            case Property::Top: {
                apply<Property::Top>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::Right: {
                apply<Property::Right>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::Bottom: {
                apply<Property::Bottom>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::Left: {
                apply<Property::Left>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::FlexDirection: {
                apply<Property::FlexDirection>(tree, node, static_cast<FlexDirection>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::JustifyContent: {
                apply<Property::JustifyContent>(tree, node, static_cast<JustifyContent>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::AlignItems: {
                apply<Property::AlignItems>(tree, node, static_cast<AlignItems>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::FlexWrap: {
                apply<Property::FlexWrap>(tree, node, static_cast<FlexWrap>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::AlignContent: {
                apply<Property::AlignContent>(tree, node, static_cast<AlignContent>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::AlignSelf: {
                apply<Property::AlignSelf>(tree, node, static_cast<AlignSelf>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::JustifyItems: {
                apply<Property::JustifyItems>(tree, node, static_cast<JustifyItems>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::JustifySelf: {
                apply<Property::JustifySelf>(tree, node, static_cast<JustifySelf>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::Overflow: {
                apply<Property::Overflow>(tree, node, static_cast<Overflow>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::Translate: {
                apply<Property::Translate>(tree, node, simd_make_float2(std::get<double>(operands[0]), std::get<double>(operands[1])));
                break;
            }
            case Property::Rotate: {
                apply<Property::Rotate>(tree, node, static_cast<float>(std::get<double>(operands[0])));
                break;
            }
            case Property::Scale: {
                apply<Property::Scale>(tree, node, simd_make_float2(std::get<double>(operands[0]), std::get<double>(operands[1])));
                break;
            }
            case Property::TransformOrigin: {
                apply<Property::TransformOrigin>(tree, node, std::get<Size>(operands[0]), std::get<Size>(operands[1]));
                break;
            }
            case Property::Opacity: {
                apply<Property::Opacity>(tree, node, static_cast<float>(std::get<double>(operands[0])));
                break;
            }
            case Property::Transform: {
                const simd_float3x3 transform = simd_matrix(
                    simd_make_float3(std::get<double>(operands[0]), std::get<double>(operands[1]), std::get<double>(operands[2])),
                    simd_make_float3(std::get<double>(operands[3]), std::get<double>(operands[4]), std::get<double>(operands[5])),
                    simd_make_float3(std::get<double>(operands[6]), std::get<double>(operands[7]), std::get<double>(operands[8]))
                );
                apply<Property::Transform>(tree, node, std::optional<simd_float3x3>{transform});
                break;
            }
            case Property::PointerEvents: {
                apply<Property::PointerEvents>(tree, node, static_cast<PointerEvents>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::TextOverflow: {
                style::TextOverflow textOverflow;
                textOverflow.mode = static_cast<style::TextOverflow::Mode>(std::get<int64_t>(operands[0]));
                textOverflow.ending = std::get<std::string>(operands[1]);
                apply<Property::TextOverflow>(tree, node, textOverflow);
                break;
            }
            case Property::TextAlign: {
                apply<Property::TextAlign>(tree, node, std::optional<style::TextAlign>{static_cast<style::TextAlign>(std::get<int64_t>(operands[0]))});
                break;
            }
            case Property::FlexGrow: {
                apply<Property::FlexGrow>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::FlexGap: {
                apply<Property::FlexGap>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::FlexShrink: {
                apply<Property::FlexShrink>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::GridTemplateColumns: {
                std::vector<Size> tracks;
                for (const auto& operand : operands) {
                    tracks.push_back(std::get<Size>(operand));
                }
                apply<Property::GridTemplateColumns>(tree, node, tracks);
                break;
            }
            case Property::GridTemplateRows: {
                std::vector<Size> tracks;
                for (const auto& operand : operands) {
                    tracks.push_back(std::get<Size>(operand));
                }
                apply<Property::GridTemplateRows>(tree, node, tracks);
                break;
            }
            case Property::GridColumnGap: {
                apply<Property::GridColumnGap>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::GridRowGap: {
                apply<Property::GridRowGap>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::GridColumn: {
                apply<Property::GridColumn>(
                    tree,
                    node,
                    static_cast<int>(std::get<int64_t>(operands[0])),
                    static_cast<int>(std::get<int64_t>(operands[1]))
                );
                break;
            }
            case Property::GridRow: {
                apply<Property::GridRow>(
                    tree,
                    node,
                    static_cast<int>(std::get<int64_t>(operands[0])),
                    static_cast<int>(std::get<int64_t>(operands[1]))
                );
                break;
            }
            case Property::CornerRadius: {
                apply<Property::CornerRadius>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::CornerRadiusTopLeft: {
                apply<Property::CornerRadiusTopLeft>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::CornerRadiusTopRight: {
                apply<Property::CornerRadiusTopRight>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::CornerRadiusBottomRight: {
                apply<Property::CornerRadiusBottomRight>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::CornerRadiusBottomLeft: {
                apply<Property::CornerRadiusBottomLeft>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::BorderWidth: {
                apply<Property::BorderWidth>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::BorderTopWidth: {
                apply<Property::BorderTopWidth>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::BorderRightWidth: {
                apply<Property::BorderRightWidth>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::BorderBottomWidth: {
                apply<Property::BorderBottomWidth>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::BorderLeftWidth: {
                apply<Property::BorderLeftWidth>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::BorderColor: {
                apply<Property::BorderColor>(tree, node, simd_make_float4(
                    std::get<double>(operands[0]),
                    std::get<double>(operands[1]),
                    std::get<double>(operands[2]),
                    std::get<double>(operands[3])
                ));
                break;
            }
            case Property::BorderStyle: {
                apply<Property::BorderStyle>(tree, node, static_cast<style::BorderStyle>(std::get<int64_t>(operands[0])));
                break;
            }
            case Property::ShadowOffsetX: {
                apply<Property::ShadowOffsetX>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::ShadowOffsetY: {
                apply<Property::ShadowOffsetY>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::ShadowBlur: {
                apply<Property::ShadowBlur>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::ShadowSpread: {
                apply<Property::ShadowSpread>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::ShadowColor: {
                apply<Property::ShadowColor>(tree, node, simd_make_float4(
                    std::get<double>(operands[0]),
                    std::get<double>(operands[1]),
                    std::get<double>(operands[2]),
                    std::get<double>(operands[3])
                ));
                break;
            }
            case Property::ShadowInset: {
                apply<Property::ShadowInset>(tree, node, std::get<int64_t>(operands[0]) != 0);
                break;
            }
            case Property::Padding: {
                apply<Property::Padding>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::PaddingTop: {
                apply<Property::PaddingTop>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::PaddingRight: {
                apply<Property::PaddingRight>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::PaddingBottom: {
                apply<Property::PaddingBottom>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::PaddingLeft: {
                apply<Property::PaddingLeft>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::Margin: {
                apply<Property::Margin>(tree, node, std::get<Size>(operands[0]));
                break;
            }
            case Property::MarginTop: {
                apply<Property::MarginTop>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::MarginRight: {
                apply<Property::MarginRight>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::MarginBottom: {
                apply<Property::MarginBottom>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::MarginLeft: {
                apply<Property::MarginLeft>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::ZIndex: {
                apply<Property::ZIndex>(tree, node, std::optional<int64_t>{std::get<int64_t>(operands[0])});
                break;
            }
            case Property::BackgroundColor: {
                apply<Property::BackgroundColor>(tree, node, simd_make_float4(
                    std::get<double>(operands[0]),
                    std::get<double>(operands[1]),
                    std::get<double>(operands[2]),
                    std::get<double>(operands[3])
                ));
                break;
            }
            case Property::Color: {
                const simd_float4 color = simd_make_float4(
                    std::get<double>(operands[0]),
                    std::get<double>(operands[1]),
                    std::get<double>(operands[2]),
                    std::get<double>(operands[3])
                );
                apply<Property::Color>(tree, node, std::optional<simd_float4>{color});
                break;
            }
            case Property::Font: {
                apply<Property::Font>(tree, node, std::optional<std::string>{std::get<std::string>(operands[0])});
                break;
            }
            case Property::FontSize: {
                apply<Property::FontSize>(tree, node, std::optional<Size>{std::get<Size>(operands[0])});
                break;
            }
            case Property::LineHeight: {
                apply<Property::LineHeight>(tree, node, std::optional<float>{static_cast<float>(std::get<double>(operands[0]))});
                break;
            }
            case Property::WhiteSpace: {
                apply<Property::WhiteSpace>(tree, node, std::optional<style::WhiteSpace>{static_cast<style::WhiteSpace>(std::get<int64_t>(operands[0]))});
                break;
            }
            case Property::WordBreak: {
                apply<Property::WordBreak>(tree, node, std::optional<style::WordBreak>{static_cast<style::WordBreak>(std::get<int64_t>(operands[0]))});
                break;
            }
            case Property::Text: {
                apply<Property::Text>(tree, node, std::get<std::string>(operands[0]));
                break;
            }
            case Property::Source: {
                apply<Property::Source>(tree, node, std::get<std::string>(operands[0]));
                break;
            }
            case Property::AnimateWidth: {
                std::optional<Size> from;
                if (operands.size() > 3) {
                    from = std::get<Size>(operands[3]);
                }
                apply<Property::AnimateWidth>(
                    tree,
                    node,
                    std::get<Size>(operands[0]),
                    std::get<double>(operands[1]),
                    static_cast<animation::Easing>(std::get<int64_t>(operands[2])),
                    from
                );
                break;
            }
            case Property::AnimateHeight: {
                std::optional<Size> from;
                if (operands.size() > 3) {
                    from = std::get<Size>(operands[3]);
                }
                apply<Property::AnimateHeight>(
                    tree,
                    node,
                    std::get<Size>(operands[0]),
                    std::get<double>(operands[1]),
                    static_cast<animation::Easing>(std::get<int64_t>(operands[2])),
                    from
                );
                break;
            }
            case Property::AnimateTranslate: {
                std::optional<simd_float2> from;
                if (operands.size() > 4) {
                    from = simd_make_float2(std::get<double>(operands[4]), std::get<double>(operands[5]));
                }
                apply<Property::AnimateTranslate>(
                    tree,
                    node,
                    simd_make_float2(std::get<double>(operands[0]), std::get<double>(operands[1])),
                    std::get<double>(operands[2]),
                    static_cast<animation::Easing>(std::get<int64_t>(operands[3])),
                    from
                );
                break;
            }
            case Property::AnimateOpacity: {
                std::optional<float> from;
                if (operands.size() > 3) {
                    from = static_cast<float>(std::get<double>(operands[3]));
                }
                apply<Property::AnimateOpacity>(
                    tree,
                    node,
                    static_cast<float>(std::get<double>(operands[0])),
                    std::get<double>(operands[1]),
                    static_cast<animation::Easing>(std::get<int64_t>(operands[2])),
                    from
                );
                break;
            }
            case Property::AnimateBackgroundColor: {
                std::optional<simd_float4> from;
                if (operands.size() > 6) {
                    from = simd_make_float4(
                        std::get<double>(operands[6]),
                        std::get<double>(operands[7]),
                        std::get<double>(operands[8]),
                        std::get<double>(operands[9])
                    );
                }
                apply<Property::AnimateBackgroundColor>(
                    tree,
                    node,
                    simd_make_float4(
                        std::get<double>(operands[0]),
                        std::get<double>(operands[1]),
                        std::get<double>(operands[2]),
                        std::get<double>(operands[3])
                    ),
                    std::get<double>(operands[4]),
                    static_cast<animation::Easing>(std::get<int64_t>(operands[5])),
                    from
                );
                break;
            }
            case Property::AnimateColor: {
                std::optional<simd_float4> from;
                if (operands.size() > 6) {
                    from = simd_make_float4(
                        std::get<double>(operands[6]),
                        std::get<double>(operands[7]),
                        std::get<double>(operands[8]),
                        std::get<double>(operands[9])
                    );
                }
                apply<Property::AnimateColor>(
                    tree,
                    node,
                    simd_make_float4(
                        std::get<double>(operands[0]),
                        std::get<double>(operands[1]),
                        std::get<double>(operands[2]),
                        std::get<double>(operands[3])
                    ),
                    std::get<double>(operands[4]),
                    static_cast<animation::Easing>(std::get<int64_t>(operands[5])),
                    from
                );
                break;
            }
            case Property::ComputedX:
            case Property::ComputedY:
            case Property::ComputedWidth:
            case Property::ComputedHeight:
            case Property::ScrollOffset:
                break;
        }
    }

    void unsetProperty(RenderTree& tree, TreeNode& node, Property property) {
        const SharedDescriptor defaults{};

        switch (property) {
            case Property::Position: {
                apply<Property::Position>(tree, node, defaults.position);
                break;
            }
            case Property::Display: {
                if (node.element->isInline()) {
                    apply<Property::Display>(tree, node, Display::Inline);
                } else {
                    apply<Property::Display>(tree, node, defaults.display);
                }
                break;
            }
            case Property::Width: {
                apply<Property::Width>(tree, node, defaults.width);
                break;
            }
            case Property::MinWidth: {
                apply<Property::MinWidth>(tree, node, defaults.minWidth);
                break;
            }
            case Property::MaxWidth: {
                apply<Property::MaxWidth>(tree, node, defaults.maxWidth);
                break;
            }
            case Property::Height: {
                apply<Property::Height>(tree, node, defaults.height);
                break;
            }
            case Property::MinHeight: {
                apply<Property::MinHeight>(tree, node, defaults.minHeight);
                break;
            }
            case Property::MaxHeight: {
                apply<Property::MaxHeight>(tree, node, defaults.maxHeight);
                break;
            }
            case Property::AspectRatio: {
                apply<Property::AspectRatio>(tree, node, 0.0f, 0.0f);
                break;
            }
            case Property::Top: {
                apply<Property::Top>(tree, node, defaults.top);
                break;
            }
            case Property::Right: {
                apply<Property::Right>(tree, node, defaults.right);
                break;
            }
            case Property::Bottom: {
                apply<Property::Bottom>(tree, node, defaults.bottom);
                break;
            }
            case Property::Left: {
                apply<Property::Left>(tree, node, defaults.left);
                break;
            }
            case Property::FlexDirection: {
                apply<Property::FlexDirection>(tree, node, defaults.flexDirection);
                break;
            }
            case Property::JustifyContent: {
                apply<Property::JustifyContent>(tree, node, defaults.justifyContent);
                break;
            }
            case Property::AlignItems: {
                apply<Property::AlignItems>(tree, node, defaults.alignItems);
                break;
            }
            case Property::FlexWrap: {
                apply<Property::FlexWrap>(tree, node, defaults.flexWrap);
                break;
            }
            case Property::AlignContent: {
                apply<Property::AlignContent>(tree, node, defaults.alignContent);
                break;
            }
            case Property::AlignSelf: {
                apply<Property::AlignSelf>(tree, node, defaults.alignSelf);
                break;
            }
            case Property::JustifyItems: {
                apply<Property::JustifyItems>(tree, node, defaults.justifyItems);
                break;
            }
            case Property::JustifySelf: {
                apply<Property::JustifySelf>(tree, node, defaults.justifySelf);
                break;
            }
            case Property::Overflow: {
                apply<Property::Overflow>(tree, node, defaults.overflow);
                break;
            }
            case Property::Translate: {
                apply<Property::Translate>(tree, node, simd_make_float2(0.0f, 0.0f));
                break;
            }
            case Property::Rotate: {
                apply<Property::Rotate>(tree, node, 0.0f);
                break;
            }
            case Property::Scale: {
                apply<Property::Scale>(tree, node, simd_make_float2(1.0f, 1.0f));
                break;
            }
            case Property::TransformOrigin: {
                apply<Property::TransformOrigin>(tree, node, defaults.transformOriginX, defaults.transformOriginY);
                break;
            }
            case Property::Opacity: {
                apply<Property::Opacity>(tree, node, defaults.opacity);
                break;
            }
            case Property::Transform: {
                apply<Property::Transform>(tree, node, defaults.transform);
                break;
            }
            case Property::PointerEvents: {
                apply<Property::PointerEvents>(tree, node, defaults.pointerEvents);
                break;
            }
            case Property::TextOverflow: {
                apply<Property::TextOverflow>(tree, node, defaults.textOverflow);
                break;
            }
            case Property::TextAlign: {
                apply<Property::TextAlign>(tree, node, defaults.textAlign);
                break;
            }
            case Property::FlexGrow: {
                apply<Property::FlexGrow>(tree, node, defaults.flexGrow);
                break;
            }
            case Property::FlexGap: {
                apply<Property::FlexGap>(tree, node, defaults.flexGap);
                break;
            }
            case Property::FlexShrink: {
                apply<Property::FlexShrink>(tree, node, defaults.flexShrink);
                break;
            }
            case Property::GridTemplateColumns: {
                apply<Property::GridTemplateColumns>(tree, node, defaults.gridTemplateColumns);
                break;
            }
            case Property::GridTemplateRows: {
                apply<Property::GridTemplateRows>(tree, node, defaults.gridTemplateRows);
                break;
            }
            case Property::GridColumnGap: {
                apply<Property::GridColumnGap>(tree, node, defaults.gridColumnGap);
                break;
            }
            case Property::GridRowGap: {
                apply<Property::GridRowGap>(tree, node, defaults.gridRowGap);
                break;
            }
            case Property::GridColumn: {
                apply<Property::GridColumn>(tree, node, defaults.gridPlacement.colStart, defaults.gridPlacement.colEnd);
                break;
            }
            case Property::GridRow: {
                apply<Property::GridRow>(tree, node, defaults.gridPlacement.rowStart, defaults.gridPlacement.rowEnd);
                break;
            }
            case Property::CornerRadius: {
                apply<Property::CornerRadius>(tree, node, defaults.cornerRadius);
                break;
            }
            case Property::CornerRadiusTopLeft: {
                apply<Property::CornerRadiusTopLeft>(tree, node, defaults.cornerRadiusTopLeft);
                break;
            }
            case Property::CornerRadiusTopRight: {
                apply<Property::CornerRadiusTopRight>(tree, node, defaults.cornerRadiusTopRight);
                break;
            }
            case Property::CornerRadiusBottomRight: {
                apply<Property::CornerRadiusBottomRight>(tree, node, defaults.cornerRadiusBottomRight);
                break;
            }
            case Property::CornerRadiusBottomLeft: {
                apply<Property::CornerRadiusBottomLeft>(tree, node, defaults.cornerRadiusBottomLeft);
                break;
            }
            case Property::BorderWidth: {
                apply<Property::BorderWidth>(tree, node, defaults.border.width);
                break;
            }
            case Property::BorderTopWidth: {
                apply<Property::BorderTopWidth>(tree, node, defaults.border.topWidth);
                break;
            }
            case Property::BorderRightWidth: {
                apply<Property::BorderRightWidth>(tree, node, defaults.border.rightWidth);
                break;
            }
            case Property::BorderBottomWidth: {
                apply<Property::BorderBottomWidth>(tree, node, defaults.border.bottomWidth);
                break;
            }
            case Property::BorderLeftWidth: {
                apply<Property::BorderLeftWidth>(tree, node, defaults.border.leftWidth);
                break;
            }
            case Property::BorderColor: {
                apply<Property::BorderColor>(tree, node, defaults.border.color);
                break;
            }
            case Property::BorderStyle: {
                apply<Property::BorderStyle>(tree, node, defaults.border.style);
                break;
            }
            case Property::ShadowOffsetX: {
                apply<Property::ShadowOffsetX>(tree, node, defaults.boxShadow.offsetX);
                break;
            }
            case Property::ShadowOffsetY: {
                apply<Property::ShadowOffsetY>(tree, node, defaults.boxShadow.offsetY);
                break;
            }
            case Property::ShadowBlur: {
                apply<Property::ShadowBlur>(tree, node, defaults.boxShadow.blur);
                break;
            }
            case Property::ShadowSpread: {
                apply<Property::ShadowSpread>(tree, node, defaults.boxShadow.spread);
                break;
            }
            case Property::ShadowColor: {
                apply<Property::ShadowColor>(tree, node, defaults.boxShadow.color);
                break;
            }
            case Property::ShadowInset: {
                apply<Property::ShadowInset>(tree, node, defaults.boxShadow.inset);
                break;
            }
            case Property::Padding: {
                apply<Property::Padding>(tree, node, defaults.padding);
                break;
            }
            case Property::PaddingTop: {
                apply<Property::PaddingTop>(tree, node, defaults.paddingTop);
                break;
            }
            case Property::PaddingRight: {
                apply<Property::PaddingRight>(tree, node, defaults.paddingRight);
                break;
            }
            case Property::PaddingBottom: {
                apply<Property::PaddingBottom>(tree, node, defaults.paddingBottom);
                break;
            }
            case Property::PaddingLeft: {
                apply<Property::PaddingLeft>(tree, node, defaults.paddingLeft);
                break;
            }
            case Property::Margin: {
                apply<Property::Margin>(tree, node, defaults.margin);
                break;
            }
            case Property::MarginTop: {
                apply<Property::MarginTop>(tree, node, defaults.marginTop);
                break;
            }
            case Property::MarginRight: {
                apply<Property::MarginRight>(tree, node, defaults.marginRight);
                break;
            }
            case Property::MarginBottom: {
                apply<Property::MarginBottom>(tree, node, defaults.marginBottom);
                break;
            }
            case Property::MarginLeft: {
                apply<Property::MarginLeft>(tree, node, defaults.marginLeft);
                break;
            }
            case Property::ZIndex: {
                apply<Property::ZIndex>(tree, node, std::optional<int64_t>{});
                break;
            }
            case Property::BackgroundColor: {
                apply<Property::BackgroundColor>(tree, node, defaults.backgroundColor);
                break;
            }
            case Property::Color: {
                apply<Property::Color>(tree, node, defaults.color);
                break;
            }
            case Property::Font: {
                apply<Property::Font>(tree, node, defaults.font);
                break;
            }
            case Property::FontSize: {
                apply<Property::FontSize>(tree, node, defaults.fontSize);
                break;
            }
            case Property::LineHeight: {
                apply<Property::LineHeight>(tree, node, defaults.lineHeight);
                break;
            }
            case Property::WhiteSpace: {
                apply<Property::WhiteSpace>(tree, node, defaults.whiteSpace);
                break;
            }
            case Property::WordBreak: {
                apply<Property::WordBreak>(tree, node, defaults.wordBreak);
                break;
            }
            case Property::Text: {
                apply<Property::Text>(tree, node, std::string{});
                break;
            }
            case Property::Source: {
                apply<Property::Source>(tree, node, std::string{});
                break;
            }
            case Property::AnimateWidth: {
                node.animations[animation::Animatable::Width].reset();
                break;
            }
            case Property::AnimateHeight: {
                node.animations[animation::Animatable::Height].reset();
                break;
            }
            case Property::AnimateTranslate: {
                node.animations[animation::Animatable::Translate].reset();
                break;
            }
            case Property::AnimateOpacity: {
                node.animations[animation::Animatable::Opacity].reset();
                break;
            }
            case Property::AnimateBackgroundColor: {
                node.animations[animation::Animatable::BackgroundColor].reset();
                break;
            }
            case Property::AnimateColor: {
                node.animations[animation::Animatable::Color].reset();
                break;
            }
            case Property::ComputedX:
            case Property::ComputedY:
            case Property::ComputedWidth:
            case Property::ComputedHeight:
            case Property::ScrollOffset:
                break;
        }
    }

    std::vector<Operand> readProperty(const NodeSnapshot& node, Property property) {
        const auto& shared = node.shared;

        switch (property) {
            case Property::Position: {
                return {static_cast<int64_t>(shared.position)};
            }
            case Property::Display: {
                return {static_cast<int64_t>(shared.display)};
            }
            case Property::Width: {
                return {shared.width};
            }
            case Property::MinWidth: {
                return {shared.minWidth};
            }
            case Property::MaxWidth: {
                if (shared.maxWidth) {
                    return {*shared.maxWidth};
                }
                break;
            }
            case Property::Height: {
                return {shared.height};
            }
            case Property::MinHeight: {
                return {shared.minHeight};
            }
            case Property::MaxHeight: {
                if (shared.maxHeight) {
                    return {*shared.maxHeight};
                }
                break;
            }
            case Property::AspectRatio: {
                if (shared.aspectRatio) {
                    return {static_cast<double>(*shared.aspectRatio), 1.0};
                }
                break;
            }
            case Property::Top: {
                if (shared.top) {
                    return {*shared.top};
                }
                break;
            }
            case Property::Right: {
                if (shared.right) {
                    return {*shared.right};
                }
                break;
            }
            case Property::Bottom: {
                if (shared.bottom) {
                    return {*shared.bottom};
                }
                break;
            }
            case Property::Left: {
                if (shared.left) {
                    return {*shared.left};
                }
                break;
            }
            case Property::FlexDirection: {
                return {static_cast<int64_t>(shared.flexDirection)};
            }
            case Property::JustifyContent: {
                return {static_cast<int64_t>(shared.justifyContent)};
            }
            case Property::AlignItems: {
                return {static_cast<int64_t>(shared.alignItems)};
            }
            case Property::FlexWrap: {
                return {static_cast<int64_t>(shared.flexWrap)};
            }
            case Property::AlignContent: {
                return {static_cast<int64_t>(shared.alignContent)};
            }
            case Property::AlignSelf: {
                return {static_cast<int64_t>(shared.alignSelf)};
            }
            case Property::JustifyItems: {
                return {static_cast<int64_t>(shared.justifyItems)};
            }
            case Property::JustifySelf: {
                return {static_cast<int64_t>(shared.justifySelf)};
            }
            case Property::Overflow: {
                return {static_cast<int64_t>(shared.overflow)};
            }
            case Property::Translate: {
                if (shared.translate) {
                    const simd_float2 translate = *shared.translate;
                    return {static_cast<double>(translate.x), static_cast<double>(translate.y)};
                }
                break;
            }
            case Property::Rotate: {
                if (shared.rotate) {
                    return {static_cast<double>(*shared.rotate)};
                }
                break;
            }
            case Property::Scale: {
                if (shared.scale) {
                    const simd_float2 scale = *shared.scale;
                    return {static_cast<double>(scale.x), static_cast<double>(scale.y)};
                }
                break;
            }
            case Property::TransformOrigin: {
                return {shared.transformOriginX, shared.transformOriginY};
            }
            case Property::Opacity: {
                return {static_cast<double>(shared.opacity)};
            }
            case Property::Transform: {
                if (shared.transform) {
                    const auto& columns = shared.transform->columns;
                    return {
                        static_cast<double>(columns[0].x), static_cast<double>(columns[0].y), static_cast<double>(columns[0].z),
                        static_cast<double>(columns[1].x), static_cast<double>(columns[1].y), static_cast<double>(columns[1].z),
                        static_cast<double>(columns[2].x), static_cast<double>(columns[2].y), static_cast<double>(columns[2].z)
                    };
                }
                break;
            }
            case Property::PointerEvents: {
                return {static_cast<int64_t>(shared.pointerEvents)};
            }
            case Property::TextOverflow: {
                return {static_cast<int64_t>(shared.textOverflow.mode), shared.textOverflow.ending};
            }
            case Property::TextAlign: {
                if (shared.textAlign) {
                    return {static_cast<int64_t>(*shared.textAlign)};
                }
                break;
            }
            case Property::FlexGrow: {
                return {shared.flexGrow};
            }
            case Property::FlexGap: {
                return {shared.flexGap};
            }
            case Property::FlexShrink: {
                return {shared.flexShrink};
            }
            case Property::GridTemplateColumns: {
                return std::vector<Operand>(shared.gridTemplateColumns.begin(), shared.gridTemplateColumns.end());
            }
            case Property::GridTemplateRows: {
                return std::vector<Operand>(shared.gridTemplateRows.begin(), shared.gridTemplateRows.end());
            }
            case Property::GridColumnGap: {
                return {shared.gridColumnGap};
            }
            case Property::GridRowGap: {
                return {shared.gridRowGap};
            }
            case Property::GridColumn: {
                return {
                    static_cast<int64_t>(shared.gridPlacement.colStart),
                    static_cast<int64_t>(shared.gridPlacement.colEnd)
                };
            }
            case Property::GridRow: {
                return {
                    static_cast<int64_t>(shared.gridPlacement.rowStart),
                    static_cast<int64_t>(shared.gridPlacement.rowEnd)
                };
            }
            case Property::CornerRadius: {
                return {shared.cornerRadius};
            }
            case Property::CornerRadiusTopLeft: {
                if (shared.cornerRadiusTopLeft) {
                    return {*shared.cornerRadiusTopLeft};
                }
                break;
            }
            case Property::CornerRadiusTopRight: {
                if (shared.cornerRadiusTopRight) {
                    return {*shared.cornerRadiusTopRight};
                }
                break;
            }
            case Property::CornerRadiusBottomRight: {
                if (shared.cornerRadiusBottomRight) {
                    return {*shared.cornerRadiusBottomRight};
                }
                break;
            }
            case Property::CornerRadiusBottomLeft: {
                if (shared.cornerRadiusBottomLeft) {
                    return {*shared.cornerRadiusBottomLeft};
                }
                break;
            }
            case Property::BorderWidth: {
                return {shared.border.width};
            }
            case Property::BorderTopWidth: {
                if (shared.border.topWidth) {
                    return {*shared.border.topWidth};
                }
                break;
            }
            case Property::BorderRightWidth: {
                if (shared.border.rightWidth) {
                    return {*shared.border.rightWidth};
                }
                break;
            }
            case Property::BorderBottomWidth: {
                if (shared.border.bottomWidth) {
                    return {*shared.border.bottomWidth};
                }
                break;
            }
            case Property::BorderLeftWidth: {
                if (shared.border.leftWidth) {
                    return {*shared.border.leftWidth};
                }
                break;
            }
            case Property::BorderColor: {
                const simd_float4 color = shared.border.color;
                return {
                    static_cast<double>(color.x),
                    static_cast<double>(color.y),
                    static_cast<double>(color.z),
                    static_cast<double>(color.w)
                };
            }
            case Property::BorderStyle: {
                return {static_cast<int64_t>(shared.border.style)};
            }
            case Property::ShadowOffsetX: {
                return {shared.boxShadow.offsetX};
            }
            case Property::ShadowOffsetY: {
                return {shared.boxShadow.offsetY};
            }
            case Property::ShadowBlur: {
                return {shared.boxShadow.blur};
            }
            case Property::ShadowSpread: {
                return {shared.boxShadow.spread};
            }
            case Property::ShadowColor: {
                const simd_float4 color = shared.boxShadow.color;
                return {
                    static_cast<double>(color.x),
                    static_cast<double>(color.y),
                    static_cast<double>(color.z),
                    static_cast<double>(color.w)
                };
            }
            case Property::ShadowInset: {
                return {static_cast<int64_t>(shared.boxShadow.inset)};
            }
            case Property::Padding: {
                return {shared.padding};
            }
            case Property::PaddingTop: {
                if (shared.paddingTop) {
                    return {*shared.paddingTop};
                }
                break;
            }
            case Property::PaddingRight: {
                if (shared.paddingRight) {
                    return {*shared.paddingRight};
                }
                break;
            }
            case Property::PaddingBottom: {
                if (shared.paddingBottom) {
                    return {*shared.paddingBottom};
                }
                break;
            }
            case Property::PaddingLeft: {
                if (shared.paddingLeft) {
                    return {*shared.paddingLeft};
                }
                break;
            }
            case Property::Margin: {
                return {shared.margin};
            }
            case Property::MarginTop: {
                if (shared.marginTop) {
                    return {*shared.marginTop};
                }
                break;
            }
            case Property::MarginRight: {
                if (shared.marginRight) {
                    return {*shared.marginRight};
                }
                break;
            }
            case Property::MarginBottom: {
                if (shared.marginBottom) {
                    return {*shared.marginBottom};
                }
                break;
            }
            case Property::MarginLeft: {
                if (shared.marginLeft) {
                    return {*shared.marginLeft};
                }
                break;
            }
            case Property::ZIndex: {
                if (node.zIndex) {
                    return {*node.zIndex};
                }
                break;
            }
            case Property::BackgroundColor: {
                const simd_float4 color = shared.backgroundColor;
                return {
                    static_cast<double>(color.x),
                    static_cast<double>(color.y),
                    static_cast<double>(color.z),
                    static_cast<double>(color.w)
                };
            }
            case Property::Color: {
                if (shared.color) {
                    const simd_float4 color = *shared.color;
                    return {
                        static_cast<double>(color.x),
                        static_cast<double>(color.y),
                        static_cast<double>(color.z),
                        static_cast<double>(color.w)
                    };
                }
                break;
            }
            case Property::Font: {
                if (shared.font) {
                    return {*shared.font};
                }
                break;
            }
            case Property::FontSize: {
                if (shared.fontSize) {
                    return {*shared.fontSize};
                }
                break;
            }
            case Property::LineHeight: {
                if (shared.lineHeight) {
                    return {static_cast<double>(*shared.lineHeight)};
                }
                break;
            }
            case Property::WhiteSpace: {
                if (shared.whiteSpace) {
                    return {static_cast<int64_t>(*shared.whiteSpace)};
                }
                break;
            }
            case Property::WordBreak: {
                if (shared.wordBreak) {
                    return {static_cast<int64_t>(*shared.wordBreak)};
                }
                break;
            }
            case Property::Text: {
                if (shared.text) {
                    return {*shared.text};
                }
                break;
            }
            case Property::Source: {
                if (shared.source) {
                    return {*shared.source};
                }
                break;
            }
            case Property::AnimateWidth: {
                if (const auto& state = node.animations[animation::Animatable::Width]) {
                    return {
                        shared.width,
                        state->end - state->start,
                        static_cast<int64_t>(state->easing),
                        std::get<Size>(state->initial)
                    };
                }
                break;
            }
            case Property::AnimateHeight: {
                if (const auto& state = node.animations[animation::Animatable::Height]) {
                    return {
                        shared.height,
                        state->end - state->start,
                        static_cast<int64_t>(state->easing),
                        std::get<Size>(state->initial)
                    };
                }
                break;
            }
            case Property::AnimateTranslate: {
                const auto& state = node.animations[animation::Animatable::Translate];
                if (state && shared.translate) {
                    const simd_float2 target = *shared.translate;
                    const simd_float2 initial = std::get<simd_float2>(state->initial);
                    return {
                        static_cast<double>(target.x),
                        static_cast<double>(target.y),
                        state->end - state->start,
                        static_cast<int64_t>(state->easing),
                        static_cast<double>(initial.x),
                        static_cast<double>(initial.y)
                    };
                }
                break;
            }
            case Property::AnimateOpacity: {
                if (const auto& state = node.animations[animation::Animatable::Opacity]) {
                    return {
                        static_cast<double>(shared.opacity),
                        state->end - state->start,
                        static_cast<int64_t>(state->easing),
                        static_cast<double>(std::get<float>(state->initial))
                    };
                }
                break;
            }
            case Property::AnimateBackgroundColor: {
                if (const auto& state = node.animations[animation::Animatable::BackgroundColor]) {
                    const simd_float4 target = shared.backgroundColor;
                    const simd_float4 initial = std::get<simd_float4>(state->initial);
                    return {
                        static_cast<double>(target.x),
                        static_cast<double>(target.y),
                        static_cast<double>(target.z),
                        static_cast<double>(target.w),
                        state->end - state->start,
                        static_cast<int64_t>(state->easing),
                        static_cast<double>(initial.x),
                        static_cast<double>(initial.y),
                        static_cast<double>(initial.z),
                        static_cast<double>(initial.w)
                    };
                }
                break;
            }
            case Property::AnimateColor: {
                const auto& state = node.animations[animation::Animatable::Color];
                if (state && shared.color) {
                    const simd_float4 target = *shared.color;
                    const simd_float4 initial = std::get<simd_float4>(state->initial);
                    return {
                        static_cast<double>(target.x),
                        static_cast<double>(target.y),
                        static_cast<double>(target.z),
                        static_cast<double>(target.w),
                        state->end - state->start,
                        static_cast<int64_t>(state->easing),
                        static_cast<double>(initial.x),
                        static_cast<double>(initial.y),
                        static_cast<double>(initial.z),
                        static_cast<double>(initial.w)
                    };
                }
                break;
            }
            case Property::ComputedX: {
                return {static_cast<double>(node.box.x)};
            }
            case Property::ComputedY: {
                return {static_cast<double>(node.box.y)};
            }
            case Property::ComputedWidth: {
                return {static_cast<double>(node.box.width)};
            }
            case Property::ComputedHeight: {
                return {static_cast<double>(node.box.height)};
            }
            case Property::ScrollOffset: {
                return {static_cast<double>(node.scrollOffset.x), static_cast<double>(node.scrollOffset.y)};
            }
        }

        return {};
    }
}
