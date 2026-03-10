# 编译器
CXX = g++

# 编译选项
CXXFLAGS = -std=c++20 -O2 -pthread -Iinclude
#-std=c++20:使用 C++20 标准进行编译。
#-O2:启用优化级别 2，提高代码性能。
#-pthread:启用多线程支持，允许使用 C++11 线程库。
#-Iinclude:指定头文件搜索路径为 include 目录。

# 链接库
LIBS = -lboost_system
#链接 Boost.System 库


# ==========================
# 默认目标
# ==========================
all: processor udp_client
#当你输入 make 时,会同时构建 processor 和 udp_client

# ==========================
# 服务器程序
# ==========================
processor:
	$(CXX) $(CXXFLAGS) \
	src/main.cpp \
	src/network/UDPServer.cpp \
	src/engine/MatchingEngine.cpp \
	src/engine/OrderBook.cpp \
	src/router/OrderRouter.cpp \
	$(LIBS) \
	-o processor 
#编译器使用 g++，编译选项包括 C++20 标准、优化级别 2、多线程支持和头文件搜索路径。链接 Boost.System 库。
#输入 src/main.cpp、src/network/UDPServer.cpp、src/engine/MatchingEngine.cpp 和 src/engine/OrderBook.cpp 作为源文件，
#输出可执行文件 processor。

# ==========================
# 客户端程序
# ==========================
udp_client:
	$(CXX) $(CXXFLAGS) \
	src/UDPClient.cpp \
	-o udp_client \
	$(LIBS)


# ==========================
# 清理
# ==========================
clean:
	rm -f processor udp_client