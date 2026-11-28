#ifndef _EOKAS_ROSE_AXION_UIKIT_H_
#define _EOKAS_ROSE_AXION_UIKIT_H_

#include "./Theme.h"
#include "UI/Main.h"

#include <functional>
#include <vector>

namespace eokas::RoseAxion {

    void setBox(UIWidget& widget, const Rect& box);
    void setBox(const std::shared_ptr<UIWidget>& widget, const Rect& box);
    void placeOnOverlay(UIWidget& overlay, UIWidget& widget, const Rect& screen, bool below = false);
    void placePopup(UIWidget& overlay, UIWidget& menu, const Rect& anchor);
    String fileTitleFromPath(const String& path);
    void styleText(UIText& text, const String& font, float size, const Color& color);

    std::shared_ptr<UIText> makeTextField();
    void styleRoseInputField(
        UIText& field,
        float scale,
        float fontPx,
        const String& fontPath,
        const Color& fill,
        const Color& ink,
        const std::function<void(const String&)>& writeClipboard,
        const std::function<String()>& readClipboard);

    std::shared_ptr<UIText> makeText(const String& value, const String& font, float size, const Color& color, float width, float height);
    std::shared_ptr<UIButton> makeButton(const String& label, const String& font, float size, float minWidth, float minHeight, const Color& fill, const Color& ink);
    std::shared_ptr<UIButton> makeDangerButton(const String& label, const String& font, float size, float minWidth, float minHeight);
    std::shared_ptr<UIButton> makeMoreButton(const String& font, float size, float width, float height, const Color& ink);
    std::shared_ptr<UITag> makeChip(const String& label, const String& font, float size, const Color& fill, const Color& ink);
    std::shared_ptr<UIWidget> makeRule(float width, const Color& color);
    void fillSurface(UIWidget& widget, const Color& color);
    std::shared_ptr<UIWidget> makeSplit(float length, bool vertical);
    void styleDropdown(UIDropdown& drop, const String& font, float size);
    void stylePopupMenu(UIMenu& menu, float scale = 1.0f);
    void styleMenuItem(UIMenuItem& item, const String& font, float size, float scale = 1.0f);
    void styleMenuBarItem(UIMenuItem& item, const String& font, float size, const Color& barBg);

    std::shared_ptr<UIButton> makePrimaryButton(const String& label, const String& font, float size, float minWidth, float minHeight);
    std::shared_ptr<UIButton> makeSecondaryButton(const String& label, const String& font, float size, float minWidth, float minHeight);

    void bindCommitOnFocusLoss(
        UIWidget& widget,
        const std::function<bool()>& isRebuilding,
        const std::function<void()>& commit);

    constexpr float kTitleLgPx = 24.0f;
    constexpr float kTitleMdPx = 18.0f;
    constexpr float kBodyPx = 12.0f;

    constexpr float kRoseNavSidePad = 6.0f;
    constexpr float kRoseNavMarkW = 3.0f;
    constexpr float kRoseOutlinerHeaderH = 36.0f;
    constexpr float kRoseOutlinerMinW = 160.0f;
    constexpr float kRoseOutlinerDefaultW = 240.0f;
    constexpr float kRoseOutlinerEditorMinW = 80.0f;
    constexpr float kRosePaneGrip = 6.0f;
    constexpr float kRoseContentInset = 14.0f;
    constexpr float kRoseEditorNameMaxPx = 300.0f;
    constexpr float kRoseEditorRowBtnPx = 26.0f;

    inline float titleLgPx(float scale) { return kTitleLgPx * scale; }
    inline float titleMdPx(float scale) { return kTitleMdPx * scale; }
    inline float bodyPx(float scale) { return kBodyPx * scale; }
    inline float menuFontPx(float scale) { return bodyPx(scale); }

    void warmupRoseAxionFont(eokas::UIFont& font, float scale);

    class PaintPanel : public UIWidget
    {
    public:
        Color tl;
        Color tr;
        Color br;
        Color bl;
        Color accent;
        float accentW = 0.0f;
        Color underline;
        float underlineH = 0.0f;
        Color hair;
        bool framed = false;
        bool hoverLift = false;

        struct Orb
        {
            float x = 0.0f;
            float y = 0.0f;
            float r = 0.0f;
            Color color;
            float phase = 0.0f;
            bool pulse = false;
        };
        std::vector<Orb> orbs;

        PaintPanel();
        void fill(const Color& color);
        void fill(const Color& top, const Color& bottom);
        void render(UIPrimitive& primitive) override;

    private:
        void addDisc(UIPrimitive& primitive, float cx, float cy, float radius, const Color& color);
        void addGlow(UIPrimitive& primitive, const Orb& orb, float alphaScale);
    };

    enum class RoseCardFill
    {
        Paper,
        Raised,
    };

    struct RoseCardStyle
    {
        RoseCardFill fill = RoseCardFill::Paper;
        bool framed = true;
        bool hoverLift = false;
        float accentW = 0.0f;
        Color accent = Color(0.0f, 0.0f, 0.0f, 0.0f);
        bool rowDivider = false;
        float rowDividerH = 1.0f;
    };

    void applyRoseCard(PaintPanel& panel, const RoseTheme& t, const RoseCardStyle& style);
    void styleRoseListRow(PaintPanel& row, const RoseTheme& t, bool selected, float scale, bool hoverLift = true);
    std::shared_ptr<PaintPanel> makeRoseCard(const RoseTheme& t, const RoseCardStyle& style);

    struct RoseChartBar
    {
        String label;
        float value = 0.0f;
        Color color;
        std::function<void()> onActivate;
    };

    struct RoseChartSlice
    {
        String label;
        float value = 0.0f;
        Color color;
    };

    class RoseHBarChart : public UIWidget
    {
    public:
        std::vector<RoseChartBar> bars;
        float labelWidth = 96.0f;
        float rowHeight = 26.0f;
        float rowGap = 6.0f;
        float pad = 4.0f;
        Color track;
        Color ink;
        String font;
        float fontSize = 12.0f;

        RoseHBarChart();
        void layout() override;
        void render(UIPrimitive& primitive) override;
        bool handleClick(float screenX, float screenY) override;

    private:
        float valueMax() const;
        int rowAtY(float localY) const;
    };

    class RoseDonutChart : public UIWidget
    {
    public:
        std::vector<RoseChartSlice> slices;
        float ringThickness = 12.0f;
        Color emptyColor;
        std::function<void()> onActivate;

        RoseDonutChart();
        void render(UIPrimitive& primitive) override;
        bool handleClick(float screenX, float screenY) override;

    private:
        void addArcRing(UIPrimitive& primitive, float cx, float cy, float rOuter, float rInner, float a0, float a1, const Color& color) const;
    };

    struct RoseEditorRowWidths
    {
        float nameW = 0.0f;
        float auxW = 0.0f;
        float btnW = 0.0f;
        float gap = 0.0f;
    };

    RoseEditorRowWidths fitRoseEditorRowWidths(float innerW, float scale, float auxNominal, float btnNominal);
    void pinRoseToolButton(UIButton& button, float width, float height);
    std::shared_ptr<UIButton> makeRoseRowUpButton(const String& font, float size, float btnW, float height);
    std::shared_ptr<UIButton> makeRoseRowDownButton(const String& font, float size, float btnW, float height);
    std::shared_ptr<UIButton> makeRoseRowDeleteButton(const String& font, float size, float btnW, float height);

}

#endif
