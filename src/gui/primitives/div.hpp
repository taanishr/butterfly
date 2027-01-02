//
//  div.hpp
//  gui
//
//  Created by Taanish Reja on 12/19/25.
//

#pragma once

#include "gui/rendering/fragment_types.hpp"
#include <format>
#include <mutex>
#include <print>
#include "gui/tree/element.hpp"
#include "gui/input/events.hpp"
#include "gui/layout/layout.hpp"
#include "gui/rendering/frame_buffered_buffer.hpp"
#include "gui/rendering/renderer_constants.hpp"
#include "gui/layout/sizing.hpp"
#include <any>
#include <simd/vector_types.h>
#include "common/overloaded.hpp"
#include "gui/rendering/sdf_helpers.hpp"

namespace elements {
    using layout::AtomizeConstraints;
    using layout::Atomized;
    using layout::Constraints;
    using layout::ElementLayout;
    using layout::Finalized;
    using layout::FlowCursor;
    using layout::InlineFormattingInput;
    using layout::LayoutEngine;
    using layout::LayoutInput;
    using layout::LayoutStateType;
    using layout::PostLayoutConstraints;
    using layout::toLayoutInput;
    using gui::HitTestContext;
    using gui::UIContext;
    using style::BorderUniform;
    using style::ClipUniform;
    using style::CornerRadii;
    using style::ShadowUniform;
    using style::SharedDescriptor;
    using style::Size;
    using style::Unit;

    struct DivPoint {
        simd_float2 point;
        unsigned int id;
    };
};


template <>
struct std::formatter<elements::DivPoint> : std::formatter<float>
{
    auto format(const elements::DivPoint& v, format_context& ctx) const
    {
        return std::format_to(ctx.out(), "({}, {})", v.point.x, v.point.y);
    }
};

namespace elements {
    struct DivDescriptor {
        DivDescriptor();

        std::any request(std::any const& payloadAny) {
            if (!payloadAny.has_value()) return std::any{};
            if (auto payloadPtr = std::any_cast<DescriptorPayload>(&payloadAny)) {
                return std::visit(Overloaded{
                    [this](GetFull const&) -> std::any { return std::any(*this); },
                    [](GetField const&) -> std::any {
                        return std::any{};
                    }
                }, *payloadPtr);
            }
            return std::any{};
        }
    };

    struct DivUniforms {
        simd_float4 color;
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
        simd_float4 borderWidths;
        uint32_t numClips;
        simd_float3x3 transform;
    };

    enum class DivPipeline : uint8_t {
        OpaqueFlat = 0,
        Simple = 1,
        SimpleClipped = 2,
        Full = 3,
        Count = 4
    };

    struct DivStorage {
        DivStorage(UIContext& ctx):
            atomsBuffer{ctx.allocator, 4*sizeof(DivPoint), MaxOutstandingFrameCount},
            placementsBuffer{ctx.allocator, sizeof(simd_float2), MaxOutstandingFrameCount},
            uniformsBuffer{ctx.allocator, sizeof(DivUniforms), MaxOutstandingFrameCount},
            fragmentsBuffer{ctx.allocator, sizeof(DivGeometry), MaxOutstandingFrameCount},
            clipsBuffer{ctx.allocator, sizeof(ClipUniform) * 4, MaxOutstandingFrameCount}
        {}

        FrameBufferedBuffer<DivPoint> atomsBuffer;
        FrameBufferedBuffer<simd_float2> placementsBuffer;
        FrameBufferedBuffer<DivUniforms> uniformsBuffer;
        FrameBufferedBuffer<DivGeometry> fragmentsBuffer;
        FrameBufferedBuffer<ClipUniform> clipsBuffer;
        DivPipeline pipeline{DivPipeline::Full};
        bool culled{false};
    };

    template <typename S = DivStorage>
    struct Div {
        static constexpr std::string_view elementName = "Div";

        Div(UIContext& ctx):
        desc{},
        fragment{ctx}
        {}
        
        DivDescriptor& getDescriptor()
        {
            return desc;
        }
        
        Fragment<S>& getFragment()
        {
            return fragment;
        }

        std::any request(RequestTarget target, std::any payload) {
            switch (target) {
                case RequestTarget::Descriptor: 
                {
                    return desc.request(payload);
                }
                default: {
                    return std::any{};
                }
            }
        }

        DivDescriptor desc;
        Fragment<S> fragment;

        using StorageType = S;
        using UniformsType = DivUniforms;
        using DescriptorType = DivDescriptor;
    };

    template <typename S = DivStorage, typename U = DivUniforms>
    struct DivProcessor {
        DivProcessor(UIContext& ctx):
        ctx{ctx}
        {}
        
        // pipeline specific
        void buildPipeline(MTL::RenderPipelineState*& pipeline, DivPipeline variant) {
            MTL::RenderPipelineDescriptor* renderPipelineDescriptor = MTL::RenderPipelineDescriptor::alloc()->init();
            
            // set up vertex descriptor
            MTL::VertexDescriptor* vertexDescriptor = MTL::VertexDescriptor::alloc()->init();
            vertexDescriptor->attributes()->object(0)->setFormat(MTL::VertexFormat::VertexFormatFloat2);
            vertexDescriptor->attributes()->object(0)->setOffset(0);
            vertexDescriptor->attributes()->object(0)->setBufferIndex(0);
            
            vertexDescriptor->attributes()->object(1)->setFormat(MTL::VertexFormat::VertexFormatUInt);
            vertexDescriptor->attributes()->object(1)->setOffset(sizeof(simd_float2));
            vertexDescriptor->attributes()->object(1)->setBufferIndex(0);
            
            vertexDescriptor->layouts()->object(0)->setStride(sizeof(DivPoint));
            
            renderPipelineDescriptor->setVertexDescriptor(vertexDescriptor);
            
            
            // set up vertex function
            MTL::Function* vertexFunction = ctx.shaderLibrary->newFunction(NS::String::string("vertex_div", NS::UTF8StringEncoding));
            renderPipelineDescriptor->setVertexFunction(vertexFunction);
            
            // color attachments
            const bool opaqueFlat = variant == DivPipeline::OpaqueFlat;
            const bool hasClips = variant == DivPipeline::SimpleClipped || variant == DivPipeline::Full;
            const bool fullEffects = variant == DivPipeline::Full;

            auto* colorAttachment = renderPipelineDescriptor->colorAttachments()->object(0);
            colorAttachment->setPixelFormat(ctx.view->colorPixelFormat());
            if (opaqueFlat) {
                colorAttachment->setBlendingEnabled(false);
            } else {
                colorAttachment->setBlendingEnabled(true);
                colorAttachment->setAlphaBlendOperation(MTL::BlendOperationAdd);
                colorAttachment->setSourceRGBBlendFactor(MTL::BlendFactorOne);
                colorAttachment->setDestinationRGBBlendFactor(MTL::BlendFactorOneMinusSourceAlpha);
                colorAttachment->setSourceAlphaBlendFactor(MTL::BlendFactorOne);
                colorAttachment->setDestinationAlphaBlendFactor(MTL::BlendFactorOneMinusSourceAlpha);
            }
            
            
            renderPipelineDescriptor->setDepthAttachmentPixelFormat(ctx.view->depthStencilPixelFormat());
            
            
            // set up fragment function
            MTL::FunctionConstantValues* constants = MTL::FunctionConstantValues::alloc()->init();
            // constants encode which shader pipeline to use; skips lots of expensive shader steps for simpler permutations
            constants->setConstantValue(&opaqueFlat, MTL::DataTypeBool, NS::UInteger(0));
            constants->setConstantValue(&hasClips, MTL::DataTypeBool, NS::UInteger(1));
            constants->setConstantValue(&fullEffects, MTL::DataTypeBool, NS::UInteger(2));

            NS::Error* error = nullptr;
            MTL::Function* fragmentFunction = ctx.shaderLibrary->newFunction(
                NS::String::string("fragment_div", NS::UTF8StringEncoding),
                constants,
                &error
            );
            constants->release();

            if (error != nullptr)
                std::println("error in fragment function creation: {}", error->localizedDescription()->utf8String());

            renderPipelineDescriptor->setFragmentFunction(fragmentFunction);
            
            
            error = nullptr;
            pipeline = ctx.device->newRenderPipelineState(renderPipelineDescriptor, &error);
            
            if (error != nullptr)
                std::println("error in pipeline creation: {}", error->localizedDescription()->utf8String());
            
            
            renderPipelineDescriptor->release();
            vertexDescriptor->release();
            vertexFunction->release();
            if (fragmentFunction) {
                fragmentFunction->release();
            }
        }
        
        
        MTL::RenderPipelineState* getPipeline(DivPipeline variant) {
            static std::once_flag initFlag;
            static std::array<MTL::RenderPipelineState*, static_cast<size_t>(DivPipeline::Count)> pipelines {};
        
            std::call_once(initFlag, [&](){
                for (size_t i = 0; i < pipelines.size(); ++i) {
                    buildPipeline(pipelines[i], static_cast<DivPipeline>(i));
                }
            });
        
            return pipelines[static_cast<size_t>(variant)];
        }
        
        // resolve percents as explicit width/height, also resolve explicit width/height (like divs default 100% width?)
        
        // won't be problematic since we know constraints before hand... so percents can be resolved easily
        // and also, we know 100% width so divs can be easily resolved. this makes sense
        
        // after we resolved the measurements, we can actually atomize... question is, do I need a new struct in between?
        Atomized atomize(Fragment<S>& fragment, AtomizeConstraints& constraints, SharedDescriptor& shared, DivDescriptor& desc) {
            std::vector<Atom> atoms {};
            
            // prepare buffer
            size_t bufferLen = 4*sizeof(DivPoint);

            std::array<DivPoint, 4> atomPoints {{
                {{0,0}, 0},
                {{0,0}, 0},
                {{0,0}, 0},
                {{0,0}, 0},
            }};

            // std::memcpy(atomsBuffer->contents(), atomPoints.data(), bufferLen);
            fragment.fragmentStorage.atomsBuffer.write(ctx.frameIndex, atomPoints.data(), bufferLen);

            // finish allocating atom
            Atom atom;
            atom.atomBufferHandle = fragment.fragmentStorage.atomsBuffer.getBufferHandle();
            atom.offset = 0;
            atom.length = bufferLen;
            atoms.push_back(atom);
            
            return Atomized{
                .id = fragment.id,
                .atoms = std::move(atoms)
            };
        }

        ElementLayout layout(Fragment<S>& fragment, Constraints& constraints, const FlowCursor* flow, const InlineFormattingInput* inlineFormatting, style::Display computedDisplay, const ResolvedMargins& resolvedMargins, SharedDescriptor& shared, DivDescriptor& desc, Atomized& atomized, const SizeResult& sizeResult) {
            auto li = toLayoutInput(shared, computedDisplay);
            auto lr = ctx.layoutEngine.resolve(constraints, flow, inlineFormatting, li, resolvedMargins, atomized, sizeResult);
            return lr;
        }
        
        // OHHH!  Do I need to alter my later passes to have a computed size? Computed width? Ok, makes sense.

        template <LayoutStateType L>
        Atomized postLayout(Fragment<S>& fragment, PostLayoutConstraints&, SharedDescriptor& shared, DivDescriptor& desc, Atomized& atomized, L& layout) {
            std::vector<Atom> atoms {};
            std::vector<simd_float2> atomOffsets {};

            for (const auto& boxFragment : layout.boxFragments) {
                atomOffsets.push_back(simd_float2{boxFragment.computedBox.x, boxFragment.computedBox.y});

                // get measurements
                float width = boxFragment.computedBox.width;
                float height = boxFragment.computedBox.height;

                // finish allocating atom
                Atom atom;
                atom.atomBufferHandle = fragment.fragmentStorage.atomsBuffer.getBufferHandle();
                atom.offset = 0;
                atom.length = 4*sizeof(DivPoint);
                atom.width = width;
                atom.height = height;

                atoms.push_back(atom);
            }

            layout.atomOffsets = std::move(atomOffsets);

            fragment.fragmentStorage.placementsBuffer.write(
                ctx.frameIndex,
                layout.atomOffsets.data(),
                layout.atomOffsets.size() * sizeof(simd_float2)
            );

            return Atomized{
                .id = fragment.id,
                .atoms = std::move(atoms)
            };
        }

        template <LayoutStateType L>
        Finalized<U> finalize(Fragment<S>& fragment, PostLayoutConstraints& constraints, SharedDescriptor& shared, DivDescriptor& desc, Atomized& atomized, L& layout, const SizeResult& sizeResult)
        {
            const auto& border = sizeResult.border;
            simd_float4 borderWidths {std::get<float>(border.top), std::get<float>(border.right), std::get<float>(border.bottom), std::get<float>(border.left)};

            const auto& box = layout::boundingBox(layout.boxFragments).computedBox;

            // radius calculation
            CornerRadii cornerRadius = style::resolveCornerRadii(
                shared,
                box.width,
                box.height
            );

            // shadow calculation
            float width = box.width;
            float height = box.height;
            const auto& boxShadow = shared.boxShadow;
            float shadowBlur = std::max(boxShadow.blur.resolveOr(Size::px(width), 0.0f), 0.0f);

            ShadowUniform shadow {
                .offset = {
                    boxShadow.offsetX.resolveOr(Size::px(width), 0.0f),
                    boxShadow.offsetY.resolveOr(Size::px(height), 0.0f)
                },
                .spread = boxShadow.spread.resolveOr(Size::px(width), 0.0f),
                .sigma = shadowBlur / 2.0f,
                .color = boxShadow.color,
                .inset = boxShadow.inset ? 1u : 0u
            };

            float shadowExtent = 0.0f;

            if (!boxShadow.inset) {
                shadowExtent = std::max(shadow.spread, 0.0f) + 1.5f * shadowBlur;
            }

            // push style uniforms
            DivUniforms uniforms{
                .color = constraints.backgroundColor,
                .cornerRadius = cornerRadius,
                .border = { .widths = borderWidths, .color = shared.border.color, .style = shared.border.style },
                .shadow = shadow,
                .opacity = constraints.opacity
            };

            // geometry
            std::vector<DivGeometry> geometries {};
            geometries.reserve(layout.boxFragments.size());

            for (size_t i = 0; i < layout.boxFragments.size() && i < layout.atomOffsets.size(); ++i) {
                const auto& boxFragment = layout.boxFragments[i];
                const auto& fragmentBox = boxFragment.computedBox;
                auto offset = layout.atomOffsets[i];

                DivGeometry geometry {};

                simd_float2 halfExtent { fragmentBox.width / 2.0f, fragmentBox.height / 2.0f };
                simd_float2 rectCenter { offset.x + halfExtent.x, offset.y + halfExtent.y };

                geometry.halfExtent = halfExtent;
                geometry.rectCenter = rectCenter;

                CornerRadii fragmentRadius = cornerRadius;
                simd_float4 fragmentBorderWidths = borderWidths;

                if (boxFragment.brokenTop) {
                    fragmentRadius.topLeft = 0;
                    fragmentRadius.topRight = 0;
                    fragmentBorderWidths.x = 0;
                }

                if (boxFragment.brokenRight) {
                    fragmentRadius.topRight = 0;
                    fragmentRadius.bottomRight = 0;
                    fragmentBorderWidths.y = 0;
                }

                if (boxFragment.brokenBottom) {
                    fragmentRadius.bottomRight = 0;
                    fragmentRadius.bottomLeft = 0;
                    fragmentBorderWidths.z = 0;
                }

                if (boxFragment.brokenLeft) {
                    fragmentRadius.topLeft = 0;
                    fragmentRadius.bottomLeft = 0;
                    fragmentBorderWidths.w = 0;
                }

                geometry.cornerRadius = fragmentRadius;
                geometry.borderWidths = fragmentBorderWidths;

                // draw quad; expanded past the box to hold the outer shadow
                geometry.quadMin = {
                    std::min(0.0f, shadow.offset.x - shadowExtent),
                    std::min(0.0f, shadow.offset.y - shadowExtent)
                };
                geometry.quadMax = {
                    std::max(fragmentBox.width, fragmentBox.width + shadow.offset.x + shadowExtent),
                    std::max(fragmentBox.height, fragmentBox.height + shadow.offset.y + shadowExtent)
                };

                geometry.numClips = 0;
                geometry.transform = constraints.transform;

                geometries.push_back(geometry);
            }

            // this checks, using the gpu's shader map, if something will be culled
            //
            std::vector<ClipUniform> activeClips;
            bool culled = false;

            if (!layout.clipUniforms.empty() && !geometries.empty()) {
                activeClips.reserve(layout.clipUniforms.size());

                for (const auto& clip : layout.clipUniforms) {
                    if (clip.halfExtent.x <= 0.0f || clip.halfExtent.y <= 0.0f) {
                        culled = true;
                        break;
                    }

                    bool allFragmentsOutside = true;
                    bool allCornersInside = true;

                    for (size_t i = 0; i < geometries.size(); ++i) {
                        const auto& g = geometries[i];
                        const auto offset = layout.atomOffsets[i];
                        const std::array<simd_float2, 4> worldCorners {{
                            { offset.x + g.quadMin.x, offset.y + g.quadMin.y },
                            { offset.x + g.quadMax.x, offset.y + g.quadMin.y },
                            { offset.x + g.quadMin.x, offset.y + g.quadMax.y },
                            { offset.x + g.quadMax.x, offset.y + g.quadMax.y },
                        }};

                        float minX = std::numeric_limits<float>::infinity();
                        float maxX = -std::numeric_limits<float>::infinity();
                        float minY = std::numeric_limits<float>::infinity();
                        float maxY = -std::numeric_limits<float>::infinity();

                        for (const auto& wc : worldCorners) {
                            simd_float3 screenPos = simd_mul(g.transform, simd_float3{wc.x, wc.y, 1.0f});
                            simd_float3 localClip = simd_mul(clip.inverseTransform, simd_float3{screenPos.x, screenPos.y, 1.0f});
                            simd_float2 q { localClip.x - clip.rectCenter.x, localClip.y - clip.rectCenter.y };

                            minX = std::min(minX, q.x);
                            maxX = std::max(maxX, q.x);
                            minY = std::min(minY, q.y);
                            maxY = std::max(maxY, q.y);

                            if (allCornersInside && rounded_rect_sdf(q, clip.halfExtent, clip.cornerRadius) > -1e-3f) {
                                allCornersInside = false;
                            }
                        }

                        constexpr float outsideMargin = 1.0f;
                        const bool fragmentOutside =
                            maxX < -clip.halfExtent.x - outsideMargin ||
                            minX > clip.halfExtent.x + outsideMargin ||
                            maxY < -clip.halfExtent.y - outsideMargin ||
                            minY > clip.halfExtent.y + outsideMargin;

                        if (!fragmentOutside) {
                            allFragmentsOutside = false;
                        }
                    }

                    if (allFragmentsOutside) {
                        culled = true;
                        break;
                    }

                    if (!allCornersInside) {
                        activeClips.push_back(clip);
                    }
                }
            }

            fragment.fragmentStorage.culled = culled;

            // if not culled, setup shader pipeline
            if (!culled) {
                const uint32_t numClips = static_cast<uint32_t>(activeClips.size());
                for (auto& g : geometries) {
                    g.numClips = numClips;
                }

                const bool hasBorder = uniforms.border.color.w > 0.0f && simd_reduce_max(uniforms.border.widths) > 0.0f;
                const bool hasShadow = uniforms.shadow.color.w > 0.0f;
                const bool hasRadius =
                    cornerRadius.topLeft.x > 0.0f || cornerRadius.topLeft.y > 0.0f ||
                    cornerRadius.topRight.x > 0.0f || cornerRadius.topRight.y > 0.0f ||
                    cornerRadius.bottomRight.x > 0.0f || cornerRadius.bottomRight.y > 0.0f ||
                    cornerRadius.bottomLeft.x > 0.0f || cornerRadius.bottomLeft.y > 0.0f;
                const bool isAxisAligned =
                    std::abs(constraints.transform.columns[0].y) <= 1e-5f &&
                    std::abs(constraints.transform.columns[1].x) <= 1e-5f;
                const bool isOpaque = uniforms.color.w >= 1.0f && uniforms.opacity >= 1.0f;

                if (hasShadow || (hasBorder && uniforms.border.style != style::BorderStyle::Solid)) {
                    fragment.fragmentStorage.pipeline = DivPipeline::Full;
                } else if (numClips > 0) {
                    fragment.fragmentStorage.pipeline = DivPipeline::SimpleClipped;
                } else if (!hasBorder && !hasRadius && isOpaque && isAxisAligned) {
                    fragment.fragmentStorage.pipeline = DivPipeline::OpaqueFlat;
                } else {
                    fragment.fragmentStorage.pipeline = DivPipeline::Simple;
                }

                std::array<DivPoint, 4> atomPoints {{
                    {{0, 0}, 0},
                    {{1, 0}, 0},
                    {{0, 1}, 0},
                    {{1, 1}, 0},
                }};

                fragment.fragmentStorage.atomsBuffer.write(ctx.frameIndex, atomPoints.data(), 4*sizeof(DivPoint));

                fragment.fragmentStorage.uniformsBuffer.write(ctx.frameIndex, &uniforms, sizeof(DivUniforms));
                fragment.fragmentStorage.fragmentsBuffer.write(ctx.frameIndex, geometries.data(), sizeof(DivGeometry) * geometries.size());
                if (!activeClips.empty()) {
                    fragment.fragmentStorage.clipsBuffer.write(
                        ctx.frameIndex,
                        activeClips.data(),
                        sizeof(ClipUniform) * activeClips.size()
                    );
                }
            }
            
            return Finalized<U> {
                .id = fragment.id,
                .atomized = atomized,
                .uniforms = uniforms
            };
        }
        
        void encode(MTL::RenderCommandEncoder* encoder, Fragment<S>& fragment, Finalized<U>& finalized) {
            // TODO: to support things like gradients, we have two options
            // blow up the cost of the normal shader
            // separate shaders
            // the obvious ideal is: separate shaders
            // so we'd switch on what finalized's DivStyleUniforms type looks like
            // then run diff pipelines for each
            // if culled, skip
            if (finalized.atomized.atoms.empty() || fragment.fragmentStorage.culled) {
                return;
            }

            /* skip invisible divs */
            const auto& uniforms = finalized.uniforms;
            bool hasBackground = uniforms.color.w > 0.0f;
            bool hasBorder = uniforms.border.color.w > 0.0f && simd_reduce_max(uniforms.border.widths) > 0.0f;
            bool hasShadow = uniforms.shadow.color.w > 0.0f;
            if (uniforms.opacity <= 0.0f || !(hasBackground || hasBorder || hasShadow)) {
                return;
            }

            const DivPipeline variant = fragment.fragmentStorage.pipeline;
            auto pipeline = getPipeline(variant);
            encoder->setRenderPipelineState(pipeline);
            
            // vertex buffers
            auto atomBuf = fragment.fragmentStorage.atomsBuffer.getBinding();
            auto atomPlacementBuf = fragment.fragmentStorage.placementsBuffer.getBinding();
            auto frameInfoBuf = ctx.frameInfoBuffer.binding();
            
            // fragment buffers
            auto uniformsBuf = fragment.fragmentStorage.uniformsBuffer.getBinding();
            auto fragmentsBuf = fragment.fragmentStorage.fragmentsBuffer.getBinding();

            encoder->setVertexBuffer(atomBuf.buffer, atomBuf.offset, 0);
            encoder->setVertexBuffer(atomPlacementBuf.buffer, atomPlacementBuf.offset, 1);
            encoder->setVertexBuffer(frameInfoBuf.buffer, frameInfoBuf.offset, 2);
            encoder->setVertexBuffer(fragmentsBuf.buffer, fragmentsBuf.offset, 3);

            encoder->setFragmentBuffer(uniformsBuf.buffer, uniformsBuf.offset, 0);
            if (variant == DivPipeline::SimpleClipped || variant == DivPipeline::Full) {
                auto clipsBuf = fragment.fragmentStorage.clipsBuffer.getBinding();
                encoder->setFragmentBuffer(clipsBuf.buffer, clipsBuf.offset, 1);
            }
            if (variant != DivPipeline::OpaqueFlat) {
                encoder->setFragmentBuffer(fragmentsBuf.buffer, fragmentsBuf.offset, 2);
            }

            encoder->drawPrimitives(MTL::PrimitiveTypeTriangleStrip, NS::UInteger(0), NS::UInteger(4), NS::UInteger(finalized.atomized.atoms.size()));
        }

        std::function<bool(HitTestContext<U>& context, simd_float2 testPoint)> setupHitTestFunction() {
            auto hitTestFunction = [](HitTestContext<U>& context, simd_float2 testPoint){
                const auto& boxFragments = std::visit(
                    [](const auto& state) -> const std::vector<layout::BoxFragment>& { return state.boxFragments; },
                    context.layout
                );

                for (const auto& boxFragment : boxFragments) {
                    const auto& box = boxFragment.computedBox;
                    simd_float2 halfExtent {box.width / 2.0f, box.height / 2.0f};
                    simd_float2 centerPoint {box.x + halfExtent.x, box.y + halfExtent.y};
                    simd_float2 localTestPoint = testPoint - centerPoint;
                    CornerRadii cr = context.finalized.uniforms.cornerRadius;

                    if (boxFragment.brokenTop) {
                        cr.topLeft = 0;
                        cr.topRight = 0;
                    }

                    if (boxFragment.brokenRight) {
                        cr.topRight = 0;
                        cr.bottomRight = 0;
                    }

                    if (boxFragment.brokenBottom) {
                        cr.bottomRight = 0;
                        cr.bottomLeft = 0;
                    }

                    if (boxFragment.brokenLeft) {
                        cr.topLeft = 0;
                        cr.bottomLeft = 0;
                    }

                    if (rounded_rect_sdf(localTestPoint, halfExtent, cr) < 0.0) {
                        return true;
                    }
                }

                return false;
            };

            return hitTestFunction;
        }
        
        // Shared resources (optional)
        using UniformsType = U;


        // Shared context
        UIContext& ctx;
    };



}
