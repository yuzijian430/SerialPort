#pragma once
#include "CComControl.h"

class CSerialPortDlg : public CDialogEx
{
public:
    CSerialPortDlg(CWnd* pParent = nullptr);
    virtual ~CSerialPortDlg();

    enum { IDD = IDD_SERIALPORT_DIALOG };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    DECLARE_MESSAGE_MAP()

    afx_msg void OnBnClickedButtonSend();
    afx_msg void OnBnClickedButtonQuit();
    static UINT ReceiveThread(LPVOID pParam);
    afx_msg LRESULT OnReceiveMsg(WPARAM wParam, LPARAM lParam);

private:
    HICON m_hIcon;
    CComboBox m_cboCom;
    CString m_strSend;
    CString m_strReceive;
    CComControl m_Com;
    // 初始化线程指针，解决C26495
    CWinThread* m_pReceiveThread = nullptr;
};