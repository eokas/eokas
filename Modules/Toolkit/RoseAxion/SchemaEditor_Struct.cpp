#include "./SchemaEditor_Struct.h"
#include "./SchemaSelectDialog.h"
#include "./Theme.h"
#include "./UiKit.h"

#include "UI/Main.h"
#include "UI/Core/UIFont.h"

namespace eokas::RoseAxion {

    void RoseSchemaEditor_Struct::bind(RoseDocument& doc, const Host& host)
    {
        mDoc = &doc;
        mHost = host;
        int active = doc.hasActiveSchema() ? static_cast<int>(doc.activeSchemaIndex()) : -1;
        if (active != mBoundSchemaIndex)
        {
            mBoundSchemaIndex = active;
            mKindIndex = -2;
            mRenameIndex = -1;
            mFocusMemberIndex = -1;
            mRenameSeed = String::empty;
        }
    }

    void RoseSchemaEditor_Struct::setOverlay(UIWidget* overlay)
    {
        if (mOverlay == overlay)
        {
            return;
        }
        this->closeSchemaSelect(false);
        mOverlay = overlay;
        mHost.overlay = overlay;
    }

    void RoseSchemaEditor_Struct::closeSchemaSelect(bool resetKindIndex)
    {
        if (mOverlay != nullptr)
        {
            closeSchemaSelectOnOverlay(*mOverlay);
        }
        if (resetKindIndex)
        {
            mKindIndex = -2;
        }
    }

    void RoseSchemaEditor_Struct::openSchemaSelectIfNeeded()
    {
        if (mDoc == nullptr || mOverlay == nullptr || mKindIndex < 0)
        {
            return;
        }
        const u32_t members = mDoc->schemaMemberCount();
        if (static_cast<u32_t>(mKindIndex) >= members)
        {
            mKindIndex = -2;
            return;
        }
        const float w = mOverlay->shape.size.x;
        const float h = mOverlay->shape.size.y;
        if (w < 1.0f || h < 1.0f)
        {
            return;
        }
        const u32_t memberIndex = static_cast<u32_t>(mKindIndex);
        RoseSchemaSelectDialog::Host dlgHost;
        dlgHost.font = mHost.font;
        dlgHost.scale = mHost.scale;
        dlgHost.schemaNames = schemaSelectDialogNames(*mDoc);
        dlgHost.initialSelection = mDoc->schemaMemberTypeName(memberIndex);
        dlgHost.requireSelection = true;
        dlgHost.onCancel = [this]()
        {
            mKindIndex = -2;
            this->closeSchemaSelect(false);
            this->notifyRebuild();
        };
        dlgHost.onConfirm = [this, memberIndex](const String& typeName)
        {
            if (mDoc == nullptr)
            {
                return;
            }
            if (!mDoc->setSchemaMemberType(memberIndex, typeName))
            {
                return;
            }
            mKindIndex = -2;
            this->closeSchemaSelect(false);
            this->notifyRebuild();
        };
        openSchemaSelectOnOverlay(*mOverlay, w, h, dlgHost);
    }

    const String& RoseSchemaEditor_Struct::font() const
    {
        return mHost.font;
    }

    float RoseSchemaEditor_Struct::scale() const
    {
        return hostScale(mHost.scale);
    }

    void RoseSchemaEditor_Struct::notifyRebuild()
    {
        if (mHost.requestRebuild)
        {
            mHost.requestRebuild();
        }
    }

    void RoseSchemaEditor_Struct::reset()
    {
        mRenameIndex = -1;
        mKindIndex = -2;
        mFocusMemberIndex = -1;
        mBoundSchemaIndex = -1;
        mRenameSeed = String::empty;
        mKeepY = 0.0f;
        mView = nullptr;
        mFocus = nullptr;
        this->closeSchemaSelect(true);
        this->detachChildren();
    }

    float RoseSchemaEditor_Struct::scrollY() const
    {
        return mView != nullptr ? mView->scrollY() : mKeepY;
    }

    void RoseSchemaEditor_Struct::setScroll(float y)
    {
        mKeepY = y;
        if (mView != nullptr)
        {
            mView->setScroll(0.0f, y);
        }
    }

    void RoseSchemaEditor_Struct::layout()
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
        this->placeOverlayEditors();
        UIWidget::layout();
    }

    void RoseSchemaEditor_Struct::placeOverlayEditors()
    {
        if (mOverlay == nullptr)
        {
            return;
        }
        RoseSchemaSelectDialog* dlg = schemaSelectDialogOnOverlay(*mOverlay);
        if (dlg != nullptr)
        {
            dlg->syncOverlayBounds(mOverlay->shape.size.x, mOverlay->shape.size.y);
            return;
        }
        this->openSchemaSelectIfNeeded();
    }

    void RoseSchemaEditor_Struct::commitMemberName(u32_t memberIndex, const String& text)
    {
        if (mDoc == nullptr)
        {
            return;
        }
        String next = trimCopy(text);
        if (mDoc->schemaMemberName(memberIndex) == next)
        {
            if (mRenameIndex == static_cast<int>(memberIndex))
            {
                mRenameIndex = -1;
            }
            return;
        }
        if (!mDoc->renameSchemaMember(memberIndex, text))
        {
            mRenameSeed = text;
            mRenameIndex = static_cast<int>(memberIndex);
            this->notifyRebuild();
            return;
        }
        if (mRenameIndex == static_cast<int>(memberIndex))
        {
            mRenameIndex = -1;
        }
        this->notifyRebuild();
    }

    bool RoseSchemaEditor_Struct::handleEscape()
    {
        if ((mOverlay != nullptr && schemaSelectOpenOnOverlay(*mOverlay)) || mKindIndex >= 0)
        {
            mKindIndex = -2;
            this->closeSchemaSelect(false);
            this->notifyRebuild();
            return true;
        }
        return false;
    }

    void RoseSchemaEditor_Struct::rebuild()
    {
        this->closeSchemaSelect(false);
        this->detachChildren();
        mView = nullptr;
        mFocus = nullptr;
        if (mDoc == nullptr || !mDoc->isOpen() || !mDoc->hasActiveSchema())
        {
            return;
        }

        const float s = this->scale();
        const float smallPx = bodyPx(s);
        const float inset = kRoseContentInset * s;
        const float fieldH = 28.0f * s;
        const RoseTheme& t = theme();
        const Color paper = t.paper;
        const Color ink = t.ink;
        const Color mute = t.mute;
        const Color quiet = t.quiet;
        const Color field = t.field;
        const Color clear(0.0f, 0.0f, 0.0f, 0.0f);
        const String& fontPath = this->font();
        const float width = shape.size.x;
        const float height = shape.size.y;
        fillSurface(*this, t.voidBg);
        this->shape.pivot = Vector2(0.0f, 0.0f);

        float cardW = width;
        if (cardW < 1.0f)
        {
            cardW = 1.0f;
        }
        const float innerW = cardW - inset * 2.0f;

        auto styleField = [&](UIText& input, float size)
        {
            styleRoseInputField(input, s, size, fontPath, field, ink, mHost.writeClipboard, mHost.readClipboard);
        };

        auto makeCard = [&]()
        {
            RoseCardStyle style;
            style.fill = RoseCardFill::Raised;
            style.framed = true;
            auto card = makeRoseCard(t, style);
            card->pickable = false;
            return card;
        };

        auto view = std::make_shared<UIView>();
        view->shape.pivot = Vector2(0.0f, 0.0f);
        fillSurface(*view, t.voidBg);
        setBox(view, Rect(0.0f, 0.0f, width, height));

        auto stack = std::make_shared<UIList>();
        stack->direction = UIDirection::Vertical;
        stack->padding = 0.0f;
        stack->spacing = 0.0f;
        stack->color = clear;
        stack->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(stack, Rect(0.0f, 0.0f, width, 0.0f));

        auto bodyCard = makeCard();
        auto body = std::make_shared<UIList>();
        body->direction = UIDirection::Vertical;
        body->padding = inset;
        body->spacing = 6.0f * s;
        body->color = clear;
        body->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(body, Rect(0.0f, 0.0f, cardW, 0.0f));

        const RoseEditorRowWidths row = fitRoseEditorRowWidths(innerW, s, 120.0f * s, kRoseEditorRowBtnPx * s);
        const float nameW = row.nameW;
        const float memberTypeW = row.auxW;
        const float btnW = row.btnW;
        const float optGap = row.gap;

        auto cols = std::make_shared<UIWidget>();
        cols->shape.pivot = Vector2(0.0f, 0.0f);
        cols->pickable = false;
        cols->color = clear;
        setBox(cols, Rect(0.0f, 0.0f, innerW, 18.0f * s));
        auto hName = makeText("Name", fontPath, smallPx, mute, nameW, 16.0f * s);
        hName->layout();
        setBox(hName, Rect(0.0f, 0.0f, hName->shape.size.x, hName->shape.size.y));
        auto hType = makeText("Type", fontPath, smallPx, mute, memberTypeW, 16.0f * s);
        hType->layout();
        setBox(hType, Rect(nameW + optGap, 0.0f, hType->shape.size.x, hType->shape.size.y));
        cols->attachChild(hName);
        cols->attachChild(hType);
        body->attachChild(cols);

        const u32_t members = mDoc->schemaMemberCount();
        if (mRenameIndex >= 0 && static_cast<u32_t>(mRenameIndex) >= members)
        {
            mRenameIndex = -1;
            mRenameSeed = String::empty;
        }
        if (mKindIndex >= 0 && static_cast<u32_t>(mKindIndex) >= members)
        {
            mKindIndex = -2;
        }
        if (mFocusMemberIndex >= 0 && static_cast<u32_t>(mFocusMemberIndex) >= members)
        {
            mFocusMemberIndex = -1;
        }

        auto openKindMenu = [this](int slot)
        {
            mKindIndex = slot;
            this->notifyRebuild();
        };

        for (u32_t index = 0; index < members; ++index)
        {
            const int i = static_cast<int>(index);
            auto line = std::make_shared<UIList>();
            line->direction = UIDirection::Horizontal;
            line->padding = 0.0f;
            line->spacing = optGap;
            line->color = clear;
            line->shape.pivot = Vector2(0.0f, 0.0f);

            auto name = makeTextField();
            name->shape.pivot = Vector2(0.0f, 0.0f);
            setBox(name, Rect(0.0f, 0.0f, nameW, fieldH));
            styleField(*name, smallPx);
            if (mRenameIndex == i)
            {
                name->setText(mRenameSeed);
            }
            else
            {
                name->setText(mDoc->schemaMemberName(index));
            }
            UIText* nameRaw = name.get();
            bindCommitOnFocusLoss(*name, mHost.isRebuildingUi, [this, nameRaw, index]()
            {
                if (mDoc != nullptr && nameRaw != nullptr)
                {
                    this->commitMemberName(index, nameRaw->text);
                }
            });
            name->onFocusGain = [this, i]()
            {
                mFocusMemberIndex = i;
            };
            if (mFocusMemberIndex == i)
            {
                mFocus = name.get();
            }
            name->onSubmit = [this, index](const String& text)
            {
                this->commitMemberName(index, text);
            };
            line->attachChild(name);

            attachSchemaTypeChip(
                *line,
                mDoc->schemaMemberTypeName(index),
                mKindIndex == i,
                0.0f,
                0.0f,
                memberTypeW,
                fieldH,
                mHost.scale,
                fontPath,
                smallPx,
                ink,
                t,
                [openKindMenu, i]() { openKindMenu(i); });

            auto up = makeRoseRowUpButton(fontPath, smallPx, btnW, fieldH);
            up->onClick = [this, i]()
            {
                if (mDoc == nullptr || i <= 0)
                {
                    return;
                }
                mDoc->moveSchemaMember(static_cast<u32_t>(i), -1);
                this->notifyRebuild();
            };
            auto down = makeRoseRowDownButton(fontPath, smallPx, btnW, fieldH);
            down->onClick = [this, i]()
            {
                if (mDoc == nullptr || i + 1 >= static_cast<int>(mDoc->schemaMemberCount()))
                {
                    return;
                }
                mDoc->moveSchemaMember(static_cast<u32_t>(i), 1);
                this->notifyRebuild();
            };
            auto remove = makeRoseRowDeleteButton(fontPath, smallPx, btnW, fieldH);
            remove->onClick = [this, i]()
            {
                if (mDoc == nullptr)
                {
                    return;
                }
                mDoc->deleteSchemaMember(static_cast<u32_t>(i));
                this->notifyRebuild();
            };
            line->attachChild(up);
            line->attachChild(down);
            line->attachChild(remove);
            const float rowW = nameW + memberTypeW + btnW * 3.0f + optGap * 4.0f;
            setBox(line, Rect(0.0f, 0.0f, rowW, fieldH));
            body->attachChild(line);
        }
        auto add = makeButton("Add Member", fontPath, smallPx, 96.0f * s, fieldH, t.ghost, ink);
        add->onClick = [this]()
        {
            if (mDoc == nullptr || !mDoc->addSchemaMember())
            {
                return;
            }
            this->notifyRebuild();
        };
        body->attachChild(add);

        body->layout();
        setBox(bodyCard, Rect(0.0f, 0.0f, cardW, body->shape.size.y));
        bodyCard->attachChild(body);
        stack->attachChild(bodyCard);
        stack->layout();
        view->addChild(stack);
        view->setScroll(0.0f, mKeepY);
        this->attachChild(view);
        mView = view.get();

        this->openSchemaSelectIfNeeded();
    }

}