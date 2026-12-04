#include <graphics.h>

#include <algorithm>

#include "../draw_board.hpp"

int main()
{
    initgraph(100, 100, INIT_RENDERMANUAL);

    if (!load_images()) {
        closegraph();
        return 2;
    }

    bool dimensions_valid = true;
    const PIMAGE images[] = {
        unknown_image,
        flag_image,
        flag_false_image,
        bomb_image,
        bomb_click_image,
    };
    for (PIMAGE image : images) {
        dimensions_valid =
            dimensions_valid &&
            getwidth(image) == grid_x &&
            getheight(image) == grid_y;
    }
    for (PIMAGE image : safe_images) {
        dimensions_valid =
            dimensions_valid &&
            getwidth(image) == grid_x &&
            getheight(image) == grid_y;
    }

    release_images();
    const bool released =
        unknown_image == nullptr &&
        flag_image == nullptr &&
        flag_false_image == nullptr &&
        bomb_image == nullptr &&
        bomb_click_image == nullptr &&
        std::all_of(
            safe_images.begin(),
            safe_images.end(),
            [](PIMAGE image) { return image == nullptr; });

    closegraph();

    if (!dimensions_valid) {
        return 3;
    }
    return released ? 0 : 4;
}
