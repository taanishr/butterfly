#include "interpreter.hpp"
#include "gui/context/context_manager.hpp"
#include "common/overloaded.hpp"
#include "gui/primitives/div.hpp"
#include "gui/primitives/image.hpp"
#include "gui/primitives/svg.hpp"
#include "gui/primitives/text.hpp"
#include "properties.hpp"
#include "protocol/protocol.hpp"
#include <algorithm>
#include <memory>

namespace tree {
    using gui::getDivProcessor;
    using gui::getImageProcessor;
    using gui::getSVGProcessor;
    using gui::getTextProcessor;

    std::unique_ptr<TreeNode> createNode(UIContext& ctx, ElementKind kind) {
        switch (kind) {
            case ElementKind::Div: {
                return std::make_unique<TreeNode>(elements::Div{ctx}, getDivProcessor(ctx));
            }
            case ElementKind::Text: {
                auto node = std::make_unique<TreeNode>(elements::Text{ctx}, getTextProcessor(ctx));
                node->shared.display = Display::Inline;
                node->shared.text = "";
                return node;
            }
            case ElementKind::Image: {
                auto node = std::make_unique<TreeNode>(elements::Image{ctx}, getImageProcessor(ctx));
                node->shared.display = Display::Inline;
                node->shared.source = "";
                return node;
            }
            case ElementKind::Svg: {
                auto node = std::make_unique<TreeNode>(elements::SVG{ctx}, getSVGProcessor(ctx));
                node->shared.display = Display::Inline;
                node->shared.source = "";
                return node;
            }
        }
    }

    void append(RenderTree& tree, TreeNode* parent, TreeNode* child) {
        std::unique_ptr<TreeNode> moved;

        if (child->parent) {
            auto* oldImmediateParent = child->parent;
            auto* oldLogicalParent = oldImmediateParent->metadata.anonymous ? oldImmediateParent->parent : oldImmediateParent;
            auto it = std::ranges::find(oldImmediateParent->children, child, &std::unique_ptr<TreeNode>::get);
            moved = std::move(*it);
            oldImmediateParent->children.erase(it);
            tree.markDirty(oldLogicalParent, layoutDirtyBits() | DirtyBits::PaintOrder | DirtyBits::Fixup);
        } else {
            moved = std::move(tree.detachedNodes.at(child->id));
            tree.detachedNodes.erase(child->id);
        }

        moved->parent = parent;
        parent->children.push_back(std::move(moved));
        tree.markSubtreeDirty(child, DirtyBits::Atomize);
        tree.markDirty(parent, layoutDirtyBits() | DirtyBits::PaintOrder | DirtyBits::Fixup);
    }

    void insert(RenderTree& tree, TreeNode* position, TreeNode* child) {
        std::unique_ptr<TreeNode> moved;

        if (child->parent) {
            auto* oldImmediateParent = child->parent;
            auto* oldLogicalParent = oldImmediateParent->metadata.anonymous ? oldImmediateParent->parent : oldImmediateParent;
            auto it = std::ranges::find(oldImmediateParent->children, child, &std::unique_ptr<TreeNode>::get);
            moved = std::move(*it);
            oldImmediateParent->children.erase(it);
            tree.markDirty(oldLogicalParent, layoutDirtyBits() | DirtyBits::PaintOrder | DirtyBits::Fixup);
        } else {
            moved = std::move(tree.detachedNodes.at(child->id));
            tree.detachedNodes.erase(child->id);
        }

        auto* immediateParent = position->parent;
        auto* logicalParent = immediateParent->metadata.anonymous ? immediateParent->parent : immediateParent;
        auto it = std::ranges::find(immediateParent->children, position, &std::unique_ptr<TreeNode>::get);
        moved->parent = immediateParent;
        immediateParent->children.insert(it, std::move(moved));
        tree.markSubtreeDirty(child, DirtyBits::Atomize);
        tree.markDirty(logicalParent, layoutDirtyBits() | DirtyBits::PaintOrder | DirtyBits::Fixup);
    }

    TreeNode* findNode(RenderTree& tree, const std::unordered_map<uint64_t, uint64_t>& createdIds, const messages::NodeID& id) {
        return std::visit(Overloaded{
            [&](const messages::Known& known) { return tree.nodesById.at(known.id); },
            [&](const messages::Unknown& unknown) { return tree.nodesById.at(createdIds.at(unknown.id)); },
        }, id);
    }

    std::vector<WriteResult> interpret(UIContext& ctx, RenderTree& tree, const std::vector<messages::Write>& writes) {
        std::unordered_map<uint64_t, uint64_t> createdIds;
        std::vector<WriteResult> results;
        results.reserve(writes.size());

        for (const auto& write : writes) {
            results.push_back(std::visit(Overloaded{
                [&](const messages::Create& op) -> WriteResult {
                    auto node = createNode(ctx, op.kind);
                    const uint64_t id = node->id;
                    createdIds[op.local.id] = id;
                    tree.nodesById[id] = node.get();
                    tree.detachedNodes[id] = std::move(node);
                    return id;
                },
                [&](const messages::SetProperty& op) -> WriteResult {
                    auto* node = findNode(tree, createdIds, op.node);
                    if (op.property == Property::Text && !node->shared.text) {
                        return Failure::NotText;
                    }

                    setProperty(tree, *node, op.property, op.operands);
                    return {};
                },
                [&](const messages::Unset& op) -> WriteResult {
                    auto* node = findNode(tree, createdIds, op.node);
                    if (op.property == Property::Text && !node->shared.text) {
                        return Failure::NotText;
                    }

                    unsetProperty(tree, *node, op.property);
                    return {};
                },
                [&](const messages::Append& op) -> WriteResult {
                    auto* parent = findNode(tree, createdIds, op.parent);
                    if (parent->element->isLeaf()) {
                        return Failure::LeafParent;
                    }

                    append(tree, parent, findNode(tree, createdIds, op.child));
                    return {};
                },
                [&](const messages::Insert& op) -> WriteResult {
                    insert(tree, findNode(tree, createdIds, op.position), findNode(tree, createdIds, op.child));
                    return {};
                },
                [&](const messages::Remove& op) -> WriteResult {
                    tree.removeNode(findNode(tree, createdIds, op.node));
                    return {};
                },
                [&](const messages::Listen& op) -> WriteResult {
                    findNode(tree, createdIds, op.node)->listeners.insert(op.type);
                    return {};
                },
            }, write));
        }

        return results;
    }
}
