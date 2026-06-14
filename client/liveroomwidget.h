#ifndef LIVEROOMWIDGET_H
#define LIVEROOMWIDGET_H

#include <QWidget>
#include <QTcpSocket>
#include <QInputDialog>
#include <QMessageBox>
#include "messageserializer.h"
#include <QListWidgetItem>
#include "roomwidget.h"

namespace Ui {
class LiveRoomWidget;
}

// 房间信息结构体（用于列表显示）
struct RoomInfo {
    int roomId;       // 房间Id
    QString roomName; // 房间名
    QString ownerName;// 主播名
};

class LiveRoomWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LiveRoomWidget(QTcpSocket* m_pTcpSocket , const QString& username , QWidget *parent = nullptr);
    ~LiveRoomWidget();

    // 设置用户信息（登录成功后传入）
    void setUserInfo(const QString& name);





// 🔘按钮槽函数
public slots:
    void create_Room();                         // 🔘按钮槽函数：创建房间
    void join_Room();                           // 🔘按钮槽函数：加入房间
    void Refresh_Clicked();                     // 🔘按钮槽函数：刷新房间列表
    void item_Clicked(QListWidgetItem* item);   // 🔘按钮槽函数：点击房间列表



// 💻网络槽函数
public slots:
    void ready_Read(); // 使用通信套接字解包

private:
    void loadRoomList(const QStringList& content);  // 解析并加载房间列表
    void showError(const QString& msg);             // 显示错误提示
    void enterRoom(int roomId, const QString& roomName, const QString& ownerName);  // 进入房间


// 解包分支
private:
    void handleCreateRoomResult(const QStringList &body);   // 创建房间的结果
    void handleJoinRoomResult(const QStringList &body);     // 加入房间的结果


private:
    Ui::LiveRoomWidget *ui;


    // 1.====变量类====
private:
    QTcpSocket* m_pTcpSocket;    // 与服务端的连接
    QString m_username;          // 当前登录用户
    QList<RoomInfo> m_roomList;  // 房间列表缓存（数组）
    QString join_room_id;        // 加入房间的Id


    // 2.====界面类====
private:
    RoomWidget* m_RoomWidget;    // 直播界面

    // 3.====辅助函数====
private:
    void refreshRoomList();                     // 刷新房间列表
    void getRoomList(const QStringList &body);  // 获取房间列表
    void requestRoomList();                     // 请求发送房间列表
};

#endif // LIVEROOMWIDGET_H
