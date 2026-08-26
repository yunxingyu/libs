# mpc说明

mpc编译为动态库，供其它模块加载使用

# 重要模块说明

## 编译信息的打印（不是本节点提供的内容，单需要每个节点都有这个功能）
	
	在每个模块的初始处应当打印程序的编译信息及日期 使用 `BUID_TIME_INFO` 宏可以打印编译的日期
	对于每一个子模块,应当给出其编译时间和git信息，具体方法如下：
	

	1. 在CMakeLists.txt中添加

```
exec_program(
    "git"
    ${CMAKE_CURRENT_SOURCE_DIR}
    ARGS "log --format='[sha1]:%h [author]:%cn [time]:%ci [commit]:%s [branch]:%d' -1"
    OUTPUT_VARIABLE VERSION_SHA1 )
add_definitions( -DGIT_SHA1="${VERSION_SHA1}" )

```
	2. 在Main函数中打印GIT_SHA1和BUID_TIME_INFO的值。

## 输出的使用

	LOGD用于输出基本日志，在程序中禁用printf

## 通讯模块 ZmqManager

通讯模块的作用为多进程间通讯，封装了进程间通讯的功能，以[zeromq](http://zeromq.org/intro:read-the-manual)为主。

这里要说明的是，所有使用mpc的模块必须要在其程序内声明一个外部变量 ZmqManager *ZmqMgr ,否则将会编译不通过。

### 使用说明

每个ZmqManager封装了对外通信的发送与接收功能，但是这个模块的正确使用依赖于正确的参数配置。

关于进程所使用的通讯模型，暂时只用到了PUB-SUB，PUSH-PULL两种

PUB-SUB通讯如下：

![4](http://ls.imscv.com/guankang/myimage/raw/master/img_cleanpack_3/images/chapter1_4.png)

关于此模式，需要一个服务端（PUB）和一个客户端（SUB）

PUSH-PULL通讯如下：

![6](http://ls.imscv.com/guankang/myimage/raw/master/img_cleanpack_3/images/chapter1_6.png)


#### 统一约定

关于地址格式，因为在配置ZmqManager时候需要指定对端的地址，所以地址格式在这里做一下限制与说明。

地址格式有四种，分别为 "tcp://*" "tcp://x.x.x.x" "tcp://localhost" "ipc://auto_create" , 因为IPC为统一格式，所以关于IPC的地址，只需要统一给出 “ipc://auto_create” 即可。

实际地址会根据sock_id(假设为7805)相应的变成 "tcp://*：7805" "tcp://x.x.x.x:7805","tcp://localhost:7805","ipc:///tmp/ipcs_7805"

#### 生成PUB服务端的方法
    
```C
    ZmqManager::Create() 
```

要说明一下，publisher_type 表示Publisher支持的通讯类型，当前支持两种TCP和IPC，IPC通讯只能在机器内部通讯，效率会高于TCP，所以大部分的模块，发布版本一定会使用IPC通讯，缺点是不能远程接入。 publisher_type值只能是TCP或者IPC不能同时存在。

如果需要对外发布消息，需要使用PublishFrame方法。

#### 使用SUB客户端的方法

```C
    ZmqManager().AddSubscriber() 
```

rx_callback 为接收的回掉函数，需要在里面处理收到的信息。

#### 使用PULL服务端的问题

pull需要指定自己的需要绑定的地址，server_addr形式应当是："tcp://*" 或者 “ipc://auto_create”

```C

AddPullReceiver(int32_t sock_id, const char* server_addr, function<void(void *, const uint8_t *, int32_t)> rx_callback, void *param)

```

其中rx_callback为接收到消息后的回掉函数，需要在里面做消息处理。关于此函数的server_addr其值应当是："tcp://*"或者"ipc://auto_create"

#### 使用PUSH客户端的方法

push的话需要指定特定sock_id对应的puller的地址。

```C

    SetPullerInfo(int32_t sock_id, const char* server_addr)

```

如果要相puller发送消息，则应当调用PushToPuller函数向外推送消息，需要注意的是，此条消息不判断发送结果。如果要等待返回，需要使用其他接口。暂时未完成。

### 发送事件

这里的发送时间专门指的是向event_hub发送事件，发送事件分为事件的发布和时间的发布并得到回复两种。

#### 发送普通事件PostEvent

此方法将会对event_hub发送一个消息

#### 发送普通事件并等待反馈结果SendEventAndWaitReply

其实际使用pub-sub的方式实现了一个同步的通讯，效率会比较低，不建议高频使用。

# 文件目录结构
cleanpack3的所有程序节点及库均放在/tmp/cleanpack3目录下。节点中关于文件的操作均由config_server节点完成。其他节点通过事件向config_server节点获取文件的内容及修改

# ParamManager

工程参数只读接口（`ParamManager`），全局单例 `GLOBAL_PARAM()` 首次访问时自动加载
`GLOBAL_PARAM_FILE_PATH`（`/oem/mowpack/configs/global.json`），调用方无需再手动
`Load` / `Loaded` 判断。键缺失或类型不匹配时记录日志（`LOGD`/`LOGE`）并返回
默认值或 `T{}`，不抛异常。

```cpp
#include "param_manager.hpp"

double kp      = GLOBAL_PARAM().Get("kp_lateral", 0.8);
auto   strategy = GLOBAL_PARAM().Get<std::string>("path.strategy", "zigzag");
auto   speeds   = GLOBAL_PARAM().Get("cutter.speed_table",
                                     std::vector<int32_t>{30, 50, 70});

// 需要判断字段是否存在时用 Has()
if (GLOBAL_PARAM().Has("cloud.auth_token")) {
    auto token = GLOBAL_PARAM().Get<std::string>("cloud.auth_token");
}
```