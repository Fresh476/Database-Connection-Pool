#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include "public.h"
#include "Connection.h"
#include "CommonConnectionPool.h"

/*
* 压力测试
* 依次测试连接量为1000/5000/10000时,使用连接池和不使用连接池的访问效率
* 对于每个连接量,均测试单线程和四线程时的访问效率
*/

/*
* 本地测试结果:
* 1000个连接(单线程):不使用连接池5600ms,使用连接池2300ms
* 1000个连接(四线程):不使用连接池1600ms,使用连接池950ms
* 5000个连接(单线程):不使用连接池27500ms,使用连接池11400ms
* 5000个连接(四线程):不使用连接池8000ms,使用连接池4550ms
* 10000个连接(单线程):不使用连接池53600ms,使用连接池22700ms
* 10000个连接(四线程):不使用连接池15600ms,使用连接池9300ms
*/
int main() {
	//Connection conn;
	//conn.connect("127.0.0.1", 3306, "root", "123456", "chat");

	clock_t begin = clock();
	thread t1([]() {
		mysql_thread_init();
		ConnectionPool *cp = ConnectionPool::getConnectionPool();
		for (int i = 0; i < 2500; ++i){
			char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			shared_ptr<Connection> sp = cp->getConnection();
			sp->update(sql);
		}
		mysql_thread_end();
		});
	thread t2([]() {
		mysql_thread_init();
		ConnectionPool *cp = ConnectionPool::getConnectionPool();
		for (int i = 0; i < 2500; ++i){
			char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			shared_ptr<Connection> sp = cp->getConnection();
			sp->update(sql);
		}
		mysql_thread_end();
		});
	thread t3([]() {
		mysql_thread_init();
		ConnectionPool *cp = ConnectionPool::getConnectionPool();
		for (int i = 0; i < 2500; ++i){
			char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			shared_ptr<Connection> sp = cp->getConnection();
			sp->update(sql);
		}
		mysql_thread_end();
		});
	thread t4([]() {
		mysql_thread_init();
		ConnectionPool *cp = ConnectionPool::getConnectionPool();
		for (int i = 0; i < 2500; ++i){
			char sql[1024] = { 0 };
			sprintf(sql, "insert into user(name,age,sex) values('%s',%d,'%s')",
				"zhang san", 20, "male");
			shared_ptr<Connection> sp = cp->getConnection();
			sp->update(sql);
		}
		mysql_thread_end();
		});

	t1.join();
	t2.join();
	t3.join();
	t4.join();
	clock_t end = clock();
	cout << end - begin << "ms" << endl;
	return 0;
}