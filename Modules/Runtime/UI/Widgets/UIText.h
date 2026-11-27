#ifndef _EOKAS_UI_TEXT_H_
#define _EOKAS_UI_TEXT_H_

#include "../Core/UIWidget.h"
#include <chrono>
#include <functional>

namespace eokas
{
    class UIFont;

    class UIText : public UIWidget
    {
    public:
        static constexpr float kDefaultFontSize = 16.0f;

        UIText()
        {
            pickable = false;
            style.fontSize = kDefaultFontSize;
            color.a = 0.0f;
            mCaretBlinkAnchor = std::chrono::steady_clock::now();
        }

        bool editable = false;
        String text;
        UITextStyle style;
        float maxWidth = 0.0f;

        String placeholder;
        float paddingX = 8.0f;
        float paddingY = 6.0f;
        size_t maxLength = 0;
        bool readOnly = false;
        bool multiline = false;
        Color background { Color(0.14f, 0.15f, 0.18f, 1.0f) };
        Color hoverFill { Color(0.20f, 0.22f, 0.28f, 1.0f) };
        UIStrokeStyle border { Color(0.32f, 0.44f, 0.68f, 1.0f) };
        UITextStyle placeholderStyle { {}, 16.0f, Color(0.55f, 0.58f, 0.64f, 1.0f) };
        UIStrokeStyle caret { Color(0.92f, 0.92f, 0.94f, 1.0f) };
        Color selection { Color(0.32f, 0.44f, 0.68f, 1.0f) };
        std::function<void(const String&)> onValueChanged;
        std::function<void(const String&)> onSubmit;
        std::function<void(const String&)> writeClipboard;
        std::function<String()> readClipboard;

        void setText(const String& value);
        void initEditingDefaults();

        void layout() override;
        void render(UIPrimitive& primitive) override;
        bool handlePointerPress(const UIPointerEvent& event) override;
        bool handlePointerMove(const UIPointerEvent& event) override;
        bool handlePointerRelease(const UIPointerEvent& event) override;
        bool handleKeyPress(const UIKeyEvent& event) override;
        bool handleKeyChar(uint32_t character) override;

    private:
        String mShown;
        bool mEditingDefaultsApplied = false;
        size_t mCaret = 0;
        size_t mAnchor = 0;
        float mScroll = 0.0f;
        float mScrollY = 0.0f;
        float mPreferredX = -1.0f;
        bool mPointerSelecting = false;
        bool mCaretPlaced = false;
        std::chrono::steady_clock::time_point mCaretBlinkAnchor;

        void layoutReadOnly();
        void renderReadOnly(UIPrimitive& primitive);
        void renderEditable(UIPrimitive& primitive);

        UIFont* activeFont() const;
        float fontSize() const;
        void textMetrics(float& scale, float& ascender, float& descender) const;
        void textBand(const Rect& content, float& top, float& height, float& baseline) const;
        float lineBox(UIFont* font) const;
        float advanceBetween(const String& value, size_t begin, size_t end) const;
        size_t indexOnLine(const String& value, size_t begin, size_t end, float localX) const;
        Rect contentRect() const;
        String sanitize(const String& value) const;
        bool hasSelection() const;
        String selectedText() const;
        void clampCaret();
        void assignText(const String& next, size_t caret, size_t anchor, bool notify);
        void insertText(const String& raw);
        void deleteCaret(bool backspace);
        void moveCaret(size_t index, bool shift);
        void moveCaretBy(int direction, bool shift);
        void moveCaretVertically(int direction, bool shift);
        size_t stepCodepoint(size_t index, int direction) const;
        void ensureCaretVisible();
        void resetCaretBlink();
        float offsetOf(size_t index) const;
        size_t indexAt(float x, float y) const;
        void drawBorder(UIPrimitive& primitive, const Matrix3& localToScreen) const;
        void drawSelection(UIPrimitive& primitive, const Matrix3& localToScreen, const Rect& content) const;
        void drawGlyphRun(UIPrimitive& primitive, const Matrix3& localToScreen, const String& value, const Color& color, const Rect& content, float scroll) const;
        void paintRange(UIPrimitive& primitive, const Matrix3& localToScreen, const String& value, size_t begin, size_t end, const Color& color, const Rect& content, float baseline, float scrollX) const;
        void drawCaret(UIPrimitive& primitive, const Matrix3& localToScreen, const Rect& content) const;
    };
}

#endif//_EOKAS_UI_TEXT_H_