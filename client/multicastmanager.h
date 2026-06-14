#ifndef MULTICASTMANAGER_H
#define MULTICASTMANAGER_H

#include <QObject>
#include <QUdpSocket>
#include <QNetworkInterface>
#include <QMessageBox>


/**
 * @brief 组播管理器
 *
 * 职责：
 * 1. 发送端：通过 UDP 组播发送视频帧数据
 * 2. 接收端：加入组播组，接收并转发视频帧数据
 *
 * 使用流程：
 * - 主播端：startSend() -> sendFrame() -> stop()
 * - 观众端：startReceive() -> 接收 frameReceived 信号 -> stop()
 */
class MulticastManager : public QObject
{
    Q_OBJECT
public:
    explicit MulticastManager(QObject *parent = nullptr);
    ~MulticastManager();

public:
    bool startSend(const QString& groupIp, int port);   // 启动发送端
    bool startReceive(const QString& groupIp, int port);// 启动接收端
    void stop();                                        // 停止发送/接收，释放资源
    void sendFrame(const QByteArray& data);             // 主播发送一帧视频数据


// 📶信号
signals:
    void frameReceived(const QByteArray& data); // 收到画面触发的信号
    void errorOccurred(const QString& error);   // 出错时报错

private slots:
    void Ready_Read();         // 当 UDP 套接字有数据到达时触发

private:
    QUdpSocket* m_socket;      // UDP套接字
    QString m_groupIp;         // 组播IP
    int m_port;                // 端口号
    bool m_isSending;          // 是否为发送模式？
    bool m_isReceiving;        // 是否为接收模式？
};

#endif // MULTICASTMANAGER_H
