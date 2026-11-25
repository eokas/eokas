#ifndef _EOKAS_ROSE_AXION_SCHEMA_KIND_DROP_H_
#define _EOKAS_ROSE_AXION_SCHEMA_KIND_DROP_H_

#include "./Document.h"
#include "./Host.h"
#include "./Theme.h"

#include "UI/UIWidget.h"

#include <functional>
#include <utility>
#include <vector>

namespace eokas::RoseAxion {

    class RoseSchemaKindDrop : public UIWidget
    {
    public:
        Color field;
        Color hoverFill;
        Color pressedFill;
        UIStrokeStyle border;
        Color chevron;
        bool open = false;
        float paddingX = 8.0f;

        void layout() override;
        void render(UIPrimitive& primitive) override;
    };

    class RoseSchemaKindMenu
    {
    public:
        void close(UIWidget* overlay);
        bool visible() const;
        int activeSlot() const { return mKindSlot; }
        UIWidget* menu() const { return mMenu; }
        UIWidget* anchor() const { return mKindAnchor; }
        void setAnchor(UIWidget* anchor) { mKindAnchor = anchor; }
        void place(UIWidget* overlay);
        void open(
            UIWidget& anchor,
            int kindSlot,
            RoseDocument& doc,
            const RoseUiHost& host,
            float scale,
            UIWidget* overlay,
            const std::function<void(const String&)>& onPick);
    private:
        UIWidget* mMenu = nullptr;
        UIWidget* mKindAnchor = nullptr;
        int mKindSlot = -2;
    };

    std::vector<std::pair<String, std::function<void()>>> schemaAssignableKindEntries(
        RoseDocument& doc,
        const std::function<void(const String&)>& onPick);

    RoseSchemaKindDrop* attachSchemaKindDrop(
        UIWidget& row,
        const String& typeName,
        int kindSlot,
        int activeSlot,
        float x,
        float y,
        float dropW,
        float fieldH,
        float scale,
        const String& fontPath,
        float smallPx,
        const Color& ink,
        const Color& mute,
        const RoseTheme& theme,
        RoseDocument& doc,
        const RoseUiHost& host,
        UIWidget* overlay,
        RoseSchemaKindMenu& menu,
        const std::function<void(const String&)>& onPick,
        const std::function<void()>& onOpenMenu);

}

#endif