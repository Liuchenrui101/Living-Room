#include "messageserializer.h"

MessageSerializer::MessageSerializer(QObject *parent)
    : QObject{parent}
{

}





// 设置要打包的内容（字符串列表）
void MessageSerializer::set_content(const QStringList &content)
{
    m_content = content;
}





// 设置包的类型
void MessageSerializer::set_type(TYPE type)
{
    m_type = (unsigned char)type;
    return;
}





// 序列化打包成字节数组
QByteArray MessageSerializer::data()
{
    // 序列化包体
    QByteArray bodyData;
    QDataStream bodyStream(&bodyData, QIODevice::WriteOnly);
    bodyStream << m_content;

    m_header = bodyData.length();// 计算序列化后包体长度

    // 序列化包头+包类型+包体
    QByteArray fullPacket;
    QDataStream packetStream(&fullPacket, QIODevice::WriteOnly);
    packetStream << m_header << m_type << m_content;

    // 返回完整的包: fullPacket
    return fullPacket;

}





// 解包：从 ptcpsocket 中读取一个完整的包（使用事务机制处理粘包/半包,保证消息边界顺利读取）
PacketResult MessageSerializer::unpackFromSocket(QTcpSocket *ptcpsocket)
{
    // 初始化结构体，准备一个空容器
    PacketResult result;

    // 判断套接字状态和数据量
    if (!ptcpsocket || ptcpsocket->bytesAvailable() == 0) {
        return result;
    }

    // 开始事务 —— 关键！如果后续 commit 不调用，数据会回滚
    QDataStream stream(ptcpsocket);
    stream.startTransaction();

    // 1. 读取包头（4字节，包体长度）
    unsigned int header = 0;
    stream >> header;

    if (stream.status() != QDataStream::Ok) {

        // 数据不足，回滚事务，等待更多数据
        stream.rollbackTransaction();
        return result;
    }

    // 2. 读取包类型（1字节）
    unsigned char type = 0;
    stream >> type;

    if (stream.status() != QDataStream::Ok) {

        stream.rollbackTransaction();
        return result;
    }

    // 3. 读取包体（长度为 header）
    QStringList content;
    stream >> content;

    if (stream.status() != QDataStream::Ok) {

        stream.rollbackTransaction();
        return result;
    }

    // 所有数据都完整读取，提交事务
    stream.commitTransaction();

    // 填充结果
    result.isValid = true;
    result.type = static_cast<TYPE>(type);
    result.content = content;

    return result;// 返回解包结果（结构体）
}









