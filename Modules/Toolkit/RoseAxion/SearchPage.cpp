#include "./SearchPage.h"
#include "./Theme.h"
#include "./UiKit.h"

#include "UI/Main.h"

namespace eokas::RoseAxion {

    void RoseSearchPage::bind(const Host& host)
    {
        mHost = host;
    }

    void RoseSearchPage::rebuild()
    {
        this->detachChildren();
        const RoseTheme& t = theme();
        fillSurface(*this, t.voidBg);
        this->shape.pivot = Vector2(0.0f, 0.0f);
        const float s = hostScale(mHost.scale);
        const float pad = 28.0f * s;
        auto title = makeText("Search", mHost.font, titleLgPx(s), t.ink, 400.0f * s, 28.0f * s);
        title->layout();
        setBox(title, Rect(pad, pad, title->shape.size.x, title->shape.size.y));
        this->attachChild(title);
        auto sub = makeText("Full-text search across instances and schemas is coming in a later release.", mHost.font, bodyPx(s), t.mute, 560.0f * s, 20.0f * s);
        sub->layout();
        setBox(sub, Rect(pad, pad + title->shape.size.y + 8.0f * s, sub->shape.size.x, sub->shape.size.y));
        this->attachChild(sub);
    }

    void RoseSearchPage::layout()
    {
        if (!visible)
        {
            return;
        }
        UIWidget::layout();
    }

}