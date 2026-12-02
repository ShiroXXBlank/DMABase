#include "Makcu.hpp"
#include <iostream>

int main()
{
    if (!c_Makcu::Initialize())
    {
        std::wcout << L"Failed to initialize MAKCU\n";
        return 1;
    }

    while (true)
    {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000)
            break;

        if (GetAsyncKeyState('O'))
        {
            c_Makcu::Move(5, 0);
        }

        Sleep(1);
    }

    c_Makcu::Shutdown();
    return 0;
}