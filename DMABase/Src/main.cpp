#include "Makcu.hpp"
#include <iostream>

int main()
{
    if (!c_Makcu::Initialize())
    {
        std::wcout << L"Failed to initialize MAKCU\n";
        return 1;
    }

    std::wcout << L"Hold O on this PC to move the USB1 host cursor. Press Esc to quit.\n";
    while (true)
    {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000)
            break;

        if (GetAsyncKeyState('O') & 0x8000)
        {
            if (!c_Makcu::Move(5, 0)) { std::wcerr << L"Serial write failed.\n"; c_Makcu::Shutdown(); return 1; }
        }

        Sleep(10);
    }

    c_Makcu::Shutdown();
    return 0;
}