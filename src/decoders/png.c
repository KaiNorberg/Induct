#include <induct/renderer.h>

#include <png.h>

static bool induct_png_decode(const uint8_t* data, size_t length, induct_image_data_t* out)
{
    if (data == NULL || out == NULL || length < 8)
    {
        return false;
    }

    png_image image;
    memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;

    if (!png_image_begin_read_from_memory(&image, data, length))
    {
        return false;
    }

    image.format = PNG_FORMAT_BGRA;

    const uint32_t width = image.width;
    const uint32_t height = image.height;
    if (width == 0 || height == 0)
    {
        png_image_free(&image);
        return false;
    }

    const size_t rowBytes = (size_t)width * sizeof(induct_pixel_t);
    const size_t rowStride = PNG_IMAGE_ROW_STRIDE(image);
    const size_t bufferSize = rowStride * (size_t)height;

    uint8_t* buffer = malloc(bufferSize);
    if (buffer == NULL)
    {
        png_image_free(&image);
        return false;
    }

    if (!png_image_finish_read(&image, NULL, buffer, (png_int_32)rowStride, NULL))
    {
        free(buffer);
        png_image_free(&image);
        return false;
    }

    png_image_free(&image);

    induct_pixel_t* pixels = malloc(rowBytes * (size_t)height);
    if (pixels == NULL)
    {
        free(buffer);
        return false;
    }

    for (uint32_t y = 0; y < height; y++)
    {
        memcpy(&pixels[(size_t)y * width], buffer + (size_t)y * rowStride, rowBytes);
    }

    free(buffer);

    out->width = width;
    out->height = height;
    out->pixels = pixels;

    return true;
}

__attribute__((constructor)) static void induct_png_init()
{
    induct_renderer_decoder_register("png", induct_png_decode);
}

#ifdef INDUCT_TESTING

#include "../test.h"

static uint8_t* induct_test_read_file(const char* path, size_t* length)
{
    FILE* file = fopen(path, "rb");
    if (file == NULL)
    {
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return NULL;
    }

    const long size = ftell(file);
    if (size <= 0 || fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return NULL;
    }

    uint8_t* data = malloc((size_t)size);
    if (data == NULL)
    {
        fclose(file);
        return NULL;
    }

    const size_t read = fread(data, 1, (size_t)size, file);
    fclose(file);

    if (read != (size_t)size)
    {
        free(data);
        return NULL;
    }

    *length = (size_t)size;
    return data;
}

INDUCT_TEST_DEFINE(image_decode_png)
{
    size_t length = 0;
    uint8_t* data = induct_test_read_file(INDUCT_ASSET_DIR "/images/test/pattern.png", &length);
    INDUCT_TEST_ASSERT(data != NULL);

    induct_image_data_t image = {0};
    INDUCT_TEST_ASSERT(induct_png_decode(data, length, &image));
    INDUCT_TEST_ASSERT_EQ(image.width, 8);
    INDUCT_TEST_ASSERT_EQ(image.height, 8);

    INDUCT_TEST_ASSERT_EQ(image.pixels[0].r, 0);
    INDUCT_TEST_ASSERT_EQ(image.pixels[0].g, 0);
    INDUCT_TEST_ASSERT_EQ(image.pixels[0].b, 255);
    INDUCT_TEST_ASSERT_EQ(image.pixels[0].a, 255);

    INDUCT_TEST_ASSERT_EQ(image.pixels[7].r, 224);
    INDUCT_TEST_ASSERT_EQ(image.pixels[7].b, 31);

    INDUCT_TEST_ASSERT_EQ(image.pixels[7 * 8].r, 0);
    INDUCT_TEST_ASSERT_EQ(image.pixels[7 * 8].g, 224);
    INDUCT_TEST_ASSERT_EQ(image.pixels[7 * 8].b, 255);

    free(image.pixels);
    free(data);

    data = induct_test_read_file(INDUCT_ASSET_DIR "/fonts/GeistSans.ttf", &length);
    INDUCT_TEST_ASSERT(data != NULL);
    INDUCT_TEST_ASSERT(!induct_png_decode(data, length, &image));
    free(data);
}

#endif