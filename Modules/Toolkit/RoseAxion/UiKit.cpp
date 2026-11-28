#include "./UiKit.h"
#include "./SchemaValue.h"

#include "UI/Core/UIFont.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace eokas::RoseAxion {

    void setBox(UIWidget& widget, const Rect& box)
    {
        widget.shape.size = box.size;
        widget.shape.origin = box.origin + widget.shape.pivot * widget.shape.size;
    }

    void setBox(const std::shared_ptr<UIWidget>& widget, const Rect& box)
    {
        setBox(*widget, box);
    }

    void bindCommitOnFocusLoss(
        UIWidget& widget,
        const std::function<bool()>& isRebuilding,
        const std::function<void()>& commit)
    {
        widget.onFocusLoss = [isRebuilding, commit]()
        {
            if (isRebuilding && isRebuilding())
            {
                return;
            }
            if (commit)
            {
                commit();
            }
        };
    }

    void placeOnOverlay(UIWidget& overlay, UIWidget& widget, const Rect& screen, bool below)
    {
        Vector2 topLeft = overlay.screenToLocal(Vector2(screen.origin.x, below ? screen.origin.y + screen.size.y : screen.origin.y));
        if (!below)
        {
            widget.shape.setBox(topLeft, screen.size);
            return;
        }
        float w = widget.shape.size.x;
        if (w < screen.size.x)
        {
            w = screen.size.x;
        }
        widget.shape.setBox(topLeft, Vector2(w, widget.shape.size.y));
    }

    void placePopup(UIWidget& overlay, UIWidget& menu, const Rect& anchor)
    {
        menu.layout();
        Vector2 size = menu.shape.size;
        Rect limit = overlay.screenBounds();
        float x = anchor.origin.x;
        float y = anchor.origin.y + anchor.size.y;
        float limitRight = limit.origin.x + limit.size.x;
        float limitBottom = limit.origin.y + limit.size.y;
        if (x + size.x > limitRight)
        {
            x = limitRight - size.x;
        }
        if (x < limit.origin.x)
        {
            x = limit.origin.x;
        }
        if (y + size.y > limitBottom)
        {
            y = anchor.origin.y - size.y;
        }
        if (y < limit.origin.y)
        {
            y = limit.origin.y;
        }
        Vector2 local = overlay.screenToLocal(Vector2(x, y));
        menu.shape.setBox(local, size);
    }

    String fileTitleFromPath(const String& path)
    {
        if (path.isEmpty())
        {
            return "Untitled";
        }
        size_t slash = path.rfind('\\');
        size_t slash2 = path.rfind('/');
        size_t pos = String::npos;
        if (slash != String::npos)
        {
            pos = slash;
        }
        if (slash2 != String::npos && (pos == String::npos || slash2 > pos))
        {
            pos = slash2;
        }
        if (pos == String::npos)
        {
            return path;
        }
        return path.substr(pos + 1);
    }

    void styleText(UIText& text, const String& font, float size, const Color& color)
    {
        text.style.fontPath = font;
        text.style.fontSize = size;
        text.style.color = color;
    }

    std::shared_ptr<UIText> makeTextField()
    {
        auto field = std::make_shared<UIText>();
        field->editable = true;
        field->initEditingDefaults();
        return field;
    }

    void styleRoseInputField(
        UIText& field,
        float scale,
        float fontPx,
        const String& fontPath,
        const Color& fill,
        const Color& ink,
        const std::function<void(const String&)>& writeClipboard,
        const std::function<String()>& readClipboard)
    {
        const RoseTheme& t = theme();
        field.paddingX = 8.0f * scale;
        field.paddingY = 4.0f * scale;
        field.background = fill;
        field.hoverFill = hoverOf(fill);
        field.border.color = t.ring;
        field.border.thickness = 1.0f;
        field.caret.color = ink;
        field.selection = t.selection;
        styleText(field, fontPath, fontPx, ink);
        field.writeClipboard = writeClipboard;
        field.readClipboard = readClipboard;
    }

    void warmupRoseAxionFont(UIFont& font, float scale)
    {
        const float sizes[] = { kBodyPx, kTitleMdPx, kTitleLgPx };
        const String text = fontWarmupText();
        for (float px : sizes)
        {
            const float logical = px * scale;
            const uint32_t prepared = static_cast<uint32_t>(logical + 0.5f);
            (void)font.prepareSize(prepared);
            (void)font.measure(text, logical);
        }
    }

    std::shared_ptr<UIText> makeText(const String& value, const String& font, float size, const Color& color, float width, float height)
    {
        auto text = std::make_shared<UIText>();
        text->text = value;
        styleText(*text, font, size, color);
        text->maxWidth = width;
        setBox(text, Rect(0.0f, 0.0f, width, height));
        return text;
    }

    void applyRoseCard(PaintPanel& panel, const RoseTheme& t, const RoseCardStyle& style)
    {
        const Color fillColor = style.fill == RoseCardFill::Raised ? t.raised : t.paper;
        panel.fill(fillColor);
        panel.hair = t.hair;
        panel.framed = style.framed;
        panel.hoverLift = style.hoverLift;
        panel.accent = style.accent;
        panel.accentW = style.accentW;
        panel.underline = Color(0.0f, 0.0f, 0.0f, 0.0f);
        panel.underlineH = 0.0f;
        if (style.rowDivider)
        {
            panel.framed = false;
            panel.underline = t.hair;
            panel.underlineH = style.rowDividerH;
        }
    }

    void styleRoseListRow(PaintPanel& row, const RoseTheme& t, bool selected, float scale, bool hoverLift)
    {
        row.fill(selected ? t.selected : t.paper);
        row.hair = t.hair;
        row.framed = false;
        row.hoverLift = hoverLift && !selected;
        row.accent = Color(0.0f, 0.0f, 0.0f, 0.0f);
        row.accentW = 0.0f;
        row.underline = t.hair;
        row.underlineH = 1.0f * scale;
    }

    std::shared_ptr<PaintPanel> makeRoseCard(const RoseTheme& t, const RoseCardStyle& style)
    {
        auto card = std::make_shared<PaintPanel>();
        applyRoseCard(*card, t, style);
        return card;
    }

    std::shared_ptr<UIButton> makePrimaryButton(const String& label, const String& font, float size, float minWidth, float minHeight)
    {
        const RoseTheme& t = theme();
        return makeButton(label, font, size, minWidth, minHeight, t.accent, t.inkOnAccent);
    }

    RoseEditorRowWidths fitRoseEditorRowWidths(float innerW, float scale, float auxNominal, float btnNominal)
    {
        RoseEditorRowWidths w;
        w.gap = 6.0f * scale;
        w.btnW = btnNominal;
        w.auxW = auxNominal;
        const float kMinName = 32.0f * scale;
        const float kGaps = 4.0f;
        const float nameCap = kRoseEditorNameMaxPx * scale;
        auto rowTotal = [&](float nameW)
        {
            return nameW + w.auxW + w.btnW * 3.0f + w.gap * kGaps;
        };
        while (rowTotal(kMinName) > innerW && w.btnW > 22.0f * scale)
        {
            w.btnW -= 2.0f * scale;
        }
        while (rowTotal(kMinName) > innerW && w.auxW > 56.0f * scale)
        {
            w.auxW -= 4.0f * scale;
        }
        float tail = w.auxW + w.btnW * 3.0f + w.gap * kGaps;
        w.nameW = nameCap;
        if (tail + w.nameW > innerW)
        {
            w.nameW = innerW - tail;
        }
        if (w.nameW < kMinName)
        {
            w.nameW = kMinName;
            float overflow = rowTotal(w.nameW) - innerW;
            if (overflow > 0.0f)
            {
                w.nameW -= overflow;
                if (w.nameW < 20.0f * scale)
                {
                    w.nameW = 20.0f * scale;
                }
            }
        }
        return w;
    }

    void pinRoseToolButton(UIButton& button, float width, float height)
    {
        button.paddingX = 2.0f;
        button.paddingY = 2.0f;
        setBox(button, Rect(0.0f, 0.0f, width, height));
    }

    std::shared_ptr<UIButton> makeRoseRowUpButton(const String& font, float size, float btnW, float height)
    {
        const RoseTheme& t = theme();
        auto button = makeButton(String("\xE2\x86\x91"), font, size + 3.0f, btnW, height, t.raised, t.accentBright);
        button->border.color = t.line;
        button->border.thickness = 1.0f;
        button->hoverFill = hoverOf(t.raised);
        button->pressedFill = pressOf(t.raised);
        pinRoseToolButton(*button, btnW, height);
        return button;
    }

    std::shared_ptr<UIButton> makeRoseRowDownButton(const String& font, float size, float btnW, float height)
    {
        const RoseTheme& t = theme();
        auto button = makeButton(String("\xE2\x86\x93"), font, size + 3.0f, btnW, height, t.raised, t.accentBright);
        button->border.color = t.line;
        button->border.thickness = 1.0f;
        button->hoverFill = hoverOf(t.raised);
        button->pressedFill = pressOf(t.raised);
        pinRoseToolButton(*button, btnW, height);
        return button;
    }

    std::shared_ptr<UIButton> makeRoseRowDeleteButton(const String& font, float size, float btnW, float height)
    {
        auto button = makeDangerButton(String("\xC3\x97"), font, size + 2.0f, btnW, height);
        pinRoseToolButton(*button, btnW, height);
        return button;
    }

    std::shared_ptr<UIButton> makeSecondaryButton(const String& label, const String& font, float size, float minWidth, float minHeight)
    {
        const RoseTheme& t = theme();
        auto button = makeButton(label, font, size, minWidth, minHeight, t.paper, t.ink);
        button->border.color = t.line;
        button->border.thickness = 1.0f;
        button->hoverFill = hoverOf(t.paper);
        button->pressedFill = pressOf(t.paper);
        return button;
    }

    std::shared_ptr<UIButton> makeButton(const String& label, const String& font, float size, float minWidth, float minHeight, const Color& fill, const Color& ink)
    {
        auto button = std::make_shared<UIButton>();
        button->shape.pivot = Vector2(0.0f, 0.0f);
        float unit = size / 15.0f;
        if (unit < 0.5f)
        {
            unit = 1.0f;
        }
        button->paddingX = 12.0f * unit;
        button->paddingY = 6.0f * unit;
        button->background = fill;
        button->hoverFill = hoverOf(fill);
        button->pressedFill = pressOf(fill);
        button->setText(label);
        float width = minWidth;
        float height = minHeight;
        if (UIText* text = button->label())
        {
            styleText(*text, font, size, ink);
            text->layout();
            float tw = text->shape.size.x + button->paddingX * 2.0f;
            float th = text->shape.size.y + button->paddingY * 2.0f;
            if (tw > width)
            {
                width = tw;
            }
            if (th > height)
            {
                height = th;
            }
        }
        if (width < 1.0f)
        {
            width = 1.0f;
        }
        if (height < 1.0f)
        {
            height = 1.0f;
        }
        setBox(button, Rect(0.0f, 0.0f, floorf(width + 0.5f), floorf(height + 0.5f)));
        return button;
    }

    std::shared_ptr<UIButton> makeDangerButton(const String& label, const String& font, float size, float minWidth, float minHeight)
    {
        const RoseTheme& t = theme();
        auto button = makeButton(label, font, size, minWidth, minHeight, t.raised, t.danger);
        float unit = size / 15.0f;
        if (unit < 1.0f)
        {
            unit = 1.0f;
        }
        button->border.color = t.danger;
        button->border.thickness = unit;
        return button;
    }

    std::shared_ptr<UIButton> makeMoreButton(const String& font, float size, float width, float height, const Color& ink)
    {
        auto button = makeButton("...", font, size, width, height, Color(0.0f, 0.0f, 0.0f, 0.0f), ink);
        button->paddingX = 0.0f;
        button->paddingY = 0.0f;
        button->hoverFill = theme().overlayHover;
        button->pressedFill = theme().overlayPress;
        setBox(button, Rect(0.0f, 0.0f, width, height));
        return button;
    }

    std::shared_ptr<UITag> makeChip(const String& label, const String& font, float size, const Color& fill, const Color& ink)
    {
        auto chip = std::make_shared<UITag>();
        chip->shape.pivot = Vector2(0.0f, 0.0f);
        chip->paddingX = 10.0f;
        chip->paddingY = 4.0f;
        chip->background = fill;
        chip->caption().text = label;
        styleText(chip->caption(), font, size, ink);
        chip->layout();
        return chip;
    }

    std::shared_ptr<UIWidget> makeRule(float width, const Color& color)
    {
        auto rule = std::make_shared<UIWidget>();
        rule->pickable = false;
        rule->color = color;
        rule->shape.pivot = Vector2(0.0f, 0.0f);
        setBox(rule, Rect(0.0f, 0.0f, width, 1.0f));
        return rule;
    }

    void fillSurface(UIWidget& widget, const Color& color)
    {
        widget.color = color;
    }

    std::shared_ptr<UIWidget> makeSplit(float length, bool vertical)
    {
        auto split = std::make_shared<UIWidget>();
        split->pickable = false;
        split->color = theme().line;
        split->shape.pivot = Vector2(0.0f, 0.0f);
        if (vertical)
        {
            setBox(split, Rect(0.0f, 0.0f, 1.0f, length));
        }
        else
        {
            setBox(split, Rect(0.0f, 0.0f, length, 1.0f));
        }
        return split;
    }

    void styleDropdown(UIDropdown& drop, const String& font, float size)
    {
        const RoseTheme& t = theme();
        drop.background = t.field;
        drop.hoverFill = hoverOf(t.field);
        drop.pressedFill = pressOf(t.field);
        drop.border.color = t.ring;
        drop.border.thickness = 1.0f;
        drop.text.color = t.ink;
        drop.placeholderStyle.color = t.mute;
        drop.chevron = t.mute;
        drop.popup = t.popup;
        drop.itemHover = t.quiet;
        drop.itemPressed = pressOf(t.quiet);
        drop.itemSelected = t.accent;
        drop.itemInk = t.ink;
        drop.itemSelectedInk = t.inkOnAccent;
        if (UIText* caption = drop.caption())
        {
            styleText(*caption, font, size, t.ink);
        }
        if (drop.dropdown != nullptr)
        {
            drop.dropdown->color = t.popup;
        }
    }

    void stylePopupMenu(UIMenu& menu, float scale)
    {
        const RoseTheme& t = theme();
        menu.color = t.popup;
        menu.padding = 4.0f * scale;
        menu.spacing = 0.0f;
        menu.border.color = t.hair;
        menu.border.thickness = 1.0f;
    }

    void styleMenuItem(UIMenuItem& item, const String& font, float size, float scale)
    {
        const RoseTheme& t = theme();
        item.padding = 8.0f * scale;
        item.hoverInset = 4.0f * scale;
        item.background = Color(0.0f, 0.0f, 0.0f, 0.0f);
        item.hoverFill = t.quiet;
        item.selectedFill = t.selected;
        if (UIText* text = item.label())
        {
            styleText(*text, font, size, t.ink);
        }
    }

    void styleMenuBarItem(UIMenuItem& item, const String& font, float size, const Color& barBg)
    {
        const RoseTheme& t = theme();
        item.background = barBg;
        item.hoverFill = t.light ? t.quiet : hoverOf(barBg);
        item.selectedFill = t.selected;
        if (UIText* text = item.label())
        {
            styleText(*text, font, size, t.ink);
        }
    }

    PaintPanel::PaintPanel()
        : tl(0.0f, 0.0f, 0.0f, 0.0f)
        , tr(0.0f, 0.0f, 0.0f, 0.0f)
        , br(0.0f, 0.0f, 0.0f, 0.0f)
        , bl(0.0f, 0.0f, 0.0f, 0.0f)
        , accent(0.0f, 0.0f, 0.0f, 0.0f)
        , underline(0.0f, 0.0f, 0.0f, 0.0f)
        , hair(1.0f, 1.0f, 1.0f, 0.0f)
    {
        pickable = false;
        color = Color(0.0f, 0.0f, 0.0f, 0.0f);
        shape.pivot = Vector2(0.0f, 0.0f);
    }

    void PaintPanel::fill(const Color& color)
    {
        tl = tr = br = bl = color;
    }

    void PaintPanel::fill(const Color& top, const Color& bottom)
    {
        tl = tr = top;
        bl = br = bottom;
    }

    void PaintPanel::addDisc(UIPrimitive& primitive, float cx, float cy, float radius, const Color& color)
    {
        if (radius <= 1.0f || color.a <= 0.001f)
        {
            return;
        }
        constexpr int kSeg = 28;
        Rect uv = UIFont::solidUV();
        Vector2 center(cx, cy);
        for (int i = 0; i < kSeg; ++i)
        {
            float a0 = 6.28318530718f * ((float)i / (float)kSeg);
            float a1 = 6.28318530718f * ((float)(i + 1) / (float)kSeg);
            Vector2 e0(cx + cosf(a0) * radius, cy + sinf(a0) * radius);
            Vector2 e1(cx + cosf(a1) * radius, cy + sinf(a1) * radius);
            primitive.addQuad(
                this->localToScreen(center),
                this->localToScreen(e0),
                this->localToScreen(e1),
                this->localToScreen(center),
                uv,
                color);
        }
    }

    void PaintPanel::addGlow(UIPrimitive& primitive, const Orb& orb, float alphaScale)
    {
        Color c = orb.color;
        c.a *= alphaScale;
        if (c.a <= 0.001f)
        {
            return;
        }
        constexpr int kLayers = 7;
        for (int i = kLayers; i >= 1; --i)
        {
            float layerT = (float)i / (float)kLayers;
            Color layer = c;
            float falloff = (1.0f - layerT) * (1.0f - layerT);
            layer.a = c.a * (0.12f + 0.88f * falloff);
            if (layer.a > 0.01f)
            {
                this->addDisc(primitive, orb.x, orb.y, orb.r * layerT, layer);
            }
        }
    }

    void PaintPanel::render(UIPrimitive& primitive)
    {
        if (!visible)
        {
            return;
        }
        const bool hot = hoverLift && this->isHovered();
        const float lift = hot ? theme().cardMix : 0.0f;
        const bool darken = theme().light;
        auto tint = [lift, darken](const Color& color)
        {
            return darken ? mixBlack(color, lift) : liftColor(color, lift);
        };
        Color a = tint(tl);
        Color b = tint(tr);
        Color c = tint(br);
        Color d = tint(bl);
        primitive.addQuad(
            this->matrixLocalToScreen(),
            Rect(0.0f, 0.0f, shape.size.x, shape.size.y),
            UIFont::solidUV(),
            a, b, c, d);
        if (hair.a > 0.0f)
        {
            const float w = shape.size.x;
            const float h = shape.size.y;
            auto edge = [&](float x, float y, float ew, float eh)
            {
                primitive.addQuad(
                    this->matrixLocalToScreen(),
                    Rect(x, y, ew, eh),
                    UIFont::solidUV(),
                    hair);
            };
            if (framed)
            {
                edge(0.0f, 0.0f, w, 1.0f);
                edge(0.0f, h - 1.0f, w, 1.0f);
                edge(0.0f, 0.0f, 1.0f, h);
                edge(w - 1.0f, 0.0f, 1.0f, h);
            }
            else
            {
                edge(0.0f, 0.0f, w, 1.0f);
            }
        }
        if (accentW > 0.0f && accent.a > 0.0f)
        {
            primitive.addQuad(
                this->matrixLocalToScreen(),
                Rect(0.0f, 0.0f, accentW, shape.size.y),
                UIFont::solidUV(),
                accent);
        }
        if (underlineH > 0.0f && underline.a > 0.0f)
        {
            primitive.addQuad(
                this->matrixLocalToScreen(),
                Rect(0.0f, shape.size.y - underlineH, shape.size.x, underlineH),
                UIFont::solidUV(),
                underline);
        }
        if (!orbs.empty())
        {
            const float now = std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count();
            for (const Orb& orb : orbs)
            {
                float scale = 1.0f;
                if (orb.pulse)
                {
                    scale = 0.78f + 0.22f * (0.5f + 0.5f * sinf(now * 1.35f + orb.phase));
                }
                this->addGlow(primitive, orb, scale);
            }
        }
        UIWidget::render(primitive);
    }

    RoseHBarChart::RoseHBarChart()
    {
        pickable = true;
        color.a = 0.0f;
        shape.pivot = Vector2(0.0f, 0.0f);
        track = Color(0.0f, 0.0f, 0.0f, 0.08f);
    }

    float RoseHBarChart::valueMax() const
    {
        float maxV = 0.0f;
        for (const RoseChartBar& bar : bars)
        {
            if (bar.value > maxV)
            {
                maxV = bar.value;
            }
        }
        if (maxV < 1.0f)
        {
            maxV = 1.0f;
        }
        return maxV;
    }

    int RoseHBarChart::rowAtY(float localY) const
    {
        if (localY < pad)
        {
            return -1;
        }
        float y = localY - pad;
        float stride = rowHeight + rowGap;
        if (stride < 1.0f)
        {
            return -1;
        }
        int row = (int)floorf(y / stride);
        float inRow = y - (float)row * stride;
        if (row < 0 || row >= (int)bars.size() || inRow > rowHeight)
        {
            return -1;
        }
        return row;
    }

    void RoseHBarChart::layout()
    {
        if (!visible)
        {
            return;
        }
        float h = pad * 2.0f;
        if (!bars.empty())
        {
            h += (float)bars.size() * rowHeight + (float)(bars.size() > 1 ? bars.size() - 1 : 0) * rowGap;
        }
        else
        {
            h += rowHeight;
        }
        shape.size.y = h;
        this->detachChildren();
        const float plotX = labelWidth + 8.0f;
        const float plotW = shape.size.x - plotX - pad;
        if (bars.empty())
        {
            if (!font.isEmpty())
            {
                auto hint = makeText("No data", font, fontSize, ink, shape.size.x, rowHeight);
                hint->pickable = false;
                hint->layout();
                setBox(hint, Rect(0.0f, pad, hint->shape.size.x, hint->shape.size.y));
                this->attachChild(hint);
            }
        }
        else
        {
            float y = pad;
            for (const RoseChartBar& bar : bars)
            {
                if (!font.isEmpty() && !bar.label.isEmpty())
                {
                    auto label = makeText(bar.label, font, fontSize, ink, labelWidth, rowHeight);
                    label->pickable = false;
                    label->layout();
                    float labelY = y + (rowHeight - label->shape.size.y) * 0.5f;
                    setBox(label, Rect(0.0f, labelY, label->shape.size.x, label->shape.size.y));
                    this->attachChild(label);
                }
                if (!font.isEmpty())
                {
                    String valText = String::format("%.0f", static_cast<double>(bar.value));
                    auto val = makeText(valText, font, fontSize, ink, 64.0f, rowHeight);
                    val->pickable = false;
                    val->layout();
                    float valX = plotX + plotW + 6.0f;
                    if (valX + val->shape.size.x > shape.size.x - pad)
                    {
                        valX = shape.size.x - pad - val->shape.size.x;
                    }
                    float valY = y + (rowHeight - val->shape.size.y) * 0.5f;
                    setBox(val, Rect(valX, valY, val->shape.size.x, val->shape.size.y));
                    this->attachChild(val);
                }
                y += rowHeight + rowGap;
            }
        }
        UIWidget::layout();
    }

    void RoseHBarChart::render(UIPrimitive& primitive)
    {
        if (!visible)
        {
            return;
        }
        const float maxV = this->valueMax();
        const float plotX = labelWidth + 8.0f;
        const float plotW = shape.size.x - plotX - pad;
        if (plotW < 8.0f || bars.empty())
        {
            UIWidget::render(primitive);
            return;
        }
        Rect uv = UIFont::solidUV();
        Matrix3 xform = this->matrixLocalToScreen();
        float y = pad;
        for (const RoseChartBar& bar : bars)
        {
            float fillW = plotW * (bar.value / maxV);
            if (fillW < 0.0f)
            {
                fillW = 0.0f;
            }
            primitive.addQuad(
                xform,
                Rect(plotX, y + rowHeight * 0.22f, plotW, rowHeight * 0.56f),
                uv,
                track);
            if (fillW > 0.5f)
            {
                primitive.addQuad(
                    xform,
                    Rect(plotX, y + rowHeight * 0.22f, fillW, rowHeight * 0.56f),
                    uv,
                    bar.color);
            }
            y += rowHeight + rowGap;
        }
        UIWidget::render(primitive);
    }

    bool RoseHBarChart::handleClick(float screenX, float screenY)
    {
        Vector2 local = this->screenToLocal(Vector2(screenX, screenY));
        int row = this->rowAtY(local.y);
        if (row < 0 || row >= (int)bars.size())
        {
            return false;
        }
        if (bars[(size_t)row].onActivate)
        {
            bars[(size_t)row].onActivate();
            return true;
        }
        return false;
    }

    RoseDonutChart::RoseDonutChart()
    {
        pickable = true;
        color.a = 0.0f;
        shape.pivot = Vector2(0.0f, 0.0f);
        emptyColor = Color(0.0f, 0.0f, 0.0f, 0.10f);
    }

    void RoseDonutChart::addArcRing(
        UIPrimitive& primitive,
        float cx,
        float cy,
        float rOuter,
        float rInner,
        float a0,
        float a1,
        const Color& color) const
    {
        if (color.a <= 0.001f || rOuter <= 1.0f)
        {
            return;
        }
        if (a1 < a0)
        {
            float swap = a0;
            a0 = a1;
            a1 = swap;
        }
        float span = a1 - a0;
        if (span <= 0.0001f)
        {
            return;
        }
        constexpr int kSegMin = 6;
        int seg = (int)ceilf(span / 0.35f);
        if (seg < kSegMin)
        {
            seg = kSegMin;
        }
        Rect uv = UIFont::solidUV();
        for (int i = 0; i < seg; ++i)
        {
            float t0 = (float)i / (float)seg;
            float t1 = (float)(i + 1) / (float)seg;
            float ang0 = a0 + span * t0;
            float ang1 = a0 + span * t1;
            Vector2 o0(cx + cosf(ang0) * rOuter, cy + sinf(ang0) * rOuter);
            Vector2 o1(cx + cosf(ang1) * rOuter, cy + sinf(ang1) * rOuter);
            Vector2 i0(cx + cosf(ang0) * rInner, cy + sinf(ang0) * rInner);
            Vector2 i1(cx + cosf(ang1) * rInner, cy + sinf(ang1) * rInner);
            primitive.addQuad(
                this->localToScreen(o0),
                this->localToScreen(o1),
                this->localToScreen(i1),
                this->localToScreen(i0),
                uv,
                color);
        }
    }

    void RoseDonutChart::render(UIPrimitive& primitive)
    {
        if (!visible)
        {
            return;
        }
        float side = shape.size.x < shape.size.y ? shape.size.x : shape.size.y;
        float cx = shape.size.x * 0.5f;
        float cy = shape.size.y * 0.5f;
        float rOuter = side * 0.5f - 2.0f;
        if (rOuter < 4.0f)
        {
            UIWidget::render(primitive);
            return;
        }
        float rInner = rOuter - ringThickness;
        if (rInner < 1.0f)
        {
            rInner = 1.0f;
        }
        float total = 0.0f;
        for (const RoseChartSlice& slice : slices)
        {
            if (slice.value > 0.0f)
            {
                total += slice.value;
            }
        }
        constexpr float kTau = 6.28318530718f;
        float start = -kTau * 0.25f;
        if (total <= 0.0f)
        {
            this->addArcRing(primitive, cx, cy, rOuter, rInner, start, start + kTau, emptyColor);
        }
        else
        {
            float cursor = start;
            for (const RoseChartSlice& slice : slices)
            {
                if (slice.value <= 0.0f)
                {
                    continue;
                }
                float sweep = kTau * (slice.value / total);
                this->addArcRing(primitive, cx, cy, rOuter, rInner, cursor, cursor + sweep, slice.color);
                cursor += sweep;
            }
        }
        UIWidget::render(primitive);
    }

    bool RoseDonutChart::handleClick(float screenX, float screenY)
    {
        if (onActivate)
        {
            onActivate();
            return true;
        }
        return false;
    }

}
