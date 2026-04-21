#pragma once
#include <afxwin.h>

class CComControl
{
public:
    CComControl();
    virtual ~CComControl();

    BOOL OpenConnection();
    void CloseConnection();
    HANDLE GetComHandle() const;
    BOOL IsConnected() const;
    void SetComId(BYTE comId);

protected:
    HANDLE m_hCom;
    BYTE m_bComId;
    BYTE m_bByteSize;
    BYTE m_bStopBits;
    BYTE m_bParity;
    DWORD m_dwBaudRate;
    BOOL m_bConnected;
};