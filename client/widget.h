#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QString>
#include <QMessageBox>
#include <QTcpSocket>
#include "liveroomwidget.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class Widget;
}
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

public:
    QTcpSocket* m_pTcpSocket;// 通信套接字

public:
    void init_network();

// 🔘按钮槽函数
public slots:
    void registerbtn_clicked();   // 用户点击 “注册” 按钮
    void loginbtn_clicked();      // 用户点击 “登录” 按钮

// 💻网络槽函数
public slots:
    void connected_ok();    // 若链接服务器成功,则按钮可用
    void ready_Read();      // 接收到服务器发来的消息


private:
    Ui::Widget *ui;                     // 初始主界面
    LiveRoomWidget* m_liveroomwidget;   // 直播间列表窗口

// 解包分支
private:
    void handleRegisterResult(const QStringList &body); // 根据返回的注册结果弹窗
    void handleLoginResult(const QStringList &body);    // 根据返回的登录结果弹窗


};
#endif // WIDGET_H
