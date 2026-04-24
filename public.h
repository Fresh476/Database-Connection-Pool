#pragma once
#include <iostream>

using std::cout;
using std::endl;
using std::cerr;
using std::cin;

// 打印日志的宏函数
#define LOG(str) \
	cout<<__FILE__<<": "<<__LINE__<<" "<<\
	__TIMESTAMP__<<": "<<str<<endl;