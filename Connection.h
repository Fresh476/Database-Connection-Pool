#pragma once
#include "mysql.h"
#include <string>

using std::string;

/*
* 实现MySQL数据库的增删改查
*/

/*
* 先配置项目
* C/C++ -> 常规 -> 附加包含目录 -> 填写mysql.h所在的路径
* 链接器 -> 常规 -> 附加库目录 -> 填写libmysql.lib所在的路径
* 链接器 -> 输入 -> 附加依赖项 -> 填写libmysql.lib库的名字
* 把libmysql.dll拷贝到当前文件所在目录下
*/

class Connection {
public:
	Connection(); // 初始化数据库连接
	~Connection(); // 释放数据库连接资源
	// 连接数据库(ip地址,端口号,用户名,密码,数据库名称)
	bool connect(string ip, unsigned short port,
		string user, string password, string dbname);
	bool update(string sql); // 更新操作,包含insert/update/delete
	MYSQL_RES* query(string sql); // 查询操作
	// 刷新起始的空闲时间点
	void refreshAliveTime() { _aliveTime=clock(); } 
	// 返回存活的时长(当前时间-进入队列的时间)
	clock_t getAliveTime() { return clock()-_aliveTime; }
private:
	MYSQL* _conn; // 表示和MySQL Server的一条连接
	clock_t _aliveTime; // 记录进入空闲队列后的存活时间(ms)
};