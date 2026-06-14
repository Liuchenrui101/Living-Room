#include "liveroomwidget.h"
#include "ui_liveroomwidget.h"
#include <QDebug>

LiveRoomWidget::LiveRoomWidget(QTcpSocket* m_pTcpSocket , const QString& username , QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LiveRoomWidget)
    , m_pTcpSocket(m_pTcpSocket)
    , m_username(username)
    , join_room_id()
    , m_RoomWidget(NULL)
{
    ui->setupUi(this);

    // 设置窗口标题为当前用户名
    setWindowTitle(m_username);

    // 初始化，立即刷新一次房间列表
    requestRoomList();


    // 🔘按钮槽函数：创建房间
    connect(ui->pushButton_createRoom,&QPushButton::clicked,
            this,&LiveRoomWidget::create_Room);

    // 🔘按钮槽函数：加入房间
    connect(ui->pushButton_joinRoom,&QPushButton::clicked,
            this,&LiveRoomWidget::join_Room);

    // 🔘按钮槽函数：刷新房间列表
    connect(ui->pushButton_refresh, &QPushButton::clicked,
            this, &LiveRoomWidget::Refresh_Clicked);

    // 🔘按钮槽函数：点击房间列表
    connect(ui->listWidget_room,&QListWidget::itemClicked,
            this,&LiveRoomWidget::item_Clicked);

    // LiveRoomWidget 接受服务器的消息，并做出反应
    connect(m_pTcpSocket, &QTcpSocket::readyRead,
            this, &LiveRoomWidget::ready_Read);
}




LiveRoomWidget::~LiveRoomWidget()
{
    delete ui;
}




// 刷新房间列表
void LiveRoomWidget::refreshRoomList()
{

    // 1. 清空列表控件
    ui->listWidget_room->clear();

    // 2. 遍历 m_roomList，逐个添加到 UI
    for (const RoomInfo& room : m_roomList) {
        QString text = QString("房间号：%1 | 房间：%2 | 主播：%3")
                           .arg(room.roomId)
                           .arg(room.roomName)
                           .arg(room.ownerName);
        ui->listWidget_room->addItem(text);

    }

    return;
}




// 获取房间列表
void LiveRoomWidget::getRoomList(const QStringList &body)
{

    // 解析数据，更新 m_roomList 缓存
    if (body.isEmpty()) {
        QMessageBox::warning(nullptr, "客户端调试", "body 为空");
        return;
    }

    m_roomList.clear();

    // 读出共有 roomCount 个房间
    int roomCount = body[0].toInt();


    // 循环读出房间信息 [roomId,roomName,ownerName]
    for (int i = 1; i <= roomCount && i < body.size(); i++) {

        QStringList fields = body[i].split(',');

        if (fields.size() >= 3) {
            RoomInfo info;
            info.roomId = fields[0].toInt();
            info.roomName = fields[1];
            info.ownerName = fields[2];
            m_roomList.append(info);
        }
    }

    // 更新缓存后，刷新 UI
    refreshRoomList();
}




// 请求发送房间列表
void LiveRoomWidget::requestRoomList()
{
    MessageSerializer MessageSerializer;
    MessageSerializer.set_type(TYPE_GET_ROOM_LIST);

    MessageSerializer.set_content({});  // 空包体
    m_pTcpSocket->write(MessageSerializer.data());

    return;

}


// 🔘按钮槽函数：创建房间
void LiveRoomWidget::create_Room()
{

    // 弹出输入框，让用户输入房间名
    QString roomName = QInputDialog::getText(this, "创建房间", "请输入房间名称：");

    if (roomName.isEmpty()) {
        return;  // 用户取消或没输入，不发送请求
    }

    // 发送 TYPE_CREATE_ROOM 类型的包，申请房间号,待添加房间名
    MessageSerializer serializer;
    serializer.set_type(TYPE_CREATE_ROOM);
    serializer.set_content({roomName , m_username});

    // 发包给服务器
    m_pTcpSocket->write(serializer.data());

    return;
}



// 🔘按钮槽函数：加入房间
void LiveRoomWidget::join_Room()
{
    // 1. 获取选中的房间
    int currentRow = ui->listWidget_room->currentRow();

    // 2. 检查是否选中了房间
    if (currentRow < 0 || currentRow >= m_roomList.size()) {
        QMessageBox::warning(this, "加入失败", "请先选中要加入的房间");
        return;
    }

    // 3. 获取房间号
    int roomId = m_roomList[currentRow].roomId;

    // 4. 发送加入请求
    MessageSerializer serializer;
    serializer.set_type(TYPE_JOIN_ROOM);
    serializer.set_content({QString::number(roomId), m_username});  // 房间号 + 用户名
    m_pTcpSocket->write(serializer.data());

    return;
}




// 🔘按钮槽函数：刷新房间列表
void LiveRoomWidget::Refresh_Clicked()
{
    requestRoomList();// 发送请求
    return;
}




// 🔘按钮槽函数：点击房间列表
void LiveRoomWidget::item_Clicked(QListWidgetItem* item)
{
    join_room_id = item->text();
    return;
}





// 💻网络槽函数：使用通信套接字解包，并调用相应动作
void LiveRoomWidget::ready_Read()
{
    // 校验套接字状态
    if (!m_pTcpSocket) {
        return;
    }

    // 如果有消息到来（可用字节＞0），开始解包
    while(m_pTcpSocket->bytesAvailable() > 0){

        // 解包
        PacketResult packet = MessageSerializer::unpackFromSocket(m_pTcpSocket);

        // 检查解包是否成功
        if (!packet.isValid) {
            break;// 数据不完整，退出循环等待更多数据
        }


        // 根据类型处理服务器返回的结果
        switch (packet.type) {

            case TYPE_CREATE_ROOM:
                handleCreateRoomResult(packet.content);// 处理创建房间
                break;

            case TYPE_JOIN_ROOM:
                handleJoinRoomResult(packet.content);// 处理加入房间
                break;

            case TYPE_GET_ROOM_LIST:
                getRoomList(packet.content);// 获取房间列表
                break;
            default:
                break;
        }
    }

    return;
}



// 处理创建房间的结果
void LiveRoomWidget::handleCreateRoomResult(const QStringList &body)
{
    // 内容是否为空？
    if (body.isEmpty()) return;

    // 判断服务器返回的状态码（0：正常   1：异常）
    int create_room_rst = body[0].toInt();

    switch (create_room_rst) {

        case 0:{
                // 登录成功即断开 LiveRoomWidget 的 ready_Read 连接
                disconnect(m_pTcpSocket, &QTcpSocket::readyRead, this, &LiveRoomWidget::ready_Read);

                int roomId = body[1].toInt();// 拿到房间号

                // 状态正常，则弹窗提示
                QMessageBox::information(this,"创建结果","🌟创建房间成功🌟");

                // 创建主播界面
                m_RoomWidget = new RoomWidget(m_pTcpSocket, // 通信套接字
                                              roomId,       // 房间Id
                                              true,         // 主播标记：是
                                              m_username,   // 用户名
                                              "",           // 组播IP（空，需要时现场分发）
                                              0,            // 组播端口（空，需要时现场分发）
                                              nullptr);     // 父对象：无

                m_RoomWidget->setAttribute(Qt::WA_DeleteOnClose);// 关闭后释放资源
                m_RoomWidget->show();

                this->hide();

                // 监听直播界面的关闭信号
                connect(m_RoomWidget, &RoomWidget::backToHall, this, [this]() {

                    // 重新触发 ready_Read 链接到服务器
                    connect(m_pTcpSocket, &QTcpSocket::readyRead,
                            this, &LiveRoomWidget::ready_Read);

                    this->show();           // 显示自己
                    requestRoomList();      // 刷新列表
                });

                break;
            }
        case 1:

            // 状态异常，弹窗报错
            QMessageBox::warning(this,"创建结果","创建房间失败");
            break;

        default:
            // 未知错误
            QMessageBox::warning(this,"注册结果","未知错误");
            break;
    }

    return;
}



// 加入房间的结果
void LiveRoomWidget::handleJoinRoomResult(const QStringList &body)
{
    // 内容是否为空？
    if (body.isEmpty()) return;

    // 判断服务器返回的状态码（0：正常 ，1：房间不存在 ， 2：房间已满 ， 3：已加入房间）
    int join_room_rst = body[0].toInt();

    switch (join_room_rst) {
        case 0:{

            // 加入成功即断开 LiveRoomWidget 的 ready_Read 连接
            disconnect(m_pTcpSocket, &QTcpSocket::readyRead, this, &LiveRoomWidget::ready_Read);

            int roomId = body[1].toInt();                               // 拿到房间号
            QString multicastIp = body.size() > 2 ? body[2] : "";       // 取出组播IP
            int multicastPort = body.size() > 3 ? body[3].toInt() : 0;  // 取出组播端口

            // 状态正常，则弹窗提示
            QMessageBox::information(this,"加入结果","🌟加入房间成功🌟");

            this->hide();

            if (!m_pTcpSocket) return;

            // 创建观众界面
            m_RoomWidget = new RoomWidget(m_pTcpSocket, // 通信套接字
                                          roomId,       // 房间Id
                                          false,        // 主播标记：否
                                          m_username,   // 用户名
                                          multicastIp,  // 组播IP
                                          multicastPort,// 组播端口
                                          nullptr);     // 父对象：无

            if (!m_RoomWidget) return;

            m_RoomWidget->setAttribute(Qt::WA_DeleteOnClose);// 关闭后释放资源
            m_RoomWidget->show();

            this->hide();


            // 监听直播界面的关闭信号
            connect(m_RoomWidget, &RoomWidget::backToHall, this, [this]() {

                // 重新触发 ready_Read 链接到服务器
                connect(m_pTcpSocket, &QTcpSocket::readyRead,
                        this, &LiveRoomWidget::ready_Read);

                this->show();           // 显示大厅界面
                requestRoomList();      // 刷新列表
            });

            break;
        }

        case 1:
            QMessageBox::warning(this,"加入失败","该房间不存在");
            break;

        case 2:
            QMessageBox::warning(this,"加入失败","该房间已满员");
            break;

        case 3:
            QMessageBox::warning(this,"加入失败","请勿重复加入该房间");
            break;

        default:
            QMessageBox::warning(this,"未知错误","请稍候重试");
            break;
        }

    return;
}



