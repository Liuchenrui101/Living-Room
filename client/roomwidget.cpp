#include "roomwidget.h"
#include "messageserializer.h"
#include "ui_roomwidget.h"
#include <QMessageBox>
#include <qdatetime.h>



RoomWidget::RoomWidget(QTcpSocket *socket
                       , int roomId
                       , bool isOwner
                       , const QString& username
                       , const QString& multicastIp
                       , int multicastPort
                       , QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::RoomWidget)

    , m_pTcpSocket(socket)
    , m_roomId(roomId)
    , m_isOwner(isOwner)
    , m_username(username)
    , m_multicastIp(multicastIp)
    , m_multicastPort(multicastPort)

    , m_multicastManager(nullptr)
    , m_player(nullptr)
    , m_videoSink(nullptr)
    , m_expectedFrameSeq(0)
{

    ui->setupUi(this);


    // 设置窗口标题
    this->setWindowTitle(QString("直播间 - 房间号 %1").arg(roomId));


    // 🔘根据身份控制按钮显示/隐藏
    if (m_isOwner) {
        ui->pushButton_startLive->show();    // 主播：显示 开播按钮
        ui->pushButton_StopLive->show();     // 主播：显示 切断画面按钮
        ui->pushButton_destroyRoom->show();  // 主播：显示 销毁按钮

    } else {
        ui->pushButton_startLive->hide();    // 对观众隐藏：开播
        ui->pushButton_destroyRoom->hide();  // 对观众隐藏：销毁房间
        ui->pushButton_StopLive->hide();     // 对观众隐藏：断画面
    }

    // 💻链接到服务器
    connect(m_pTcpSocket,&QTcpSocket::readyRead,
            this,&RoomWidget::ready_Read);

    // 初始化组播接收端
    init_Receive();

    // 🔘销毁房间按钮
    connect(ui->pushButton_destroyRoom,&QPushButton::clicked,
            this,&RoomWidget::pushButton_destroyRoom);

    // 🔘开始直播按钮
    connect(ui->pushButton_startLive,&QPushButton::clicked,
            this,&RoomWidget::pushButton_startLive);

    // 🔘切断画面按钮
    connect(ui->pushButton_StopLive, &QPushButton::clicked,
            this, &RoomWidget::pushButton_StopLive);

    // 🔘发送消息按钮
    connect(ui->pushButton_send,&QPushButton::clicked,
            this,&RoomWidget::pushButton_send);


    // 请求用户列表
    requestUserList();
}

RoomWidget::~RoomWidget()
{
    delete ui;
}




// 初始化组播接收端
void RoomWidget::init_Receive()
{
    // 如果是观众且组播地址有效，初始化接收端
    if (!m_isOwner && !m_multicastIp.isEmpty() && m_multicastPort > 0) {

        m_multicastManager = new MulticastManager(this);

        connect(m_multicastManager, &MulticastManager::frameReceived,
                this, &RoomWidget::Video_Frame_Received);

        m_multicastManager->startReceive(m_multicastIp, m_multicastPort);
    }

    return;
}


// 解包分支
void RoomWidget::ready_Read()
{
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

            case TYPE_GET_ROOM_USERS:
                handleUserList(packet.content);       // 处理获取房间用户列表的结果
                break;

            case TYPE_DESTROY_ROOM:
                handleRoomDestroyed(packet.content);  // 处理服务器关闭房间的指令
                break;

            case TYPE_TALKING:
                handleChatMessage(packet.content);    // 处理用户的聊天
                break;

            case TYPE_START_LIVE:
                handleStartLiveResult(packet.content);// 处理开播响应
                break;

            default:
                break;
        }

    }

    return;
}



//槽函数：视频帧捕获
void RoomWidget::Video_Frame(const QVideoFrame &frame)
{
    // 校验组播管理器
    if (!m_multicastManager) return;

    // 1. 将视频帧转换为 QImage
    QVideoFrame cloneFrame(frame);                     // 浅拷贝
    if (!cloneFrame.map(QVideoFrame::ReadOnly)) return;// 建立映射，把帧存储在内存某处

    QImage image = cloneFrame.toImage();               // 原始格式转换成 QImage
    cloneFrame.unmap();                                // 删除映射，避免内存泄漏

    if (image.isNull()) return;



    // 2. 压缩为 JPEG（质量70%，平衡画质和大小）
    QByteArray jpegData;                // 创建用于网络传输的字节容器
    QBuffer buffer(&jpegData);          // 用内存充当临时硬盘存储数据
    image.save(&buffer, "JPEG", 70);    // image 经过压缩，保存在 buffer 里



    // 3. 添加帧序号（用于观众端检测丢包）
    static int frameSeq = 0;          // 帧序号
    QByteArray packet;                // 网络数据传输包
    QDataStream stream(&packet, QIODevice::WriteOnly);
    stream << frameSeq++ << jpegData;



    // 4. 组播发送
    m_multicastManager->sendFrame(packet);

    return;
}



// 🔘按钮槽函数:销毁房间
void RoomWidget::pushButton_destroyRoom()
{
    MessageSerializer serializer;
    serializer.set_type(TYPE_DESTROY_ROOM);
    serializer.set_content({QString::number(m_roomId)});
    m_pTcpSocket->write(serializer.data());

    return;
}




// 🔘按钮槽函数:开播
void RoomWidget::pushButton_startLive()
{
    // 1. 向服务端请求分配组播地址
    MessageSerializer serializer;
    serializer.set_type(TYPE_START_LIVE);
    serializer.set_content({QString::number(m_roomId)});
    m_pTcpSocket->write(serializer.data());

    // 2. 更新UI状态
    ui->pushButton_startLive->setEnabled(false);
    ui->pushButton_destroyRoom->setEnabled(true);
    ui->label_status->setText("直播状态: 开播中...");

    return;
}



// 🔘按钮槽函数:切断视频画面
void RoomWidget::pushButton_StopLive()
{
    // 校验主播身份
    if (!m_isOwner) return;


    // 1. 通知服务端停播
    MessageSerializer serializer;
    serializer.set_type(TYPE_STOP_LIVE);
    serializer.set_content({QString::number(m_roomId)});
    m_pTcpSocket->write(serializer.data());

    // 2. 停止视频发送
    if (m_player) {
        m_player->stop();
        delete m_player;
        m_player = nullptr;
    }

    if (m_multicastManager) {
        m_multicastManager->stop();
        delete m_multicastManager;
        m_multicastManager = nullptr;
    }

    // 3. 更新UI
    ui->pushButton_startLive->setEnabled(true);
    ui->pushButton_StopLive->setEnabled(false);
    ui->label_status->setText("直播状态: 未开播");



    return;
}




// 🔘按钮槽函数:发送消息
void RoomWidget::pushButton_send()
{
    QString message = ui->textEdit_talking->toPlainText().trimmed();

    if (message.isEmpty()) return;  // 空消息不发

    // 打包发送
    MessageSerializer serializer;
    serializer.set_type(TYPE_TALKING);
    serializer.set_content({QString::number(m_roomId),
                            m_username,
                            message});
    m_pTcpSocket->write(serializer.data());

    // 清空输入框
    ui->textEdit_talking->clear();

    return;
}



// 发送请求：房间用户列表
void RoomWidget::requestUserList()
{
    MessageSerializer serializer;
    serializer.set_type(TYPE_GET_ROOM_USERS);
    serializer.set_content({QString::number(m_roomId)});// m_roomId 这个 Id 的房间在请求用户列表
    m_pTcpSocket->write(serializer.data());

    return;
}



// 处理返回的用户列表
void RoomWidget::handleUserList(const QStringList &body)
{
    // 列表UI更新
    ui->listWidget_users->clear();

    for (const QString& username : body) {
        ui->listWidget_users->addItem(username);
    }

    // 计数器UI更新
    ui->label_userCount->setText(QString("在线: %1人").arg(body.size()));

    return;
}



// 解包分支： TYPE_DESTROY_ROOM
void RoomWidget::handleRoomDestroyed(const QStringList &body)
{

    if (body.isEmpty()) return;

    int roomId = body[0].toInt();

    if (roomId == m_roomId) this->close();

    return;
}



// 解包分支： TYPE_TALKING
void RoomWidget::handleChatMessage(const QStringList &body)
{
    // 校验包格式： userName ， massage
    if (body.size() < 2) return;

    // 拿到消息
    QString userName = body[0];
    QString message = body[1];

    // 格式化消息
    QString displayText = QString("[%1] %2: %3")
                              .arg(QTime::currentTime().toString("hh:mm:ss"))// 时间
                              .arg(userName)// 用户名
                              .arg(message);// 消息

    // 添加到消息列表
    ui->listWidget_message->addItem(displayText);

    // 滚动到底部
    ui->listWidget_message->scrollToBottom();

    return;
}



// 处理服务器返回的开播响应
void RoomWidget::handleStartLiveResult(const QStringList &body)
{

    // 校验包是否完整
    if (body.size() < 2) return;

    // 取出组播 IP 与 端口
    m_multicastIp = body[0];
    m_multicastPort = body[1].toInt();


    // 1. 初始化组播发送端
    m_multicastManager = new MulticastManager(this);
    if (!m_multicastManager->startSend(m_multicastIp, m_multicastPort)) {
        QMessageBox::warning(this, "错误", "组播初始化失败");
        return;
    }



    // 2. 创建播放器
    m_player = new QMediaPlayer(this);           // 创建播放器
    m_player->setVideoOutput(ui->widget_screen); // 在 widget_screen 里播放



    // 3. 截帧发给观众
    m_videoSink = new QVideoSink(this);       // 创建截帧器
    m_player->setVideoSink(m_videoSink);      // 在播放器里截帧
    connect(m_videoSink, &QVideoSink::videoFrameChanged,
            this, &RoomWidget::Video_Frame);  // 截帧后出发信号，由 Video_Frame 函数处理



    // 4. 加载并播放视频
    QString videoPath = QCoreApplication::applicationDirPath() + "/video.mp4";      // 返回 exe 文件所在的目录，迅速定位到视频资源地址

    // 保险，若 exe 旁边找不到资源，则去工作目录里找
    if (!QFile::exists(videoPath)) videoPath = "video.mp4";


    m_player->setSource(QUrl::fromLocalFile(videoPath));// 播放器设置资源位置
    m_player->play();                                   // 开始播放


    // 5. UI 更新
    ui->label_status->setText("直播状态: 直播中");
    QMessageBox::information(this, "提示", "正在直播！");

    return;
}



// 观众监听收到的视频帧
void RoomWidget::Video_Frame_Received(const QByteArray &data)
{
    // 解析帧序号和图像数据
    QDataStream stream(data);       // 原始帧数据流
    int frameSeq;                   //帧序号
    QByteArray jpegData;            // 图像数据
    stream >> frameSeq >> jpegData; // 从数据流里输出



    // 丢包检测
    if (frameSeq == m_expectedFrameSeq) {

        // 帧序号正确，正常显示
        QPixmap pixmap; // 图片快速显示容器

        // 把 jpegData 加载成图片
        if (pixmap.loadFromData(jpegData)) {

            // scaled 缩放，在 label 上显示图片，并设置参数
            ui->label_screen->setPixmap(pixmap.scaled(
                                        ui->label_screen->size(),   // 大小为 label_screen 的大小
                                        Qt::KeepAspectRatio,        // 保持宽高比
                                        Qt::SmoothTransformation    // 平滑缩放
                                        ));
        }
        m_expectedFrameSeq++;
    } else if (frameSeq > m_expectedFrameSeq) {
        m_expectedFrameSeq = frameSeq + 1;  // 丢包了，跳过丢失的帧，继续下一帧
    }

    return;
}


// 关闭窗口后发送信号
void RoomWidget::closeEvent(QCloseEvent *event)
{
    // 如果是主播且正在直播，停播
    if (m_isOwner && m_player && m_player->isPlaying()) pushButton_StopLive();

    // 清理组播资源
    if (m_multicastManager) m_multicastManager->stop();


    if (m_isOwner) {

        // 通知服务端销毁房间
        MessageSerializer serializer;
        serializer.set_type(TYPE_DESTROY_ROOM);
        serializer.set_content({QString::number(m_roomId)});
        m_pTcpSocket->write(serializer.data());
    }

    emit backToHall();// 发送返回信号

    QWidget::closeEvent(event);// 包含父类默认行为（关闭）

    return;
}
