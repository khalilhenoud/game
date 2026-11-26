/**
 * @file asset_manager.h
 * @author khalilhenoud@gmail.com
 * @brief
 * @version 0.1
 * @date 2026-11-25
 *
 * @copyright Copyright (c) 2026
 *
 */
#ifndef ASSET_MANAGEMENT_ASSET_MANAGER_H
#define ASSET_MANAGEMENT_ASSET_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <library/asset/asset_ref.h>
#include <library/containers/chashmap.h>


typedef struct asset_ref_t asset_ref_t;

typedef
struct asset_manager_t {
  chashmap_t assets;
} asset_manager_t;

void
asset_manager_initialize(asset_manager_t *manager, int32_t reserve);

void
load_asset_recursive(
  asset_manager_t *manager,
  const asset_ref_t *asset_ref);

void
asset_manager_cleanup(asset_manager_t *manager);

////////////////////////////////////////////////////////////////////////////////
/** internal use only. assumes the asset exist */
inline
void** get_raw_asset(asset_manager_t *manager, asset_ref_t *ref)
{
  void **data = NULL;
  chashmap_at(&manager->assets, *ref, asset_ref_t, void *, data);
  return data;
}

#define get_asset(manager__, asset_ref__, asset_type__)         \
  *(asset_type__ **)get_raw_asset((manager__), (asset_ref__))

#ifdef __cplusplus
}
#endif

#endif