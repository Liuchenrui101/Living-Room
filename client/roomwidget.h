#ifndef ROOMWIDGET_H
#define ROOMWIDGET_H

#include <QWidget>
#include <QCloseEvent>
#include <QTcpSocket>
#include <QMediaPlayer>
#include <QVideoSink>
#include <QVideoWidget>
#include <QTimer>
#include <QTime>
#include <QBuffer>
#include <QDataStream>
#include <QFile>
#include <QVideoFrame>
#include "messageserializer.h"
#include "multicastmanager.h"


namespace Ui {
class RoomWidget;
}

class RoomWidget : public QWidget
{
    Q_OBJECT

public:
    explicit RoomWidget(QTcpSocket* socket ,                // 通信套接字
                        int roomId ,                        // 房间Id
                        bool isOwner ,                      // 主播/观众 标记
                        const QString& username,            // 用户名
                        const QString& multicastIp = "",    // 组播IP
                        int multicastPort = 0,              // 组播端口
                        QWidget *parent = nullptr);

    ~RoomWidget();





// 📶信号
signals:
    void backToHall();// 📶关闭界面，发送信号

// 初始化
public:
    void init_Receive();// 初始化组播接收端


// 💻网络槽函数
public slots:
    void ready_Read();                            // TCP数据接收
    void Video_Frame(const QVideoFrame& frame);   // 视频帧捕获

// 🔘按钮槽函数
    void pushButton_destroyRoom();// 销毁房间
    void pushButton_startLive();  // 开播
    void pushButton_StopLive();   // 切断视频画面
    void pushButton_send();       // 发送消息


// 辅助函数
private:
    void requestUserList();                             // 发送请求：房间用户列表
    void Video_Frame_Received(const QByteArray& data);  // 观众监听收到的视频帧

// 解包分支
private:
    void handleUserList(const QStringList &body);       // TYPE_GET_ROOM_USERS
    void handleRoomDestroyed(const QStringList &body);  // TYPE_DESTROY_ROOM
    void handleChatMessage(const QStringList& body);    // TYPE_TALKING
    void handleStartLiveResult(const QStringList& body);// TYPE_START_LIVE




private:
    Ui::RoomWidget *ui;

private:
    void closeEvent(QCloseEvent* event) override;

// 私有变量
private:
    QTcpSocket* m_pTcpSocket;// 通信套接字
    bool m_isOwner;          // 是否是主播？
    int m_roomId;            //房间Id
    QString m_username;      // 用户名


    // 组播相关
    MulticastManager* m_multicastManager;   // 组播管理器
    QString m_multicastIp;                  // 组播IP
    int m_multicastPort;                    // 组播端口

    // 视频相关
    QMediaPlayer* m_player;     // 媒体播放器
    QVideoSink* m_videoSink;    // 截帧器

    // 帧序号（用于检测丢包）
    int m_expectedFrameSeq;     // 预期帧序号
};

#endif // ROOMWIDGET_H
