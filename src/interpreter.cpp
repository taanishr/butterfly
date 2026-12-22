#include "interpreter.hpp"
#include "context_manager.hpp"
#include "overloaded.hpp"
#include "primitives/div.hpp"
#include "primitives/image.hpp"
#include "primitives/svg.hpp"
#include "primitives/text.hpp"
#include "properties.hpp"
#include "protocol.hpp"
#include <algorithm>
#include <memory>

namespace tree {
    using runtime::getDivProcessor;
    using runtime::getImageProcessor;
    using runtime::getSVGProcessor;
    using runtime::getTextProcessor;

    std::unique_ptr<TreeNode> createNode(UIContext& ctx, ElementKind kind) {
        switch (kind) {
            case ElementKind::Div: {
                return std::make_unique<TreeNode>(ctx, elements::Div{ctx}, getDivProcessor(ctx));
            }
            case ElementKind::Text: {
                auto node = std::make_unique<TreeNode>(ctx, elements::Text{ctx}, getTextProcessor(ctx));
                node->shared.display = Display::Inline;
                return node;
            }
            case ElementKind::Image: {
                auto node = std::make_unique<TreeNode>(ctx, elements::Image{ctx}, getImageProcessor(ctx));
                node->shared.display = Display::Inline;
                return node;
            }
            case ElementKind::Svg: {
                auto node = std::make_unique<TreeNode>(ctx, elements::SVG{ctx}, getSVGProcessor(ctx));
                node->shared.display = Display::Inline;
                return node;
            }
        }
    }

    void append(RenderTree& tree, TreeNode* parent, TreeNode* child) {
        std::unique_ptr<TreeNode> moved;

        if (child->parent) {
            auto* oldParent = child->parent;
            auto it = std::ranges::find(oldParent->children, child, &std::unique_ptr<TreeNode>::get);
            moved = std::move(*it);
            oldParent->children.erase(it);
            tree.markDirty(oldParent, layoutDirtyBits() | DirtyBits::PaintOrder);
        } else {
            moved = std::move(tree.detachedNodes.at(child->id));
            tree.detachedNodes.erase(child->id);
        }

        moved->parent = parent;
        parent->children.push_back(std::move(moved));
        tree.markDirty(parent, layoutDirtyBits() | DirtyBits::PaintOrder);
    }

    void insert(RenderTree& tree, TreeNode* position, TreeNode* child) {
        if (position->parent->metadata.anonymous) {
            dissolveAnonymousBoxes(tree, position->parent->parent);
        }

        std::unique_ptr<TreeNode> moved;

        if (child->parent) {
            auto* oldParent = child->parent;
            auto it = std::ranges::find(oldParent->children, child, &std::unique_ptr<TreeNode>::get);
            moved = std::move(*it);
            oldParent->children.erase(it);
            tree.markDirty(oldParent, layoutDirtyBits() | DirtyBits::PaintOrder);
        } else {
            moved = std::move(tree.detachedNodes.at(child->id));
            tree.detachedNodes.erase(child->id);
        }

        auto* parent = position->parent;
        auto it = std::ranges::find(parent->children, position, &std::unique_ptr<TreeNode>::get);
        moved->parent = parent;
        parent->children.insert(it, std::move(moved));
        tree.markDirty(parent, layoutDirtyBits() | DirtyBits::PaintOrder);
    }

    TreeNode* findNode(RenderTree& tree, const std::unordered_map<uint64_t, uint64_t>& createdIds, const operations::NodeID& id) {
        return std::visit(Overloaded{
            [&](const operations::Known& known) { return tree.nodesById.at(known.id); },
            [&](const operations::Unknown& unknown) { return tree.nodesById.at(createdIds.at(unknown.id)); },
        }, id);
    }

    std::unordered_map<uint64_t, uint64_t> interpret(UIContext& ctx, RenderTree& tree, const std::vector<operations::Operation>& ops) {
        std::unordered_map<uint64_t, uint64_t> createdIds;

        for (const auto& operation : ops) {
            std::visit(Overloaded{
                [&](const operations::Create& op) {
                    auto node = createNode(ctx, op.kind);
                    const uint64_t id = node->id;
                    createdIds[op.local.id] = id;
                    tree.nodesById[id] = node.get();
                    tree.detachedNodes[id] = std::move(node);
                },
                [&](const operations::SetProperty& op) {
                    setProperty(tree, *findNode(tree, createdIds, op.node), op.property, op.operands);
                },
                [&](const operations::Unset& op) {
                    unsetProperty(tree, *findNode(tree, createdIds, op.node), op.property);
                },
                [&](const operations::Append& op) {
                    append(tree, findNode(tree, createdIds, op.parent), findNode(tree, createdIds, op.child));
                },
                [&](const operations::Insert& op) {
                    insert(tree, findNode(tree, createdIds, op.position), findNode(tree, createdIds, op.child));
                },
                [&](const operations::Remove& op) {
                    tree.removeNode(findNode(tree, createdIds, op.node));
                },
            }, operation);
        }

        return createdIds;
    }
}
