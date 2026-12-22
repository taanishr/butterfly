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
    using layout::Atomized;
    using layout::Constraints;
    using layout::Finalized;
    using layout::LayoutEngine;
    using layout::LayoutInput;
    using layout::LayoutState;
    using layout::LayoutStateType;
    using layout::Placed;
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
        void buildPipeline(MTL::RenderPipelineState*& pipeline) {
            MTL::Library* defaultLibrary = ctx.device->newDefaultLibrary();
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
            MTL::Function* vertexFunction = defaultLibrary->newFunction(NS::String::string("vertex_div", NS::UTF8StringEncoding));
            renderPipelineDescriptor->setVertexFunction(vertexFunction);
            
            // color attachments
            renderPipelineDescriptor->colorAttachments()->object(0)->setPixelFormat(ctx.view->colorPixelFormat());
            renderPipelineDescriptor->colorAttachments()->object(0)->setBlendingEnabled(true);
            renderPipelineDescriptor->colorAttachments()->object(0)->setAlphaBlendOperation(MTL::BlendOperationAdd);
            renderPipelineDescriptor->colorAttachments()->object(0)->setSourceRGBBlendFactor(MTL::BlendFactorSourceAlpha);
            renderPipelineDescriptor->colorAttachments()->object(0)->setDestinationRGBBlendFactor(MTL::BlendFactorOneMinusSourceAlpha);
            renderPipelineDescriptor->colorAttachments()->object(0)->setSourceAlphaBlendFactor(MTL::BlendFactorSourceAlpha);
            renderPipelineDescriptor->colorAttachments()->object(0)->setDestinationAlphaBlendFactor(MTL::BlendFactorOneMinusSourceAlpha);
            
            
            renderPipelineDescriptor->setDepthAttachmentPixelFormat(ctx.view->depthStencilPixelFormat());
            
            
            // set up fragment function
            MTL::Function* fragmentFunction = defaultLibrary->newFunction(NS::String::string("fragment_div", NS::UTF8StringEncoding));
            renderPipelineDescriptor->setFragmentFunction(fragmentFunction);
            
            
            NS::Error* error = nullptr;
            pipeline = ctx.device->newRenderPipelineState(renderPipelineDescriptor, &error);
            
            if (error != nullptr)
                std::println("error in pipeline creation: {}", error->localizedDescription()->utf8String());
            
            
            defaultLibrary->release();
            renderPipelineDescriptor->release();
            vertexDescriptor->release();
            vertexFunction->release();
        }
        
        
        MTL::RenderPipelineState* getPipeline() {
            static std::once_flag initFlag;
            static MTL::RenderPipelineState* pipeline = nullptr;
        
            std::call_once(initFlag, [&](){
                buildPipeline(pipeline);
            });
        
            return pipeline;
        }
        
        // resolve percents as explicit width/height, also resolve explicit width/height (like divs default 100% width?)
        
        // won't be problematic since we know constraints before hand... so percents can be resolved easily
        // and also, we know 100% width so divs can be easily resolved. this makes sense
        
        // after we resolved the measurements, we can actually atomize... question is, do I need a new struct in between?
        Atomized atomize(Fragment<S>& fragment, Constraints& constraints, SharedDescriptor& shared, DivDescriptor& desc) {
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
            atom.atomBufferHandle = fragment.fragmentStorage.atomsBuffer.getBufferHandle(0);
            atom.offset = 0;
            atom.length = bufferLen;
            atoms.push_back(atom);
            
            return Atomized{
                .id = fragment.id,
                .atoms = std::move(atoms)
            };
        }

        LayoutState layout(Fragment<S>& fragment, Constraints& constraints, SharedDescriptor& shared, DivDescriptor& desc, Atomized& atomized, const SizeResult& sizeResult) {
            auto li = toLayoutInput(shared, constraints.computedDisplay);
            auto lr = ctx.layoutEngine.resolve(constraints, li, atomized, sizeResult);
            return lr;
        }
        
        // OHHH!  Do I need to alter my later passes to have a computed size? Computed width? Ok, makes sense.

        template <LayoutStateType L>
        Atomized postLayout(Fragment<S>& fragment, Constraints&, SharedDescriptor& shared, DivDescriptor& desc, Atomized& atomized, L& layout) {
            std::vector<Atom> atoms {};
            std::vector<simd_float2> atomOffsets {};

            for (const auto& boxFragment : layout.boxFragments) {
                atomOffsets.push_back(simd_float2{boxFragment.computedBox.x, boxFragment.computedBox.y});

                // get measurements
                float width = boxFragment.computedBox.width;
                float height = boxFragment.computedBox.height;

                // finish allocating atom
                Atom atom;
                atom.atomBufferHandle = fragment.fragmentStorage.atomsBuffer.getBufferHandle(0);
                atom.offset = 0;
                atom.length = 4*sizeof(DivPoint);
                atom.width = width;
                atom.height = height;

                atoms.push_back(atom);
            }

            layout.atomOffsets = std::move(atomOffsets);

            return Atomized{
                .id = fragment.id,
                .atoms = std::move(atoms)
            };
        }

        template <LayoutStateType L>
        Placed place(Fragment<S>& fragment, Constraints& constraints, SharedDescriptor& shared, DivDescriptor& desc, Atomized& atomized, L& lr)
        {
            std::vector<AtomPlacement> placements;
            const auto& offsets = lr.atomOffsets;
            placements.reserve(offsets.size());

            
            // copy placements into buffer
            size_t bufferLen = offsets.size()*sizeof(simd_float2);
            fragment.fragmentStorage.placementsBuffer.write(ctx.frameIndex, offsets.data(), bufferLen);
            
            // make the actual placement
            for (int i = 0; i < offsets.size(); ++i) {
                placements.push_back({
                    .placementBufferHandle = fragment.fragmentStorage.placementsBuffer.getBufferHandle(0),
                    .x = offsets[i].x,
                    .y = offsets[i].y
                });
            }
            
            return Placed{
                .id = fragment.id,
                .placements = std::move(placements)
            };
        }

        template <LayoutStateType L>
        Finalized<U> finalize(Fragment<S>& fragment, Constraints& constraints, SharedDescriptor& shared, DivDescriptor& desc, Atomized& atomized, L& layout, const SizeResult& sizeResult, Placed& placed)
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

            for (size_t i = 0; i < layout.boxFragments.size() && i < placed.placements.size(); ++i) {
                const auto& boxFragment = layout.boxFragments[i];
                const auto& fragmentBox = boxFragment.computedBox;
                auto offset = placed.placements[i];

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

                geometry.numClips = static_cast<uint32_t>(layout.clipUniforms.size());
                geometry.transform = constraints.transform;

                geometries.push_back(geometry);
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
            fragment.fragmentStorage.clipsBuffer.write(
                ctx.frameIndex,
                layout.clipUniforms.data(),
                sizeof(ClipUniform) * layout.clipUniforms.size()
            );
            
            return Finalized<U> {
                .id = fragment.id,
                .atomized = atomized,
                .placed = placed,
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
            if (finalized.atomized.atoms.empty()) {
                return;
            }

            auto pipeline = getPipeline();
            encoder->setRenderPipelineState(pipeline);
            
            // vertex buffers
            auto atomBuf = fragment.fragmentStorage.atomsBuffer.getBuffer(ctx.frameIndex);
            auto atomPlacementBuf = fragment.fragmentStorage.placementsBuffer.getBuffer(ctx.frameIndex);
            auto frameInfoBuf = ctx.frameInfoBuffer.get();
            
            // fragment buffers
            auto uniformsBuf = fragment.fragmentStorage.uniformsBuffer.getBuffer(ctx.frameIndex);
            auto clipsBuf = fragment.fragmentStorage.clipsBuffer.getBuffer(ctx.frameIndex);
            auto fragmentsBuf = fragment.fragmentStorage.fragmentsBuffer.getBuffer(ctx.frameIndex);

            encoder->setVertexBuffer(atomBuf, 0, 0);
            encoder->setVertexBuffer(atomPlacementBuf, 0, 1);
            encoder->setVertexBuffer(frameInfoBuf, 0, 2);
            encoder->setVertexBuffer(fragmentsBuf, 0, 3);

            encoder->setFragmentBuffer(uniformsBuf, 0, 0);
            encoder->setFragmentBuffer(clipsBuf, 0, 1);
            encoder->setFragmentBuffer(fragmentsBuf, 0, 2);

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
