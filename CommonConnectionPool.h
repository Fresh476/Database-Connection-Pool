#pragma once
/*
* 实现连接池功能模块
*/

#include <string>
#include <queue>
#include <memory>
#include <mutex>
#include <atomic>
#include <thread>
#include <functional>
#include <condition_variable>
#include <chrono>
#include "Connection.h"

using std::string;
using std::queue;
using std::unique_ptr;
using std::shared_ptr;
using std::make_unique;
using std::make_shared;
using std::mutex;
using std::unique_lock;
using std::atomic_int;
using std::thread;
using std::bind;
using std::condition_variable;
using std::chrono::milliseconds;
using std::chrono::seconds;
using std::cv_status;

// 连接池对象(单例模式)
// 注意连接池使用shared_ptr管理可用的连接,有申请则分配,用完了则归还到连接池中
// shared_ptr在引用计数为0时,默认的操作是把底层管理的对象析构,导致连接资源被释放
// 因此需要给shared_ptr自定义删除器,将析构操作改为归还到队列里,而不是释放连接资源
// 在构造shared_ptr对象时可传入第二个参数,该参数为函数对象或lambda表达式,用于自定义析构操作
class ConnectionPool {
public:
	// 获取连接池对象实例(线程安全,懒汉式)
	static ConnectionPool* getConnectionPool();
	shared_ptr<Connection> getConnection(); // 从连接池中获取一个可用的空闲连接(返回智能指针)
	
private:
	ConnectionPool(); // 构造函数私有化
	bool loadConfigFile(); // 从配置文件中加载配置项
	void produceConnectionTask(); // 专门负责生产新连接(运行在专门的线程中)
	void scannerConnectionTask(); // 专门负责扫描回收多余且长时间未使用的空闲连接
private:
	string _ip; // ip地址
	unsigned short _port; // 端口号(默认为3306)
	string _username; // 登录用户名
	string _password; // 登录密码
	string _dbname; // 数据库名称

	int _initSize; // 连接池的初始连接量
	int _maxSize; // 连接池的最大连接量
	int _maxIdleTime; // 连接池的最大空闲时间
	int _connectionTimeout; // 连接池获取连接的超时时间

	queue<Connection*> _connectionQue; // 存储MySQL连接的队列
	mutex _queueMutex; // 维护连接队列线程安全的互斥锁
	atomic_int _connectionCnt; // 记录所创建的connection连接的总数量
	condition_variable cv; // 设置条件变量用于连接生产线程和连接消费线程的通信

};