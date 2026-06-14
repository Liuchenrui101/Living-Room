#ifndef LIVINGROOMDB_H
#define LIVINGROOMDB_H

#include <QSqlDatabase>
#include <QObject>

class LivingRoomDatabase : public QObject
{

    Q_OBJECT

private:
    // 单例模式
    LivingRoomDatabase();
    LivingRoomDatabase(const LivingRoomDatabase&);
    ~LivingRoomDatabase();

public:
    // 获取单例
    static LivingRoomDatabase& get_instance(){
        static LivingRoomDatabase instance;
        return instance;
    }

public:
    bool init_db();         // 链接数据库到 “livingroomdb”
    QString last_error();   // 抛出异常

public:
    bool init_db(const QString& name,const QString& price);

public:
    int user_register(const QString& name,const QString& pwd);  // 处理用户注册的逻辑
    int user_login(const QString& name,const QString& pwd);     // 处理用户登录的逻辑

private:
    QSqlDatabase m_db;  // 数据库操作员
    QString m_error;    // 异常记录员
};

#endif // LIVINGROOMDB_H
