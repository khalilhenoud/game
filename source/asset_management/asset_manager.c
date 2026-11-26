/**
 * @file asset_manager.c
 * @author khalilhenoud@gmail.com
 * @brief
 * @version 0.1
 * @date 2026-11-25
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <assert.h>
#include <game/asset_management/asset_manager.h>


void
asset_manager_initialize(asset_manager_t *manager, int32_t reserve)
{
  assert(manager);

  chashmap_def(&manager->assets);
  chashmap_setup2(&manager->assets, asset_ref_t, void *);
  chashmap_reserve(&manager->assets, reserve);
}

void
load_asset_recursive(
  asset_manager_t *manager,
  const asset_ref_t *asset_ref)
{
  assert(manager && asset_ref);
  assert(!chashmap_is_def(&manager->assets));

  {
    chashmap_t *assets = &manager->assets;
    uint32_t index;
    chashmap_contains(assets, *asset_ref, asset_ref_t, index);
    if (index != CHASHTABLE_INVALID_INDEX)
      return;

    vtable_t *vtable = get_vtable(asset_ref->type_id);
    loader_t loader = vtable->fn_get_loader();
    void *data = NULL;
    loader(&data, asset_ref, &g_default_allocator);
    uint32_t count = vtable->fn_type_asset_count(data);

    chashmap_insert(
      assets, *asset_ref, asset_ref_t, data, void*);

    if (!count)
      return;

    cvector_t asset_refs;
    cvector_setup2(&asset_refs, asset_ref_t*);
    cvector_resize(&asset_refs, count);
    vtable->fn_type_get_assets(data, asset_refs.data);

    for (uint32_t i = 0; i < asset_refs.size; ++i) {
      asset_ref_t **ref = cvector_as(&asset_refs, i, asset_ref_t*);
      load_asset_recursive(manager, *ref);
    }
  }
}

void
asset_manager_cleanup(asset_manager_t *manager)
{
  assert(manager);

  {
    chashmap_t *assets = &manager->assets;
    asset_ref_t *asset_ref = NULL;
    void **data = NULL;

    for (
      chashmap_iterator_t iter = chashmap_begin(assets);
      !chashmap_iter_equal(iter, chashmap_end(assets));
      chashmap_advance(&iter)) {
        asset_ref = chashmap_key(&iter, asset_ref_t);
        data = chashmap_value(&iter, void *);
        vtable_t *vtable = get_vtable(asset_ref->type_id);
        deloader_t deloader = vtable->fn_get_deloader();
        deloader(data, asset_ref, &g_default_allocator);
      }

    chashmap_cleanup(assets, NULL);
  }
}