#pragma once
#include <windows.h>
#include <afxwin.h>

class CComControl
{
public:
    CComControl();
    CComControl(BYTE bComId, BYTE bByteSize, BYTE bStopBits, BYTE bParity,
        DWORD dwBaudRate, WORD fChEVL, char bEvtChar, DWORD fBinary);
    ~CComControl();

    BOOL OpenConnection();
    BOOL SetupConnection();
    void CloseConnection();
    // 声明必须带const，和cpp实现完全一致
    HANDLE GetComHandle() const;
    BOOL IsConnected() const;

private:
    HANDLE m_hCom = INVALID_HANDLE_VALUE;  // 初始化，解决C26495
    BYTE m_bComId = 1;
    BYTE m_bByteSize = 8;
    BYTE m_bStopBits = ONESTOPBIT;
    BYTE m_bParity = NOPARITY;
    DWORD m_dwBaudRate = CBR_9600;
    char m_bEvtChar = 0;
    BOOL m_fBinary = TRUE;
    BOOL m_bConnected = FALSE;
    BOOL m_fXonXoff = FALSE;
    BYTE m_bFlowCtrl = 0;  // 初始化，解决C26495
};