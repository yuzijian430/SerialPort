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
    BOOL CalculateExpression(const CString& exp, double& outResult);

private:
    HICON m_hIcon;
    CComboBox m_cboCom;
    CString m_strSend;
    CString m_strReceive;
    CComControl m_Com;
    CWinThread* m_pReceiveThread;
    BOOL m_bThreadRunning; // 线程终止标志
};