#pragma once

#include <windows.h>
#include <setupapi.h>
#include <devguid.h>
#include <regstr.h>

#include <string>
#include <algorithm>

#pragma comment(lib, "setupapi.lib")

class c_Makcu
{
public:
    // Lifecycle
    static bool Initialize();
    static void Shutdown();
    static bool IsInitialized();

    // Commands
    static bool SendCommand(const std::string& cmd);
    static bool SendNoWait(const std::string& cmd);

    // Mouse
    static bool Move(int x, int y);
    static bool LeftDown();
    static bool LeftUp();
    static bool RightDown();
    static bool RightUp();
    static bool MiddleDown();
    static bool MiddleUp();
    static bool Side1Down();
    static bool Side1Up();
    static bool Side2Down();
    static bool Side2Up();
    static bool Scroll(int delta);
    static bool LeftClick();
    static bool RightClick();
    static bool MiddleClick();
    static bool Side1Click();
    static bool Side2Click();

private:
    static inline std::wstring s_ComPort{};
    static inline HANDLE       s_Handle = INVALID_HANDLE_VALUE;

    static bool         WriteString(HANDLE h, const std::string& s);
    static std::string  ReadAvailable(HANDLE h, DWORD totalWaitMs);
    static HANDLE       OpenSerial(const std::wstring& comPort, DWORD baud);
    static std::wstring FindMakcuComPort();
    static std::wstring GetDevicePropertyString(HDEVINFO hDevInfo, SP_DEVINFO_DATA& devInfoData, DWORD property);
    static std::wstring GetRegistryPortName(HDEVINFO hDevInfo, SP_DEVINFO_DATA& devInfoData);
    static bool         ContainsI(const std::wstring& haystack, const std::wstring& needle);
    static std::wstring ToLower(std::wstring s);
};