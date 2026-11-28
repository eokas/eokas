#include "./SchemaSelectDialog.h"
#include "./Document.h"
#include "./ValueEditors.h"
#include "./SchemaValue.h"
#include "./Theme.h"
#include "./UiKit.h"

#include "UI/Main.h"
#include "UI/Core/UIFont.h"
#include "UI/Core/UIStroke.h"

#include <cmath>
#include <vector>

namespace eokas::RoseAxion {

    std::vector<String> schemaSelectDialogNames(const RoseDocument& doc)
    {
        return doc.librarySchemaNames();
    }

    namespace {

        std::vector<UIWidget::Ref>& retainedSchemaSelectDialogs()
        {
            static std::vector<UIWidget::Ref> held;
            return held;
        }

    }

    void releaseRetainedSchemaSelectDialogs()
    {
        retainedSchemaSelectDialogs().clear();
    }

    namespace {

        constexpr float kSchemaSelectScrollBar = 8.0f;

        bool schemaNameMatchesFilter(const String& name, const String& filterLower)
        {
            if (filterLower.isEmpty())
            {
                return true;
            }
            return name.toLower().contains(filterLower);
        }

    }

    void RoseSchemaCheckView::bind(const Host& host)
    {
        mHost = host;
        mSelected = host.selected;
    }

    void RoseSchemaCheckView::setFilter(const String& query)
    {
        mFilter = trimCopy(query);
        this->rebuildRows();
    }

    void RoseSchemaCheckView::setSelection(const String& name)
    {
        mSelected = name;
        this->rebuildRows();
    }

    void RoseSchemaCheckView::rebuildRows()
    {
        const RoseTheme& t = theme();
        const float s = hostScale(mHost.scale);
        if (mView == nullptr)
        {
            auto view = std::make_shared<UIView>();
            view->shape.pivot = Vector2(0.0f, 0.0f);
            fillSurface(*view, t.field);
            this->attachChild(view);
            mView = view.get();
            mRowH = 34.0f * s;
        }
        mView->root()->detachChildren();
        const float fontPx = bodyPx(s);
        const Color ink = t.ink;
        const Color clear(0.0f, 0.0f, 0.0f, 0.0f);
        const String filterLower = mFilter.toLower();
        const float width = shape.size.x;
        const float rowH = mRowH > 1.0f ? mRowH : 34.0f * s;
        const float listPad = 6.0f * s;
        const float rowGap = 2.0f * s;
        const float markGap = listPad;
        const float dotSize = 10.0f * s;
        const float dotGap = 8.0f * s;
        float listH = 0.0f;

        u32_t rowCount = 0;
        for (const String& name : mHost.names)
        {
            if (schemaNameMatchesFilter(name, filterLower))
            {
                rowCount++;
            }
        }

        const float viewH = shape.size.y;
        float estContentH = rowH;
        if (rowCount > 0)
        {
            estContentH = listPad * 2.0f + rowCount * rowH + (rowCount > 1 ? (rowCount - 1) * rowGap : 0.0f);
        }
        float contentW = width;
        if (estContentH > viewH + 0.5f)
        {
            contentW -= kSchemaSelectScrollBar;
            if (contentW < 48.0f)
            {
                contentW = 48.0f;
            }
        }
        const float rowW = contentW - listPad * 2.0f;
        const float lead = markGap + dotSize + dotGap;

        auto list = std::make_shared<UIList>();
        list->direction = UIDirection::Vertical;
        list->padding = listPad;
        list->spacing = rowGap;
        list->color = clear;
        list->shape.pivot = Vector2(0.0f, 0.0f);

        for (const String& name : mHost.names)
        {
            if (!schemaNameMatchesFilter(name, filterLower))
            {
                continue;
            }
            const bool on = !mSelected.isEmpty() && name == mSelected;
            auto row = std::make_shared<PaintPanel>();
            row->shape.pivot = Vector2(0.0f, 0.0f);
            row->pickable = true;
            styleRoseListRow(*row, t, on, s, false);
            setBox(row, Rect(0.0f, 0.0f, rowW, rowH));

            const Color dotColor = on ? t.accent : t.mute;
            auto dot = makeButton(String::empty, mHost.font, fontPx, dotSize, dotSize, dotColor, ink);
            dot->circle = true;
            dot->pickable = false;
            dot->paddingX = 0.0f;
            dot->paddingY = 0.0f;
            dot->hoverFill = dotColor;
            dot->pressedFill = dotColor;
            setBox(dot, Rect(markGap, (rowH - dotSize) * 0.5f, dotSize, dotSize));
            row->attachChild(dot);

            float labelW = rowW - lead - 8.0f * s;
            if (labelW < 1.0f)
            {
                labelW = 1.0f;
            }
            auto label = makeText(schemaLabel(name), mHost.font, fontPx, ink, labelW, 20.0f * s);
            label->pickable = false;
            label->layout();
            float labelH = label->shape.size.y;
            if (labelH < 1.0f)
            {
                labelH = 20.0f * s;
            }
            setBox(label, Rect(lead, (rowH - labelH) * 0.5f, labelW, labelH));
            row->attachChild(label);

            row->onClick = [this, name]()
            {
                mSelected = name;
                if (mHost.onSelect)
                {
                    mHost.onSelect(name);
                }
                this->rebuildRows();
            };
            list->attachChild(row);
        }

        if (rowCount > 0)
        {
            listH = listPad * 2.0f + rowCount * rowH + (rowCount > 1 ? (rowCount - 1) * rowGap : 0.0f);
        }

        if (listH < 1.0f)
        {
            listH = rowH;
            auto empty = std::make_shared<UIText>();
            styleText(*empty, mHost.font, fontPx, t.mute);
            empty->text = String("No matching schemas");
            empty->maxWidth = contentW - 16.0f * s;
            empty->layout();
            setBox(empty, Rect(8.0f * s, (rowH - empty->shape.size.y) * 0.5f, empty->shape.size.x, empty->shape.size.y));
            list->attachChild(empty);
        }

        list->layout();
        setBox(list, Rect(0.0f, 0.0f, contentW, listH));
        mView->addChild(list);
        mView->layout();
    }

    void RoseSchemaCheckView::layout()
    {
        if (!visible)
        {
            return;
        }
        if (mView != nullptr)
        {
            setBox(*mView, Rect(0.0f, 0.0f, shape.size.x, shape.size.y));
            mView->layout();
        }
        UIWidget::layout();
    }

    void RoseSchemaTypeChip::layout()
    {
        if (!visible)
        {
            return;
        }
        if (children().empty() || !children()[0])
        {
            return;
        }
        UIWidget& label = *children()[0];
        label.layout();
        float y = (shape.size.y - label.shape.size.y) * 0.5f;
        if (y < 0.0f)
        {
            y = 0.0f;
        }
        this->placeChild(label, Vector2(floorf(paddingX + 0.5f), floorf(y + 0.5f)));
    }

    void RoseSchemaTypeChip::render(UIPrimitive& primitive)
    {
        if (!visible)
        {
            return;
        }
        Matrix3 localToScreen = this->matrixLocalToScreen();
        Color bg = baseFill;
        if (this->isPressed())
        {
            bg = pressedFill;
        }
        else if (this->isHovered() || active)
        {
            bg = hoverFill;
        }
        primitive.addQuad(localToScreen, Rect(0.0f, 0.0f, shape.size.x, shape.size.y), UIFont::solidUV(), bg);
        UIStroke::border(primitive, localToScreen, Rect(0.0f, 0.0f, shape.size.x, shape.size.y), border);
        UIWidget::render(primitive);
    }

    void RoseSchemaSelectDialog::bind(const Host& host)
    {
        mHost = host;
        mPendingSelection = host.initialSelection;
        mCachedOverlayW = -1.0f;
        mCachedOverlayH = -1.0f;
    }

    void RoseSchemaSelectDialog::syncOverlayBounds(float overlayW, float overlayH)
    {
        if (overlayW == mCachedOverlayW && overlayH == mCachedOverlayH)
        {
            return;
        }
        this->rebuild(overlayW, overlayH);
    }

    void RoseSchemaSelectDialog::cancel()
    {
        if (mHost.onCancel)
        {
            mHost.onCancel();
        }
    }

    void RoseSchemaSelectDialog::confirm()
    {
        if (mHost.requireSelection && mPendingSelection.isEmpty())
        {
            return;
        }
        if (mHost.onConfirm)
        {
            mHost.onConfirm(mPendingSelection);
        }
    }

    void RoseSchemaSelectDialog::syncOkEnabled()
    {
        if (mOkButton == nullptr)
        {
            return;
        }
        const bool ok = !mHost.requireSelection || !mPendingSelection.isEmpty();
        mOkButton->pickable = ok;
    }

    void RoseSchemaSelectDialog::refreshList()
    {
        if (mCheckView == nullptr)
        {
            return;
        }
        RoseSchemaCheckView::Host viewHost;
        viewHost.font = mHost.font;
        viewHost.scale = mHost.scale;
        viewHost.names = mHost.schemaNames;
        viewHost.selected = mPendingSelection;
        viewHost.onSelect = [this](const String& name)
        {
            mPendingSelection = name;
            this->syncOkEnabled();
        };
        mCheckView->bind(viewHost);
        mCheckView->setFilter(mSearchQuery);
    }

    bool RoseSchemaSelectDialog::handleEscape()
    {
        this->cancel();
        return true;
    }

    UIWidget* RoseSchemaSelectDialog::focusWidget() const
    {
        return mFocus;
    }

    void RoseSchemaSelectDialog::rebuild(float overlayW, float overlayH)
    {
        this->detachChildren();
        mFocus = nullptr;
        mCheckView = nullptr;
        mOkButton = nullptr;
        mSearch = nullptr;

        const RoseTheme& t = theme();
        const float s = hostScale(mHost.scale);
        const float fontPx = bodyPx(s);
        const float smallPx = bodyPx(s);
        const Color ink = t.ink;
        const Color field = t.field;
        const Color clear(0.0f, 0.0f, 0.0f, 0.0f);

        this->overlay = true;
        this->pickable = true;
        this->color = t.shade;
        this->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(*this, Rect(0.0f, 0.0f, overlayW, overlayH));
        this->onClick = [this]() { this->cancel(); };

        const float padX = 28.0f * s;
        const float bodyPadY = 16.0f * s;
        const float footPadY = 14.0f * s;
        const float sectionGap = 10.0f * s;
        const float searchH = 34.0f * s;
        const float btnH = 32.0f * s;
        const float closeBtnH = 28.0f * s;
        const float closeBtnW = 64.0f * s;
        float panelW = 440.0f * s;
        float maxW = overlayW - 32.0f * s;
        if (panelW > maxW)
        {
            panelW = maxW;
        }
        float innerW = panelW - padX * 2.0f;
        if (innerW < 200.0f * s)
        {
            innerW = 200.0f * s;
            panelW = innerW + padX * 2.0f;
        }

        float listH = 360.0f * s;
        float maxList = overlayH * 0.5f;
        if (listH > maxList && maxList > 120.0f * s)
        {
            listH = maxList;
        }

        auto search = std::make_shared<EscapeInput>();
        search->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(search, Rect(0.0f, 0.0f, innerW, searchH));
        styleValueInput(
            *search,
            field,
            s,
            mHost.font,
            fontPx,
            std::function<void(const String&)>(),
            std::function<String()>());
        search->border.color = t.ring;
        search->border.thickness = 1.0f;
        search->hoverFill = hoverOf(field);
        search->placeholder = String("Search schemas");
        search->setText(mSearchQuery);
        search->onEscape = [this]() { this->cancel(); };
        EscapeInput* searchRaw = search.get();
        search->onValueChanged = [this, searchRaw](const String& value)
        {
            mSearchQuery = value;
            if (searchRaw != nullptr && mCheckView != nullptr)
            {
                mCheckView->setFilter(mSearchQuery);
            }
        };
        mSearch = searchRaw;
        mFocus = search.get();

        auto selectView = std::make_shared<RoseSchemaCheckView>();
        selectView->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(selectView, Rect(0.0f, 0.0f, innerW, listH));
        mCheckView = selectView.get();

        auto listFrame = std::make_shared<PaintPanel>();
        listFrame->fill(field);
        listFrame->hair = t.ring;
        listFrame->framed = true;
        listFrame->pickable = false;
        listFrame->shape.pivot = Vector2(0.0f, 0.0f);
        listFrame->attachChild(selectView);

        auto cancel = makeSecondaryButton("Cancel", mHost.font, fontPx, 88.0f * s, btnH);
        cancel->onClick = [this]() { this->cancel(); };
        auto ok = makePrimaryButton("OK", mHost.font, fontPx, 88.0f * s, btnH);
        ok->onClick = [this]() { this->confirm(); };
        mOkButton = ok.get();

        float headH = 48.0f * s;
        float footerH = footPadY + btnH + footPadY;
        float bodyH = bodyPadY + searchH + sectionGap + listH + bodyPadY;
        float panelH = headH + bodyH + footerH;

        float panelX = (overlayW - panelW) * 0.5f;
        float panelY = (overlayH - panelH) * 0.5f;
        if (panelX < 16.0f * s)
        {
            panelX = 16.0f * s;
        }
        if (panelY < 16.0f * s)
        {
            panelY = 16.0f * s;
        }

        RoseCardStyle panelStyle;
        panelStyle.fill = RoseCardFill::Raised;
        panelStyle.framed = true;
        auto panel = makeRoseCard(t, panelStyle);
        panel->pickable = true;
        panel->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(panel, Rect(panelX, panelY, panelW, panelH));

        RoseCardStyle headStyle;
        headStyle.fill = RoseCardFill::Paper;
        headStyle.framed = false;
        auto header = makeRoseCard(t, headStyle);
        header->pickable = false;
        header->fill(t.header);
        header->underline = t.accent;
        header->underlineH = 2.0f * s;
        header->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(header, Rect(0.0f, 0.0f, panelW, headH));
        const float titleW = innerW - closeBtnW - 12.0f * s;
        auto title = makeText(String("Select a Schema"), mHost.font, titleMdPx(s), ink, titleW, headH);
        title->layout();
        setBox(title, Rect(padX, (headH - title->shape.size.y) * 0.5f, title->shape.size.x, title->shape.size.y));
        header->attachChild(title);
        auto closeBtn = makeButton("Close", mHost.font, smallPx, closeBtnW, closeBtnH, t.quiet, ink);
        setBox(closeBtn, Rect(panelW - padX - closeBtnW, (headH - closeBtnH) * 0.5f, closeBtnW, closeBtnH));
        closeBtn->onClick = [this]() { this->cancel(); };
        header->attachChild(closeBtn);

        const float searchY = headH + bodyPadY;
        const float listY = searchY + searchH + sectionGap;
        const float footerY = headH + bodyH;
        setBox(search, Rect(padX, searchY, innerW, searchH));
        setBox(listFrame, Rect(padX, listY, innerW, listH));

        auto footer = std::make_shared<UIWidget>();
        footer->pickable = false;
        footer->color = t.header;
        footer->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(footer, Rect(0.0f, footerY, panelW, footerH));
        auto footRule = makeRule(panelW, t.line);
        setBox(footRule, Rect(0.0f, 0.0f, panelW, 1.0f));
        footer->attachChild(footRule);
        const float actionY = footPadY + (btnH - cancel->shape.size.y) * 0.5f;
        float actionX = panelW - padX - ok->shape.size.x;
        setBox(ok, Rect(actionX, actionY, ok->shape.size.x, ok->shape.size.y));
        actionX -= 8.0f * s + cancel->shape.size.x;
        setBox(cancel, Rect(actionX, actionY, cancel->shape.size.x, cancel->shape.size.y));
        footer->attachChild(cancel);
        footer->attachChild(ok);

        panel->attachChild(header);
        panel->attachChild(search);
        panel->attachChild(listFrame);
        panel->attachChild(footer);
        this->attachChild(panel);

        this->refreshList();
        this->syncOkEnabled();

        auto keyHandler = [this](const UIKeyEvent& event)
        {
            if (event.key == UIKeyCode::Escape)
            {
                this->handleEscape();
            }
            else if (event.key == UIKeyCode::Enter)
            {
                this->confirm();
            }
        };
        search->onKeyPress = keyHandler;
        cancel->onKeyPress = keyHandler;
        ok->onKeyPress = keyHandler;
        closeBtn->onKeyPress = keyHandler;

        mCachedOverlayW = overlayW;
        mCachedOverlayH = overlayH;
    }

    RoseSchemaSelectDialog* schemaSelectDialogOnOverlay(UIWidget& overlay)
    {
        for (auto& child : overlay.children())
        {
            if (child)
            {
                RoseSchemaSelectDialog* dlg = dynamic_cast<RoseSchemaSelectDialog*>(child.get());
                if (dlg != nullptr)
                {
                    return dlg;
                }
            }
        }
        return nullptr;
    }

    bool schemaSelectOpenOnOverlay(const UIWidget& overlay)
    {
        for (auto& child : overlay.children())
        {
            if (child && dynamic_cast<const RoseSchemaSelectDialog*>(child.get()) != nullptr)
            {
                return true;
            }
        }
        return false;
    }

    void closeSchemaSelectOnOverlay(UIWidget& overlay)
    {
        RoseSchemaSelectDialog* dlg = schemaSelectDialogOnOverlay(overlay);
        if (dlg != nullptr)
        {
            UIWidget::Ref held = overlay.detachChild(dlg);
            if (held)
            {
                retainedSchemaSelectDialogs().push_back(std::move(held));
            }
        }
    }

    void openSchemaSelectOnOverlay(
        UIWidget& overlay,
        float w,
        float h,
        const RoseSchemaSelectDialog::Host& host)
    {
        closeSchemaSelectOnOverlay(overlay);
        auto dialog = std::make_shared<RoseSchemaSelectDialog>();
        dialog->bind(host);
        dialog->rebuild(w, h);
        overlay.attachChild(dialog);
    }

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
        const std::function<void()>& onOpen)
    {
        const float s = hostScale(scale);
        const Color fillColor = t.field;
        auto chip = std::make_shared<RoseSchemaTypeChip>();
        chip->shape.pivot = Vector2(0.0f, 0.0f);
        chip->baseFill = fillColor;
        chip->hoverFill = hoverOf(fillColor);
        chip->pressedFill = pressOf(fillColor);
        chip->border.color = t.ring;
        chip->border.thickness = 1.0f;
        chip->paddingX = 8.0f * s;
        chip->active = active;
        setBox(chip, Rect(x, y, fieldW, fieldH));
        String caption = schemaLabel(typeName);
        if (caption.isEmpty())
        {
            caption = schemaLabel(String("String"));
        }
        auto label = makeText(caption, fontPath, smallPx, ink, fieldW - 16.0f * s, 20.0f * s);
        label->pickable = false;
        chip->attachChild(label);
        chip->onClick = [onOpen]()
        {
            if (onOpen)
            {
                onOpen();
            }
        };
        row.attachChild(chip);
        return chip.get();
    }

}