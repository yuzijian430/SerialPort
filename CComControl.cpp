#include "pch.h"
#include "CComControl.h"

CComControl::CComControl()
{
    // 成员变量已在头文件初始化，这里仅做兜底
    m_hCom = INVALID_HANDLE_VALUE;
    m_bComId = 1;
    m_bByteSize = 8;
    m_bStopBits = ONESTOPBIT;
    m_bParity = NOPARITY;
    m_dwBaudRate = CBR_9600;
    m_bEvtChar = 0;
    m_fBinary = TRUE;
    m_bConnected = FALSE;
    m_fXonXoff = FALSE;
    m_bFlowCtrl = 0;
}

CComControl::CComControl(BYTE bComId, BYTE bByteSize, BYTE bStopBits, BYTE bParity,
    DWORD dwBaudRate, WORD fChEVL, char bEvtChar, DWORD fBinary)
{
    m_hCom = INVALID_HANDLE_VALUE;
    m_bComId = bComId;
    m_bByteSize = bByteSize;
    m_bStopBits = bStopBits;
    m_bParity = bParity;
    m_dwBaudRate = dwBaudRate;
    m_bEvtChar = bEvtChar;
    m_fBinary = fBinary;
    m_bConnected = FALSE;
    m_fXonXoff = FALSE;
    m_bFlowCtrl = 0;
}

CComControl::~CComControl()
{
    CloseConnection();
}

BOOL CComControl::OpenConnection()
{
    CString strCom;
    strCom.Format(_T("COM%d"), m_bComId);

    // 去掉重叠IO，避免新手踩坑
    m_hCom = CreateFile(
        strCom,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (m_hCom == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        CString errMsg;
        errMsg.Format(_T("打开串口失败！错误码：%d"), err);
        MessageBox(NULL, errMsg, _T("错误"), MB_OK);
        return FALSE;
    }

    // 配置超时
    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadTotalTimeoutConstant = 100;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 100;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    SetCommTimeouts(m_hCom, &timeouts);

    // 配置串口参数
    DCB dcb = { 0 };
    dcb.DCBlength = sizeof(DCB);
    GetCommState(m_hCom, &dcb);
    dcb.BaudRate = m_dwBaudRate;
    dcb.ByteSize = m_bByteSize;
    dcb.StopBits = m_bStopBits;
    dcb.Parity = m_bParity;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;
    SetCommState(m_hCom, &dcb);

    m_bConnected = TRUE;
    return TRUE;
}

BOOL CComControl::SetupConnection()
{
    if (!m_hCom || m_hCom == INVALID_HANDLE_VALUE)
        return FALSE;

    DCB dcb = { 0 };
    dcb.DCBlength = sizeof(DCB);
    GetCommState(m_hCom, &dcb);
    dcb.BaudRate = m_dwBaudRate;
    dcb.ByteSize = m_bByteSize;
    dcb.StopBits = m_bStopBits;
    dcb.Parity = m_bParity;
    SetCommState(m_hCom, &dcb);
    return TRUE;
}

void CComControl::CloseConnection()
{
    if (m_hCom != INVALID_HANDLE_VALUE)
    {
        CloseHandle(m_hCom);
        m_hCom = INVALID_HANDLE_VALUE;
    }
    m_bConnected = FALSE;
}

// 实现必须带const，和头文件完全一致
HANDLE CComControl::GetComHandle() const
{
    return m_hCom;
}

// 实现必须带const，和头文件完全一致
BOOL CComControl::IsConnected() const
{
    return m_bConnected;
}