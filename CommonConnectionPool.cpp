#define _CRT_SECURE_NO_WARNINGS

#include "CommonConnectionPool.h"
#include "public.h"

using namespace std;

// 获取唯一的连接池对象
ConnectionPool* ConnectionPool::getConnectionPool() {
	static ConnectionPool pool; // static对象在运行到此处时才构造对象,属于懒汉式
	return &pool;
}

// 从配置文件中加载配置项
bool ConnectionPool::loadConfigFile() {
	FILE* pf = fopen("mysql.ini", "r"); // 以只读方式打开配置文件
	if (pf == nullptr) {
		LOG("mysql.ini file is not exist!");
		return false;
	}
	// 循环读取文件直到文件末尾
	while (!feof(pf)) {
		char line[1024] = { 0 };
		fgets(line, 1024, pf); // 读取一行保存到line中
		string str = line;
		size_t idx = str.find('=', 0); // 从下标为0处开始查找等号的位置
		if (idx == -1) {
			continue; // 本行没有等号,读取下一行
		}
		size_t endidx = str.find('\n', idx); // 从idx开始查找换行符
		// 根据等号的下标和换行符的下标构造键值对
		string key = str.substr(0, idx); // 从0开始提取idx个字符
		string value = str.substr(idx + 1, endidx-idx-1); //从idx+1开始提取endidx-idx-1个字符
		
		if (key == "ip") {
			_ip = value;
		}
		else if (key == "port") {
			_port = atoi(value.c_str());
		}
		else if (key == "username") {
			_username = value;
		}
		else if (key == "password") {
			_password = value;
		}
		else if (key == "dbname") {
			_dbname = value;
		}
		else if (key == "initSize") {
			_initSize = atoi(value.c_str());
		}
		else if (key == "maxSize") {
			_maxSize = atoi(value.c_str());
		}
		else if (key == "maxIdleTime") {
			_maxIdleTime = atoi(value.c_str());
		}
		else if (key == "connectionTimeout") {
			_connectionTimeout = atoi(value.c_str());
		}
		else {
			cerr << "unknown config!" << endl;
			return false;
		}
	}
	return true;
}

// 连接池的私有构造函数
ConnectionPool::ConnectionPool() {
	// 加载配置项
	if (!loadConfigFile()) {
		return;
	};
	// 创建初始数量的连接
	for (int i = 0; i < _initSize; i++) {
		Connection* p = new Connection();
		p->connect(_ip, _port, _username, _password, _dbname);
		p->refreshAliveTime(); // 刷新开始空闲的起始时间
		_connectionQue.push(p);
		_connectionCnt++;
	}
	// 启动一个新的线程作为连接的生产者
	// 名为produce的新线程将执行ConnectionPool类的produceConnTask方法
	// 线程produce需要接收一个可执行函数,但是该函数是成员方法,只能通过对象调用,无法直接作为参数传递
	// 使用bind将待执行函数与线程对象绑定,同时传入ConnectionPool对象的指针
	// 等价于在线程produce中构造一个ConnetionPool类的匿名对象,调用其produceConnTask成员方法
	thread produce(bind(&ConnectionPool::produceConnectionTask,this));
	produce.detach();

	// 启动一个新的定时线程扫描多余的空闲连接,将超过_maxIdleTime的空闲连接回收
	thread scanner(bind(&ConnectionPool::scannerConnectionTask, this));
	scanner.detach();
}

// 生产新连接
void ConnectionPool::produceConnectionTask() {
	for (;;) {
		unique_lock<mutex> lock(_queueMutex);
		while (!_connectionQue.empty()) {
			cv.wait(lock); // 队列不空,无需生产
		} // 出循环,队列已空

		// 连接数量未达到上限,继续创建新的连接
		if (_connectionCnt < _maxSize) {
			Connection* p = new Connection();
			p->connect(_ip, _port, _username, _password, _dbname);
			p->refreshAliveTime(); // 入队前先刷新起始空闲时间
			_connectionQue.push(p);
			_connectionCnt++;
		}
		// 通知消费者线程可以消费连接了
		cv.notify_all();
	}
}

// 给外部提供接口,从连接池获取一个可用的连接
shared_ptr<Connection> ConnectionPool::getConnection() {
	// 先获取互斥锁
	unique_lock<mutex>lock(_queueMutex);
	// 如果队列为空,则至多等待100毫秒,醒来后再判断,如此循环
	while(_connectionQue.empty()) {
		// 100毫秒后必然醒来,此时需要区分是超时醒来还是有可用连接从而醒来
		if (cv_status::timeout==cv.wait_for(lock, chrono::milliseconds(_connectionTimeout))) {
			// 100ms后队列仍然无可用连接,打印错误信息
			if (_connectionQue.empty()) {
				LOG("获取连接超时...");
				return nullptr;
			}
		}
	}
	// 队列不空,可获取队首的可用连接,同时传入自定义的删除器令其归还资源
	// 该删除器将shared_ptr的析构操作改为将底层的Connection指针重新入队
	// 注意此过程需要访问连接队列,因此需要互斥访问
	shared_ptr<Connection> sp(_connectionQue.front(),
		[&](Connection* pcon) {
			unique_lock<mutex>lock(_queueMutex);
			pcon->refreshAliveTime(); // 归还之前先刷新起始空闲时间
			_connectionQue.push(pcon);
		});
	_connectionQue.pop(); // 移除队首元素
	cv.notify_all(); // 唤醒生产者生产新的连接
	return sp; // 返回可用连接
}

void ConnectionPool::scannerConnectionTask() {
	for (;;) {
		// 先睡眠(定时)60s
		this_thread::sleep_for(seconds(_maxIdleTime));
		// 扫描整个队列,释放多余的连接
		unique_lock<mutex>lock(_queueMutex);
		// 当前连接数大于初始连接数,需要释放多余的连接
		while (_connectionCnt > _initSize) {
			Connection* p = _connectionQue.front();
			// 该连接空闲时间超出_maxIdleTime
			if (p->getAliveTime() >= (_maxIdleTime * 1000)) {
				_connectionQue.pop(); // 先从队列中删除
				_connectionCnt--; // 空闲连接数减1
				delete p; // 释放资源
			}
			else {
				break; // 如果队首空闲时间没超,那么后面入队的必然也没超时,退出
			}
		}
	}
}