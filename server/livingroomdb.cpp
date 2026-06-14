#include "livingroomdb.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>

/*
 *数据库名: livingroomdb
 *表   名:  users
 */

LivingRoomDatabase::LivingRoomDatabase():
    m_db(QSqlDatabase::addDatabase("QODBC"))
{

}

LivingRoomDatabase::~LivingRoomDatabase()
{

}




// 链接数据库到 “livingroomdb”
bool LivingRoomDatabase::init_db()
{
    m_db.setDatabaseName("livingroomdb");

    if(!m_db.open()){

        m_error=m_db.lastError().text();
        return false;
    }

    m_error.clear();
    return true;
}




// 抛出异常
QString LivingRoomDatabase::last_error()
{
    return m_error;
}




/*
 *处理用户注册的逻辑：⬇
 *0：注册成功
 *1：用户名长度不符 3~12 字符
 *2：用户密码不符 3~12 字符
 *3：重复注册
 *4：数据库异常
 */
int LivingRoomDatabase::user_register(const QString &name, const QString &pwd)
{
    /*⚠⚠检查部分⚠⚠*/

    // 1:检查用户名长度 3~12 字符
    if(name.length() > 12 || name.length() < 3){
        return 1;
    }

    // 2:检查用户密码长度 3~12 字符
    if(pwd.length() > 12 || pwd.length() < 3){
        return 2;
    }

    // 3:检查重复注册
    QSqlQuery query;
    QString strsql = QString("SELECT * FROM users WHERE NAME='%1';").arg(name);// 查询传过来的 name 是否与数据库里的name重复

    if(!query.exec(strsql)) return 4;   // 如果语句执行失败，返回 4：数据库异常
    if(query.next())        return 3;   // 如果顺利取出，则 next() 返回 ture，对外返回 3：重复注册





    /*🌟🌟执行部分🌟🌟*/

    // 注册功能
    strsql = QString("INSERT INTO users(NAME,PWD) VALUES('%1','%2');").arg(name, pwd);

    if(!query.exec(strsql)) return 4;// 如果语句执行失败，返回 4：数据库异常


    return 0;// 正常注册
}





/*
 *处理用户登录的逻辑：⬇
 *0：登录成功
 *1：用户名长度不符 3~12 字符
 *2：用户密码不符 3~12 字符
 *3：用户名错误
 *4：密码错误
 *5：重复登录（在 Widget::user_login 处实现）
 *6：数据库错误
 */
int LivingRoomDatabase::user_login(const QString &name, const QString &pwd)
{
    /*⚠⚠检查部分⚠⚠*/

    // 1:检查用户名长度 3~12 字符
    if(name.length() > 12 || name.length() < 3){
        return 1;
    }

    // 2:检查用户密码长度 3~12 字符
    if(pwd.length() > 12 || pwd.length() < 3){
        return 2;
    }

    // 3:检查用户名
    QSqlQuery query;
    QString strsql = QString("SELECT * FROM users WHERE NAME='%1';").arg(name);

    if(!query.exec(strsql)){

        return 6;// 如果语句执行失败，返回 6：数据库异常
    }
    // 如果查到 name ，则用户名正确，继续验证密码
    if(query.next()){

        if(query.value("pwd").toString() == pwd){
            return 0;// 若密码正确，返回 0：登录成功
        }else {
            return 4;// 否则密码错误，返回 4：密码错误
        }

    }else {
        return 3;// 若没查到 name，则返回 3：用户名错误
    }


}













