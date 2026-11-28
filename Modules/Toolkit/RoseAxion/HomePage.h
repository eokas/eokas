#ifndef _EOKAS_ROSE_AXION_HOME_PAGE_H_
#define _EOKAS_ROSE_AXION_HOME_PAGE_H_

#include "./Document.h"
#include "./Host.h"
#include "./Navigator.h"

#include "UI/Core/UIWidget.h"

#include <functional>

namespace eokas {
    class UIView;
}

namespace eokas::RoseAxion {

    class RoseHomePage : public UIWidget
    {
    public:
        struct Host : RoseUiHost
        {
            std::function<void(EditorPage)> selectPage;
            std::function<void(u32_t)> openInstance;
            std::function<void(u32_t)> openSchema;
            UIWidget* overlay = nullptr;
        };

        void bind(RoseDocument& doc, const Host& host);
        void reset();
        void rebuild();
        bool handleEscape();
        bool handleWheel(float screenX, float screenY, float deltaX, float deltaY) override;
        void layout() override;

    private:
        void notifyRebuild();
        void goTo(EditorPage page);
        void addInstance();
        void openInstanceAt(u32_t index);
        void openSchemaAt(u32_t index);
        void closeSchemaSelect();
        void openSchemaSelectIfNeeded();
        const String& font() const;
        float scale() const;
        String documentTitle() const;
        String documentSubtitle() const;

        RoseDocument* mDoc = nullptr;
        Host mHost;
        UIWidget* mBackdrop = nullptr;
        UIView* mView = nullptr;
        bool mPickSchemaForNewInstance = false;
        float mKeepY = 0.0f;
        float mBuiltWidth = 0.0f;
        float mBuiltHeight = 0.0f;
    };

}

#endif
