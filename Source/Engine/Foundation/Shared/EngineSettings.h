#pragma once


// ---------- Window ----------
#define WINDOW_FULLSCREEN 1
#define WINDOW_WIDTH 1800
#define WINDOW_HEIGHT 1200

// ---------- Camera ----------
#define CAMERA_START_POS_X 0.0f
#define CAMERA_START_POS_Y 50.0f
#define CAMERA_START_POS_Z -150.0f
#define CAMERA_START_YAW_DEGREES 45.0f
#define CAMERA_FOV_DEGREES 60.0f
#define CAMERA_Z_NEAR 1.0f
#define CAMERA_Z_FAR 10000.0f
#define CAMERA_MOVE_SPEED 100.0f
#define CAMERA_ACCELERATION_MULTIPLIER 10.0f
#define CAMERA_MOUSE_SENSITIVITY 12.0f

// ---------- Lighting ----------
#define SUN_DIRECTION_X 0.3f
#define SUN_DIRECTION_Y -0.8f
#define SUN_DIRECTION_Z 0.75f
#define SUN_INTENSITY 1.2f
#define SUN_COLOR_R 1.0f
#define SUN_COLOR_G 0.95f
#define SUN_COLOR_B 0.9f
#define AMBIENT_LOW 0.04f
#define AMBIENT_HIGH 0.08f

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
#define GPU_STATS_SAMPLE_INTERVAL 60

// ---------- Culling & LOD ----------
#define LOD_PIXEL_THRESHOLD 1.0f
#define CONE_CULL_MIN_PIXEL_RADIUS 6.0f
#define CONE_CULL_PIXEL_FALLOFF_RANGE 30.0f