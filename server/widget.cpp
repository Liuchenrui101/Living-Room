#include "widget.h"
#include "roommanager.h"
#include "ui_widget.h"
#include "livingroomdb.h"


// 全局静态变量
static int g_nextMulticastPort = 9000;// 全局端口分配器

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
    , m_QTcpServer(new QTcpServer(this))// 初始化监听套接字，并作为widget的子对象
{
    ui->setupUi(this);

    init_db();      // 先链接数据库
    init_network(); // 再链接客户端

}

Widget::~Widget()
{
    delete ui;
}

// 链接数据库
void Widget::init_db()
{
    if(!LivingRoomDatabase::get_instance().init_db()){

        QMessageBox::warning(this,"链接数据库失败:",LivingRoomDatabase::get_instance().last_error());

        exit(1);
    }

    return;
}






// 链接客户端，创建会话
void Widget::init_network()
{
    // 监听客户端链接
    if(!m_QTcpServer->listen(QHostAddress::Any,8077)) return;


    // 客户端链接成功，则分发通信套接字，创建会话
    connect(m_QTcpServer,&QTcpServer::newConnection,
            this,&Widget::new_Connection);

    return;

}










// 💻网络槽函数
// 客户端链接成功
void Widget::new_Connection()
{
    // 分发通信套接字
    QTcpSocket* ptcpsocket =  m_QTcpServer->nextPendingConnection();

    // 设置父对象为 Widget，Widget 销毁时自动删除
    ptcpsocket->setParent(this);


    // 正在使用的通信套接字保存到列表，方便后续使用
    m_clientSockets.append(ptcpsocket);

    // 初始化状态（ 链接≠登录 ）
    m_loginStatus[ptcpsocket] = false;

    // 使用通信套接字解包
    connect(ptcpsocket, &QTcpSocket::readyRead,
            this, &Widget::ready_Read);

    //通信套接字断开后删除，释放资源
    connect(ptcpsocket, &QTcpSocket::disconnected,
            this, &Widget::disconnected_ok);

    return;
}







// 链接成功后，通信套接字解包
void Widget::ready_Read()
{
    // 将 sender 信号源返回的 QObject 类型转化为 QTcpSocket* 类型
    QTcpSocket* ptcpsocket = qobject_cast<QTcpSocket*>(sender());
    if (!ptcpsocket) return;


    // 循环处理所有完整包
    while (ptcpsocket->bytesAvailable() > 0) {

        // 解包
        PacketResult packet = MessageSerializer::unpackFromSocket(ptcpsocket);

        // 检查解包是否成功
        if (!packet.isValid) break;// 数据不完整，退出循环等待更多数据


        // 识别包类型，调用相应函数
        switch (packet.type) {

            // 注册
            case TYPE_REGISTER:
                if (packet.content.size() >= 2) {
                    user_register(ptcpsocket, packet.content);
                }
                break;

            // 登录
            case TYPE_LOGIN:
                if (packet.content.size() >= 2) {
                    user_login(ptcpsocket, packet.content);
                }
                break;

            // 创建房间
            case TYPE_CREATE_ROOM:
                if (packet.content.size() >= 2) {
                    user_create_room(ptcpsocket, packet.content);
                }
                break;

            // 加入房间
            case TYPE_JOIN_ROOM:
                user_join_room(ptcpsocket, packet.content);
                break;

            // 获取房间列表
            case TYPE_GET_ROOM_LIST:
                user_get_room_list(ptcpsocket, packet.content);
                break;

            // 获取用户列表
            case TYPE_GET_ROOM_USERS:
                user_get_room_users(ptcpsocket, packet.content);
                break;

            // 主播销毁房间
            case TYPE_DESTROY_ROOM:
                user_destroy_room(ptcpsocket, packet.content);
                break;

            // 用户发送消息
            case TYPE_TALKING:
                user_talking(ptcpsocket, packet.content);
                break;

            // 用户请求开播
            case TYPE_START_LIVE:
                user_start_live(ptcpsocket, packet.content);
                break;

            // 用户请求停播
            case TYPE_STOP_LIVE:
                user_stop_live(ptcpsocket, packet.content);
                break;

            default:
                break;
        }
    }

    return;
}






// 断开链接后，自动删除通信套接字，释放资源
void Widget::disconnected_ok()
{
    // 将 sender 信号源返回的 QObject 类型转化为 QTcpSocket* 类型
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());

    // 空指针检查
    if (!socket) return;

    // 主播掉线即删除房间
    int roomId = m_RoomManager.getRoomIdBySocket(socket);
    if (roomId != -1) {
        broadcastRoomDestroyed(roomId);   // 先广播
        m_RoomManager.destroyRoom(roomId);// 后销毁
    }

    // 清理双向映射
    if (m_socketToUser.contains(socket)) {
        QString name = m_socketToUser[socket];
        m_userToSocket.remove(name);
        m_socketToUser.remove(socket);
    }

    // 更新套接字状态表
    m_loginStatus.remove(socket);

    // 从套接字列表中移除
    m_clientSockets.removeOne(socket);

    // 删除套接字
    socket->deleteLater();// 套接字慢删除，等待消息队列，避免迅速删除导致崩溃

    return;
}




// 解包分支 TYPE_REGISTER : 收到客户端发来的注册信息，做判断，向客户端返回 int 枚举数
void Widget::user_register(QTcpSocket* ptcpsocket,const QStringList &body)
{

    // 先从 body 中提取数据
    if (body.size() < 2) return;

    QString name = body[0];
    QString pwd = body[1];

    // 处理用户注册的逻辑,返回状态枚举
    int register_rst = LivingRoomDatabase::get_instance().user_register(name,pwd);

    // 将状态枚举打包到发送客户端
    MessageSerializer pack;
    pack.set_type(TYPE_REGISTER);// 设置包类型：注册
    pack.set_content({QString::number(register_rst)});// 设置返回枚举，直接初始化成员为 QString 类型

    ptcpsocket->write(pack.data());// 通信套接字向客户端发包

    return;
}




// 解包分支 TYPE_LOGIN : 收到客户端发来的登录信息，做判断，向客户端返回 int 枚举数
void Widget::user_login(QTcpSocket* ptcpsocket,const QStringList &body)
{

    MessageSerializer pack;     // 网络通信包
    pack.set_type(TYPE_LOGIN);  // 设置包类型：登录

    // 先从 body 中提取数据
    if (body.size() < 2) {
        return;
    }

    QString name = body[0];
    QString pwd = body[1];

    // 检查当前套接字是否已登录
    if (m_loginStatus.value(ptcpsocket, false)) {

        pack.set_content({QString::number(5)}); // 错误码5：重复登录
        ptcpsocket->write(pack.data());         // 直接发送

        return ;
    }

    // 检查该用户名是否已经被其他套接字登录
    if (m_userToSocket.contains(name)) {
        QTcpSocket* existingSocket = m_userToSocket[name];
        if (existingSocket != ptcpsocket && m_loginStatus.value(existingSocket, false)) {

            pack.set_content({QString::number(5)}); // 错误码5：重复登录
            ptcpsocket->write(pack.data());         // 直接发送

            return;
        }
    }

    // 处理用户登录的逻辑,返回状态枚举
    int login_rst = LivingRoomDatabase::get_instance().user_login(name,pwd);

    // 建立映射
    if(login_rst == 0){
        m_loginStatus[ptcpsocket] = true;   // map当前套接字状态：登录
        m_socketToUser[ptcpsocket] = name;  // 键：ptcpsocket ➡ 值：name
        m_userToSocket[name] = ptcpsocket;  // 键：name  ➡ 值：ptcpsocket
    }

    // 将状态枚举打包到发送客户端
    pack.set_content({QString::number(login_rst)}); // 设置返回枚举，直接初始化成员为 QString 类型
    ptcpsocket->write(pack.data());                 // 通信套接字向客户端发包

    return;
}




// 解包分支 TYPE_CREATE_ROOM
void Widget::user_create_room(QTcpSocket *ptcpsocket, const QStringList &body)
{
    // 先从 body 中提取数据
    if (body.size() < 2) {
        return;
    }

    // 读数组，拿到 “房间名” 和 “用户名”
    QString roomName = body[0];
    QString ownerName = body[1];

    // 调用 RoomManager 创建房间，更新房间信息（结构体）
    int roomId = m_RoomManager.createRoom(roomName, ownerName, ptcpsocket);

    // 准备返回给客户端
    MessageSerializer serializer;
    serializer.set_type(TYPE_CREATE_ROOM);

    if (roomId > 0) {
        // 成功：返回 ["0", 房间号]
        serializer.set_content({QString::number(0),
                                QString::number(roomId)});
    } else {
        // 失败：返回 ["1"]
        serializer.set_content({QString::number(1)});
    }

    // 发送结果给客户端
    ptcpsocket->write(serializer.data());

    return;
}



// 解包分支 TYPE_JOIN_ROOM
void Widget::user_join_room(QTcpSocket *ptcpsocket, const QStringList &body)
{
    // 检查包是否完整
    if (body.size() < 2) return;

    int roomId = body[0].toInt();
    QString userName = body[1];

    // 定位房间
    Room* room = m_RoomManager.getRoom(roomId);

    // 状态码
    int join_room_rst = 0;

    if (!room) {
        join_room_rst = 1;  // 房间不存在
    } else if (room->isFull()) {
        join_room_rst = 2;  // 房间已满
    } else if (room->users.contains(ptcpsocket)) {
        join_room_rst = 3;  // 已在房间
    } else {
        // 加入成功
        m_RoomManager.addUserToRoom(roomId, ptcpsocket);
        join_room_rst = 0;  // 成功
    }


    // 返回:状态码、roomId、组播IP、组播端口
    MessageSerializer serializer;
    serializer.set_type(TYPE_JOIN_ROOM);
    serializer.set_content({QString::number(join_room_rst)      // 状态码
                            , QString::number(roomId)           // roomId
                            , room->multicastIp,                // 组播IP
                            QString::number(room->multicastPort)// 组播端口
                            });
    ptcpsocket->write(serializer.data());


    // 通知房间内其他用户（有人进入）
    if (join_room_rst == 0) {
        broadcastRoomUpdate(roomId);
    }

    return;
}




// 解包分支 TYPE_GET_ROOM_LIST
void Widget::user_get_room_list(QTcpSocket *ptcpsocket, const QStringList &body)
{
    Q_UNUSED(body);  // 我知道是空包，别报警

    // 获取所有房间
    QList<Room> rooms = m_RoomManager.getAllRooms();


    // 打包响应
    QStringList content;
    content << QString::number(rooms.size());  // 房间总数

    for (const Room& room : rooms) {

        // 格式：房间号,房间名,主播名,当前人数,最大人数
        QString roomInfo = QString("%1,%2,%3")
                               .arg(room.roomId)
                               .arg(room.roomName)
                               .arg(room.ownerName);
        content << roomInfo;
    }

    // 发送所有房间信息
    MessageSerializer MessageSerializer;
    MessageSerializer.set_type(TYPE_GET_ROOM_LIST);
    MessageSerializer.set_content(content);
    ptcpsocket->write(MessageSerializer.data());

    return;
}



// 解包分支 TYPE_GET_ROOM_USERS
void Widget::user_get_room_users(QTcpSocket *ptcpsocket, const QStringList &body)
{
    if (body.isEmpty()) return;

    int roomId = body[0].toInt();               // 读类型
    Room* room = m_RoomManager.getRoom(roomId); // 拿到房间信息

    QStringList userList;// 存储用户列表的容器

    if (room) {

        for (QTcpSocket* userSocket : room->users) {

            QString username = m_socketToUser.value(userSocket);

                if (!username.isEmpty()) {

                    userList << username;
                }
        }
    }

    MessageSerializer serializer;
    serializer.set_type(TYPE_GET_ROOM_USERS);
    serializer.set_content(userList);
    ptcpsocket->write(serializer.data());

    return;
}



// 解包分支 TYPE_DESTROY_ROOM
void Widget::user_destroy_room(QTcpSocket *ptcpsocket, const QStringList &body)
{
    // 检查包体是否为空
    if (body.isEmpty()) return;

    // 拿到 Id ，定位房间
    int roomId = body[0].toInt();
    Room* room = m_RoomManager.getRoom(roomId);

    // 检查房间是否存在
    if (!room) return;

    // 检查是否由主播销毁房间
    if (room->ownerSocket != ptcpsocket) return;


    // 广播通知观众：房间已销毁
    if (room) {
        broadcastRoomDestroyed(roomId);   // 先广播
        m_RoomManager.destroyRoom(roomId);// 后销毁
    }

    return;
}



// 解包分支 TYPE_TALKING
void Widget::user_talking(QTcpSocket *ptcpsocket, const QStringList &body)
{
    // 校验包是否完整
    if (body.size() < 3) return;

    // 拿到信息
    int roomId = body[0].toInt();
    QString userName = body[1];
    QString message = body[2];

    // 获取房间内所有用户
    Room* room = m_RoomManager.getRoom(roomId);
    if (!room) return;


    // 广播给房间内所有用户
    MessageSerializer serializer;
    serializer.set_type(TYPE_TALKING);
    serializer.set_content({userName, message});  // 只需要用户名和消息

    // 遍历套接字列表发送消息
    for (QTcpSocket* userSocket : room->users) {
        userSocket->write(serializer.data());
    }

    return;
}



// 处理开播请求
void Widget::user_start_live(QTcpSocket *socket, const QStringList &body)
{
    // 校验包体是否完整
    if (body.isEmpty()) return;

    // 定位到房间
    int roomId = body[0].toInt();
    Room* room = m_RoomManager.getRoom(roomId);

    // 校验房间和主播信息
    if (!room || room->ownerSocket != socket) return;

    // 分配 端口 和 IP
    room->multicastIp = "224.0.0.1";
    room->multicastPort = g_nextMulticastPort++;

    MessageSerializer serializer;
    serializer.set_type(TYPE_START_LIVE);
    serializer.set_content({room->multicastIp, QString::number(room->multicastPort)});
    socket->write(serializer.data());

    return;
}



// 处理停播请求
void Widget::user_stop_live(QTcpSocket *socket, const QStringList &body)
{
    // 校验包体是否完整
    if (body.isEmpty()) return;

    // 定位房间
    int roomId = body[0].toInt();
    Room* room = m_RoomManager.getRoom(roomId);

    // 回收 IP 和端口
    if (room && room->ownerSocket == socket) {
        room->multicastIp.clear();
        room->multicastPort = 0;
    }

    return;
}



// 📢通知房间内其他用户：有人进入
void Widget::broadcastRoomUpdate(int roomId)
{
    // 定位房间
    Room* room = m_RoomManager.getRoom(roomId);
    if (!room) return;

    // 获取房间内所有用户名
    QStringList userList;
    for (QTcpSocket* socket : room->users) {
            QString name = m_socketToUser.value(socket);
                if (!name.isEmpty()) {
                    userList << name;
                }
    }

    // 瞄准房间内所有人
    MessageSerializer serializer;
    serializer.set_type(TYPE_ROOM_UPDATE);
    serializer.set_content(userList);

    // 遍历房间内套接字，发送用户列表
    for (QTcpSocket* socket : room->users) {
        socket->write(serializer.data());
    }

    return;
}



// 📢通知房间内其他用户：房间销毁
void Widget::broadcastRoomDestroyed(int roomId)
{
    // 定位房间
    Room* room = m_RoomManager.getRoom(roomId);
    if (!room) return;

    // 给观众发 TYPE_DESTROY_ROOM 包，关闭直播间
    MessageSerializer serializer;
    serializer.set_type(TYPE_DESTROY_ROOM);
    serializer.set_content({QString::number(roomId)});

    // 遍历套接字列表，发包
    for (QTcpSocket* socket : room->users) {
        socket->write(serializer.data());
    }

    return;
}


















