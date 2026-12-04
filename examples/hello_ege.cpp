#include <graphics.h>

int main()
{
    initgraph(800, 600);
    setcaption(L"EGE 25.11 - Hello");

    setbkcolor(WHITE);
    cleardevice();

    setfillcolor(EGERGB(44, 122, 200));
    fillellipse(400, 285, 170, 170);

    settextcolor(DARKGRAY);
    setfont(30, 0, L"Microsoft YaHei");
    outtextxy(220, 470, L"EGE + MinGW-w64 x64 is ready.");

    getch();
    closegraph();
    return 0;
}
