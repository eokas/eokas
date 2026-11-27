#ifndef _EOKAS_ROSE_AXION_SCHEMA_OUTLINER_H_
#define _EOKAS_ROSE_AXION_SCHEMA_OUTLINER_H_

#include "./Document.h"
#include "./Host.h"

#include "UI/Core/UIEvent.h"
#include "UI/Core/UIWidget.h"

#include <functional>
#include <memory>

namespace eokas {
    class UIView;
}

namespace eokas::RoseAxion {

    class RoseSchemaOutliner : public UIWidget
    {
    public:
        struct Host : RoseUiHost
        {
            std::function<void(int)> confirmDeleteSchema;
        };

        void bind(RoseDocument& doc, const Host& host);
        void setOverlay(UIWidget* overlay);
        void reset();
        void rebuild();
        bool handleEscape();
        UIWidget* focusWidget() const { return mFocus; }
        float scrollY() const;
        void setScroll(float y);
        void layout() override;

    private:
        void notifyRebuild();
        const String& font() const;
        float scale() const;
        void openSchema(u32_t index);
        void addSchema(RoseSchemaKind kind);
        void beginRename(u32_t index);
        void finishRename(const String& text);
        void cancelRename();
        void placeOverlayEditors();

        RoseDocument* mDoc = nullptr;
        Host mHost;
        UIWidget* mHeader = nullptr;
        UIView* mView = nullptr;
        UIWidget* mOverlay = nullptr;
        UIWidget* mRenameAnchor = nullptr;
        UIWidget* mRenameInput = nullptr;
        UIWidget* mMenu = nullptr;
        UIWidget* mAddButton = nullptr;
        UIWidget* mFocus = nullptr;
        int mRenameIndex = -1;
        String mRenameSeed;
        float mKeepY = 0.0f;
    };

}

#endif
