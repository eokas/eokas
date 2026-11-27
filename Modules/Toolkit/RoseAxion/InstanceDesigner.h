#ifndef _EOKAS_ROSE_AXION_INSTANCE_DESIGNER_H_
#define _EOKAS_ROSE_AXION_INSTANCE_DESIGNER_H_

#include "./Document.h"
#include "./Host.h"
#include "./InstanceKind.h"
#include "./ValueEditors.h"

#include "UI/Core/UIEvent.h"
#include "UI/Core/UIWidget.h"

#include <functional>
#include <memory>
#include <vector>

namespace eokas {
    class UIColorPicker;
    class UIView;
}

namespace eokas::RoseAxion {

    class RoseInstanceEditor_List;
    class RoseInstanceEditor_Struct;

    class RoseInstanceDesigner : public UIWidget
    {
    public:
        using Host = RoseInstanceEditorHost;

        void bind(RoseDocument& doc, const Host& host);
        void setOverlay(UIWidget* overlay);
        void reset();
        void rebuild();
        float scrollY() const;
        void setScroll(float y);
        UIWidget* focusWidget() const;
        bool handleEscape();
        bool colorDropping() const;
        void sampleColorDropper(float x, float y, bool commit);
        void cancelColorDropper();
        void clearOverlayEditors();
        void placeOverlayEditors();
        void layout() override;

    private:
        void notifyRebuild();
        const String& font() const;
        float scale() const;
        void buildScalarBody(UIWidget& body, float panelW, float bodyH);
        void beginValueEdit(OverlayEditKind kind, const InstanceMember& info, const String& shown);
        void closeValueEdit();
        bool commitScalarText(const String& text);
        void commitScalarBool(bool value);
        void commitScalarLabels(const std::vector<String>& labels);

        RoseDocument* mDoc = nullptr;
        Host mHost;
        UIView* mView = nullptr;
        UIWidget* mFocus = nullptr;
        UIWidget* mOverlay = nullptr;
        UIWidget* mNameInput = nullptr;
        std::shared_ptr<RoseInstanceEditor_Struct> mStructEditor;
        std::shared_ptr<RoseInstanceEditor_List> mListEditor;
        OverlayValueEditState mEdit;
        UIWidget* mPickAnchor = nullptr;
        UIWidget* mDateAnchor = nullptr;
        UIWidget* mColorAnchor = nullptr;
        UIWidget* mJsonAnchor = nullptr;
        UIWidget* mPickMenu = nullptr;
        UIWidget* mDatePanel = nullptr;
        UIWidget* mColorPanel = nullptr;
        UIWidget* mJsonPanel = nullptr;
        UIColorPicker* mColorPicker = nullptr;
        UIWidget* mHeaderBar = nullptr;
        float mEditorTop = 0.0f;
        float mKeepY = 0.0f;
    };

}

#endif