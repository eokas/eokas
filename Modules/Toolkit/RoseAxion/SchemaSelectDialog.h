#ifndef _EOKAS_ROSE_AXION_SCHEMA_SELECT_DIALOG_H_
#define _EOKAS_ROSE_AXION_SCHEMA_SELECT_DIALOG_H_

#include "./Host.h"
#include "./Theme.h"

#include "UI/Main.h"
#include "UI/Core/UIStroke.h"

#include <functional>
#include <vector>

namespace eokas {
    class UIView;
}

namespace eokas::RoseAxion {

    class RoseDocument;
    class EscapeInput;

    std::vector<String> schemaSelectDialogNames(const RoseDocument& doc);

    class RoseSchemaCheckView : public UIWidget
    {
    public:
        struct Host
        {
            String font;
            float scale = 1.0f;
            std::vector<String> names;
            String selected;
            std::function<void(const String& name)> onSelect;
        };

        void bind(const Host& host);
        void setFilter(const String& query);
        void setSelection(const String& name);
        String selection() const { return mSelected; }
        void rebuildRows();
        void layout() override;

    private:
        Host mHost;
        String mFilter;
        String mSelected;
        UIView* mView = nullptr;
        float mRowH = 0.0f;
    };

    class RoseSchemaTypeChip : public UIWidget
    {
    public:
        Color baseFill;
        Color hoverFill;
        Color pressedFill;
        UIStrokeStyle border;
        bool active = false;
        float paddingX = 8.0f;

        void layout() override;
        void render(UIPrimitive& primitive) override;
    };

    class RoseSchemaSelectDialog : public UIWidget
    {
    public:
        struct Host
        {
            String font;
            float scale = 1.0f;
            String title = String("Select a Schema");
            std::vector<String> schemaNames;
            String initialSelection;
            bool requireSelection = false;
            std::function<void()> onCancel;
            std::function<void(const String& schemaName)> onConfirm;
        };

        void bind(const Host& host);
        void rebuild(float overlayW, float overlayH);
        void syncOverlayBounds(float overlayW, float overlayH);
        bool handleEscape();
        UIWidget* focusWidget() const;
        void cancel();
        void confirm();

    private:
        Host mHost;
        String mPendingSelection;
        String mSearchQuery;
        RoseSchemaCheckView* mCheckView = nullptr;
        UIWidget* mFocus = nullptr;
        UIWidget* mOkButton = nullptr;
        EscapeInput* mSearch = nullptr;
        float mCachedOverlayW = -1.0f;
        float mCachedOverlayH = -1.0f;
        void syncOkEnabled();
        void refreshList();
    };

    void openSchemaSelectOnOverlay(
        UIWidget& overlay,
        float w,
        float h,
        const RoseSchemaSelectDialog::Host& host);
    void closeSchemaSelectOnOverlay(UIWidget& overlay);
    void releaseRetainedSchemaSelectDialogs();
    bool schemaSelectOpenOnOverlay(const UIWidget& overlay);
    RoseSchemaSelectDialog* schemaSelectDialogOnOverlay(UIWidget& overlay);

    RoseSchemaTypeChip* attachSchemaTypeChip(
        UIWidget& row,
        const String& typeName,
        bool active,
        float x,
        float y,
        float fieldW,
        float fieldH,
        float scale,
        const String& fontPath,
        float smallPx,
        const Color& ink,
        const RoseTheme& t,
        const std::function<void()>& onOpen);

}

#endif