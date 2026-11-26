/**
 * @file utils.c
 * @author khalilhenoud@gmail.com
 * @brief
 * @version 0.1
 * @date 2026-11-26
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <math.h>
#include <stdio.h>
#include <game/levels/utils.h>
#include <game/debug/color.h>
#include <game/debug/text.h>
#include <font/font_asset.h>
#include <level/sublevel_asset.h>
#include <math/matrix4f.h>
#include <props/camera.h>
#include <props/light.h>
#include <renderer/pipeline.h>


void
render_basic_controls(
  font_asset_t *font,
  uint32_t font_texture_id,
  pipeline_t *pipeline,
  float dt_seconds,
  uint64_t frame_rate,
  int32_t disable_input)
{
  if (disable_input) {
    const char* text[1];

    text[0] = "press [0] to return to room selection";
    render_text_to_screen(
      font,
      font_texture_id,
      pipeline,
      text,
      1,
      white,
      0.f, 0.f);
  } else {
    const char* text[6];
    char delta_str[128] = { 0 };
    char frame_str[128] = { 0 };

    sprintf(delta_str, "delta: %f", dt_seconds);
    sprintf(frame_str, "fps: %llu", frame_rate);

    text[0] = delta_str;
    text[1] = frame_str;
    text[2] = "----------------";
    text[3] = "[C] RESET CAMERA";
    text[4] = "[~] CAMERA UNLOCK/LOCK";
    text[5] = "[1/2/WASD/EQ] CAMERA SPEED/MOVEMENT";
    render_text_to_screen(
      font,
      font_texture_id,
      pipeline,
      text,
      6,
      white,
      0.f, 0.f);
  }
}

void
setup_view_projection_pipeline(
  const int32_t viewport_width,
  const int32_t viewport_height,
  pipeline_t *pipeline)
{
  float view_width = (float)viewport_width;
  float view_height = (float)viewport_height;
  float aspect = view_width / view_height;
  float znear = 0.1f, zfar = 4000.f;
  float fh = (float)tan((double)60.f / 2.f / 180.f * K_PI) * znear;
  float fw = fh * aspect;
  pipeline_set_default(pipeline);
  set_viewport(pipeline, 0.f, 0.f, view_width, view_height);
  update_viewport(pipeline);
  set_perspective(pipeline, -fw, fw, -fh, fh, znear, zfar);
  update_projection(pipeline);
}

void
setup_default_camera(
  matrix4f *transform,
  camera_t *camera)
{
  vector3f_set_1f(&camera->position, 0.f);
  mult_set_m4f_p3f(transform, &camera->position);

  camera->lookat_direction.data[0] =
  camera->lookat_direction.data[1] = 0.f;
  camera->lookat_direction.data[2] = -1.f;
  camera->up_vector.data[0] =
  camera->up_vector.data[2] = 0.f;
  camera->up_vector.data[1] = 1.f;
}

void
setup_default_camera_offsetted(camera_t *camera, float x, float y, float z)
{
  matrix4f translation;
  matrix4f_translation(&translation, x, y, z);
  setup_default_camera(&translation, camera);
}

void
setup_default_light(sublevel_asset_t *sublevel)
{
  if (sublevel->lights.size)
    return;

  light_t *light = NULL;
  cvector_resize(&sublevel->lights, 1);
  light = cvector_as(&sublevel->lights, 0, light_t);
  cstring_setup(&light->name, "test", &g_default_allocator);
  vector3f_set_3f(&light->position, 0.f, 200.f, 0.f);
  vector3f_set_3f(&light->direction, -1.f, -1.f, -1.f);
  normalize_set_v3f(&light->direction);
  vector3f_set_3f(&light->up, 0.f, 0.f, 1.f);
  light->diffuse.data[0] = light->diffuse.data[1] = light->diffuse.data[2] =
  light->diffuse.data[3] = 1.f;
  light->specular = light->diffuse;
  light->ambient = light->diffuse;
  light->type = LIGHT_TYPE_DIRECTIONAL;
}

vector3f
camera_to_world_velocity(
  const float multiplier,
  camera_t *camera,
  vector3f *velocity)
{
  matrix4f cross_p;
  vector3f ortho_xz;
  vector3f relative = { 0.f, 0.f, 0.f };
  vector3f lookat_xz = { 0.f, 0.f, 0.f };
  float length;

  // cross the m_camera up vector with the flipped look at direction
  matrix4f_cross_product(&cross_p, &camera->up_vector);
  ortho_xz = mult_v3f(&camera->lookat_direction, -1.f);
  ortho_xz = mult_m4f_v3f(&cross_p, &ortho_xz);
  // only keep the xz components.
  ortho_xz.data[1] = 0;

  // we need ortho_xz.
  relative.data[0] += ortho_xz.data[0] * velocity->data[0] * multiplier;
  relative.data[2] += ortho_xz.data[2] * velocity->data[0] * multiplier;
  relative.data[1] += velocity->data[1] * multiplier;

  lookat_xz.data[0] = camera->lookat_direction.data[0];
  lookat_xz.data[2] = camera->lookat_direction.data[2];
  length = length_v3f(&lookat_xz);

  if (!IS_ZERO_MP(length)) {
    float vely = velocity->data[2];
    lookat_xz.data[0] /= length;
    lookat_xz.data[2] /= length;
    relative.data[0] += lookat_xz.data[0] * vely * multiplier;
    relative.data[2] += lookat_xz.data[2] * vely * multiplier;
  }

  return relative;
}

void
apply_friction(
  vector3f *velocity,
  const float multiplier,
  const float friction,
  const float limit)
{
  const float l_friction = friction * multiplier;
  vector3f mul;
  vector3f_set_1f(&mul, 1.f);
  mul.data[0] = velocity->data[0] > 0.f ? -1.f : 1.f;
  mul.data[1] = velocity->data[1] > 0.f ? -1.f : 1.f;
  mul.data[2] = velocity->data[2] > 0.f ? -1.f : 1.f;

  velocity->data[0] += mul.data[0] * l_friction;
  velocity->data[0] = (mul.data[0] == -1.f) ?
  fmax(velocity->data[0], 0.f) : fmin(velocity->data[0], 0.f);

  velocity->data[2] += mul.data[2] * l_friction;
  velocity->data[2] = (mul.data[2] == -1.f) ?
  fmax(velocity->data[2], 0.f) : fmin(velocity->data[2], 0.f);

  velocity->data[1] += mul.data[1] * l_friction;
  velocity->data[1] = (mul.data[1] == -1.f) ?
    fmax(velocity->data[1], 0.f) :
    fmin(velocity->data[1], 0.f);

  clamp(velocity->data + 0, -limit, limit);
  clamp(velocity->data + 2, -limit, limit);
  clamp(velocity->data + 1, -limit, limit);
}