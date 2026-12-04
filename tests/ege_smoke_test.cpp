#include <graphics.h>
#include <windows.h>

#include <fstream>

int main()
{
    initgraph(640, 480);
    if (getHWnd() == nullptr) {
        return 2;
    }

    setcaption(L"EGE compiler smoke test");
    setbkcolor(WHITE);
    cleardevice();
    setcolor(BLUE);
    setfillcolor(EGERGB(70, 145, 220));
    fillellipse(320, 210, 120, 120);
    setfont(24, 0, L"Microsoft YaHei");
    outtextxy(150, 370, L"MinGW-w64 GCC 8.1.0 / EGE 25.11");

    const bool windowValid = IsWindow(getHWnd()) && IsWindowVisible(getHWnd());
    Sleep(1200);
    closegraph();

    if (!windowValid) {
        return 3;
    }

    std::ofstream marker("ege_smoke_ok.txt", std::ios::trunc);
    if (!marker) {
        return 4;
    }
    marker << "EGE smoke test passed\n";
    marker << "Compiler: MinGW-w64 GCC 8.1.0 (x86_64)\n";
    marker << "EGE: 25.11\n";
    return 0;
}
