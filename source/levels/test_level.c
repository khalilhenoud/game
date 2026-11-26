/**
 * @file test_level.c
 * @author khalilhenoud@gmail.com
 * @brief
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <game/levels/test_level.h>
#include <game/asset_management/asset_manager.h>
#include <game/debug/flags.h>
#include <game/debug/text.h>
#include <game/input/input.h>
#include <game/levels/level.h>
#include <game/levels/utils.h>
#include <game/logic/player.h>
#include <game/rendering/render_data.h>
#include <font/font_asset.h>
#include <level/sublevel_asset.h>
#include <library/asset/asset_ref.h>
#include <library/containers/chashmap.h>
#include <library/framerate_controller/framerate_controller.h>
#include <props/camera.h>
#include <renderer/pipeline.h>
#include <renderer/renderer_opengl.h>
#include <skeleton/skeleton_asset.h>
#include <spatial/bvh/bvh.h>

#define TILDE   0xC0
#define KEY_EXIT_LEVEL           '0'


static framerate_controller_t *controller;
static uint32_t exit_level = 0;
static int32_t disable_input;
static pipeline_t pipeline;
static camera_t camera;
static bvh_t *bvh;

static asset_ref_t sublevel_ref;
static sublevel_asset_t *sublevel;
static packaged_sublevel_render_data_t *render_data;
static asset_ref_t font_ref;
static font_asset_t *font;
static packaged_font_render_data_t *font_render_data;
static chashmap_t ref_assets_map;
static asset_manager_t asset_manager;
static chashmap_t status_map;
const static uint32_t asset_map_reservation = 256;

static
void
load_level(
  const level_context_t context,
  const allocator_t *allocator)
{
  cstring_setup2(&font_ref.path, "F:\\data\\shared\\fonts\\Malgun Gothic.bin");
  font_ref.type_id = get_type_id(font_asset_t);

  // TODO: Consider loading the level on demand.
  //cstring_setup2(&sublevel_ref.path, "F:\\data\\level1\\sublevels\\e1m2.bin");
  cstring_setup2(&sublevel_ref.path, "F:\\data\\level1\\sublevels\\e1m1.bin");
  sublevel_ref.type_id = get_type_id(sublevel_asset_t);

  asset_manager_initialize(&asset_manager, asset_map_reservation);
  load_asset_recursive(&asset_manager, &sublevel_ref);
  load_asset_recursive(&asset_manager, &font_ref);

  chashmap_def(&status_map);
  chashmap_setup2(&status_map, asset_ref_t, uint32_t);
  chashmap_reserve(&status_map, asset_map_reservation);

  sublevel = get_asset(&asset_manager, &sublevel_ref, sublevel_asset_t);
  font = get_asset(&asset_manager, &font_ref, font_asset_t);

  setup_default_camera(&sublevel->transform, &camera);
  setup_default_light(sublevel);
  bvh = &sublevel->bvh;
  // TODO: Fix this.
  render_data = prep_render_data(sublevel, &asset_manager, &status_map);
  font_render_data = prep_font_render_data(font, &asset_manager, &status_map);

   setup_view_projection_pipeline(
    context.viewport.width, context.viewport.height, &pipeline);
  show_mouse_cursor(0);

  player_init(
    sublevel->metadata.player_start,
    sublevel->metadata.player_angle,
    &camera,
    bvh);

  controller = controller_allocate(allocator, 60, 1u);
  exit_level = 0;
  disable_input = 0;
}

static
void
update_level(const allocator_t* allocator)
{
  uint64_t fps = (uint64_t)controller_end(controller);
  float dt = (float)controller_start(controller);

  input_update();
  clear_color_and_depth_buffers();
  render_render_data(render_data, &pipeline, &camera, &sublevel->transform);

  if (is_key_triggered(TILDE)) {
    disable_input = !disable_input;
    show_mouse_cursor((int32_t)disable_input);
  }

  if (!disable_input) {
    update_debug_flags();
    player_update(dt);
    draw_debug_text_frame(&pipeline, font, font_render_data->texture_id);
    draw_debug_face_frame(&pipeline, g_debug_flags.disable_depth_debug);
  } else if (is_key_triggered(KEY_EXIT_LEVEL))
    exit_level = 1;

  render_basic_controls(
    font, font_render_data->texture_id, &pipeline, dt, fps, disable_input);
  flush_operations();
}

static
void
unload_level(const allocator_t* allocator)
{
  controller_free(controller, allocator);
  cleanup_render_data(render_data, &status_map);
  cleanup_font_render_data(font_render_data, &status_map);
  asset_manager_cleanup(&asset_manager);
}

static
uint32_t
should_unload(void)
{
  return exit_level;
}

void
construct_test_level(level_t* level)
{
  assert(level);

  level->load = load_level;
  level->update = update_level;
  level->unload = unload_level;
  level->should_unload = should_unload;
}