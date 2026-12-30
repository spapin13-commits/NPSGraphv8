#pragma once
#include "config-utils/shared/config-utils.hpp"
#include "UnityEngine/Color.hpp"

DECLARE_CONFIG(ModConfig) {
    CONFIG_VALUE(Enabled, bool, "Enabled", true);
    CONFIG_VALUE(ShowWholeSong, bool, "ShowWholeSong", true);
    CONFIG_VALUE(ScrollWindowSeconds, float, "ScrollWindowSeconds", 25.0f);
    CONFIG_VALUE(GraphStyle, int, "GraphStyle", 0);

    CONFIG_VALUE(GraphWidth, float, "GraphWidth", 220.0f);
    CONFIG_VALUE(GraphHeight, float, "GraphHeight", 130.0f);
    CONFIG_VALUE(Scale, float, "Scale", 1.0f);
    CONFIG_VALUE(LineThickness, float, "LineThickness", 2.5f);

    CONFIG_VALUE(PosX, float, "PosX", 0.0f);
    CONFIG_VALUE(PosY, float, "PosY", 0.65f);
    CONFIG_VALUE(PosZ, float, "PosZ", 2.6f);
    CONFIG_VALUE(RotX, float, "RotX", 18.0f);
    CONFIG_VALUE(RotY, float, "RotY", 0.0f);
    CONFIG_VALUE(Locked, bool, "Locked", true);

    CONFIG_VALUE(ShowBackground, bool, "ShowBackground", false);
    CONFIG_VALUE(ShowNpsScaleLabels, bool, "ShowNpsScaleLabels", true);
    CONFIG_VALUE(ShowGridLines, bool, "ShowGridLines", false);
    CONFIG_VALUE(HighlightPeaks, bool, "HighlightPeaks", true);

    CONFIG_VALUE(LineColor, UnityEngine::Color, "LineColor", UnityEngine::Color(0.0f, 1.0f, 0.4f, 1.0f));
    CONFIG_VALUE(PeakColor, UnityEngine::Color, "PeakColor", UnityEngine::Color(0.45f, 1.0f, 0.72f, 1.0f));
    CONFIG_VALUE(DotColor, UnityEngine::Color, "DotColor", UnityEngine::Color(0.0f, 1.0f, 0.4f, 1.0f));
    CONFIG_VALUE(BackgroundColor, UnityEngine::Color, "BackgroundColor", UnityEngine::Color(0.03f, 0.05f, 0.09f, 1.0f));
    CONFIG_VALUE(ScaleTextColor, UnityEngine::Color, "ScaleTextColor", UnityEngine::Color(0.85f, 0.95f, 0.90f, 1.0f));

    CONFIG_VALUE(OverallOpacity, float, "OverallOpacity", 1.0f);
    CONFIG_VALUE(BackgroundOpacity, float, "BackgroundOpacity", 0.55f);
};
