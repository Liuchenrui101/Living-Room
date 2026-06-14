#ifndef MESSAGESERIALIZER_H
#define MESSAGESERIALIZER_H

#include <QObject>
#include <QStringList>
#include <QDataStream>
#include <QIODevice>
#include <QTcpSocket>

// 网络包状态类型枚举
typedef enum en_type{
    TYPE_REGISTER,         // 注册
    TYPE_LOGIN,            // 登录
    TYPE_CREATE_ROOM,      // 创建房间请求/响应
    TYPE_JOIN_ROOM,        // 加入房间请求/响应
    TYPE_GET_ROOM_LIST,    // 获取房间列表请求/响应
    TYPE_GET_ROOM_USERS,   // 获取房间用户列表
    TYPE_LEAVE_ROOM,       // 观众退出房间
    TYPE_DESTROY_ROOM,     // 主播销毁房间
    TYPE_ROOM_UPDATE,      // 房间信息更新（人数变化等）
    TYPE_TALKING,          // 聊天信息
    TYPE_START_LIVE,       // 开播请求
    TYPE_STOP_LIVE,        // 停播请求
} TYPE;


// 解包结果结构体
struct PacketResult {
    bool isValid = false;           // 是否成功解包
    TYPE type = TYPE_REGISTER;      // 包类型
    QStringList content;            // 包体内容
};

class MessageSerializer : public QObject
{
    Q_OBJECT
public:
    explicit MessageSerializer(QObject *parent = nullptr);// 构造

public:

    // === 打包相关 ===
    void set_content(const QStringList& content);       // 设置要打包的内容（字符串列表）
    void set_type(TYPE type);                           // 设置包的类型
    QByteArray data();                                  // 序列化打包

    // === 解包相关（使用 QDataStream 事务机制）===
    static PacketResult unpackFromSocket(QTcpSocket* ptcpsocket);// 解包：从 ptcpsocket 中读取一个完整的包

private:
    unsigned int m_header = 0;  // 序列化后的包头长度
    unsigned char m_type = 0;   //  包体类型（）
    QStringList m_content;      // 数组：序列化后的包体内容

    // 清理缓存
    void clear();


signals:


};

#endif // MESSAGESERIALIZER_H
