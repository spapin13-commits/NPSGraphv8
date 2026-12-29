#include "main.hpp"
#include "ModConfig.hpp"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"

#include "GlobalNamespace/AudioTimeSyncController.hpp"
#include "GlobalNamespace/BeatmapObjectSpawnController.hpp"
#include "GlobalNamespace/IReadonlyBeatmapData.hpp"
#include "GlobalNamespace/NoteData.hpp"
#include "GlobalNamespace/BeatmapDataItem.hpp"

#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Canvas.hpp"
#include "UnityEngine/RenderMode.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/UI/Image.hpp"
#include "UnityEngine/UI/Button.hpp"
#include "UnityEngine/XR/InputDevices.hpp"
#include "UnityEngine/XR/InputDevice.hpp"
#include "UnityEngine/XR/CommonUsages.hpp"
#include "UnityEngine/XR/XRNode.hpp"
#include "TMPro/TextMeshProUGUI.hpp"

#include <vector>
#include <cmath>
#include <algorithm>

using namespace GlobalNamespace;
using namespace UnityEngine;
using namespace UnityEngine::UI;

static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};

static GameObject* chartRoot = nullptr;
static RectTransform* dotRect = nullptr;
static Image* bgImage = nullptr;
static Image* lockIconImage = nullptr;

static std::vector<float> npsBuckets;
static float maxNpsValue = 8.0f;
static float songTotalLength = 120.0f;
static bool inMenuPreviewMode = false;
static float menuPreviewTime = 0.0f;
static bool lastRenderedWholeSong = true;
static float lastRenderedTimeSlice = -1.0f;

void ApplySnapPreset(int snapIndex) {
    if (snapIndex == 0) {
        getModConfig().PosX.SetValue(0.0f);
        getModConfig().PosY.SetValue(2.15f);
        getModConfig().PosZ.SetValue(2.8f);
        getModConfig().RotX.SetValue(-12.0f);
        getModConfig().RotY.SetValue(0.0f);
    } else if (snapIndex == 1) {
        getModConfig().PosX.SetValue(0.0f);
        getModConfig().PosY.SetValue(0.65f);
        getModConfig().PosZ.SetValue(2.6f);
        getModConfig().RotX.SetValue(18.0f);
        getModConfig().RotY.SetValue(0.0f);
    } else if (snapIndex == 2) {
        getModConfig().PosX.SetValue(-1.35f);
        getModConfig().PosY.SetValue(1.45f);
        getModConfig().PosZ.SetValue(2.5f);
        getModConfig().RotX.SetValue(0.0f);
        getModConfig().RotY.SetValue(-26.0f);
    } else if (snapIndex == 3) {
        getModConfig().PosX.SetValue(1.35f);
        getModConfig().PosY.SetValue(1.45f);
        getModConfig().PosZ.SetValue(2.5f);
        getModConfig().RotX.SetValue(0.0f);
        getModConfig().RotY.SetValue(26.0f);
    }
}

void ApplyBuiltInTheme(int themeIndex) {
    if (themeIndex == 0) {
        getModConfig().LineColor.SetValue(Color(0.0f, 1.0f, 0.4f, 1.0f));
        getModConfig().PeakColor.SetValue(Color(0.45f, 1.0f, 0.72f, 1.0f));
        getModConfig().DotColor.SetValue(Color(0.0f, 1.0f, 0.4f, 1.0f));
        getModConfig().ShowBackground.SetValue(false);
    } else if (themeIndex == 1) {
        getModConfig().LineColor.SetValue(Color(1.0f, 0.16f, 0.52f, 1.0f));
        getModConfig().PeakColor.SetValue(Color(1.0f, 0.55f, 0.78f, 1.0f));
        getModConfig().DotColor.SetValue(Color(0.0f, 1.0f, 1.0f, 1.0f));
        getModConfig().ShowBackground.SetValue(false);
    } else if (themeIndex == 2) {
        getModConfig().LineColor.SetValue(Color(0.0f, 0.9f, 1.0f, 1.0f));
        getModConfig().PeakColor.SetValue(Color(1.0f, 0.84f, 0.0f, 1.0f));
        getModConfig().DotColor.SetValue(Color(1.0f, 0.84f, 0.0f, 1.0f));
        getModConfig().ShowBackground.SetValue(true);
    } else if (themeIndex == 3) {
        getModConfig().LineColor.SetValue(Color(1.0f, 1.0f, 1.0f, 1.0f));
        getModConfig().PeakColor.SetValue(Color(0.22f, 0.74f, 0.97f, 1.0f));
        getModConfig().DotColor.SetValue(Color(0.22f, 0.74f, 0.97f, 1.0f));
        getModConfig().ShowBackground.SetValue(false);
    }
}

void RebuildChartVisuals(bool isMenuPreview, float currentSongTime = 0.0f) {
    if (chartRoot != nullptr) {
        Object::Destroy(chartRoot);
        chartRoot = nullptr;
    }
    inMenuPreviewMode = isMenuPreview;
    if (!getModConfig().Enabled.GetValue() && !isMenuPreview) return;

    bool wholeSong = getModConfig().ShowWholeSong.GetValue();
    lastRenderedWholeSong = wholeSong;
    lastRenderedTimeSlice = currentSongTime;

    chartRoot = GameObject::New_ctor("NPSChart_WorldCanvas");
    auto* canvas = chartRoot->AddComponent<Canvas*>();
    canvas->set_renderMode(RenderMode::WorldSpace);

    auto* rootRect = chartRoot->GetComponent<RectTransform*>();
    float w = getModConfig().GraphWidth.GetValue();
    float h = getModConfig().GraphHeight.GetValue();
    rootRect->set_sizeDelta(Vector2(w, h));

    float s = getModConfig().Scale.GetValue() * 0.0025f;
    chartRoot->get_transform()->set_localScale(Vector3(s, s, s));

    if (isMenuPreview) {
        chartRoot->get_transform()->set_position(Vector3(-1.15f, 1.55f, 2.35f));
        chartRoot->get_transform()->set_eulerAngles(Vector3(0.0f, -22.0f, 0.0f));
    } else {
        chartRoot->get_transform()->set_position(Vector3(
            getModConfig().PosX.GetValue(),
            getModConfig().PosY.GetValue(),
            getModConfig().PosZ.GetValue()
        ));
        chartRoot->get_transform()->set_eulerAngles(Vector3(
            getModConfig().RotX.GetValue(),
            getModConfig().RotY.GetValue(),
            0.0f
        ));
    }

    float masterAlpha = getModConfig().OverallOpacity.GetValue();

    auto* bgObj = GameObject::New_ctor("BackgroundPanel");
    bgObj->get_transform()->SetParent(chartRoot->get_transform(), false);
    bgImage = bgObj->AddComponent<Image*>();
    auto* bgRect = bgObj->GetComponent<RectTransform*>();
    bgRect->set_sizeDelta(Vector2(w + 16.0f, h + 16.0f));
    Color bgCol = getModConfig().BackgroundColor.GetValue();
    bgCol.a = getModConfig().ShowBackground.GetValue()
        ? (getModConfig().BackgroundOpacity.GetValue() * masterAlpha)
        : 0.0f;
    bgImage->set_color(bgCol);

    std::vector<float> fullPts = npsBuckets;
    float totalLen = songTotalLength;
    if (fullPts.size() < 2 || isMenuPreview) {
        fullPts = {1.5f, 3.2f, 2.8f, 5.4f, 4.1f, 7.8f, 4.6f, 6.2f, 3.0f, 8.0f, 4.4f, 5.1f, 2.2f, 6.5f, 3.8f, 7.2f, 2.9f, 5.8f, 4.0f, 6.9f, 2.5f, 7.6f, 4.2f, 6.0f, 1.8f};
        maxNpsValue = 8.0f;
        totalLen = 120.0f;
    }

    std::vector<float> visiblePts;
    float dotNormalizedX = 0.0f;
    float dotNps = fullPts[0];

    if (wholeSong) {
        visiblePts = fullPts;
        float t = std::clamp(currentSongTime / std::max(1.0f, totalLen), 0.0f, 1.0f);
        dotNormalizedX = t;
        float exactIdx = t * static_cast<float>(fullPts.size() - 1);
        size_t i0 = static_cast<size_t>(std::floor(exactIdx));
        size_t i1 = std::min(fullPts.size() - 1, i0 + 1);
        float frac = exactIdx - static_cast<float>(i0);
        dotNps = fullPts[i0] + (fullPts[i1] - fullPts[i0]) * frac;
    } else {
        float winSec = std::max(5.0f, getModConfig().ScrollWindowSeconds.GetValue());
        float halfWinFrac = (winSec * 0.5f) / std::max(1.0f, totalLen);
        float centerFrac = std::clamp(currentSongTime / std::max(1.0f, totalLen), 0.0f, 1.0f);
        float startFrac = std::clamp(centerFrac - halfWinFrac, 0.0f, std::max(0.0f, 1.0f - halfWinFrac * 2.0f));
        float endFrac = std::min(1.0f, startFrac + halfWinFrac * 2.0f);

        size_t startIdx = static_cast<size_t>(std::floor(startFrac * (fullPts.size() - 1)));
        size_t endIdx = static_cast<size_t>(std::ceil(endFrac * (fullPts.size() - 1)));
        if (endIdx <= startIdx + 1) endIdx = std::min(fullPts.size() - 1, startIdx + 2);

        for (size_t idx = startIdx; idx <= endIdx && idx < fullPts.size(); ++idx) {
            visiblePts.push_back(fullPts[idx]);
        }
        dotNormalizedX = std::clamp((centerFrac - startFrac) / std::max(0.001f, endFrac - startFrac), 0.0f, 1.0f);
        float exactIdx = centerFrac * static_cast<float>(fullPts.size() - 1);
        size_t i0 = static_cast<size_t>(std::floor(exactIdx));
        size_t i1 = std::min(fullPts.size() - 1, i0 + 1);
        float frac = exactIdx - static_cast<float>(i0);
        dotNps = fullPts[i0] + (fullPts[i1] - fullPts[i0]) * frac;
    }

    float ceilingNps = std::max(2.0f, std::ceil(maxNpsValue / 2.0f) * 2.0f);

    if (getModConfig().ShowGridLines.GetValue()) {
        for (int v = 0; v <= static_cast<int>(ceilingNps); v += 2) {
            float normY = static_cast<float>(v) / ceilingNps;
            float yPos = -h * 0.5f + normY * h;
            auto* gridObj = GameObject::New_ctor("GridLine");
            gridObj->get_transform()->SetParent(chartRoot->get_transform(), false);
            auto* gImg = gridObj->AddComponent<Image*>();
            Color gc = getModConfig().LineColor.GetValue();
            gc.a = 0.14f * masterAlpha;
            gImg->set_color(gc);
            auto* gRect = gridObj->GetComponent<RectTransform*>();
            gRect->set_sizeDelta(Vector2(w, 1.0f));
            gRect->set_anchoredPosition(Vector2(0.0f, yPos));
        }
    }

    if (getModConfig().ShowNpsScaleLabels.GetValue()) {
        for (int v = 0; v <= static_cast<int>(ceilingNps); v += 2) {
            float normY = static_cast<float>(v) / ceilingNps;
            float yPos = -h * 0.5f + normY * h;
            auto* txt = BSML::Lite::CreateText(rootRect, std::to_string(v), Vector2(-w * 0.5f - 18.0f, yPos), Vector2(28.0f, 16.0f));
            txt->set_fontSize(10.0f);
            Color tc = getModConfig().ScaleTextColor.GetValue();
            tc.a *= masterAlpha;
            txt->set_color(tc);
        }
    }

    int style = getModConfig().GraphStyle.GetValue();
    float thickness = getModConfig().LineThickness.GetValue();
    Color baseLineCol = getModConfig().LineColor.GetValue();
    Color peakLineCol = getModConfig().PeakColor.GetValue();
    baseLineCol.a *= masterAlpha;
    peakLineCol.a *= masterAlpha;

    size_t count = visiblePts.size();
    for (size_t i = 0; i < count; ++i) {
        float x0 = -w * 0.5f + (static_cast<float>(i) / static_cast<float>(count - 1)) * w;
        float y0 = -h * 0.5f + (visiblePts[i] / ceilingNps) * h;
        bool isPeak = getModConfig().HighlightPeaks.GetValue() && (visiblePts[i] >= ceilingNps * 0.75f);

        if (style == 1) {
            float barH = std::max(2.0f, (visiblePts[i] / ceilingNps) * h);
            float barW = std::max(2.0f, (w / static_cast<float>(count)) * 0.72f);
            auto* barObj = GameObject::New_ctor("NPSBar");
            barObj->get_transform()->SetParent(chartRoot->get_transform(), false);
            auto* img = barObj->AddComponent<Image*>();
            img->set_color(isPeak ? peakLineCol : baseLineCol);
            auto* r = barObj->GetComponent<RectTransform*>();
            r->set_sizeDelta(Vector2(barW, barH));
            r->set_anchoredPosition(Vector2(x0, -h * 0.5f + barH * 0.5f));
        } else if (i + 1 < count) {
            float x1 = -w * 0.5f + (static_cast<float>(i + 1) / static_cast<float>(count - 1)) * w;
            float y1 = -h * 0.5f + (visiblePts[i + 1] / ceilingNps) * h;
            float dx = x1 - x0;
            float dy = y1 - y0;
            float dist = std::sqrt(dx * dx + dy * dy);
            float angleDeg = std::atan2(dy, dx) * (180.0f / 3.14159265f);

            auto* segObj = GameObject::New_ctor("WireSegment");
            segObj->get_transform()->SetParent(chartRoot->get_transform(), false);
            auto* img = segObj->AddComponent<Image*>();
            img->set_color(isPeak ? peakLineCol : baseLineCol);
            auto* r = segObj->GetComponent<RectTransform*>();
            r->set_sizeDelta(Vector2(dist + thickness * 0.4f, thickness));
            r->set_anchoredPosition(Vector2((x0 + x1) * 0.5f, (y0 + y1) * 0.5f));
            r->set_localEulerAngles(Vector3(0.0f, 0.0f, angleDeg));
        }
    }

    auto* dotObj = GameObject::New_ctor("ProgressDot");
    dotObj->get_transform()->SetParent(chartRoot->get_transform(), false);
    auto* dImg = dotObj->AddComponent<Image*>();
    Color dc = getModConfig().DotColor.GetValue();
    dc.a *= masterAlpha;
    dImg->set_color(dc);
    dotRect = dotObj->GetComponent<RectTransform*>();
    dotRect->set_sizeDelta(Vector2(thickness * 3.0f, thickness * 3.0f));
    dotRect->set_anchoredPosition(Vector2(-w * 0.5f + dotNormalizedX * w, -h * 0.5f + (dotNps / ceilingNps) * h));

    auto* lockBtn = BSML::Lite::CreateUIButton(rootRect, "", Vector2(-w * 0.5f + 10.0f, h * 0.5f + 12.0f), Vector2(18.0f, 18.0f), []() {
        bool nextLocked = !getModConfig().Locked.GetValue();
        getModConfig().Locked.SetValue(nextLocked);
        if (lockIconImage != nullptr) {
            lockIconImage->set_color(nextLocked ? Color(0.85f, 0.9f, 0.88f, 0.75f) : Color(0.0f, 1.0f, 0.4f, 1.0f));
        }
    });
    lockIconImage = lockBtn->GetComponentInChildren<Image*>();
    if (lockIconImage != nullptr) {
        lockIconImage->set_color(getModConfig().Locked.GetValue() ? Color(0.85f, 0.9f, 0.88f, 0.75f) : Color(0.0f, 1.0f, 0.4f, 1.0f));
    }
}

void DidActivate(HMUI::ViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    if (!firstActivation) {
        RebuildChartVisuals(true, menuPreviewTime);
        return;
    }

    auto* container = BSML::Lite::CreateScrollableSettingsContainer(self->get_transform());
    auto* parent = container->get_transform();

    BSML::Lite::CreateText(parent, "NPSChart — Live Preview & Layout Controls");

    BSML::Lite::CreateToggle(parent, "Enable NPSChart", getModConfig().Enabled.GetValue(), [](bool val) {
        getModConfig().Enabled.SetValue(val);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateToggle(parent, "Show Whole Song (Zoomed Out Overview)", getModConfig().ShowWholeSong.GetValue(), [](bool val) {
        getModConfig().ShowWholeSong.SetValue(val);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateSliderSetting(parent, "Graph Width (Squish <-> Stretch)", 10.0f, getModConfig().GraphWidth.GetValue(), 120.0f, 520.0f, [](float v) {
        getModConfig().GraphWidth.SetValue(v);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateSliderSetting(parent, "Graph Height", 10.0f, getModConfig().GraphHeight.GetValue(), 60.0f, 240.0f, [](float v) {
        getModConfig().GraphHeight.SetValue(v);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateSliderSetting(parent, "Zoomed Window Length (Sec)", 5.0f, getModConfig().ScrollWindowSeconds.GetValue(), 10.0f, 60.0f, [](float v) {
        getModConfig().ScrollWindowSeconds.SetValue(v);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateSliderSetting(parent, "Preview Song Scrub (Sec)", 5.0f, menuPreviewTime, 0.0f, 120.0f, [](float v) {
        menuPreviewTime = v;
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateToggle(parent, "Lock Chart Position (Top-Left Icon)", getModConfig().Locked.GetValue(), [](bool val) {
        getModConfig().Locked.SetValue(val);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateText(parent, "Quick HUD Position Snaps");
    auto* snapRow = BSML::Lite::CreateHorizontalLayoutGroup(parent);
    BSML::Lite::CreateUIButton(snapRow->get_transform(), "Snap Top", []() { ApplySnapPreset(0); RebuildChartVisuals(true, menuPreviewTime); });
    BSML::Lite::CreateUIButton(snapRow->get_transform(), "Snap Bottom", []() { ApplySnapPreset(1); RebuildChartVisuals(true, menuPreviewTime); });
    BSML::Lite::CreateUIButton(snapRow->get_transform(), "Snap Left", []() { ApplySnapPreset(2); RebuildChartVisuals(true, menuPreviewTime); });
    BSML::Lite::CreateUIButton(snapRow->get_transform(), "Snap Right", []() { ApplySnapPreset(3); RebuildChartVisuals(true, menuPreviewTime); });

    BSML::Lite::CreateText(parent, "Built-In Color Themes");
    auto* themeRow = BSML::Lite::CreateHorizontalLayoutGroup(parent);
    BSML::Lite::CreateUIButton(themeRow->get_transform(), "Emerald", []() { ApplyBuiltInTheme(0); RebuildChartVisuals(true, menuPreviewTime); });
    BSML::Lite::CreateUIButton(themeRow->get_transform(), "Neon Pink", []() { ApplyBuiltInTheme(1); RebuildChartVisuals(true, menuPreviewTime); });
    BSML::Lite::CreateUIButton(themeRow->get_transform(), "Cyber Cyan", []() { ApplyBuiltInTheme(2); RebuildChartVisuals(true, menuPreviewTime); });
    BSML::Lite::CreateUIButton(themeRow->get_transform(), "Minimal White", []() { ApplyBuiltInTheme(3); RebuildChartVisuals(true, menuPreviewTime); });

    BSML::Lite::CreateToggle(parent, "Show Background Panel", getModConfig().ShowBackground.GetValue(), [](bool val) {
        getModConfig().ShowBackground.SetValue(val);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateToggle(parent, "Show Tiny NPS Scale (By 2s)", getModConfig().ShowNpsScaleLabels.GetValue(), [](bool val) {
        getModConfig().ShowNpsScaleLabels.SetValue(val);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateToggle(parent, "Show Subtle Grid Lines (By 2s)", getModConfig().ShowGridLines.GetValue(), [](bool val) {
        getModConfig().ShowGridLines.SetValue(val);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateToggle(parent, "Highlight High NPS Peaks", getModConfig().HighlightPeaks.GetValue(), [](bool val) {
        getModConfig().HighlightPeaks.SetValue(val);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateColorPicker(parent, "Line / Bar Color", getModConfig().LineColor.GetValue(), [](Color c) {
        getModConfig().LineColor.SetValue(c);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateColorPicker(parent, "Peak Spike Color", getModConfig().PeakColor.GetValue(), [](Color c) {
        getModConfig().PeakColor.SetValue(c);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateColorPicker(parent, "Progress Dot Color", getModConfig().DotColor.GetValue(), [](Color c) {
        getModConfig().DotColor.SetValue(c);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateColorPicker(parent, "Background Panel Color", getModConfig().BackgroundColor.GetValue(), [](Color c) {
        getModConfig().BackgroundColor.SetValue(c);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateColorPicker(parent, "Tiny NPS Scale Text Color", getModConfig().ScaleTextColor.GetValue(), [](Color c) {
        getModConfig().ScaleTextColor.SetValue(c);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateSliderSetting(parent, "Overall Transparency", 0.05f, getModConfig().OverallOpacity.GetValue(), 0.1f, 1.0f, [](float v) {
        getModConfig().OverallOpacity.SetValue(v);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateSliderSetting(parent, "Background Opacity", 0.05f, getModConfig().BackgroundOpacity.GetValue(), 0.0f, 1.0f, [](float v) {
        getModConfig().BackgroundOpacity.SetValue(v);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateSliderSetting(parent, "Line Thickness", 0.25f, getModConfig().LineThickness.GetValue(), 1.0f, 6.0f, [](float v) {
        getModConfig().LineThickness.SetValue(v);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    BSML::Lite::CreateSliderSetting(parent, "Overall Scale", 0.05f, getModConfig().Scale.GetValue(), 0.4f, 2.2f, [](float v) {
        getModConfig().Scale.SetValue(v);
        RebuildChartVisuals(true, menuPreviewTime);
    });

    RebuildChartVisuals(true, menuPreviewTime);
}

void DidDeactivate(HMUI::ViewController* self, bool removedFromHierarchy, bool screenSystemDisabling) {
    if (chartRoot != nullptr) {
        Object::Destroy(chartRoot);
        chartRoot = nullptr;
    }
    inMenuPreviewMode = false;
}

MAKE_HOOK_MATCH(BeatmapObjectSpawnController_Start, &BeatmapObjectSpawnController::Start, void, BeatmapObjectSpawnController* self) {
    BeatmapObjectSpawnController_Start(self);
    npsBuckets.clear();
    maxNpsValue = 8.0f;
    songTotalLength = 120.0f;

    auto* beatmapData = self->_beatmapData;
    if (beatmapData != nullptr) {
        auto* items = beatmapData->get_allBeatmapDataItems();
        std::vector<float> noteTimes;
        if (items != nullptr) {
            auto* enumerator = items->GetEnumerator();
            while (enumerator->MoveNext()) {
                auto* item = enumerator->get_Current();
                auto* note = il2cpp_utils::try_cast<NoteData>(item).value_or(nullptr);
                if (note != nullptr && note->get_gameplayType() != NoteData::GameplayType::Bomb) {
                    noteTimes.push_back(note->get_time());
                }
            }
        }
        if (!noteTimes.empty()) {
            std::sort(noteTimes.begin(), noteTimes.end());
            songTotalLength = std::max(10.0f, noteTimes.back() + 2.0f);
            int bucketCount = std::clamp(static_cast<int>(std::ceil(songTotalLength / 2.0f)), 20, 120);
            float bucketDuration = songTotalLength / static_cast<float>(bucketCount);
            npsBuckets.assign(bucketCount, 0.0f);
            for (float nt : noteTimes) {
                int idx = std::clamp(static_cast<int>(nt / bucketDuration), 0, bucketCount - 1);
                npsBuckets[idx] += 1.0f / bucketDuration;
            }
            for (float v : npsBuckets) {
                if (v > maxNpsValue) maxNpsValue = v;
            }
        }
    }

    RebuildChartVisuals(false, 0.0f);
}

MAKE_HOOK_MATCH(AudioTimeSyncController_Update, &AudioTimeSyncController::Update, void, AudioTimeSyncController* self) {
    AudioTimeSyncController_Update(self);
    if (chartRoot == nullptr || dotRect == nullptr || npsBuckets.size() < 2 || inMenuPreviewMode) return;

    bool wholeSong = getModConfig().ShowWholeSong.GetValue();
    if (!wholeSong) {
        if (std::abs(self->songTime - lastRenderedTimeSlice) >= 0.25f || lastRenderedWholeSong != wholeSong) {
            RebuildChartVisuals(false, self->songTime);
        }
    } else {
        if (lastRenderedWholeSong != wholeSong) {
            RebuildChartVisuals(false, self->songTime);
        }
        float t = std::clamp(self->songTime / std::max(1.0f, songTotalLength), 0.0f, 1.0f);
        float w = getModConfig().GraphWidth.GetValue();
        float h = getModConfig().GraphHeight.GetValue();
        float ceilingNps = std::max(2.0f, std::ceil(maxNpsValue / 2.0f) * 2.0f);

        float exactIdx = t * static_cast<float>(npsBuckets.size() - 1);
        size_t i0 = static_cast<size_t>(std::floor(exactIdx));
        size_t i1 = std::min(npsBuckets.size() - 1, i0 + 1);
        float frac = exactIdx - static_cast<float>(i0);
        float interpNps = npsBuckets[i0] + (npsBuckets[i1] - npsBuckets[i0]) * frac;

        dotRect->set_anchoredPosition(Vector2(-w * 0.5f + t * w, -h * 0.5f + (interpNps / ceilingNps) * h));
    }

    if (!getModConfig().Locked.GetValue()) {
        auto rightHand = UnityEngine::XR::InputDevices::GetDeviceAtXRNode(UnityEngine::XR::XRNode::RightHand);
        bool gripPressed = false;
        if (rightHand.isValid && rightHand.TryGetFeatureValue(UnityEngine::XR::CommonUsages::gripButton, gripPressed) && gripPressed) {
            Vector3 handPos;
            if (rightHand.TryGetFeatureValue(UnityEngine::XR::CommonUsages::devicePosition, handPos)) {
                Vector3 targetPos = Vector3(handPos.x, handPos.y + 0.15f, handPos.z + 1.6f);
                chartRoot->get_transform()->set_position(targetPos);
                getModConfig().PosX.SetValue(targetPos.x);
                getModConfig().PosY.SetValue(targetPos.y);
                getModConfig().PosZ.SetValue(targetPos.z);
            }
        }
    }
}

extern "C" void setup(CModInfo* info) {
    *info = modInfo.to_c();
    getModConfig().Init(modInfo);
    Paper::Logger::RegisterFileContextId(Logger.tag);
}

extern "C" void late_load() {
    il2cpp_functions::Init();
    BSML::Init();
    BSML::Register::RegisterMainMenu("NPSChart", "NPSChart", "Customize NPSChart", DidActivate, DidDeactivate);
    INSTALL_HOOK(Logger, BeatmapObjectSpawnController_Start);
    INSTALL_HOOK(Logger, AudioTimeSyncController_Update);
}
