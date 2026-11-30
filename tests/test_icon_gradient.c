#include "goopad_icon_gradient.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    goopad_icon_gradient_t gradient;
    cJSON *macro = cJSON_Parse("{\"iconGradient\":{\"start\":\"FF0000\",\"end\":\"0000FF\",\"direction\":\"horizontal\"}}");
    assert(macro && goopad_icon_gradient_parse(macro, &gradient));
    uint8_t pixels[12] = {0, 0, 0, 0, 0, 0, 0, 0, 31, 63, 127, 255};
    goopad_icon_gradient_apply(pixels, 2, &gradient);
    assert(pixels[0] == 0x00 && pixels[1] == 0xf8);
    assert(pixels[2] == 0x1f && pixels[3] == 0x00);
    assert(pixels[4] == 0x00 && pixels[5] == 0xf8);
    assert(pixels[6] == 0x1f && pixels[7] == 0x00);
    assert(pixels[8] == 31 && pixels[9] == 63 && pixels[10] == 127 && pixels[11] == 255);
    gradient.horizontal = false;
    goopad_icon_gradient_apply(pixels, 2, &gradient);
    assert(pixels[0] == 0x00 && pixels[1] == 0xf8 && pixels[4] == 0x1f && pixels[5] == 0x00);
    uint8_t middle[27] = {0};
    goopad_icon_gradient_apply(middle, 3, &gradient);
    assert(middle[6] == 0x10 && middle[7] == 0x80);
    cJSON_Delete(macro);
    macro = cJSON_Parse("{\"iconGradient\":{\"start\":\"NOPE00\",\"end\":\"0000FF\",\"direction\":\"vertical\"}}");
    assert(macro && !goopad_icon_gradient_parse(macro, &gradient));
    cJSON_Delete(macro);
    macro = cJSON_Parse("{\"iconGradient\":{\"start\":\"FF0000\",\"end\":\"0000FF\",\"direction\":\"diagonal\"}}");
    assert(macro && !goopad_icon_gradient_parse(macro, &gradient));
    cJSON_Delete(macro);
    puts("Icon gradient tests passed");
    return 0;
}
