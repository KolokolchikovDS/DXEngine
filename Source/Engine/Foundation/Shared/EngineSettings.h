#pragma once

// ============================================================
// Engine settings — edit to experiment, rebuild to apply.
// Shared between C++ and shaders.
// ============================================================

// ---------- Window ----------
#define WINDOW_FULLSCREEN 1
#define WINDOW_WIDTH 1800
#define WINDOW_HEIGHT 1200

// ---------- Camera ----------
#define CAMERA_START_POS_X 0.0f
#define CAMERA_START_POS_Y 50.0f
#define CAMERA_START_POS_Z -150.0f
#define CAMERA_FOV_DEGREES 60.0f
#define CAMERA_Z_NEAR 1.0f
#define CAMERA_Z_FAR 10000.0f

// ---------- Lighting ----------
// Sun direction is the direction the light travels (from the sun toward the scene).
#define SUN_DIRECTION_X 0.3f
#define SUN_DIRECTION_Y -0.8f
#define SUN_DIRECTION_Z 0.75f
#define SUN_INTENSITY 2.2f
#define SUN_COLOR_R 1.0f
#define SUN_COLOR_G 0.95f
#define SUN_COLOR_B 0.9f
// Ambient is a hemisphere term: low for downward-facing surfaces, high for upward-facing.
#define AMBIENT_LOW 0.06f
#define AMBIENT_HIGH 0.16f

// ---------- Debug overlay ----------
#define DEBUG_TEXT_COLOR_R 0.0f
#define DEBUG_TEXT_COLOR_G 0.0f
#define DEBUG_TEXT_COLOR_B 0.0f
#define DEBUG_BACKGROUND_COLOR_R 0.9f
#define DEBUG_BACKGROUND_COLOR_G 0.9f
#define DEBUG_BACKGROUND_COLOR_B 0.9f
#define DEBUG_BACKGROUND_ALPHA 0.5f
#define DEBUG_PANEL_PADDING 8.0f
#define DEBUG_PANEL_MAX_DYNAMIC_WIDTH 160.0f
#define DEBUG_TEXT_FONT_SIZE 15.0f
#define DEBUG_TEXT_START_X 20.0f
#define DEBUG_TEXT_START_Y 20.0f
#define DEBUG_TEXT_STATIC_PART_WIDTH 200.0f
#define DEBUG_TEXT_SPACE_OFFSET 0.25f

// ---------- Performance ----------
// How often (in frames) GPU stats (counters, pass timings) are sampled and read back.
#define GPU_STATS_SAMPLE_INTERVAL 60