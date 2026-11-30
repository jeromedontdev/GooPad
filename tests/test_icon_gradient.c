#include "goopad_icon_gradient.h"
#include <assert.h>
#include <stdio.h>

static cJSON *parse(const char *json)
{
    cJSON *value = cJSON_Parse(json);
    assert(value);
    return value;
}

static uint16_t pixel(const uint8_t *pixels, unsigned index)
{
    return (uint16_t)(pixels[index * 2] | pixels[index * 2 + 1] << 8);
}

int main(void)
{
    goopad_icon_gradient_t gradient;
    cJSON *macro = parse("{\"iconGradient\":{\"start\":\"FF0000\",\"end\":\"0000FF\",\"direction\":\"horizontal\"}}");
    assert(goopad_icon_gradient_parse(macro, &gradient));
    uint8_t pixels[12] = {0, 0, 0, 0, 0, 0, 0, 0, 31, 63, 127, 255};
    goopad_icon_gradient_apply(pixels, 2, &gradient);
    assert(pixel(pixels, 0) == 0xf800 && pixel(pixels, 1) == 0x001f);
    assert(pixel(pixels, 2) == 0xf800 && pixel(pixels, 3) == 0x001f);
    assert(pixels[8] == 31 && pixels[9] == 63 && pixels[10] == 127 && pixels[11] == 255);
    gradient.direction = GOOPAD_GRADIENT_VERTICAL;
    goopad_icon_gradient_apply(pixels, 2, &gradient);
    assert(pixel(pixels, 0) == 0xf800 && pixel(pixels, 2) == 0x001f);
    cJSON_Delete(macro);

    macro = parse("{\"iconGradient\":{\"stops\":[{\"color\":\"FF0000\",\"position\":0},{\"color\":\"00FF00\",\"position\":50},{\"color\":\"0000FF\",\"position\":100}],\"direction\":\"horizontal\"}}");
    assert(goopad_icon_gradient_parse(macro, &gradient) && gradient.count == 3);
    uint8_t middle[27] = {0};
    goopad_icon_gradient_apply(middle, 3, &gradient);
    assert(pixel(middle, 0) == 0xf800 && pixel(middle, 1) == 0x07e0 && pixel(middle, 2) == 0x001f);
    gradient.direction = GOOPAD_GRADIENT_CIRCLE;
    goopad_icon_gradient_apply(middle, 3, &gradient);
    assert(pixel(middle, 4) == 0xf800 && pixel(middle, 0) == 0x001f && pixel(middle, 8) == 0x001f);
    cJSON_Delete(macro);

    const char *invalid[] = {
        "{\"iconGradient\":{\"start\":\"NOPE00\",\"end\":\"0000FF\",\"direction\":\"vertical\"}}",
        "{\"iconGradient\":{\"start\":\"FF0000\",\"end\":\"0000FF\",\"direction\":\"circle\"}}",
        "{\"iconGradient\":{\"stops\":[{\"color\":\"FF0000\",\"position\":0},{\"color\":\"0000FF\",\"position\":99}],\"direction\":\"vertical\"}}",
        "{\"iconGradient\":{\"stops\":[{\"color\":\"FF0000\",\"position\":0},{\"color\":\"0000FF\",\"position\":100}],\"direction\":\"diagonal\"}}"
    };
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        macro = parse(invalid[i]); assert(!goopad_icon_gradient_parse(macro, &gradient)); cJSON_Delete(macro);
    }

    goopad_icon_outline_t outline;
    macro = parse("{\"iconOutline\":{\"width\":2,\"color\":\"0000FF\"}}");
    assert(goopad_icon_outline_parse(macro, &outline) && outline.width == 2 && outline.color == 0xff);
    cJSON_Delete(macro);
    macro = parse("{\"iconOutline\":{\"width\":5,\"color\":\"0000FF\"}}");
    assert(!goopad_icon_outline_parse(macro, &outline)); cJSON_Delete(macro);

    uint8_t source[12] = {0x00,0xf8, 0,0, 0,0, 0,0, 255,0,0,0};
    uint8_t expanded[48] = {0}, scratch[20] = {0};
    assert(goopad_icon_outline_apply(source, 2, 1, 0x0000ff, expanded, scratch));
    assert(pixel(expanded, 5) == 0xf800 && expanded[32 + 5] == 255);
    assert(pixel(expanded, 0) == 0x001f && expanded[32] == 255);
    assert(expanded[32 + 15] == 0);
    source[8] = 128;
    assert(goopad_icon_outline_apply(source, 2, 1, 0x0000ff, expanded, scratch));
    assert(expanded[32] == 128 && expanded[32 + 5] == 192);
    uint8_t input[75] = {0}, output[243] = {0}, work[90] = {0};
    for (unsigned i = 0; i < 25; i++) input[50 + i] = (uint8_t)((i * 73 + 19) % 256);
    assert(goopad_icon_outline_apply(input, 5, 2, 0xffffff, output, work));
    for (unsigned y = 0; y < 9; y++) for (unsigned x = 0; x < 9; x++) {
        unsigned max = 0, original = 0;
        for (unsigned sy = 0; sy < 5; sy++) for (unsigned sx = 0; sx < 5; sx++)
            if (sx <= x && x <= sx + 4 && sy <= y && y <= sy + 4 && input[50 + sy * 5 + sx] > max)
                max = input[50 + sy * 5 + sx];
        if (x >= 2 && x < 7 && y >= 2 && y < 7) original = input[50 + (y - 2) * 5 + x - 2];
        assert(output[162 + y * 9 + x] == original + (max * (255 - original) + 127) / 255);
    }
    puts("Icon gradient and outline tests passed");
    return 0;
}
