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
}
