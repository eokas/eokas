#include "UIText.h"
#include "../Core/UIFont.h"
#include "../Core/UIStroke.h"
#include <chrono>
#include <cmath>
#include <vector>

namespace eokas
{
    namespace
    {
        float snap(float v)
        {
            return floorf(v + 0.5f);
        }

        size_t codepointCount(const String& value)
        {
            size_t index = 0;
            size_t count = 0;
            uint32_t codepoint = 0;
            while (index < value.length())
            {
                if (!UIFont::nextUtf8(value.cstr(), value.length(), index, codepoint))
                {
                    break;
                }
                count += 1;
            }
            return count;
        }

        String codepointPrefix(const String& value, size_t count)
        {
            size_t index = 0;
            size_t seen = 0;
            uint32_t codepoint = 0;
            while (index < value.length() && seen < count)
            {
                if (!UIFont::nextUtf8(value.cstr(), value.length(), index, codepoint))
                {
                    break;
                }
                seen += 1;
            }
            return value.substr(0, index);
        }

        bool clipSpan(float& pos, float& size, float& uvPos, float& uvSize, float minPos, float maxPos)
        {
            if (size <= 0.0f || pos + size <= minPos || pos >= maxPos)
            {
                return false;
            }
            if (pos < minPos)
            {
                float cut = minPos - pos;
                float t = cut / size;
                pos = minPos;
                size -= cut;
                uvPos += uvSize * t;
                uvSize -= uvSize * t;
            }
            if (pos + size > maxPos)
            {
                float cut = pos + size - maxPos;
                float t = cut / size;
                size -= cut;
                uvSize -= uvSize * t;
            }
            return size > 0.0f && uvSize > 0.0f;
        }

        struct TextLine
        {
            size_t begin = 0;
            size_t end = 0;
        };

        std::vector<TextLine> splitLines(const String& value)
        {
            std::vector<TextLine> lines;
            size_t start = 0;
            size_t size = value.length();
            const char* data = value.cstr();
            for (size_t i = 0; i < size; ++i)
            {
                if (data[i] == '\n')
                {
                    lines.push_back(TextLine{ start, i });
                    start = i + 1;
                }
            }
            lines.push_back(TextLine{ start, size });
            return lines;
        }

        size_t lineOf(const std::vector<TextLine>& lines, size_t index)
        {
            for (size_t i = 0; i < lines.size(); ++i)
            {
                if (i + 1 == lines.size() || index < lines[i + 1].begin)
                {
                    return i;
                }
            }
            return 0;
        }
    }

    UIFont* UIText::activeFont() const
    {
        String path = style.fontPath;
        if (path.isEmpty())
        {
            path = placeholderStyle.fontPath;
        }
        UIFont* font = UIFont::find(path);
        if (font == nullptr || !font->isOpen())
        {
            return nullptr;
        }
        return font;
    }

    float UIText::fontSize() const
    {
        float size = style.fontSize;
        return size > 0.0f ? size : UIText::kDefaultFontSize;
    }

    void UIText::textMetrics(float& scale, float& ascender, float& descender) const
    {
        scale = 1.0f;
        ascender = 0.0f;
        descender = 0.0f;
        if (UIFont* font = this->activeFont())
        {
            font->drawMetrics(this->fontSize(), scale, ascender, descender);
        }
    }

    void UIText::textBand(const Rect& content, float& top, float& height, float& baseline) const
    {
        float scale = 1.0f;
        float ascender = 0.0f;
        float descender = 0.0f;
        this->textMetrics(scale, ascender, descender);
        float tight = ascender - descender;
        if (tight < 1.0f)
        {
            tight = 1.0f;
        }
        if (tight > content.size.y && content.size.y > 0.0f)
        {
            tight = content.size.y;
        }
        top = snap(content.origin.y + (content.size.y - tight) * 0.5f);
        height = tight;
        baseline = top + ascender;
    }

    float UIText::lineBox(UIFont* font) const
    {
        (void)font;
        float scale = 1.0f;
        float ascender = 0.0f;
        float descender = 0.0f;
        this->textMetrics(scale, ascender, descender);
        float height = ascender - descender;
        if (height < 1.0f)
        {
            height = 1.0f;
        }
        return height;
    }

    float UIText::advanceBetween(const String& value, size_t begin, size_t end) const
    {
        UIFont* font = this->activeFont();
        if (font == nullptr || begin >= end)
        {
            return 0.0f;
        }
        if (end > value.length())
        {
            end = value.length();
        }
        if (begin > end)
        {
            return 0.0f;
        }
        return font->measure(value.cstr() + begin, end - begin, this->fontSize()).x;
    }

    size_t UIText::indexOnLine(const String& value, size_t begin, size_t end, float localX) const
    {
        if (begin > value.length())
        {
            return value.length();
        }
        if (end > value.length())
        {
            end = value.length();
        }
        if (begin > end)
        {
            begin = end;
        }
        UIFont* font = this->activeFont();
        if (font == nullptr || localX <= 0.0f || begin >= end)
        {
            return begin;
        }
        float size = this->fontSize();
        float scale = 1.0f;
        float ascender = 0.0f;
        float descender = 0.0f;
        font->drawMetrics(size, scale, ascender, descender);
        float width = 0.0f;
        size_t i = begin;
        while (i < end)
        {
            size_t before = i;
            uint32_t codepoint = 0;
            if (!UIFont::nextUtf8(value.cstr(), value.length(), i, codepoint) || i > end)
            {
                break;
            }
            float advance = font->glyphSized(codepoint, size).advance * scale;
            if (localX < width + advance * 0.5f)
            {
                return before;
            }
            width += advance;
        }
        return end;
    }

    Rect UIText::contentRect() const
    {
        float insetX = paddingX + border.thickness;
        float insetY = paddingY + border.thickness;
        float w = shape.size.x - insetX * 2.0f;
        float h = shape.size.y - insetY * 2.0f;
        if (w < 0.0f)
        {
            w = 0.0f;
        }
        if (h < 0.0f)
        {
            h = 0.0f;
        }
        return Rect(insetX, insetY, w, h);
    }

    String UIText::sanitize(const String& value) const
    {
        String out;
        size_t index = 0;
        const char* data = value.cstr();
        size_t size = value.length();
        while (index < size)
        {
            size_t before = index;
            uint32_t codepoint = 0;
            if (!UIFont::nextUtf8(data, size, index, codepoint))
            {
                continue;
            }
            if (codepoint == '\n')
            {
                if (multiline)
                {
                    out.append(value.substr(before, index - before));
                }
                continue;
            }
            if (codepoint == '\r')
            {
                if (multiline && (index >= size || data[index] != '\n'))
                {
                    out.append("\n");
                }
                continue;
            }
            if (codepoint < 32 || codepoint == 127)
            {
                continue;
            }
            out.append(value.substr(before, index - before));
        }
        return out;
    }

    bool UIText::hasSelection() const
    {
        return mAnchor != mCaret;
    }

    String UIText::selectedText() const
    {
        size_t a = Math::min_s(mAnchor, mCaret);
        size_t b = Math::max_s(mAnchor, mCaret);
        if (a >= b)
        {
            return String();
        }
        return text.substr(a, b - a);
    }

    void UIText::clampCaret()
    {
        if (mCaret > text.length())
        {
            mCaret = text.length();
        }
        if (mAnchor > text.length())
        {
            mAnchor = text.length();
        }
    }

    void UIText::resetCaretBlink()
    {
        mCaretBlinkAnchor = std::chrono::steady_clock::now();
    }

    void UIText::assignText(const String& next, size_t caret, size_t anchor, bool notify)
    {
        if (caret > next.length())
        {
            caret = next.length();
        }
        if (anchor > next.length())
        {
            anchor = next.length();
        }
        if (next == text && caret == mCaret && anchor == mAnchor)
        {
            return;
        }
        bool changed = next != text;
        text = next;
        mCaret = caret;
        mAnchor = anchor;
        mPreferredX = -1.0f;
        this->ensureCaretVisible();
        this->resetCaretBlink();
        if (changed && notify && onValueChanged)
        {
            onValueChanged(text);
        }
    }

    void UIText::insertText(const String& raw)
    {
        if (readOnly)
        {
            return;
        }
        this->clampCaret();
        size_t a = Math::min_s(mAnchor, mCaret);
        size_t b = Math::max_s(mAnchor, mCaret);
        String chunk = this->sanitize(raw);
        String left = text.substr(0, a);
        String right = text.substr(b);
        if (maxLength > 0)
        {
            size_t keep = codepointCount(left) + codepointCount(right);
            if (keep >= maxLength)
            {
                chunk.clear();
            }
            else if (keep + codepointCount(chunk) > maxLength)
            {
                chunk = codepointPrefix(chunk, maxLength - keep);
            }
        }
        if (chunk.isEmpty() && a == b)
        {
            return;
        }
        String next = left + chunk + right;
        size_t caret = a + chunk.length();
        this->assignText(next, caret, caret, true);
    }

    void UIText::deleteCaret(bool backspace)
    {
        if (readOnly)
        {
            return;
        }
        this->clampCaret();
        if (this->hasSelection())
        {
            this->insertText(String());
            return;
        }
        mAnchor = this->stepCodepoint(mCaret, backspace ? -1 : 1);
        if (mAnchor == mCaret)
        {
            return;
        }
        this->insertText(String());
    }

    void UIText::moveCaret(size_t index, bool shift)
    {
        this->clampCaret();
        if (index > text.length())
        {
            index = text.length();
        }
        mCaret = index;
        if (!shift)
        {
            mAnchor = mCaret;
        }
        mPreferredX = -1.0f;
        this->ensureCaretVisible();
        this->resetCaretBlink();
    }

    void UIText::moveCaretBy(int direction, bool shift)
    {
        this->clampCaret();
        if (!shift && this->hasSelection())
        {
            size_t edge = direction < 0 ? Math::min_s(mAnchor, mCaret) : Math::max_s(mAnchor, mCaret);
            this->moveCaret(edge, false);
            return;
        }
        this->moveCaret(this->stepCodepoint(mCaret, direction), shift);
    }

    void UIText::moveCaretVertically(int direction, bool shift)
    {
        if (!multiline || direction == 0)
        {
            return;
        }
        this->clampCaret();
        std::vector<TextLine> lines = splitLines(text);
        size_t line = lineOf(lines, mCaret);
        size_t caret = mCaret;
        if (caret < lines[line].begin)
        {
            caret = lines[line].begin;
        }
        if (caret > lines[line].end)
        {
            caret = lines[line].end;
        }
        if (mPreferredX < 0.0f)
        {
            mPreferredX = this->advanceBetween(text, lines[line].begin, caret);
        }
        int next = (int)line + direction;
        size_t index = 0;
        if (next < 0)
        {
            index = 0;
        }
        else if (next >= (int)lines.size())
        {
            index = text.length();
        }
        else
        {
            const TextLine& target = lines[(size_t)next];
            index = this->indexOnLine(text, target.begin, target.end, mPreferredX);
        }
        float column = mPreferredX;
        this->moveCaret(index, shift);
        mPreferredX = column;
    }

    size_t UIText::stepCodepoint(size_t index, int direction) const
    {
        if (direction < 0)
        {
            if (index == 0)
            {
                return 0;
            }
            size_t i = index;
            do
            {
                i -= 1;
            } while (i > 0 && ((unsigned char)text.at(i) & 0xC0) == 0x80);
            return i;
        }
        if (index >= text.length())
        {
            return text.length();
        }
        uint32_t codepoint = 0;
        size_t next = index;
        if (!UIFont::nextUtf8(text.cstr(), text.length(), next, codepoint))
        {
            return Math::min_s(index + 1, text.length());
        }
        return next;
    }

    float UIText::offsetOf(size_t index) const
    {
        if (index > text.length())
        {
            index = text.length();
        }
        if (!multiline)
        {
            return this->advanceBetween(text, 0, index);
        }
        std::vector<TextLine> lines = splitLines(text);
        size_t line = lineOf(lines, index);
        size_t from = lines[line].begin;
        size_t to = index;
        if (to < from)
        {
            to = from;
        }
        if (to > lines[line].end)
        {
            to = lines[line].end;
        }
        return this->advanceBetween(text, from, to);
    }

    void UIText::ensureCaretVisible()
    {
        Rect content = this->contentRect();
        if (!multiline)
        {
            mScrollY = 0.0f;
            float caret = this->offsetOf(mCaret);
            if (caret < mScroll)
            {
                mScroll = caret;
            }
            else if (caret > mScroll + content.size.x)
            {
                mScroll = caret - content.size.x;
            }
            float total = this->offsetOf(text.length());
            float maxScroll = total > content.size.x ? total - content.size.x : 0.0f;
            if (mScroll > maxScroll)
            {
                mScroll = maxScroll;
            }
            if (mScroll < 0.0f)
            {
                mScroll = 0.0f;
            }
            return;
        }

        std::vector<TextLine> lines = splitLines(text);
        size_t line = lineOf(lines, mCaret);
        float caretX = this->offsetOf(mCaret);
        if (caretX < mScroll)
        {
            mScroll = caretX;
        }
        else if (caretX + 1.0f > mScroll + content.size.x)
        {
            mScroll = caretX + 1.0f - content.size.x;
        }
        float widest = 0.0f;
        for (const TextLine& item : lines)
        {
            float width = this->advanceBetween(text, item.begin, item.end);
            if (width > widest)
            {
                widest = width;
            }
        }
        float maxScroll = widest > content.size.x ? widest - content.size.x : 0.0f;
        if (mScroll > maxScroll)
        {
            mScroll = maxScroll;
        }
        if (mScroll < 0.0f)
        {
            mScroll = 0.0f;
        }

        UIFont* font = this->activeFont();
        if (font == nullptr)
        {
            mScrollY = 0.0f;
            return;
        }
        float lineH = this->lineBox(font);
        float caretY = (float)line * lineH;
        if (caretY < mScrollY)
        {
            mScrollY = caretY;
        }
        else if (caretY + lineH > mScrollY + content.size.y)
        {
            mScrollY = caretY + lineH - content.size.y;
        }
        float totalH = (float)lines.size() * lineH;
        float maxScrollY = totalH > content.size.y ? totalH - content.size.y : 0.0f;
        if (mScrollY > maxScrollY)
        {
            mScrollY = maxScrollY;
        }
        if (mScrollY < 0.0f)
        {
            mScrollY = 0.0f;
        }
    }

    size_t UIText::indexAt(float x, float y) const
    {
        UIFont* font = this->activeFont();
        Rect content = this->contentRect();
        if (multiline)
        {
            if (font == nullptr)
            {
                return 0;
            }
            std::vector<TextLine> lines = splitLines(text);
            float lineH = this->lineBox(font);
            float localY = y - content.origin.y + mScrollY;
            int line = 0;
            if (lineH > 0.0f && localY >= lineH)
            {
                line = (int)floorf(localY / lineH);
            }
            if (line < 0)
            {
                line = 0;
            }
            if (line >= (int)lines.size())
            {
                line = (int)lines.size() - 1;
            }
            float localX = x - content.origin.x + mScroll;
            const TextLine& item = lines[(size_t)line];
            return this->indexOnLine(text, item.begin, item.end, localX);
        }
        if (font == nullptr || text.isEmpty())
        {
            return 0;
        }
        float size = this->fontSize();
        float scale = 1.0f;
        float ascender = 0.0f;
        float descender = 0.0f;
        font->drawMetrics(size, scale, ascender, descender);
        float local = x - content.origin.x + mScroll;
        if (local <= 0.0f)
        {
            return 0;
        }
        float width = 0.0f;
        size_t i = 0;
        while (i < text.length())
        {
            size_t before = i;
            uint32_t codepoint = 0;
            if (!UIFont::nextUtf8(text.cstr(), text.length(), i, codepoint))
            {
                break;
            }
            float advance = font->glyphSized(codepoint, size).advance * scale;
            if (local < width + advance * 0.5f)
            {
                return before;
            }
            width += advance;
        }
        return text.length();
    }

    void UIText::initEditingDefaults()
    {
        if (mEditingDefaultsApplied)
        {
            return;
        }
        focusable = true;
        pickable = true;
        mEditingDefaultsApplied = true;
    }

    void UIText::setText(const String& value)
    {
        if (!editable)
        {
            text = value;
            layout();
            return;
        }
        String next = this->sanitize(value);
        if (maxLength > 0 && codepointCount(next) > maxLength)
        {
            next = codepointPrefix(next, maxLength);
        }
        size_t end = next.length();
        this->assignText(next, end, end, true);
    }

    void UIText::layout()
    {
        if (!visible)
        {
            return;
        }
        if (editable)
        {
            clampCaret();
            return;
        }
        layoutReadOnly();
    }

    void UIText::layoutReadOnly()
    {
        UIFont* font = UIFont::find(style.fontPath);
        if (font == nullptr || !font->isOpen())
        {
            return;
        }
        mShown = text;
        Vector2 measured = font->measure(text, style.fontSize);
        float width = measured.x;
        float height = measured.y;
        if (maxWidth > 0.0f && width > maxWidth + 0.5f)
        {
            mShown = font->cut(text, style.fontSize, maxWidth);
            width = font->measure(mShown, style.fontSize).x;
            if (width > maxWidth)
            {
                width = maxWidth;
            }
        }
        this->resize(Vector2(floorf(width + 0.5f), floorf(height + 0.5f)));
    }

    void UIText::render(UIPrimitive& primitive)
    {
        if (!visible)
        {
            return;
        }
        if (editable)
        {
            renderEditable(primitive);
            return;
        }
        renderReadOnly(primitive);
    }

    void UIText::renderReadOnly(UIPrimitive& primitive)
    {
        UIFont* font = UIFont::find(style.fontPath);
        if (font == nullptr || !font->isOpen())
        {
            return;
        }

        Matrix3 localToScreen = matrixLocalToScreen();
        float scale = 1.0f;
        float ascender = 0.0f;
        float descender = 0.0f;
        font->drawMetrics(style.fontSize, scale, ascender, descender);
        float baseline = floorf(ascender + 0.5f);
        float cursorX = floorf(0.5f);
        const String& shown = mShown.isEmpty() && !text.isEmpty() ? text : mShown;
        size_t index = 0;
        while (index < shown.length())
        {
            uint32_t codepoint = 0;
            if (!UIFont::nextUtf8(shown.cstr(), shown.length(), index, codepoint))
            {
                continue;
            }
            const UIFontGlyph& g = font->glyphSized(codepoint, style.fontSize);
            if (g.uv.size.x > 0.0f && g.uv.size.y > 0.0f)
            {
                float destX = floorf(cursorX + g.bearingX * scale + 0.5f);
                float destY = floorf(baseline - g.bearingY * scale + 0.5f);
                float destW = (float)(int)(g.width * scale + 0.5f);
                float destH = (float)(int)(g.height * scale + 0.5f);
                Rect dest(destX, destY, destW, destH);
                primitive.addQuad(localToScreen, dest, g.uv, style.color);
            }
            cursorX += g.advance * scale;
        }

        UIWidget::render(primitive);
    }

    void UIText::renderEditable(UIPrimitive& primitive)
    {
        Matrix3 localToScreen = matrixLocalToScreen();
        this->clampCaret();
        this->ensureCaretVisible();
        Color bg = isHovered() ? hoverFill : background;
        primitive.addQuad(localToScreen, Rect(0.0f, 0.0f, shape.size.x, shape.size.y), UIFont::solidUV(), bg);
        if (isFocused())
        {
            this->drawBorder(primitive, localToScreen);
        }
        Rect content = this->contentRect();
        UIFont* font = this->activeFont();
        if (font != nullptr && content.size.x > 0.0f && content.size.y > 0.0f)
        {
            if (!text.isEmpty())
            {
                this->drawSelection(primitive, localToScreen, content);
                Color color = style.color.a > 0.0f ? style.color : caret.color;
                this->drawGlyphRun(primitive, localToScreen, text, color, content, mScroll);
            }
            else if (!placeholder.isEmpty())
            {
                this->drawGlyphRun(primitive, localToScreen, placeholder, placeholderStyle.color, content, 0.0f);
            }
            this->drawCaret(primitive, localToScreen, content);
        }
        UIWidget::render(primitive);
    }

    void UIText::drawBorder(UIPrimitive& primitive, const Matrix3& localToScreen) const
    {
        UIStroke::border(primitive, localToScreen, Rect(0.0f, 0.0f, shape.size.x, shape.size.y), border);
    }

    void UIText::drawSelection(UIPrimitive& primitive, const Matrix3& localToScreen, const Rect& content) const
    {
        if (!this->hasSelection())
        {
            return;
        }
        size_t a = Math::min_s(mAnchor, mCaret);
        size_t b = Math::max_s(mAnchor, mCaret);
        if (multiline)
        {
            UIFont* font = this->activeFont();
            if (font == nullptr)
            {
                return;
            }
            std::vector<TextLine> lines = splitLines(text);
            float lineH = this->lineBox(font);
            float right = content.origin.x + content.size.x;
            float bottom = content.origin.y + content.size.y;
            for (size_t i = 0; i < lines.size(); ++i)
            {
                size_t begin = lines[i].begin;
                size_t end = lines[i].end;
                if (b <= begin || a > end)
                {
                    continue;
                }
                size_t sel0 = a > begin ? a : begin;
                if (sel0 > end)
                {
                    continue;
                }
                bool throughBreak = i + 1 < lines.size() && b > end;
                size_t sel1 = b < end ? b : end;
                float x0 = content.origin.x + this->advanceBetween(text, begin, sel0) - mScroll;
                float x1 = throughBreak ? right : content.origin.x + this->advanceBetween(text, begin, sel1) - mScroll;
                if (x0 < content.origin.x)
                {
                    x0 = content.origin.x;
                }
                if (x1 > right)
                {
                    x1 = right;
                }
                if (x1 <= x0)
                {
                    continue;
                }
                float y0 = content.origin.y + (float)i * lineH - mScrollY;
                float h = lineH;
                float uvPos = 0.0f;
                float uvSize = 1.0f;
                if (!clipSpan(y0, h, uvPos, uvSize, content.origin.y, bottom))
                {
                    continue;
                }
                primitive.addQuad(localToScreen, Rect(snap(x0), snap(y0), snap(x1) - snap(x0), h), UIFont::solidUV(), selection);
            }
            return;
        }
        float x0 = content.origin.x + this->offsetOf(a) - mScroll;
        float x1 = content.origin.x + this->offsetOf(b) - mScroll;
        if (x0 < content.origin.x)
        {
            x0 = content.origin.x;
        }
        if (x1 > content.origin.x + content.size.x)
        {
            x1 = content.origin.x + content.size.x;
        }
        if (x1 <= x0)
        {
            return;
        }
        float top = content.origin.y;
        float height = content.size.y;
        float baseline = 0.0f;
        this->textBand(content, top, height, baseline);
        primitive.addQuad(localToScreen, Rect(snap(x0), snap(top), snap(x1) - snap(x0), height), UIFont::solidUV(), selection);
    }

    void UIText::drawGlyphRun(UIPrimitive& primitive, const Matrix3& localToScreen, const String& value, const Color& color, const Rect& content, float scroll) const
    {
        UIFont* font = this->activeFont();
        if (font == nullptr)
        {
            return;
        }
        if (!multiline)
        {
            float top = 0.0f;
            float height = 0.0f;
            float baseline = 0.0f;
            this->textBand(content, top, height, baseline);
            this->paintRange(primitive, localToScreen, value, 0, value.length(), color, content, baseline, scroll);
            return;
        }
        float scale = 1.0f;
        float ascender = 0.0f;
        float descender = 0.0f;
        this->textMetrics(scale, ascender, descender);
        (void)scale;
        (void)descender;
        std::vector<TextLine> lines = splitLines(value);
        float lineH = this->lineBox(font);
        float bottom = content.origin.y + content.size.y;
        for (size_t i = 0; i < lines.size(); ++i)
        {
            float top = content.origin.y - mScrollY + (float)i * lineH;
            if (top + lineH <= content.origin.y || top >= bottom)
            {
                continue;
            }
            float baseline = top + ascender;
            this->paintRange(primitive, localToScreen, value, lines[i].begin, lines[i].end, color, content, baseline, scroll);
        }
    }

    void UIText::paintRange(UIPrimitive& primitive, const Matrix3& localToScreen, const String& value, size_t begin, size_t end, const Color& color, const Rect& content, float baseline, float scrollX) const
    {
        UIFont* font = this->activeFont();
        if (font == nullptr || begin >= end)
        {
            return;
        }
        if (end > value.length())
        {
            end = value.length();
        }
        float size = this->fontSize();
        float scale = 1.0f;
        float metricsAscender = 0.0f;
        float metricsDescender = 0.0f;
        font->drawMetrics(size, scale, metricsAscender, metricsDescender);
        (void)metricsAscender;
        (void)metricsDescender;
        float cursorX = snap(content.origin.x - scrollX);
        float right = content.origin.x + content.size.x;
        size_t index = begin;
        while (index < end)
        {
            uint32_t codepoint = 0;
            if (!UIFont::nextUtf8(value.cstr(), value.length(), index, codepoint) || index > end)
            {
                continue;
            }
            const UIFontGlyph& g = font->glyphSized(codepoint, size);
            float advance = g.advance * scale;
            if (g.uv.size.x > 0.0f && g.uv.size.y > 0.0f)
            {
                float destX = cursorX + g.bearingX * scale;
                float destY = baseline - g.bearingY * scale;
                float destW = g.width * scale;
                float destH = g.height * scale;
                float u = g.uv.origin.x;
                float v = g.uv.origin.y;
                float uw = g.uv.size.x;
                float uh = g.uv.size.y;
                bool visibleX = clipSpan(destX, destW, u, uw, content.origin.x, right);
                bool visibleY = clipSpan(destY, destH, v, uh, content.origin.y, content.origin.y + content.size.y);
                if (visibleX && visibleY)
                {
                    primitive.addQuad(localToScreen, Rect(snap(destX), snap(destY), destW, destH), Rect(u, v, uw, uh), color);
                }
            }
            cursorX += advance;
        }
    }

    void UIText::drawCaret(UIPrimitive& primitive, const Matrix3& localToScreen, const Rect& content) const
    {
        if (!isFocused())
        {
            return;
        }
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - mCaretBlinkAnchor).count();
        constexpr int64_t kCaretBlinkMs = 530;
        if (((elapsed / kCaretBlinkMs) % 2) != 0)
        {
            return;
        }
        if (multiline)
        {
            UIFont* font = this->activeFont();
            if (font == nullptr)
            {
                return;
            }
            std::vector<TextLine> lines = splitLines(text);
            size_t line = lineOf(lines, mCaret);
            float lineH = this->lineBox(font);
            float x = snap(content.origin.x + this->offsetOf(mCaret) - mScroll);
            if (x < content.origin.x || x >= content.origin.x + content.size.x)
            {
                return;
            }
            float y = content.origin.y + (float)line * lineH - mScrollY;
            float h = lineH;
            float uvPos = 0.0f;
            float uvSize = 1.0f;
            if (!clipSpan(y, h, uvPos, uvSize, content.origin.y, content.origin.y + content.size.y))
            {
                return;
            }
            primitive.addQuad(localToScreen, Rect(x, snap(y), 1.0f, h), UIFont::solidUV(), caret.color);
            return;
        }
        float x = snap(content.origin.x + this->offsetOf(mCaret) - mScroll);
        if (x < content.origin.x || x >= content.origin.x + content.size.x)
        {
            return;
        }
        float top = content.origin.y;
        float height = content.size.y;
        float baseline = 0.0f;
        this->textBand(content, top, height, baseline);
        primitive.addQuad(localToScreen, Rect(x, snap(top), 1.0f, height), UIFont::solidUV(), caret.color);
    }

    bool UIText::handlePointerPress(const UIPointerEvent& event)
    {
        if (!editable)
        {
            return UIWidget::handlePointerPress(event);
        }

        mPointerSelecting = true;
        mCaretPlaced = false;
        bool handled = UIWidget::handlePointerPress(event);
        Vector2 position = this->screenToParentPivot(event.position);
        Vector2 local = shape.pivotToLocal(position);
        size_t index = this->indexAt(local.x, local.y);
        mPreferredX = -1.0f;
        mAnchor = index;
        mCaret = index;
        mCaretPlaced = true;
        this->ensureCaretVisible();
        this->resetCaretBlink();
        return handled;
    }

    bool UIText::handlePointerMove(const UIPointerEvent& event)
    {
        if (!editable)
        {
            return UIWidget::handlePointerMove(event);
        }

        Vector2 position = this->screenToParentPivot(event.position);
        bool handled = UIWidget::handlePointerMove(event);
        if (!isPressed() || !mPointerSelecting)
        {
            return handled;
        }
        Vector2 local = shape.pivotToLocal(position);
        size_t index = this->indexAt(local.x, local.y);
        mPreferredX = -1.0f;
        if (!mCaretPlaced)
        {
            mAnchor = index;
            mCaretPlaced = true;
        }
        mCaret = index;
        this->ensureCaretVisible();
        this->resetCaretBlink();
        return true;
    }

    bool UIText::handlePointerRelease(const UIPointerEvent& event)
    {
        if (!editable)
        {
            return UIWidget::handlePointerRelease(event);
        }

        mPointerSelecting = false;
        mCaretPlaced = false;
        return UIWidget::handlePointerRelease(event);
    }

    bool UIText::handleKeyChar(uint32_t character)
    {
        if (!editable)
        {
            return UIWidget::handleKeyChar(character);
        }

        if (!readOnly && character >= 32 && character != 127)
        {
            this->insertText(UIFont::encodeUtf8(character));
        }
        return UIWidget::handleKeyChar(character);
    }

    bool UIText::handleKeyPress(const UIKeyEvent& event)
    {
        if (!editable)
        {
            return UIWidget::handleKeyPress(event);
        }

        if (event.key == UIKeyCode::Escape)
        {
            return false;
        }
        const UIKeyCode key = event.key;
        const bool ctrl = event.ctrl;
        const bool shift = event.shift;
        bool handled = true;
        switch (key)
        {
        case UIKeyCode::Backspace:
            this->deleteCaret(true);
            break;
        case UIKeyCode::Delete:
            this->deleteCaret(false);
            break;
        case UIKeyCode::Left:
            this->moveCaretBy(-1, shift);
            break;
        case UIKeyCode::Right:
            this->moveCaretBy(1, shift);
            break;
        case UIKeyCode::Up:
            this->moveCaretVertically(-1, shift);
            break;
        case UIKeyCode::Down:
            this->moveCaretVertically(1, shift);
            break;
        case UIKeyCode::Home:
            if (multiline && !ctrl)
            {
                std::vector<TextLine> lines = splitLines(text);
                this->moveCaret(lines[lineOf(lines, mCaret)].begin, shift);
            }
            else
            {
                this->moveCaret(0, shift);
            }
            break;
        case UIKeyCode::End:
            if (multiline && !ctrl)
            {
                std::vector<TextLine> lines = splitLines(text);
                this->moveCaret(lines[lineOf(lines, mCaret)].end, shift);
            }
            else
            {
                this->moveCaret(text.length(), shift);
            }
            break;
        case UIKeyCode::Enter:
            if (multiline && !ctrl)
            {
                this->insertText("\n");
            }
            else if (onSubmit)
            {
                onSubmit(text);
            }
            break;
        case UIKeyCode::A:
            if (ctrl)
            {
                mAnchor = 0;
                mCaret = text.length();
                mPreferredX = -1.0f;
                this->ensureCaretVisible();
                this->resetCaretBlink();
            }
            else
            {
                handled = false;
            }
            break;
        case UIKeyCode::C:
            if (ctrl && writeClipboard && this->hasSelection())
            {
                writeClipboard(this->selectedText());
            }
            else
            {
                handled = false;
            }
            break;
        case UIKeyCode::X:
            if (ctrl && writeClipboard && this->hasSelection())
            {
                writeClipboard(this->selectedText());
                this->insertText(String());
            }
            else
            {
                handled = false;
            }
            break;
        case UIKeyCode::V:
            if (ctrl && readClipboard)
            {
                this->insertText(readClipboard());
            }
            else
            {
                handled = false;
            }
            break;
        default:
            handled = false;
            break;
        }
        return handled || UIWidget::handleKeyPress(event);
    }
}
