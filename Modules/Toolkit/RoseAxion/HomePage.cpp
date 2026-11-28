#include "./BuildinSchema.h"
#include "./HomePage.h"
#include "./SchemaSelectDialog.h"
#include "./SchemaValue.h"
#include "./Theme.h"
#include "./UiKit.h"

#include "Rose/RoseLibrary.h"
#include "UI/Main.h"
#include "UI/Core/UIFont.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace eokas::RoseAxion {

    namespace {

        void addAmbientOrb(PaintPanel& panel, float x, float y, float r, const Color& color, float phase, bool pulse)
        {
            PaintPanel::Orb orb;
            orb.x = x;
            orb.y = y;
            orb.r = r;
            orb.color = color;
            orb.phase = phase;
            orb.pulse = pulse;
            panel.orbs.push_back(orb);
        }

        struct NameCount
        {
            String name;
            u32_t count = 0;
        };

        void bumpNameCount(std::vector<NameCount>& list, const String& name)
        {
            for (NameCount& entry : list)
            {
                if (entry.name == name)
                {
                    entry.count++;
                    return;
                }
            }
            NameCount entry;
            entry.name = name;
            entry.count = 1;
            list.push_back(entry);
        }

        void sortNameCountsDesc(std::vector<NameCount>& list)
        {
            std::sort(list.begin(), list.end(), [](const NameCount& a, const NameCount& b)
            {
                return a.count > b.count;
            });
        }

        u32_t firstInstanceWithSchema(const RoseDocument& doc, const String& schemaName)
        {
            const u32_t n = doc.instanceCount();
            for (u32_t i = 0; i < n; ++i)
            {
                if (doc.instanceSchemaName(i) == schemaName)
                {
                    return i;
                }
            }
            return UINT32_MAX;
        }

    }

    void RoseHomePage::bind(RoseDocument& doc, const Host& host)
    {
        mDoc = &doc;
        mHost = host;
    }

    void RoseHomePage::reset()
    {
        mKeepY = 0.0f;
        mBuiltWidth = 0.0f;
        mBuiltHeight = 0.0f;
        mPickSchemaForNewInstance = false;
        mBackdrop = nullptr;
        mView = nullptr;
        this->detachChildren();
    }

    void RoseHomePage::closeSchemaSelect()
    {
        if (mHost.overlay != nullptr)
        {
            closeSchemaSelectOnOverlay(*mHost.overlay);
        }
    }

    void RoseHomePage::openSchemaSelectIfNeeded()
    {
        if (mDoc == nullptr || mHost.overlay == nullptr || !mPickSchemaForNewInstance)
        {
            return;
        }
        UIWidget& overlay = *mHost.overlay;
        const float w = overlay.shape.size.x;
        const float h = overlay.shape.size.y;
        if (w < 1.0f || h < 1.0f)
        {
            return;
        }
        RoseSchemaSelectDialog::Host dlgHost;
        dlgHost.font = mHost.font;
        dlgHost.scale = mHost.scale;
        dlgHost.schemaNames = schemaSelectDialogNames(*mDoc);
        dlgHost.initialSelection = String::empty;
        dlgHost.requireSelection = true;
        dlgHost.onCancel = [this]()
        {
            mPickSchemaForNewInstance = false;
            this->closeSchemaSelect();
            this->notifyRebuild();
        };
        dlgHost.onConfirm = [this](const String& schemaName)
        {
            if (mDoc == nullptr)
            {
                return;
            }
            if (!mDoc->addInstance(schemaName))
            {
                return;
            }
            mPickSchemaForNewInstance = false;
            this->closeSchemaSelect();
            if (mDoc->selectInstance(mDoc->instanceCount() - 1))
            {
                this->goTo(EditorPage::Instance);
            }
            else
            {
                this->notifyRebuild();
            }
        };
        openSchemaSelectOnOverlay(overlay, w, h, dlgHost);
    }

    bool RoseHomePage::handleEscape()
    {
        if (mHost.overlay != nullptr && schemaSelectOpenOnOverlay(*mHost.overlay))
        {
            mPickSchemaForNewInstance = false;
            this->closeSchemaSelect();
            this->notifyRebuild();
            return true;
        }
        return false;
    }

    const String& RoseHomePage::font() const
    {
        return mHost.font;
    }

    float RoseHomePage::scale() const
    {
        return hostScale(mHost.scale);
    }

    void RoseHomePage::notifyRebuild()
    {
        if (mHost.requestRebuild)
        {
            mHost.requestRebuild();
        }
    }

    void RoseHomePage::goTo(EditorPage page)
    {
        if (mHost.selectPage)
        {
            mHost.selectPage(page);
        }
    }

    void RoseHomePage::addInstance()
    {
        if (mDoc == nullptr)
        {
            return;
        }
        if (mHost.overlay == nullptr)
        {
            return;
        }
        mPickSchemaForNewInstance = true;
        this->notifyRebuild();
    }

    void RoseHomePage::openInstanceAt(u32_t index)
    {
        if (mHost.openInstance)
        {
            mHost.openInstance(index);
        }
    }

    void RoseHomePage::openSchemaAt(u32_t index)
    {
        if (mHost.openSchema)
        {
            mHost.openSchema(index);
        }
    }

    String RoseHomePage::documentTitle() const
    {
        if (mDoc == nullptr || !mDoc->isOpen())
        {
            return "RoseAxion";
        }
        return fileTitleFromPath(mDoc->path());
    }

    String RoseHomePage::documentSubtitle() const
    {
        if (mDoc == nullptr || !mDoc->isOpen())
        {
            return String::empty;
        }
        if (mDoc->path().isEmpty())
        {
            return "Library not yet saved to disk";
        }
        return mDoc->path();
    }

    bool RoseHomePage::handleWheel(float screenX, float screenY, float deltaX, float deltaY)
    {
        if (mView != nullptr)
        {
            return mView->handleWheel(screenX, screenY, deltaX, deltaY);
        }
        return false;
    }

    void RoseHomePage::layout()
    {
        if (!visible)
        {
            return;
        }
        const float w = shape.size.x;
        const float h = shape.size.y;
        if (mDoc != nullptr && mDoc->isOpen() && mView != nullptr && mBuiltWidth > 0.0f
            && (std::abs(w - mBuiltWidth) > 1.0f || std::abs(h - mBuiltHeight) > 1.0f))
        {
            mKeepY = mView->scrollY();
            this->rebuild();
            return;
        }
        if (mBackdrop != nullptr)
        {
            setBox(*mBackdrop, Rect(0.0f, 0.0f, w, h));
        }
        if (mView != nullptr)
        {
            setBox(*mView, Rect(0.0f, 0.0f, w, h));
            mView->layout();
        }
        UIWidget::layout();
    }

    void RoseHomePage::rebuild()
    {
        this->closeSchemaSelect();
        if (mView != nullptr)
        {
            mKeepY = mView->scrollY();
        }
        this->detachChildren();
        mBackdrop = nullptr;
        mView = nullptr;
        const RoseTheme& t = theme();
        this->color = t.voidBg;
        this->shape.pivot = Vector2(0.0f, 0.0f);
        if (mDoc == nullptr || !mDoc->isOpen())
        {
            return;
        }

        const float s = this->scale();
        const float fontPx = bodyPx(s);
        const float smallPx = bodyPx(s);
        const float titlePx = titleMdPx(s);
        const float heroTitlePx = titleLgPx(s);
        const float inset = kRoseContentInset * s;
        const float gap = 10.0f * s;
        const float sectionGap = 20.0f * s;
        const Color ink = t.ink;
        const Color mute = t.mute;
        const Color cyan = t.accentBright;
        const Color violet = t.secondary;
        const Color primary = t.accent;
        const Color clear(0.0f, 0.0f, 0.0f, 0.0f);
        const String& fontPath = this->font();
        const float width = shape.size.x;
        const float height = shape.size.y;
        const float colX = inset;
        float innerW = width - inset * 2.0f;
        if (innerW < 80.0f * s)
        {
            innerW = 80.0f * s;
        }

        auto backdrop = std::make_shared<PaintPanel>();
        backdrop->fill(t.voidBg);
        addAmbientOrb(*backdrop, width * 0.88f, height * 0.12f, 140.0f * s, t.orbA, 0.0f, t.glow);
        addAmbientOrb(*backdrop, width * 0.10f, height * 0.82f, 110.0f * s, t.orbB, 1.7f, t.glow);
        if (t.orbC.a > 0.001f)
        {
            addAmbientOrb(*backdrop, width * 0.52f, height * 0.48f, 180.0f * s, t.orbC, 2.4f, false);
        }
        setBox(backdrop, Rect(0.0f, 0.0f, width, height));
        this->attachChild(backdrop);
        mBackdrop = backdrop.get();

        auto view = std::make_shared<UIView>();
        view->shape.pivot = Vector2(0.0f, 0.0f);
        view->pickable = true;
        view->color = clear;
        setBox(view, Rect(0.0f, 0.0f, width, height));

        auto content = std::make_shared<UIWidget>();
        content->shape.pivot = Vector2(0.0f, 0.0f);
        content->pickable = false;
        content->color = clear;

        const u32_t instanceCount = mDoc->instanceCount();
        const u32_t schemaCount = mDoc->userSchemaCount();
        float cursorY = 0.0f;

        auto sectionHeader = [&](const String& titleText, const String& aside, std::function<void()> asideAction)
        {
            auto head = std::make_shared<UIWidget>();
            head->pickable = false;
            head->color = clear;
            head->shape.pivot = Vector2(0.0f, 0.0f);
            auto heading = makeText(titleText, fontPath, titlePx, ink, innerW * 0.65f, 24.0f * s);
            heading->layout();
            setBox(heading, Rect(0.0f, 0.0f, heading->shape.size.x, heading->shape.size.y));
            head->attachChild(heading);
            float headH = heading->shape.size.y;
            if (!aside.isEmpty())
            {
                auto link = makeText(aside, fontPath, smallPx, t.url, innerW * 0.35f, 20.0f * s);
                link->pickable = true;
                link->onClick = std::move(asideAction);
                link->layout();
                setBox(link, Rect(innerW - link->shape.size.x, (headH - link->shape.size.y) * 0.5f, link->shape.size.x, link->shape.size.y));
                head->attachChild(link);
            }
            setBox(head, Rect(colX, cursorY, innerW, headH));
            content->attachChild(head);
            cursorY += headH + 10.0f * s;
        };

        auto stateChip = mDoc->dirty()
            ? makeChip("Unsaved", fontPath, smallPx, withAlpha(t.warn, t.washAlpha), t.warn)
            : (mDoc->path().isEmpty()
                ? makeChip("Unsaved to disk", fontPath, smallPx, withAlpha(cyan, t.washAlpha), cyan)
                : makeChip("Saved", fontPath, smallPx, withAlpha(primary, t.washAlpha), primary));
        stateChip->pickable = false;
        stateChip->layout();
        const float chipReserve = stateChip->shape.size.x + 8.0f * s;

        String libraryName = this->documentTitle();
        const float titleW = innerW > chipReserve ? innerW - chipReserve : innerW;
        auto title = makeText(libraryName, fontPath, heroTitlePx, ink, titleW, 44.0f * s);
        title->layout();

        String subtitle = this->documentSubtitle();
        if (subtitle.isEmpty())
        {
            subtitle = "This library has not been written to a file yet.";
        }
        auto sub = makeText(subtitle, fontPath, smallPx, mute, innerW, 36.0f * s);
        sub->layout();

        auto btnNew = makePrimaryButton("New instance", fontPath, fontPx, 116.0f * s, 36.0f * s);
        btnNew->onClick = [this]() { this->addInstance(); };
        auto btnSchemas = makeSecondaryButton("Schema designer", fontPath, fontPx, 124.0f * s, 36.0f * s);
        btnSchemas->onClick = [this]() { this->goTo(EditorPage::Schemas); };
        auto heroActions = std::make_shared<UIList>();
        heroActions->direction = UIDirection::Horizontal;
        heroActions->padding = 0.0f;
        heroActions->spacing = 10.0f * s;
        heroActions->centerCross = true;
        heroActions->color = clear;
        heroActions->shape.pivot = Vector2(0.0f, 0.0f);
        heroActions->attachChild(btnNew);
        heroActions->attachChild(btnSchemas);
        setBox(heroActions, Rect(0.0f, 0.0f, 0.0f, 0.0f));
        heroActions->layout();

        float y = inset;
        setBox(stateChip, Rect(colX + innerW - stateChip->shape.size.x, y, stateChip->shape.size.x, stateChip->shape.size.y));
        content->attachChild(stateChip);
        setBox(title, Rect(colX, y, title->shape.size.x, title->shape.size.y));
        content->attachChild(title);
        y += title->shape.size.y + 8.0f * s;
        setBox(sub, Rect(colX, y, sub->shape.size.x, sub->shape.size.y));
        content->attachChild(sub);
        y += sub->shape.size.y + 12.0f * s;
        setBox(heroActions, Rect(colX, y, heroActions->shape.size.x, heroActions->shape.size.y));
        content->attachChild(heroActions);
        y += heroActions->shape.size.y + sectionGap;

        u32_t structCount = 0;
        u32_t listCount = 0;
        u32_t optionsCount = 0;
        for (u32_t i = 0; i < schemaCount; ++i)
        {
            switch (mDoc->schemaKind(i))
            {
            case RoseSchemaKind::Struct:
                structCount++;
                break;
            case RoseSchemaKind::List:
                listCount++;
                break;
            case RoseSchemaKind::Options:
                optionsCount++;
                break;
            default:
                break;
            }
        }

        cursorY = y;

        const u32_t buildinCount = buildinSchemaCount();
        const u32_t registryCount = static_cast<u32_t>(mDoc->librarySchemaNames().size());
        String libInternalName = mDoc->libraryName();
        if (libInternalName.isEmpty())
        {
            libInternalName = "—";
        }

        sectionHeader("Library overview", String::empty, []() {});

        RoseCardStyle overviewStyle;
        overviewStyle.fill = RoseCardFill::Paper;
        overviewStyle.framed = true;
        auto overview = makeRoseCard(t, overviewStyle);
        overview->pickable = false;
        overview->tl = t.sectionTop;
        overview->tr = t.sectionTop;
        overview->bl = t.sectionBottom;
        overview->br = t.sectionBottom;

        const float ovPad = 16.0f * s;
        const float metaKeyW = 124.0f * s;
        const float metaRowH = 22.0f * s;
        auto overviewBody = std::make_shared<UIWidget>();
        overviewBody->pickable = false;
        overviewBody->color = clear;
        overviewBody->shape.pivot = Vector2(0.0f, 0.0f);

        auto addMetaRow = [&](float& rowY, const String& key, const String& value)
        {
            auto keyText = makeText(key, fontPath, smallPx, mute, metaKeyW, metaRowH);
            keyText->layout();
            setBox(keyText, Rect(ovPad, rowY, keyText->shape.size.x, keyText->shape.size.y));
            overviewBody->attachChild(keyText);
            const float valueW = innerW - ovPad * 2.0f - metaKeyW - 8.0f * s;
            auto valueText = makeText(value, fontPath, smallPx, ink, valueW, metaRowH * 1.5f);
            valueText->layout();
            setBox(valueText, Rect(ovPad + metaKeyW + 8.0f * s, rowY, valueText->shape.size.x, valueText->shape.size.y));
            overviewBody->attachChild(valueText);
            rowY += metaRowH + 6.0f * s;
        };

        float metaY = ovPad;
        String formatInfo = String::format(
            "Rose v%d  ·  binary %s  ·  source %s",
            RoseLibrary::version,
            RoseLibrary::binaryFileExt.cstr(),
            RoseLibrary::sourceFileExt.cstr());
        addMetaRow(metaY, "Format", formatInfo);
        addMetaRow(metaY, "Library id", libInternalName);
        addMetaRow(
            metaY,
            "Type registry",
            String::format("%u built-in  ·  %u custom  ·  %u assignable", buildinCount, schemaCount, registryCount));
        addMetaRow(
            metaY,
            "Schema mix",
            String::format("Struct %u  ·  List %u  ·  Options %u", structCount, listCount, optionsCount));
        addMetaRow(metaY, "Root instances", String::format("%u", instanceCount));
        if (mDoc->path().isEmpty())
        {
            addMetaRow(metaY, "File", "Not saved to disk");
        }
        else
        {
            addMetaRow(metaY, "File", mDoc->path());
        }
        if (mDoc->loadedLibraryBytes() > 0)
        {
            addMetaRow(
                metaY,
                "On disk",
                String::format("%.2f KB", static_cast<double>(mDoc->loadedLibraryBytes()) / 1024.0));
        }
        String persistence = mDoc->dirty()
            ? "Modified — save to update file"
            : (mDoc->path().isEmpty() ? "In memory only" : "Matches last save");
        addMetaRow(metaY, "Persistence", persistence);

        const float overviewH = metaY + ovPad;
        setBox(overviewBody, Rect(0.0f, 0.0f, innerW, overviewH));
        overview->attachChild(overviewBody);
        setBox(overview, Rect(colX, cursorY, innerW, overviewH));
        content->attachChild(overview);
        cursorY += overviewH + 16.0f * s;

        const float tileGap = 10.0f * s;
        const bool kpiFourAcross = innerW >= 480.0f * s;
        const int kpiCols = kpiFourAcross ? 4 : 2;
        const float tileW = (innerW - tileGap * static_cast<float>(kpiCols - 1)) / static_cast<float>(kpiCols);
        const float statFontPx = 22.0f * s;

        auto makeKpiTile = [&](const String& metric, const String& caption, const Color& accent) -> std::shared_ptr<PaintPanel>
        {
            RoseCardStyle kpiStyle;
            kpiStyle.fill = RoseCardFill::Raised;
            kpiStyle.framed = true;
            kpiStyle.accentW = 3.0f * s;
            kpiStyle.accent = accent;
            auto tile = makeRoseCard(t, kpiStyle);
            tile->pickable = false;
            const float tilePad = 12.0f * s;
            auto captionText = makeText(caption, fontPath, smallPx, mute, tileW - tilePad * 2.0f, 18.0f * s);
            captionText->layout();
            setBox(captionText, Rect(tilePad, tilePad, captionText->shape.size.x, captionText->shape.size.y));
            tile->attachChild(captionText);
            auto metricText = makeText(metric, fontPath, statFontPx, ink, tileW - tilePad * 2.0f, 30.0f * s);
            metricText->layout();
            setBox(
                metricText,
                Rect(tilePad, tilePad + captionText->shape.size.y + 4.0f * s, metricText->shape.size.x, metricText->shape.size.y));
            tile->attachChild(metricText);
            const float tileH = tilePad * 2.0f + captionText->shape.size.y + 4.0f * s + metricText->shape.size.y;
            setBox(tile, Rect(0.0f, 0.0f, tileW, tileH));
            return tile;
        };

        String sizeMetric = mDoc->loadedLibraryBytes() > 0
            ? String::format("%.1f", static_cast<double>(mDoc->loadedLibraryBytes()) / 1024.0)
            : String("—");
        const char* sizeCaption = mDoc->loadedLibraryBytes() > 0 ? "KB on disk" : "File size";

        auto kpiTiles = std::make_shared<UIList>();
        kpiTiles->direction = kpiFourAcross ? UIDirection::Horizontal : UIDirection::Vertical;
        kpiTiles->padding = 0.0f;
        kpiTiles->spacing = tileGap;
        kpiTiles->color = clear;
        kpiTiles->shape.pivot = Vector2(0.0f, 0.0f);
        auto addKpiRow = [&](const std::shared_ptr<PaintPanel>& a, const std::shared_ptr<PaintPanel>& b)
        {
            auto row = std::make_shared<UIList>();
            row->direction = UIDirection::Horizontal;
            row->padding = 0.0f;
            row->spacing = tileGap;
            row->color = clear;
            row->shape.pivot = Vector2(0.0f, 0.0f);
            setBox(row, Rect(0.0f, 0.0f, innerW, 0.0f));
            row->attachChild(a);
            row->attachChild(b);
            row->layout();
            kpiTiles->attachChild(row);
        };
        auto t0 = makeKpiTile(String::format("%u", instanceCount), "Instances", cyan);
        auto t1 = makeKpiTile(String::format("%u", schemaCount), "Custom schemas", primary);
        auto t2 = makeKpiTile(String::format("%u", registryCount), "Assignable types", violet);
        auto t3 = makeKpiTile(sizeMetric, sizeCaption, t.accentBright);
        if (kpiFourAcross)
        {
            kpiTiles->attachChild(t0);
            kpiTiles->attachChild(t1);
            kpiTiles->attachChild(t2);
            kpiTiles->attachChild(t3);
        }
        else
        {
            addKpiRow(t0, t1);
            addKpiRow(t2, t3);
        }
        setBox(kpiTiles, Rect(colX, cursorY, innerW, 0.0f));
        kpiTiles->layout();
        content->attachChild(kpiTiles);
        cursorY += kpiTiles->shape.size.y + sectionGap;

        auto analyticsRule = makeRule(innerW, t.hair);
        setBox(analyticsRule, Rect(colX, cursorY, innerW, 1.0f));
        content->attachChild(analyticsRule);
        cursorY += sectionGap;

        sectionHeader("Analytics", String::empty, []() {});

        std::vector<NameCount> bySchema;
        for (u32_t i = 0; i < instanceCount; ++i)
        {
            bumpNameCount(bySchema, mDoc->instanceSchemaName(i));
        }
        sortNameCountsDesc(bySchema);
        constexpr u32_t kMaxChartRows = 6;

        struct SchemaWeight
        {
            u32_t index = 0;
            u32_t weight = 0;
        };
        std::vector<SchemaWeight> schemaWeights;
        schemaWeights.reserve(schemaCount);
        for (u32_t i = 0; i < schemaCount; ++i)
        {
            SchemaWeight entry;
            entry.index = i;
            entry.weight = mDoc->schemaMetricValue(i);
            schemaWeights.push_back(entry);
        }
        std::sort(schemaWeights.begin(), schemaWeights.end(), [](const SchemaWeight& a, const SchemaWeight& b)
        {
            return a.weight > b.weight;
        });

        const float donutSize = 132.0f * s;
        const float chartBlockPad = 4.0f * s;
        const bool chartColumns = innerW >= donutSize * 2.0f + 200.0f * s;
        const float chartColW = chartColumns ? (innerW - gap) * 0.5f : innerW;
        const float chartsTopY = cursorY;

        auto localSectionHeader = [&](UIWidget& parent, float x, float& localY, float colWidth, const String& titleText, const String& aside, std::function<void()> asideAction)
        {
            auto head = std::make_shared<UIWidget>();
            head->pickable = false;
            head->color = clear;
            head->shape.pivot = Vector2(0.0f, 0.0f);
            auto heading = makeText(titleText, fontPath, titlePx, ink, colWidth * 0.65f, 24.0f * s);
            heading->layout();
            setBox(heading, Rect(0.0f, 0.0f, heading->shape.size.x, heading->shape.size.y));
            head->attachChild(heading);
            float headH = heading->shape.size.y;
            if (!aside.isEmpty())
            {
                auto link = makeText(aside, fontPath, smallPx, t.url, colWidth * 0.35f, 20.0f * s);
                link->pickable = true;
                link->onClick = std::move(asideAction);
                link->layout();
                setBox(link, Rect(colWidth - link->shape.size.x, (headH - link->shape.size.y) * 0.5f, link->shape.size.x, link->shape.size.y));
                head->attachChild(link);
            }
            setBox(head, Rect(x, localY, colWidth, headH));
            parent.attachChild(head);
            localY += headH + 10.0f * s;
        };

        if (!chartColumns)
        {
            sectionHeader(
                "Schema types",
                schemaCount > 0 ? "Open designer" : String::empty,
                [this]() { this->goTo(EditorPage::Schemas); });
        }

        float blockY = chartColumns ? chartsTopY : cursorY;
        float blockH = donutSize + chartBlockPad * 2.0f;

        auto donut = std::make_shared<RoseDonutChart>();
        donut->ringThickness = 14.0f * s;
        donut->emptyColor = withAlpha(t.mute, 0.35f);
        donut->onActivate = [this]() { this->goTo(EditorPage::Schemas); };
        if (structCount > 0)
        {
            RoseChartSlice slice;
            slice.label = "Struct";
            slice.value = (float)structCount;
            slice.color = cyan;
            donut->slices.push_back(slice);
        }
        if (listCount > 0)
        {
            RoseChartSlice slice;
            slice.label = "List";
            slice.value = (float)listCount;
            slice.color = primary;
            donut->slices.push_back(slice);
        }
        if (optionsCount > 0)
        {
            RoseChartSlice slice;
            slice.label = "Options";
            slice.value = (float)optionsCount;
            slice.color = violet;
            donut->slices.push_back(slice);
        }
        setBox(donut, Rect(chartBlockPad, chartBlockPad, donutSize, donutSize));
        donut->layout();

        auto legend = std::make_shared<UIWidget>();
        legend->pickable = false;
        legend->color = clear;
        legend->shape.pivot = Vector2(0.0f, 0.0f);
        float legY = 0.0f;
        auto addLegendRow = [&](const char* label, u32_t count, const Color& color)
        {
            auto swatch = std::make_shared<UIWidget>();
            swatch->pickable = false;
            swatch->color = color;
            setBox(swatch, Rect(0.0f, legY + 3.0f * s, 10.0f * s, 10.0f * s));
            legend->attachChild(swatch);
            String line = String::format("%s  %u", label, count);
            auto row = makeText(line, fontPath, smallPx, ink, 160.0f * s, 18.0f * s);
            row->layout();
            setBox(row, Rect(16.0f * s, legY, row->shape.size.x, row->shape.size.y));
            legend->attachChild(row);
            legY += 20.0f * s;
        };
        if (schemaCount == 0)
        {
            auto hint = makeText("No custom schemas yet", fontPath, smallPx, mute, 180.0f * s, 32.0f * s);
            hint->layout();
            setBox(hint, Rect(0.0f, legY, hint->shape.size.x, hint->shape.size.y));
            legend->attachChild(hint);
            legY += hint->shape.size.y;
        }
        else
        {
            addLegendRow("Struct", structCount, cyan);
            addLegendRow("List", listCount, primary);
            addLegendRow("Options", optionsCount, violet);
        }

        auto typeBlock = std::make_shared<UIWidget>();
        typeBlock->pickable = false;
        typeBlock->color = clear;
        typeBlock->shape.pivot = Vector2(0.0f, 0.0f);
        float legendW = chartColW - donutSize - 22.0f * s;
        if (legendW < 80.0f * s)
        {
            legendW = 80.0f * s;
        }
        setBox(legend, Rect(donutSize + 18.0f * s, chartBlockPad, legendW, legY));
        typeBlock->attachChild(donut);
        typeBlock->attachChild(legend);
        if (legY + chartBlockPad * 2.0f > blockH)
        {
            blockH = legY + chartBlockPad * 2.0f;
        }
        float typeBlockY = blockY;
        if (chartColumns)
        {
            float colHeadY = chartsTopY;
            localSectionHeader(
                *content,
                colX,
                colHeadY,
                chartColW,
                "Schema types",
                schemaCount > 0 ? "Designer" : String::empty,
                [this]() { this->goTo(EditorPage::Schemas); });
            typeBlockY = colHeadY;
        }
        setBox(typeBlock, Rect(colX, typeBlockY, chartColW, blockH));
        content->attachChild(typeBlock);

        auto instanceChart = std::make_shared<RoseHBarChart>();
        instanceChart->font = fontPath;
        instanceChart->fontSize = smallPx;
        instanceChart->ink = ink;
        instanceChart->track = withAlpha(t.mute, 0.20f);
        instanceChart->labelWidth = chartColumns ? 88.0f * s : 108.0f * s;
        if (instanceChart->labelWidth > chartColW * 0.45f)
        {
            instanceChart->labelWidth = chartColW * 0.45f;
        }
        instanceChart->rowHeight = 26.0f * s;
        u32_t rows = 0;
        for (const NameCount& entry : bySchema)
        {
            if (rows >= kMaxChartRows)
            {
                break;
            }
            RoseChartBar bar;
            bar.label = schemaLabel(entry.name);
            bar.value = (float)entry.count;
            bar.color = cyan;
            String schemaRaw = entry.name;
            bar.onActivate = [this, schemaRaw]()
            {
                u32_t index = firstInstanceWithSchema(*mDoc, schemaRaw);
                if (index != UINT32_MAX)
                {
                    this->openInstanceAt(index);
                }
                else
                {
                    this->goTo(EditorPage::Instance);
                }
            };
            instanceChart->bars.push_back(bar);
            rows++;
        }

        if (chartColumns)
        {
            float rightX = colX + chartColW + gap;
            float rightHeadY = chartsTopY;
            localSectionHeader(
                *content,
                rightX,
                rightHeadY,
                chartColW,
                "Instances by schema",
                instanceCount > 0 ? "Open list" : String::empty,
                [this]() { this->goTo(EditorPage::Instance); });
            setBox(instanceChart, Rect(rightX, rightHeadY, chartColW, 0.0f));
            instanceChart->layout();
            content->attachChild(instanceChart);
            const float leftBottom = typeBlockY + blockH;
            const float rightBottom = rightHeadY + instanceChart->shape.size.y;
            cursorY = (leftBottom > rightBottom ? leftBottom : rightBottom) + sectionGap;
        }
        else
        {
            cursorY = typeBlockY + blockH + sectionGap;
            sectionHeader(
                "Instances by schema",
                instanceCount > 0 ? "Open list" : String::empty,
                [this]() { this->goTo(EditorPage::Instance); });
            setBox(instanceChart, Rect(colX, cursorY, innerW, 0.0f));
            instanceChart->layout();
            content->attachChild(instanceChart);
            cursorY += instanceChart->shape.size.y + sectionGap;
        }

        sectionHeader("Schema footprint", schemaCount > 0 ? "Open designer" : String::empty, [this]() { this->goTo(EditorPage::Schemas); });

        auto footprint = std::make_shared<RoseHBarChart>();
        footprint->font = fontPath;
        footprint->fontSize = smallPx;
        footprint->ink = ink;
        footprint->track = withAlpha(t.mute, 0.20f);
        footprint->labelWidth = 120.0f * s;
        footprint->rowHeight = 26.0f * s;
        u32_t frows = 0;
        for (const SchemaWeight& entry : schemaWeights)
        {
            if (frows >= kMaxChartRows)
            {
                break;
            }
            RoseChartBar bar;
            bar.label = mDoc->schemaName(entry.index);
            bar.value = (float)entry.weight;
            const RoseSchemaKind kind = mDoc->schemaKind(entry.index);
            bar.color = kind == RoseSchemaKind::Struct ? cyan : (kind == RoseSchemaKind::List ? primary : violet);
            u32_t schemaIndex = entry.index;
            bar.onActivate = [this, schemaIndex]() { this->openSchemaAt(schemaIndex); };
            footprint->bars.push_back(bar);
            frows++;
        }
        setBox(footprint, Rect(colX, cursorY, innerW, 0.0f));
        footprint->layout();
        content->attachChild(footprint);
        cursorY += footprint->shape.size.y;

        if (instanceCount == 0)
        {
            cursorY += 12.0f * s;
            auto createFirst = makeSecondaryButton("Create first instance", fontPath, fontPx, 168.0f * s, 34.0f * s);
            createFirst->onClick = [this]() { this->addInstance(); };
            setBox(createFirst, Rect(colX, cursorY, createFirst->shape.size.x, createFirst->shape.size.y));
            content->attachChild(createFirst);
            cursorY += createFirst->shape.size.y;
        }

        cursorY += inset;
        setBox(content, Rect(0.0f, 0.0f, width, cursorY));
        view->addChild(content);
        view->setScroll(0.0f, mKeepY);
        view->layout();
        this->attachChild(view);
        mView = view.get();
        mBuiltWidth = width;
        mBuiltHeight = height;
        this->layout();
        this->openSchemaSelectIfNeeded();
    }

}
