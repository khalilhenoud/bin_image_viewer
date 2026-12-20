/**
 * @file main.cpp
 * @author khalilhenoud@gmail.com
 * @brief
 * @version 0.1
 * @date 2023-01-03
 *
 * @copyright Copyright (c) 2023
 *
 */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <library/asset/asset_ref.h>
#include <library/streams/binary_stream.h>
#include <library/string/cstring.h>
#include <texture/texture_asset.h>
#include <windowing/windowing.h>


static window_data_t data;
static asset_ref_t texture_ref;
static texture_asset_t texture;
static uint8_t *transformed;

void transform_data(texture_asset_t *texture, uint8_t **pbuffer)
{
  uint32_t size = texture->buffer.size;
  if (texture->format == TEXTURE_FORMAT_RGB) {
    (*pbuffer) = (uint8_t *)g_default_allocator.mem_alloc(size/3 * 4);
    uint8_t *source = (uint8_t *)texture->buffer.data;
    for (uint32_t i = 0, j = 0; i < texture->buffer.size; i += 3, j += 4) {
      (*pbuffer)[j + 0] = source[i + 2];
      (*pbuffer)[j + 1] = source[i + 1];
      (*pbuffer)[j + 2] = source[i + 0];
      (*pbuffer)[j + 3] = 0xFF;
    }
  } else if (texture->format == TEXTURE_FORMAT_RGBA) {
    (*pbuffer) = (uint8_t *)g_default_allocator.mem_alloc(size);
    uint8_t *source = (uint8_t *)texture->buffer.data;
    for (uint32_t i = 0; i < texture->buffer.size; i+=4) {
      (*pbuffer)[i + 0] = source[i + 2];
      (*pbuffer)[i + 1] = source[i + 1];
      (*pbuffer)[i + 2] = source[i + 0];
      (*pbuffer)[i + 3] = source[i + 3];
    }
  } else
    assert(0 && "format not supported!");
}

void update(void)
{
  bit_blit(&data, texture.width, texture.height, 32, transformed, BLIT_RGB);
}

int main(int argc, char *argv[])
{
  // the format is folder, then file.
  assert(argc == 3);
  uint8_t path[256] = {0};
  snprintf(path, 256, "%s%s", argv[1], argv[2]);

  cstring_setup2(&texture_ref.path, path);
  texture_ref.type_id = get_type_id(texture_asset_t);

  binary_stream_t *stream = binary_stream_from_file(
    texture_ref.path.str, &g_default_allocator);

  texture_asset_def(&texture);
  texture_asset_deserialize(&texture, &g_default_allocator, stream);
  binary_stream_cleanup(stream);
  g_default_allocator.mem_free(stream);
  transform_data(&texture, &transformed);

  data = create_window(
    "bin_image_viewer", argv[2], texture.width, texture.height);
  uint64_t result = handle_message_loop_blocking(update);
  destroy_window(&data);

  texture_asset_cleanup(&texture, &g_default_allocator);
  g_default_allocator.mem_free(transformed);
  return result;
}