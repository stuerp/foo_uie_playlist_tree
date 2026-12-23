
/** $VER: PlaylistsTreeView.h (2026.12.23) P. Stuer **/

#pragma once

#include "TreeView.h"
#include "Node.h"
#include "Log.h"

#pragma warning(push)
#pragma warning(disable: 4868) // compiler may not enforce left-to-right evaluation order in braced initializer list

#include <nlohmann/json.hpp>

using json = nlohmann::ordered_json;

#pragma warning(pop)

/// <summary>
/// Implements a tree view that understands nodes.
/// </summary>
class playlist_tree_view_t : public tree_view_t
{
public:
    playlist_tree_view_t() : tree_view_t()
    {
        _hThemeTreeView = ::OpenThemeData(Get(), L"TREEVIEW");
    };

    playlist_tree_view_t(const playlist_tree_view_t &) = delete;
    playlist_tree_view_t(const playlist_tree_view_t &&) = delete;

    playlist_tree_view_t & operator=(const playlist_tree_view_t &) = delete;
    playlist_tree_view_t & operator=(playlist_tree_view_t &&) = delete;

    virtual ~playlist_tree_view_t()
    {
        if (_hThemeTreeView)
        {
            ::CloseThemeData(_hThemeTreeView);
            _hThemeTreeView = NULL;
        }
    }

    bool GetNodeText(const GUID & id, std::string & text) const noexcept;
    bool SetNodeName(const GUID & id, const std::string & name) const noexcept;

    node_t * AddNode(const GUID & parentId, const GUID & insertAfterId, const GUID & id, const std::string & name, bool isFolder, bool isExpanded, bool isFrozen) const noexcept;
    bool RemoveNode(const GUID & id) const noexcept;
    bool SelectNode(const GUID & id) const noexcept;
    bool SelectNode(const std::string & name) const noexcept;
    node_t * GetSelectedNode() const noexcept;
    bool RefreshNode(const GUID & id) const noexcept;

    using tree_view_t::GetItemText;         // Adds the base class overload.
    using tree_view_t::SelectItem;          // Adds the base class overload.
    using tree_view_t::RemoveItem;          // Adds the base class overload.
    using tree_view_t::GetHighlightedItem;  // Adds the base class overload.

    HTREEITEM FindItem(const GUID & id) const noexcept;

    bool IsExpanded(const GUID & id) const noexcept;

    void DrawNode(HDC hDC, HTREEITEM hItem, int level, int scrollX, const RECT & rcItem, HIMAGELIST imageList, uint32_t imageWidth, bool hasFolders, bool isHot, bool isFocused, bool isDragging) const noexcept;

    void MeasureDragImage(HTREEITEM hItem, RECT & rc) const noexcept final;
    void DrawDragImage(HDC hDC, HTREEITEM hItem, const RECT & rc) const noexcept final;

    size_t GetChildCount(const GUID & id) const noexcept;

    /// <summary>
    /// Serializes this instance to JSON.
    /// </summary>
    template<typename Visitor> bool ToJSON(Visitor && visitor, json::array_t * nodes) const noexcept
    {
        return ToJSON_(TreeView_GetRoot(Get()), visitor, nodes);
    }

    /// <summary>
    /// Walks the complete tree view.
    /// </summary>
    template<typename Visitor> bool Walk(Visitor && visitor) const noexcept
    {
        const auto hItem = TreeView_GetRoot(Get());

        return Walk_(hItem, visitor);
    }

    /// <summary>
    /// Walks the tree view starting at the specified node.
    /// </summary>
    template<typename Visitor> bool WalkBranch(Visitor && visitor, const node_t * const startNode) const noexcept
    {
        if (startNode == nullptr)
            return false;

        auto hItem = FindItem(startNode->Id);

        if (hItem == NULL)
            return false;

        return WalkBranch_(hItem, visitor);
    }

protected:
    virtual bool AllowDrop(DropZone dropZone) noexcept override;

private:
    /// <summary>
    /// Serializes this instance to JSON.
    /// </summary>
    template<typename Visitor> bool ToJSON_(HTREEITEM hItem, Visitor && visitor, json::array_t * const nodes) const noexcept
    {
        while (hItem != NULL)
        {
            json::object_t Node;

            if (!visitor(hItem, &Node))
                return false;

            json::array_t Nodes;

            // Walk the sub branch if the current item has children.
            const auto hChild = TreeView_GetChild(Get(), hItem);

            if ((hChild != NULL) && !ToJSON_(hChild, visitor, &Nodes))
                return false;

            if (Nodes.size() != 0)
                Node["nodes"] = Nodes;

            (*nodes).push_back(Node);

            hItem = TreeView_GetNextSibling(Get(), hItem);
        }

        return true;
    }

    /// <summary>
    /// Walks this instance.
    /// </summary>
    template<typename Visitor> bool Walk_(HTREEITEM hItem, Visitor && visitor) const noexcept
    {
        while (hItem != NULL)
        {
            const auto Node = (node_t *) GetItemData(hItem);

            if (!visitor(Node))
                return false;

            // Walk the sub branch if the current item has children.
            const auto hChild = TreeView_GetChild(Get(), hItem);

            if ((hChild != NULL) && !Walk_(hChild, visitor))
                return false;

            hItem = TreeView_GetNextSibling(Get(), hItem);
        }

        return true; // Continue walking.
    }

    /// <summary>
    /// Walks the branch starting at the specified item.
    /// </summary>
    template<typename Visitor> bool WalkBranch_(HTREEITEM hParent, Visitor && visitor) const noexcept
    {
        auto hChild = TreeView_GetChild(Get(), hParent);

        while (hChild != NULL)
        {
            const auto Node = (node_t *) GetItemData(hChild);

            if (!visitor(Node))
                return false;

            if (!WalkBranch_(hChild, visitor))
                return false;

            hChild = TreeView_GetNextSibling(Get(), hChild);
        }

        return true; // Continue walking.
    }

private:
    HTHEME _hThemeTreeView = NULL;
};
