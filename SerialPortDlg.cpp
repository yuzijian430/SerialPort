#include "pch.h"
#include "SerialPort.h"
#include "SerialPortDlg.h"
#include "afxdialogex.h"
#include <ctype.h>
#include <math.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CSerialPortDlg::CSerialPortDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_SERIALPORT_DIALOG, pParent)
    , m_strSend(_T(""))
    , m_strReceive(_T(""))
    , m_pReceiveThread(nullptr)
    , m_bThreadRunning(TRUE)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

CSerialPortDlg::~CSerialPortDlg()
{
    // 先终止线程，再关闭串口，彻底释放
    m_bThreadRunning = FALSE;
    if (m_pReceiveThread)
    {
        WaitForSingleObject(m_pReceiveThread->m_hThread, 2000);
    }
    m_Com.CloseConnection();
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

    // 启动接收线程
    m_pReceiveThread = AfxBeginThread(ReceiveThread, this, 0, 0, 0, NULL);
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

BOOL CSerialPortDlg::CalculateExpression(const CString& exp, double& outResult)
{
    double numStack[100];
    TCHAR opStack[100];
    int nTop = -1, oTop = -1;
    int len = exp.GetLength();
    int i = 0;

    while (i < len)
    {
        if (exp[i] == ' ') { i++; continue; }
        if (_istdigit(exp[i]) || exp[i] == '.')
        {
            CString numStr;
            while (i < len && (_istdigit(exp[i]) || exp[i] == '.'))
                numStr += exp[i++];
            numStack[++nTop] = _ttof(numStr);
        }
        else if (exp[i] == '(')
        {
            opStack[++oTop] = exp[i++];
        }
        else if (exp[i] == ')')
        {
            while (oTop >= 0 && opStack[oTop] != '(')
            {
                if (nTop < 1) return FALSE;
                double b = numStack[nTop--];
                double a = numStack[nTop--];
                TCHAR op = opStack[oTop--];
                if (op == '+') numStack[++nTop] = a + b;
                else if (op == '-') numStack[++nTop] = a - b;
                else if (op == '*') numStack[++nTop] = a * b;
                else if (op == '/') { if (fabs(b) < 1e-6) return FALSE; numStack[++nTop] = a / b; }
            }
            if (oTop < 0 || opStack[oTop] != '(') return FALSE;
            oTop--; i++;
        }
        else if (exp[i] == '+' || exp[i] == '-' || exp[i] == '*' || exp[i] == '/')
        {
            TCHAR curr = exp[i];
            while (oTop >= 0 && opStack[oTop] != '(')
            {
                TCHAR top = opStack[oTop];
                int pCurr = (curr == '*' || curr == '/') ? 2 : 1;
                int pTop = (top == '*' || top == '/') ? 2 : 1;
                if (pTop >= pCurr)
                {
                    if (nTop < 1) return FALSE;
                    double b = numStack[nTop--];
                    double a = numStack[nTop--];
                    TCHAR op = opStack[oTop--];
                    if (op == '+') numStack[++nTop] = a + b;
                    else if (op == '-') numStack[++nTop] = a - b;
                    else if (op == '*') numStack[++nTop] = a * b;
                    else if (op == '/') { if (fabs(b) < 1e-6) return FALSE; numStack[++nTop] = a / b; }
                }
                else break;
            }
            opStack[++oTop] = curr; i++;
        }
        else i++;
    }

    while (oTop >= 0)
    {
        if (opStack[oTop] == '(') return FALSE;
        if (nTop < 1) return FALSE;
        double b = numStack[nTop--];
        double a = numStack[nTop--];
        TCHAR op = opStack[oTop--];
        if (op == '+') numStack[++nTop] = a + b;
        else if (op == '-') numStack[++nTop] = a - b;
        else if (op == '*') numStack[++nTop] = a * b;
        else if (op == '/') { if (fabs(b) < 1e-6) return FALSE; numStack[++nTop] = a / b; }
    }

    if (nTop == 0) { outResult = numStack[0]; return TRUE; }
    return FALSE;
}

// ===================== 核心修改：Send按钮自动切换串口 =====================
void CSerialPortDlg::OnBnClickedButtonSend()
{
    UpdateData(TRUE);

    // 1. 获取当前选择的串口号
    int nSel = m_cboCom.GetCurSel();
    if (nSel < 0) { MessageBox(_T("请选择串口")); return; }

    CString strCom;
    m_cboCom.GetLBText(nSel, strCom);
    int comId = _ttoi(strCom.Mid(3));

    // 2. 关键：先彻底关闭旧串口，再打开新选择的串口
    m_Com.CloseConnection();
    m_Com.SetComId(comId);

    if (!m_Com.OpenConnection())
    {
        MessageBox(_T("串口打开失败"));
        return;
    }

    if (m_strSend.IsEmpty()) return;

    // 3. 表达式计算和发送
    CString exp = m_strSend;
    CString sendStr;

    bool isExpr = false;
    for (int i = 0; i < exp.GetLength(); i++)
        if (exp[i] == '+' || exp[i] == '-' || exp[i] == '*' || exp[i] == '/')
        {
            isExpr = true; break;
        }

    if (isExpr)
    {
        double res;
        if (CalculateExpression(exp, res))
            sendStr.Format(_T("%s=%.2f"), exp, res);
        else { MessageBox(_T("表达式格式错误")); return; }
    }
    else sendStr = exp;

    DWORD dwWrite;
    CStringA sendAnsi(sendStr);
    WriteFile(m_Com.GetComHandle(), sendAnsi, sendAnsi.GetLength(), &dwWrite, NULL);

    m_strSend.Empty();
    UpdateData(FALSE);
}

void CSerialPortDlg::OnBnClickedButtonQuit()
{
    m_bThreadRunning = FALSE;
    if (m_pReceiveThread)
    {
        WaitForSingleObject(m_pReceiveThread->m_hThread, 2000);
    }
    m_Com.CloseConnection();
    CDialogEx::OnOK();
}

// ===================== 接收线程：彻底修复占用问题 =====================
UINT CSerialPortDlg::ReceiveThread(LPVOID pParam)
{
    CSerialPortDlg* pDlg = static_cast<CSerialPortDlg*>(pParam);
    char buf[1024];
    DWORD dwRead = 0;

    while (pDlg->m_bThreadRunning)
    {
        // 串口没打开时，循环等待，不占用资源
        if (!pDlg->m_Com.IsConnected())
        {
            Sleep(100);
            continue;
        }

        // 串口打开时，读取数据
        BOOL ret = ReadFile(
            pDlg->m_Com.GetComHandle(),
            buf,
            1023,
            &dwRead,
            NULL
        );

        if (ret && dwRead > 0)
        {
            buf[dwRead] = '\0';
            char* pBuf = new char[dwRead + 1];
            memcpy(pBuf, buf, dwRead + 1);
            pDlg->PostMessage(WM_USER + 1, (WPARAM)pBuf, dwRead);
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

    // 1. 先把收到的数据转成CString
    CString strRecv(buf, len);
    strRecv.Trim(); // 去掉首尾空格、换行

    // 2. 判断是不是表达式（有没有+-*/）
    bool isExpr = false;
    for (int i = 0; i < strRecv.GetLength(); i++)
    {
        if (strRecv[i] == '+' || strRecv[i] == '-' || strRecv[i] == '*' || strRecv[i] == '/')
        {
            isExpr = true;
            break;
        }
    }

    CString displayStr;
    if (isExpr)
    {
        // 3. 如果是表达式，计算结果
        double res;
        if (CalculateExpression(strRecv, res))
        {
            displayStr.Format(_T("%s=%.2f"), strRecv, res);
        }
        else
        {
            // 表达式格式错误，原样显示
            displayStr = strRecv + _T("（表达式错误）");
        }
    }
    else
    {
        // 不是表达式，直接显示
        displayStr = strRecv;
    }

    // 4. 追加到接收框，换行
    m_strReceive += displayStr + _T("\r\n");
    UpdateData(FALSE);

    delete[] buf;
    return 0;
}