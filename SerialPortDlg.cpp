#include "pch.h"
#include "SerialPort.h"
#include "SerialPortDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CSerialPortDlg::CSerialPortDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_SERIALPORT_DIALOG, pParent)
    , m_strSend(_T(""))
    , m_strReceive(_T(""))
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

CSerialPortDlg::~CSerialPortDlg()
{
    if (m_pReceiveThread)
    {
        m_Com.CloseConnection();
        WaitForSingleObject(m_pReceiveThread->m_hThread, 2000);
    }
}

void CSerialPortDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_EDIT_SEND, m_strSend);
    DDX_Text(pDX, IDC_EDIT_RECEIVE, m_strReceive);
    DDX_Control(pDX, IDC_COMBO_COM, m_cboCom);
}

BEGIN_MESSAGE_MAP(CSerialPortDlg, CDialogEx)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_BN_CLICKED(IDC_BUTTON_SEND, &CSerialPortDlg::OnBnClickedButtonSend)
    ON_BN_CLICKED(IDC_BUTTON_QUIT, &CSerialPortDlg::OnBnClickedButtonQuit)
    ON_MESSAGE(WM_USER + 1, &CSerialPortDlg::OnReceiveMsg)
END_MESSAGE_MAP()

BOOL CSerialPortDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    m_cboCom.AddString(_T("COM1"));
    m_cboCom.AddString(_T("COM2"));
    m_cboCom.SetCurSel(0);

    if (!m_Com.OpenConnection())
    {
        MessageBox(_T("串口打开失败！"), _T("错误"), MB_OK);
    }

    m_pReceiveThread = AfxBeginThread(ReceiveThread, this);

    return TRUE;
}

void CSerialPortDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    CDialogEx::OnSysCommand(nID, lParam);
}

void CSerialPortDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}

HCURSOR CSerialPortDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void CSerialPortDlg::OnBnClickedButtonSend()
{
    UpdateData(TRUE);

    if (!m_Com.IsConnected()) {
        MessageBox(_T("串口未打开！"));
        return;
    }
    if (m_strSend.IsEmpty()) return;

    CString exp = m_strSend;
    CString sendStr;

    // ===================== 自动判断：表达式就计算，文本就直接发 =====================
    bool isExpression = false;
    for (int i = 0; i < exp.GetLength(); i++) {
        if (exp[i] == '+' || exp[i] == '-' || exp[i] == '*' || exp[i] == '/') {
            isExpression = true;
            break;
        }
    }

    if (isExpression) {
        // --- 发送表达式：自动拼成 表达式=结果 ---
        double a, b;
        TCHAR op = 0;
        int pos = -1;

        for (int i = 0; i < exp.GetLength(); i++) {
            if (exp[i] == '+' || exp[i] == '-' || exp[i] == '*' || exp[i] == '/') {
                op = exp[i];
                pos = i;
                break;
            }
        }

        if (pos != -1) {
            CString strA = exp.Left(pos);
            CString strB = exp.Mid(pos + 1);
            a = _ttof(strA);
            b = _ttof(strB);
            double res = 0;

            switch (op) {
            case '+': res = a + b; break;
            case '-': res = a - b; break;
            case '*': res = a * b; break;
            case '/':
                if (b == 0) {
                    MessageBox(_T("除零错误"));
                    return;
                }
                res = a / b;
                break;
            }
            sendStr.Format(_T("%s=%.2f"), exp, res);
        }
    }
    else {
        // --- 发送文本：直接发送原文 ---
        sendStr = exp;
    }

    // 发送
    DWORD dwWrite;
    CStringA sendAnsi(sendStr);
    WriteFile(m_Com.GetComHandle(), sendAnsi, sendAnsi.GetLength(), &dwWrite, NULL);

    m_strSend.Empty();
    UpdateData(FALSE);
}

void CSerialPortDlg::OnBnClickedButtonQuit()
{
    m_Com.CloseConnection();
    if (m_pReceiveThread)
    {
        WaitForSingleObject(m_pReceiveThread->m_hThread, 2000);
    }
    CDialogEx::OnOK();
}

UINT CSerialPortDlg::ReceiveThread(LPVOID pParam)
{
    CSerialPortDlg* pDlg = static_cast<CSerialPortDlg*>(pParam);
    char buf[1024] = { 0 };
    DWORD dwRead = 0;

    while (pDlg->m_Com.IsConnected())
    {
        BOOL ret = ReadFile(
            pDlg->m_Com.GetComHandle(),
            buf,
            1023,
            &dwRead,
            nullptr
        );

        if (ret && dwRead > 0)
        {
            buf[dwRead] = '\0';
            // 堆上分配内存，避免栈覆盖，修复类型转换
            char* pBuf = new char[dwRead + 1];
            memcpy(pBuf, buf, dwRead + 1);
            // 用PostMessage，避免SendMessage阻塞
            pDlg->PostMessage(WM_USER + 1, reinterpret_cast<WPARAM>(pBuf), static_cast<LPARAM>(dwRead));
        }

        Sleep(50);
        ZeroMemory(buf, sizeof(buf));
    }

    return 0;
}

LRESULT CSerialPortDlg::OnReceiveMsg(WPARAM wParam, LPARAM lParam)
{
    char* buf = reinterpret_cast<char*>(wParam);
    DWORD len = static_cast<DWORD>(lParam);

    // 转成字符串
    CString strRecv(buf);

    // ===================== 自动判断：是表达式就计算，不是就直接显示 =====================
    bool isExpression = false;
    for (int i = 0; i < strRecv.GetLength(); i++) {
        if (strRecv[i] == '+' || strRecv[i] == '-' || strRecv[i] == '*' || strRecv[i] == '/') {
            isExpression = true;
            break;
        }
    }

    if (isExpression) {
        // --- 是表达式：计算后显示 表达式=结果 ---
        double a, b;
        TCHAR op = 0;
        int pos = -1;

        for (int i = 0; i < strRecv.GetLength(); i++) {
            if (strRecv[i] == '+' || strRecv[i] == '-' || strRecv[i] == '*' || strRecv[i] == '/') {
                op = strRecv[i];
                pos = i;
                break;
            }
        }

        if (pos != -1) {
            CString strA = strRecv.Left(pos);
            CString strB = strRecv.Mid(pos + 1);
            a = _ttof(strA);
            b = _ttof(strB);
            double res = 0;

            switch (op) {
            case '+': res = a + b; break;
            case '-': res = a - b; break;
            case '*': res = a * b; break;
            case '/':
                if (b == 0) {
                    m_strReceive += strRecv + _T("=除零错误\r\n");
                    UpdateData(FALSE);
                    delete[] buf;
                    return 0;
                }
                res = a / b;
                break;
            }
            CString show;
            show.Format(_T("%s=%.2f\r\n"), strRecv, res);
            m_strReceive += show;
        }
    }
    else {
        // --- 不是表达式：直接显示原文 ---
        m_strReceive += strRecv + _T("\r\n");
    }

    UpdateData(FALSE);
    delete[] buf;
    return 0;
}