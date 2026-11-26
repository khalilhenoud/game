/**
 * @file utils.h
 * @author khalilhenoud@gmail.com
 * @brief
 * @version 0.1
 * @date 2026-11-26
 *
 * @copyright Copyright (c) 2026
 *
 */
#ifndef GAME_LEVELS_UTILS
#define GAME_LEVELS_UTILS

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <math/vector3f.h>


typedef struct camera_t camera_t;
typedef struct font_asset_t font_asset_t;
typedef struct matrix4f matrix4f;
typedef struct pipeline_t pipeline_t;
typedef struct sublevel_asset_t sublevel_asset_t;

void
render_basic_controls(
  font_asset_t *font,
  uint32_t font_texture_id,
  pipeline_t *pipeline,
  float dt_seconds,
  uint64_t frame_rate,
  int32_t disable_input);

void
setup_view_projection_pipeline(
  const int32_t viewport_width,
  const int32_t viewport_height,
  pipeline_t *pipeline);

void
setup_default_camera(
  matrix4f *transform,
  camera_t *camera);

void
setup_default_camera_offsetted(camera_t *camera, float x, float y, float z);

void
setup_default_light(sublevel_asset_t *sublevel);

inline
void
clamp(float *f, float min, float max)
{
  *f = (*f < min) ? min : *f;
  *f = (*f > max) ? max : *f;
}

vector3f
camera_to_world_velocity(
  const float multiplier,
  camera_t *camera,
  vector3f *velocity);

void
apply_friction(
  vector3f *velocity,
  const float multiplier,
  const float friction,
  const float limit);

#ifdef __cplusplus
}
#endif

#endif