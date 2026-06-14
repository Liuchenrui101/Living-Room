#include "multicastmanager.h"

MulticastManager::MulticastManager(QObject *parent)
    : QObject{parent}
    , m_socket(nullptr)
    , m_groupIp()
    , m_port(0)
    , m_isSending(false)
    , m_isReceiving(false)
{

}

MulticastManager::~MulticastManager()
{
    stop();
}



// 启动发送端
bool MulticastManager::startSend(const QString &groupIp , int port)
{
    // 如果已经在运行，先停止
    if (m_isSending || m_isReceiving) stop();

    // 创建UDP套接字
    m_socket = new QUdpSocket(this);
    m_groupIp = groupIp;
    m_port = port;
    m_isSending = true;

    return true;
}



// 启动接收端
bool MulticastManager::startReceive(const QString &groupIp, int port)
{
    // 如果已经在运行，先停止
    if (m_isSending || m_isReceiving) stop();


    // 创建UDP套接字
    m_socket = new QUdpSocket(this);
    m_groupIp = groupIp;
    m_port = port;
    m_isReceiving = true;

    // 绑定到本地端口（监听所有网络接口）
    if (!m_socket->bind(QHostAddress::AnyIPv4, port)) return false;


    // 加入组播组
    QHostAddress groupAddr(groupIp);
    if (!m_socket->joinMulticastGroup(groupAddr)) return false;


    // 连接数据到达信号
    connect(m_socket, &QUdpSocket::readyRead, this, &MulticastManager::Ready_Read);

    return true;
}



// 停止发送/接收，释放资源
void MulticastManager::stop()
{
    if (m_socket) {

        // 如果是接收模式，需要离开组播组
        if (m_isReceiving) {
            m_socket->leaveMulticastGroup(QHostAddress(m_groupIp));
        }

        m_socket->close();
        m_socket->deleteLater();
        m_socket = nullptr;
    }

    m_isSending = false;
    m_isReceiving = false;

    return;
}



// 主播发送一帧视频数据
void MulticastManager::sendFrame(const QByteArray &data)
{
    // 校验发送是否初始化
    if (!m_isSending || !m_socket) return;


    // 组播发送
    QHostAddress groupAddr(m_groupIp);
    qint64 bytes = m_socket->writeDatagram(data, groupAddr, m_port);

    // 检验该帧是否发送失败
    if (bytes == -1) return;

    return;

}



// 当 UDP 套接字有数据到达时触发
void MulticastManager::Ready_Read()
{
    // 校验接收状态是否正常
    if (!m_isReceiving || !m_socket) return;


    // 读取所有待处理的数据包
    while (m_socket->hasPendingDatagrams()) {

        QByteArray buffer;
        buffer.resize(m_socket->pendingDatagramSize());

        QHostAddress senderAddr;
        quint16 senderPort;

        // 读取数据包
        qint64 bytes = m_socket->readDatagram(buffer.data(), buffer.size(),
                                              &senderAddr, &senderPort);

        // 发射信号，通知上层处理
        if (bytes > 0) emit frameReceived(buffer);
    }

    return;
}













