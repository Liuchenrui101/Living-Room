#ifndef ROOMMANAGER_H
#define ROOMMANAGER_H

#include <QMap>
#include <QList>
#include <QString>
#include <QTcpSocket>

// 房间信息结构体
struct Room {

    int roomId;                        // 房间号
    QString roomName;                  // 房间名
    QString ownerName;                 // 主播名
    QTcpSocket* ownerSocket;           // 主播socket（用于断线检测）
    QList<QTcpSocket*> users;          // 房间内所有用户（包括主播）
    int maxUsers = 100;                // 最大用户数量

    QString multicastIp;               // 组播IP地址
    int multicastPort;                 // 组播端口


    // 辅助方法
    int currentUsers() const { return users.size(); }
    bool isFull() const { return users.size() >= maxUsers; }
    bool isEmpty() const { return users.isEmpty(); }
    bool isOwner(QTcpSocket* socket) const { return ownerSocket == socket; }
};



class RoomManager
{
public:
    RoomManager();


    // ========== 1. 房间管理核心接口 ==========

    // 主播创建房间
    int createRoom(const QString& roomName,
                   const QString& ownerName,
                   QTcpSocket* ownerSocket);

    // 主播销毁房间
    bool destroyRoom(int roomId);

    // 观众加入房间
    bool joinRoom(int roomId,
                  QTcpSocket* userSocket,
                  const QString& userName);

    // 添加用户到房间信息
    bool addUserToRoom(int roomId, QTcpSocket* userSocket);

    // 移除用户
    void removeUserFromRoom(QTcpSocket* socket);









    // ========== 2. 查询接口 ==========

    // 获取房间信息
    Room* getRoom(int roomId);

    // 获取所有房间
    QList<Room> getAllRooms() const;

    // 获取房间内所有用户socket（用于广播）
    QList<QTcpSocket*> getRoomUsers(int roomId) const;

    // 通过套接字查找房间Id
    int getRoomIdBySocket(QTcpSocket* socket) const;





private:
    QMap<int, Room> m_rooms;              // 房间号 ➡ Room 结构体
    QMap<QTcpSocket*, int> m_userToRoom;  // 套接字 → 房间号 （定位你在哪个房间）
    int m_nextRoomId;                     // 下一个可用的房间号

private:

    // 生成唯一房间号✅
    int generateRoomId();


};

#endif // ROOMMANAGER_H
