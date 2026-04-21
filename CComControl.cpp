#include "pch.h"
#include "CComControl.h"

CComControl::CComControl()
{
    m_hCom = INVALID_HANDLE_VALUE;
    m_bComId = 1;
    m_bByteSize = 8;
    m_bStopBits = ONESTOPBIT;
    m_bParity = NOPARITY;
    m_dwBaudRate = CBR_9600;
    m_bConnected = FALSE;
}

CComControl::~CComControl()
{
    CloseConnection();
}

void CComControl::SetComId(BYTE comId)
{
    if (IsConnected())
        CloseConnection();
    m_bComId = comId;
}

BOOL CComControl::OpenConnection()
{
    if (m_bConnected)
        CloseConnection();

    CString strCom;
    strCom.Format(_T("COM%d"), m_bComId);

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
        errMsg.Format(_T("´ò¿ª%sÊ§°Ü£¡´íÎóÂë£º%d"), strCom, err);
        MessageBox(NULL, errMsg, _T("´íÎó"), MB_OK);
        return FALSE;
    }

    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.ReadTotalTimeoutConstant = 100;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 100;
    SetCommTimeouts(m_hCom, &timeouts);

    DCB dcb = { 0 };
    dcb.DCBlength = sizeof(DCB);
    GetCommState(m_hCom, &dcb);
    dcb.BaudRate = m_dwBaudRate;
    dcb.ByteSize = m_bByteSize;
    dcb.StopBits = m_bStopBits;
    dcb.Parity = m_bParity;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;
    SetCommState(m_hCom, &dcb);

    m_bConnected = TRUE;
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

HANDLE CComControl::GetComHandle() const
{
    return m_hCom;
}

BOOL CComControl::IsConnected() const
{
    return m_bConnected;
}