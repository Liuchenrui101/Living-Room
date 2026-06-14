#include "widget.h"
#include "ui_widget.h"
#include "messageserializer.h"

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
    , m_pTcpSocket(new QTcpSocket(this))// 初始化，并作为widget的子对象
    , m_liveroomwidget(NULL)// 初始化房间列表窗口，但先不创建
{
    ui->setupUi(this);

    init_network();// 链接服务器

    // 🔘用户点击 “注册” 按钮
    connect(ui->pushButton_register,&QPushButton::clicked,
            this,&Widget::registerbtn_clicked);

    // 🔘用户点击 “登录” 按钮
    connect(ui->pushButton_login,&QPushButton::clicked,
            this,&Widget::loginbtn_clicked);
}

Widget::~Widget()
{
    delete ui;
}






// 将客户端连接到服务器
void Widget::init_network()
{
    // 套接字链接服务器 IP 和端口
    m_pTcpSocket->connectToHost("127.0.0.1",8077);

    // 若链接服务器成功,则按钮可用
    connect(m_pTcpSocket,&QTcpSocket::connected,
            this,&Widget::connected_ok);

    // 收到服务器的消息
    connect(m_pTcpSocket,&QTcpSocket::readyRead,
            this,&Widget::ready_Read);
}






// 🔘按钮槽函数:用户点击 “注册” 按钮,做判断并弹窗提示
void Widget::registerbtn_clicked()
{
    // 取出姓名、密码，转化为字符
    QString name = ui->lineEdit_name->text();
    QString pwd = ui->lineEdit_pwd->text();

    // 验证输入内容是否合法
    // 1:检查用户名长度 3~12 字符
    if(name.length() > 12 || name.length() < 3){

        QMessageBox::warning(this,"注册结果","用户名长度应为 3~12 字符");
        return;
    }

    // 2:检查用户密码长度 3~12 字符
    if(pwd.length() > 12 || pwd.length() < 3){

         QMessageBox::warning(this,"注册结果","用户密码应为 3~12 字符");
        return;
    }

    // 设置包类型
    MessageSerializer MessageSerializer;
    MessageSerializer.set_type(TYPE_REGISTER);

    // 设置包内容，用 QStringList 打包 name 和 pwd
    QStringList content;
    content << name << pwd;
    MessageSerializer.set_content(content);



    // 套接字使用 “data()” 发送内容到服务器
    m_pTcpSocket->write(MessageSerializer.data());


    QMessageBox::information(this,"注册结果","注册成功");
    return;
}





// 🔘按钮槽函数:用户点击 “登录” 按钮,做判断并弹窗提示
void Widget::loginbtn_clicked()
{
    // 取出姓名、密码，转化为字符
    QString name = ui->lineEdit_name->text();
    QString pwd = ui->lineEdit_pwd->text();

    // 验证输入内容是否合法
    // 1:检查用户名长度 3~12 字符
    if(name.length() > 12 || name.length() < 3){

        QMessageBox::warning(this,"注册结果","用户名长度应为 3~12 字符");
        return;
    }

    // 2:检查用户密码长度 3~12 字符
    if(pwd.length() > 12 || pwd.length() < 3){

        QMessageBox::warning(this,"注册结果","用户密码应为 3~12 字符");
        return;
    }

    // 设置要打包的内容：姓名+密码
    MessageSerializer MessageSerializer;
    MessageSerializer.set_type(TYPE_LOGIN);

    // 设置包内容，用 QStringList 打包 name 和 pwd
    QStringList content;
    content << name << pwd;
    MessageSerializer.set_content(content);

    // 套接字使用 “data()” 发送内容到服务器
    m_pTcpSocket->write(MessageSerializer.data());

    return;
}






// 💻网络槽函数：若链接服务器成功,则按钮可用
void Widget::connected_ok()
{
    ui->pushButton_login->setEnabled(true);// 启用登录按钮
    ui->pushButton_register->setEnabled(true);// 启用注册按钮

    return;
}





// 💻网络槽函数：接收到服务器发来的消息
void Widget::ready_Read()
{

    if (!m_pTcpSocket) return;



    // 如果有消息到来（可用字节＞0），开始解包
    while(m_pTcpSocket->bytesAvailable() > 0){

        // 解包
        PacketResult packet = MessageSerializer::unpackFromSocket(m_pTcpSocket);

        // 检查解包是否成功
        if (!packet.isValid) break;// 数据不完整，退出循环等待更多数据


        // 根据类型处理服务器返回的结果
        switch (packet.type) {

            case TYPE_REGISTER:
                handleRegisterResult(packet.content);  // 处理注册结果
                break;
            case TYPE_LOGIN:
                handleLoginResult(packet.content);     // 处理登录结果
                break;
            default:
                break;
        }
    }

    return;
}






// 根据返回的注册结果弹窗
void Widget::handleRegisterResult(const QStringList &body)
{
    if (body.isEmpty()) return;

    int register_rst = body[0].toInt();  // 服务器返回的状态码

    // 根据状态码弹窗
    switch (register_rst) {
    case 0:
        QMessageBox::information(this,"注册结果","注册成功");
        break;
    case 1:
        QMessageBox::warning(this,"注册结果","用户名长度应为 3~12 字符");
        break;
    case 2:
        QMessageBox::warning(this,"注册结果","用户密码应为 3~12 字符");
        break;
    case 3:
        QMessageBox::warning(this,"注册结果","你已注册！");
        break;
    case 4:
        QMessageBox::warning(this,"注册结果","数据库异常");
        break;
    default:
        QMessageBox::warning(this,"注册结果","未知错误");
        break;
    }

    return;
}






// 根据返回的登录结果弹窗
void Widget::handleLoginResult(const QStringList &body)
{
    if (body.isEmpty()) return;


    int login_rst = body[0].toInt();  // 服务器返回的状态码

    // 根据状态码反馈
    switch (login_rst) {
    case 0:

        // 登录成功即断开 Widget 的 readyRead 连接
        disconnect(m_pTcpSocket, &QTcpSocket::readyRead, this, &Widget::ready_Read);
        QMessageBox::information(this,"登录结果","登录成功");

        hide();// 隐藏登录窗口
        m_liveroomwidget = new LiveRoomWidget(m_pTcpSocket,               // 传入通信套接字
                                              ui->lineEdit_name->text(),  // 传入用户名
                                              nullptr);                   // 创建房间列表窗口
        m_liveroomwidget->setAttribute(Qt::WA_DeleteOnClose); // 窗口关闭时删除资源
        m_liveroomwidget->show();// 展示房间列表窗口

        break;
    case 1:
        QMessageBox::warning(this,"登录结果","用户名长度应为 3~12 字符");
        break;
    case 2:
        QMessageBox::warning(this,"登录结果","用户密码应为 3~12 字符");
        break;
    case 3:
        QMessageBox::warning(this,"登录结果","用户名错误");
        break;
    case 4:
        QMessageBox::warning(this,"登录结果","密码错误");
        break;
    case 5:
        QMessageBox::warning(this,"登录结果","重复登录");
        break;
    case 6:
        QMessageBox::warning(this,"登录结果","数据库异常");
        break;
    default:
        QMessageBox::warning(this,"注册结果","未知错误");
        break;
    }

    return;
}




















