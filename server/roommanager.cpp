#include "roommanager.h"
#include <QDebug>
#include <QMessageBox>

RoomManager::RoomManager()
    : m_nextRoomId(1000)  // 初始化房间 Id 从1000开始
{
}





// 主播创建房间：传入房间名、用户名、通信套接字。返回 int roomId
int RoomManager::createRoom(const QString &roomName, const QString &ownerName, QTcpSocket *ownerSocket)
{
    // 校验 ownerSocket 和 roomName 是否为空，若空返回 -1 做判断
    if (!ownerSocket) return -1;
    if (roomName.isEmpty()) return -1;


    // 生成房间号
    int roomId = generateRoomId();

    // 构建房间信息
    Room room;
    room.roomId = roomId;
    room.roomName = roomName;
    room.ownerName = ownerName;
    room.ownerSocket = ownerSocket;
    room.users.append(ownerSocket);  // 用户列表


    // 保存到 map<roomId,Room>，房间信息更新
    m_rooms[roomId] = room;

    // 建立 map 映射：主播套接字 ➡ roomId
    m_userToRoom[ownerSocket] = roomId;

    return roomId;
}




// 主播销毁房间
bool RoomManager::destroyRoom(int roomId)
{
    // 判断是否有这个房间
    if (!m_rooms.contains(roomId)) return false;


    // 清理用户到房间的映射
    Room& room = m_rooms[roomId];
    for (QTcpSocket* socket : room.users) {
        m_userToRoom.remove(socket);
    }


    // 根据 Id ，删除 map 中的这个房间
    m_rooms.remove(roomId);


    return true;
}



// 添加用户到房间信息
bool RoomManager::addUserToRoom(int roomId, QTcpSocket *userSocket)
{
    // 1. 判断
    if (!m_rooms.contains(roomId)) return false;                 // 检查房间是否存在，不存在则返回 false
    if (m_rooms[roomId].users.contains(userSocket)) return false;// 检查套接字是否存在，存在则返回 false
    if (m_rooms[roomId].isFull()) return false;                  // 检查房间是否满员，满员则返回 false

    // 2. 更新 map
    m_rooms[roomId].users.append(userSocket);// 房间结构体，添加观众套接字
    m_userToRoom[userSocket] = roomId;// 建立映射：观众套接字 ➡ roomId

    // 3. 正常操作的返回值
    return true;
}



// 移除用户
void RoomManager::removeUserFromRoom(QTcpSocket *socket)
{
    // 1. 判断用户在不在房间
    if (m_userToRoom.contains(socket)) {

        // 2. 根据套接字拿到房间号
        int roomId = m_userToRoom[socket];

            // 3. 判断房间列表是否包含这个 roomId
            if (m_rooms.contains(roomId)) {

                // 4. 在 “房间列表 ➡ 用户列表” 中移除这个套接字
                m_rooms[roomId].users.removeOne(socket);
        }

        // 5. 移除 “套接字 ➡ 房间号” 的映射
        m_userToRoom.remove(socket);
    }

    return;
}



// 获取房间信息
Room *RoomManager::getRoom(int roomId)
{
    // 检查房间是否存在
    if (m_rooms.contains(roomId)) {
        return &m_rooms[roomId];  // 返回房间指针
    }

    // 房间不存在，返回 nullptr
    return nullptr;
}




// 生成唯一房间号
int RoomManager::generateRoomId()
{
    return m_nextRoomId++;
}



// 获取所有房间
QList<Room> RoomManager::getAllRooms() const
{
    return m_rooms.values();
}



// 获取房间内所有用户socket（用于广播）
QList<QTcpSocket *> RoomManager::getRoomUsers(int roomId) const
{
    if (m_rooms.contains(roomId)) {
        return m_rooms[roomId].users;
    }

    return QList<QTcpSocket*>();
}




// 通过套接字查找房间 Id
int RoomManager::getRoomIdBySocket(QTcpSocket *socket) const
{
    // 若根据套接字找到，则返回对应 Id ，若没找到，默认返回 “-1”
    return m_userToRoom.value(socket, -1);
}








