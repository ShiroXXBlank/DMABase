#include "Makcu.hpp"
#include <iostream>

bool c_Makcu::Initialize()
{
    if (s_Handle != INVALID_HANDLE_VALUE)
        return true;

    s_ComPort = FindMakcuComPort();
    if (s_ComPort.empty())
        return false;

    for (DWORD baud : { 4'000'000u, 115'200u })
    {
        HANDLE port = OpenSerial(s_ComPort, baud);
        if (port == INVALID_HANDLE_VALUE)
            continue;
        if (WriteString(port, "km.version()\r"))
        {
            const auto reply = ReadAvailable(port, 1500);
            if (reply.find("km.MAKCU") != std::string::npos)
            {
                s_Handle = port;
                std::wcout << s_ComPort << L" connected at " << baud << L" baud\n";
                return true;
            }
        }
        CloseHandle(port);
    }
    std::wcerr << s_ComPort << L" did not confirm MAKCU identity at either supported speed. Close other serial tools and check USB2.\n";
    return false;
}

void c_Makcu::Shutdown()
{
    if (s_Handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(s_Handle);
        s_Handle = INVALID_HANDLE_VALUE;
    }

    s_ComPort.clear();
}

bool c_Makcu::IsInitialized()
{
    return s_Handle != INVALID_HANDLE_VALUE;
}

bool c_Makcu::SendCommand(const std::string& cmd)
{
    if (s_Handle == INVALID_HANDLE_VALUE)
        return false;

    std::string wire = cmd + "\r";
    if (!WriteString(s_Handle, wire))
        return false;

    std::string resp = ReadAvailable(s_Handle, 1500);

    std::wcout << L"Response bytes: " << resp.size() << L"\n";
    if (!resp.empty())
        std::cout << "RAW RESPONSE:\n" << resp << "\n";
    else
        std::wcout << L"No response\n";

    return true;
}

bool c_Makcu::SendNoWait(const std::string& cmd)
{
    if (s_Handle == INVALID_HANDLE_VALUE)
        return false;
    return WriteString(s_Handle, cmd + "\r");
}

// ─── Mouse ────────────────────────────────────────────────────────────────────

bool c_Makcu::Move(int x, int y)
{
    return SendNoWait("km.move(" + std::to_string(x) + "," + std::to_string(y) + ")");
}

bool c_Makcu::LeftDown() { return SendNoWait("km.left(1)"); }
bool c_Makcu::LeftUp() { return SendNoWait("km.left(0)"); }
bool c_Makcu::RightDown() { return SendNoWait("km.right(1)"); }
bool c_Makcu::RightUp() { return SendNoWait("km.right(0)"); }
bool c_Makcu::MiddleDown() { return SendNoWait("km.middle(1)"); }
bool c_Makcu::MiddleUp() { return SendNoWait("km.middle(0)"); }
bool c_Makcu::Side1Down() { return SendNoWait("km.side1(1)"); }
bool c_Makcu::Side1Up() { return SendNoWait("km.side1(0)"); }
bool c_Makcu::Side2Down() { return SendNoWait("km.side2(1)"); }
bool c_Makcu::Side2Up() { return SendNoWait("km.side2(0)"); }

bool c_Makcu::Scroll(int delta)
{
    return SendNoWait("km.wheel(" + std::to_string(delta) + ")");
}

bool c_Makcu::LeftClick()
{
    SendNoWait("km.left(1)");
    return SendNoWait("km.left(0)");
}

bool c_Makcu::RightClick()
{
    SendNoWait("km.right(1)");
    return SendNoWait("km.right(0)");
}

bool c_Makcu::MiddleClick()
{
    SendNoWait("km.middle(1)");
    return SendNoWait("km.middle(0)");
}

bool c_Makcu::Side1Click()
{
    SendNoWait("km.side1(1)");
    return SendNoWait("km.side1(0)");
}

bool c_Makcu::Side2Click()
{
    SendNoWait("km.side2(1)");
    return SendNoWait("km.side2(0)");
}

// ─── Serial I/O ───────────────────────────────────────────────────────────────

bool c_Makcu::WriteString(HANDLE h, const std::string& s)
{
    DWORD written = 0;
    if (!WriteFile(h, s.data(), (DWORD)s.size(), &written, nullptr))
        return false;

    return written == s.size();
}

std::string c_Makcu::ReadAvailable(HANDLE h, DWORD totalWaitMs)
{
    std::string out;
    const ULONGLONG start = GetTickCount64();

    while ((GetTickCount64() - start) < totalWaitMs)
    {
        char buf[256];
        DWORD got = 0;

        if (!ReadFile(h, buf, sizeof(buf), &got, nullptr))
            break;

        if (got > 0)
        {
            out.append(buf, buf + got);

            if (out.find(">>> ") != std::string::npos)
                break;
        }
        else
        {
            Sleep(20);
        }
    }

    return out;
}

HANDLE c_Makcu::OpenSerial(const std::wstring& comPort, DWORD baud)
{
    std::wstring path = L"\\\\.\\" + comPort;

    HANDLE h = CreateFileW(
        path.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr);

    if (h == INVALID_HANDLE_VALUE)
        return INVALID_HANDLE_VALUE;

    DCB dcb = {};
    dcb.DCBlength = sizeof(dcb);

    if (!GetCommState(h, &dcb))
    {
        CloseHandle(h);
        return INVALID_HANDLE_VALUE;
    }

    dcb.BaudRate = baud;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_DISABLE;
    dcb.fDsrSensitivity = FALSE;
    dcb.fTXContinueOnXoff = TRUE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;
    dcb.fErrorChar = FALSE;
    dcb.fNull = FALSE;
    dcb.fRtsControl = RTS_CONTROL_DISABLE;
    dcb.fAbortOnError = FALSE;

    if (!SetCommState(h, &dcb))
    {
        CloseHandle(h);
        return INVALID_HANDLE_VALUE;
    }

    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 1000;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 500;
    timeouts.WriteTotalTimeoutMultiplier = 0;

    if (!SetCommTimeouts(h, &timeouts))
    {
        CloseHandle(h);
        return INVALID_HANDLE_VALUE;
    }

    SetupComm(h, 4096, 4096);
    PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_TXABORT);

    return h;
}

std::wstring c_Makcu::FindMakcuComPort()
{
    HDEVINFO hDevInfo = SetupDiGetClassDevsW(
        &GUID_DEVCLASS_PORTS,
        nullptr,
        nullptr,
        DIGCF_PRESENT);

    if (hDevInfo == INVALID_HANDLE_VALUE)
        return L"";

    SP_DEVINFO_DATA devInfoData = {};
    devInfoData.cbSize = sizeof(devInfoData);

    std::wstring result;
    DWORD index = 0;

    while (SetupDiEnumDeviceInfo(hDevInfo, index, &devInfoData))
    {
        std::wstring portName = GetRegistryPortName(hDevInfo, devInfoData);
        std::wstring hardwareId = GetDevicePropertyString(hDevInfo, devInfoData, SPDRP_HARDWAREID);

        if (!portName.empty() && ContainsI(hardwareId, L"VID_1A86&PID_55D3"))
        {
            result = portName;
            break;
        }

        ++index;
    }

    SetupDiDestroyDeviceInfoList(hDevInfo);
    return result;
}

std::wstring c_Makcu::GetDevicePropertyString(HDEVINFO hDevInfo, SP_DEVINFO_DATA& devInfoData, DWORD property)
{
    wchar_t buffer[2048] = {};
    DWORD regType = 0;

    if (SetupDiGetDeviceRegistryPropertyW(
        hDevInfo,
        &devInfoData,
        property,
        &regType,
        reinterpret_cast<PBYTE>(buffer),
        sizeof(buffer),
        nullptr))
    {
        return buffer;
    }

    return L"";
}

std::wstring c_Makcu::GetRegistryPortName(HDEVINFO hDevInfo, SP_DEVINFO_DATA& devInfoData)
{
    HKEY hKey = SetupDiOpenDevRegKey(
        hDevInfo,
        &devInfoData,
        DICS_FLAG_GLOBAL,
        0,
        DIREG_DEV,
        KEY_READ);

    if (hKey == INVALID_HANDLE_VALUE)
        return L"";

    wchar_t buffer[512] = {};
    DWORD type = 0;
    DWORD size = sizeof(buffer);
    std::wstring result;

    if (RegQueryValueExW(
        hKey,
        L"PortName",
        nullptr,
        &type,
        reinterpret_cast<LPBYTE>(buffer),
        &size) == ERROR_SUCCESS)
    {
        if (type == REG_SZ)
            result = buffer;
    }

    RegCloseKey(hKey);
    return result;
}

std::wstring c_Makcu::ToLower(std::wstring s)
{
    std::transform(s.begin(), s.end(), s.begin(),
        [](wchar_t c) { return (wchar_t)towlower(c); });
    return s;
}

bool c_Makcu::ContainsI(const std::wstring& haystack, const std::wstring& needle)
{
    return ToLower(haystack).find(ToLower(needle)) != std::wstring::npos;
}