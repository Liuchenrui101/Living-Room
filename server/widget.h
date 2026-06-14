#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QTcpServer>
#include <QTcpSocket>
#include <QList>
#include <QDataStream>
#include "messageserializer.h"
#include <QTcpSocket>
#include <QMessageBox>
#include "roommanager.h"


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
    void init_db();         // 链接数据库
    void init_network();    // 链接客户端


// 💻网络槽函数
public slots:
    void new_Connection();  // 客户端链接成功，分发通信套接字
    void ready_Read();      // 链接成功后，通信套接字解包
    void disconnected_ok(); // 断开链接后，删除通信套接字，释放资源


// 解包分支
private:
    void user_register(QTcpSocket* ptcpsocket,const QStringList &body);         // 解包分支 TYPE_REGISTER
    void user_login(QTcpSocket* ptcpsocket,const QStringList &body);            // 解包分支 TYPE_LOGIN
    void user_create_room(QTcpSocket* ptcpsocket,const QStringList &body);      // 解包分支 TYPE_CREATE_ROOM
    void user_join_room(QTcpSocket* ptcpsocket,const QStringList &body);        // 解包分支 TYPE_JOIN_ROOM
    void user_get_room_list(QTcpSocket* ptcpsocket,const QStringList &body);    // 解包分支 TYPE_GET_ROOM_LIST
    void user_get_room_users(QTcpSocket* ptcpsocket,const QStringList &body);   // 解包分支 TYPE_GET_ROOM_USERS
    void user_destroy_room(QTcpSocket* ptcpsocket,const QStringList &body);     // 解包分支 TYPE_DESTROY_ROOM
    void user_talking(QTcpSocket* ptcpsocket,const QStringList &body);          // 解包分支 TYPE_TALKING
    void user_start_live(QTcpSocket* socket, const QStringList& body);          // 解包分支 TYPE_START_LIVE
    void user_stop_live(QTcpSocket* socket, const QStringList& body);           // 解包分支 TYPE_STOP_LIVE


// 辅助方法
private:
    void broadcastRoomUpdate(int roomId);   // 📢通知房间内其他用户：有人进入
    void broadcastRoomDestroyed(int roomId);// 📢通知房间内其他用户：房间销毁


private:
    Ui::Widget *ui;

    // 套接字 + 列表
    QTcpServer* m_QTcpServer;            // 监听套接字
    QTcpSocket* existingSocket;          // 现有套接字
    QList<QTcpSocket*> m_clientSockets;  // 保存所有客户端连接的套接字的列表

    // 用户登录状态 map
    QMap<QTcpSocket*, QString> m_socketToUser;  // 套接字 → 用户名
    QMap<QString, QTcpSocket*> m_userToSocket;  // 用户名 → 套接字
    QMap<QTcpSocket*, bool> m_loginStatus;      // 套接字 → 登录状态

    // 用户房间状态 map
    QMap<QTcpSocket*, int> m_userToRoom;    // 套接字 → 房间Id （定位你在哪个房间）

    // 房间管理
    RoomManager m_RoomManager;  // 房间管理类
};
#endif // WIDGET_H
