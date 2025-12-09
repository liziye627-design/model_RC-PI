/*
 * Copyright (c) 2006-2024 RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-06-06     chenYong     first version
 * 2022-06-02     xianxistu    add implement about "AT server"
 */

#ifndef __AT_SOCKET_H__
#define __AT_SOCKET_H__

#include <rtthread.h>// RT-Thread内核基础API
#include <rtdevice.h>// RT-Thread设备抽象层API
#include <rthw.h>//RT-Thread硬件抽象层

#include <netdb.h>//网络数据库(主机名解析相关)
#include <sys/socket.h>//POSIX（可移植网络接口）的标准

#ifdef __cplusplus
extern "C" {
#endif
// 定义 AT socket 默认接收缓冲区大小（单位：字节）
#ifndef AT_SOCKET_RECV_BFSZ
#define AT_SOCKET_RECV_BFSZ            512//默认每次可以接受512字节的数据
#endif

#define AT_DEFAULT_RECVMBOX_SIZE       10// 数据接收事件邮箱大小
#define AT_DEFAULT_ACCEPTMBOX_SIZE     10// 连接接受事件邮箱大小


#define AT_SOCKET_MAGIC                0xA100/ 魔术字，用于识别 AT socket 类型

#ifdef AT_USING_SOCKET_SERVER
#define AT_SOCKET_INFO_LEN (sizeof("SOCKET:") + 4) // SOCKET 信息字符串长度（仅服务器用）
#endif

/* Current state of the AT socket. */
enum at_socket_state
{
    AT_SOCKET_NONE,             // 未初始化
        AT_SOCKET_OPEN,             // 已打开
        AT_SOCKET_LISTEN,           // 监听中（服务器端专用）
        AT_SOCKET_CONNECT,          // 已连接
        AT_SOCKET_CLOSED            // 已关闭
};

enum at_socket_type
{
    AT_SOCKET_INVALID   = 0,
    AT_SOCKET_TCP       = 0x10,      /* TCP IPv4 */
    AT_SOCKET_UDP       = 0x20,      /* UDP IPv4 */
};
// 枚举：AT socket 事件类型
typedef enum
{
    AT_SOCKET_EVT_RECV,           // 收到数据事件
    AT_SOCKET_EVT_CLOSED,         // 连接关闭事件
#ifdef AT_USING_SOCKET_SERVER
    AT_SOCKET_EVT_CONNECTED,      // 新连接建立事件（服务器端使用）
#endif
} at_socket_evt_t;

// 结构体前置声明（用于回调参数）
struct at_socket;
struct at_device;

/* AT socket 事件回调函数类型定义
 * 参数 socket：当前发生事件的套接字结构体指针
 * 参数 event：事件类型（枚举值）
 * 参数 buff：数据缓冲区指针
 * 参数 bfsz：缓冲区长度
 */
typedef void (*at_evt_cb_t)(struct at_socket *socket, at_socket_evt_t event, const char *buff, size_t bfsz);

/* AT socket 回调函数定义，用于事件通知（多用于底层驱动）
 * 参数 conn：当前连接（socket 对象）
 * 参数 event：事件类型
 * 参数 len：相关数据长度
 */
typedef void (* at_socket_callback)(struct at_socket *conn, int event, uint16_t len);

/* AT socket 操作函数集（指向底层和驱动的实际实现）
 * 每个成员是此 socket 支持的基本操作
 */
struct at_socket_ops
{
    int (*at_connect)(struct at_socket *socket, char *ip, int32_t port, enum at_socket_type type, rt_bool_t is_client); // 建立连接
    int (*at_closesocket)(struct at_socket *socket); // 关闭连接
    int (*at_send)(struct at_socket *socket, const char *buff, size_t bfsz, enum at_socket_type type); // 发送数据
    int (*at_domain_resolve)(const char *name, char ip[16]);    // 域名字符串解析成 IP 地址
    void (*at_set_event_cb)(at_socket_evt_t event, at_evt_cb_t cb); // 注册事件回调
    int (*at_socket)(struct at_device *device, enum at_socket_type type); // 创建 socket
#ifdef AT_USING_SOCKET_SERVER
    int (*at_listen)(struct at_socket *socket, int backlog);   // 开始监听
#endif
};

/* AT socket 接收包结构体
 * 用于链表管理收到的数据
 * list: 链表结点
 * bfsz_totle: 总数据长度
 * bfsz_index: 当前处理数据偏移指针
 * buff: 数据缓存区
 */
struct at_recv_pkt
{
    rt_slist_t list;      // 结构体链表节点，用于管理多个数据包
    size_t bfsz_totle;    // 当前包的总长度
    size_t bfsz_index;    // 已读写数据长度（index）
    char *buff;           // 数据缓存区
};
typedef struct at_recv_pkt *at_recv_pkt_t;

#ifdef AT_USING_SOCKET_SERVER
struct at_listen_state
{
    uint16_t is_listen;   // 是否处于监听状态
    uint16_t port;        // 当前监听端口号
};
#endif

/* AT socket 结构体，表示一个具体的网络连接对象 */
struct at_socket
{
    uint32_t magic;               // 魔术字，标识有效性

    int socket;                   // socket 句柄（int 类型，唯一标识本连接）
#ifdef AT_USING_SOCKET_SERVER
    struct at_listen_state listen;// 监听状态（服务器端专用）
#endif

    void *device;                 // 绑定的 AT 设备指针（例如模块驱动）

    enum at_socket_type type;     // socket 类型（TCP/UDP 等）
    enum at_socket_state state;   // 当前状态（见以上枚举）

    const struct at_socket_ops *ops; // 指向底层操作函数集

    rt_sem_t recv_notice;         // 接收数据通知信号量
    rt_mutex_t recv_lock;         // 接收互斥锁
    rt_slist_t recvpkt_list;      // 数据包链表头

    int32_t recv_timeout;         // 数据接收超时时间（毫秒）
    int32_t send_timeout;         // 数据发送超时时间（毫秒）
    at_socket_callback callback;  // 事件回调函数

    uint16_t rcvevent;            // 数据接收事件计数
    uint16_t sendevent;           // 数据发送（ACK）计数
    uint16_t errevent;            // 错误事件计数
    struct sockaddr last_udp_adr; // UDP 最后一次通信地址

#ifdef SAL_USING_POSIX
    rt_wqueue_t wait_head;        // 等待队列头（SAL/Posix扩展）
#endif
    rt_slist_t list;              // 本对象的链表结点

    void *user_data;              // 用户自定义数据指针
};

/* 以下为 AT socket 的标准操作接口说明，每个参数含义见注释 */

// 创建 AT socket
int at_socket(int domain, int type, int protocol); // domain 填 AF_INET（IPv4）；type 填 SOCK_STREAM (TCP) 或 SOCK_DGRAM (UDP)；protocol 通常填 0

// 关闭一个 socket 连接
int at_closesocket(int socket); // 参数 socket：socket 句柄

// shutdown：关闭某个方向的传输（读/写/全部）
int at_shutdown(int socket, int how); // how 可填 SHUT_RD/SHUT_WR/SHUT_RDWR

// 绑定本地 IP 和端口
int at_bind(int socket, const struct sockaddr *name, socklen_t namelen); // name：本地地址；namelen：地址长度

#ifdef AT_USING_SOCKET_SERVER
int at_listen(int socket, int backlog); // 将 socket 设置为监听状态，backlog：最大等待队列长度
#endif

int at_connect(int socket, const struct sockaddr *name, socklen_t namelen); // 发起连接（客户端用），name：服务端地址

#ifdef AT_USING_SOCKET_SERVER
int at_accept(int socket, struct sockaddr *name, socklen_t *namelen); // 接受一个新连接（服务器端用），name：保存远端地址，返回新连接句柄
#endif

int at_sendto(int socket, const void *data, size_t size, int flags, const struct sockaddr *to, socklen_t tolen); // UDP 发送，to/tolen 为接收方信息

int at_send(int socket, const void *data, size_t size, int flags); // TCP 发送，flags 通常填 0

int at_recvfrom(int socket, void *mem, size_t len, int flags, struct sockaddr *from, socklen_t *fromlen); // UDP 接收，from 保存来源地址

int at_recv(int socket, void *mem, size_t len, int flags); // TCP 接收，len：期望读取字节数

int at_getsockopt(int socket, int level, int optname, void *optval, socklen_t *optlen); // 获取 socket 参数

int at_setsockopt(int socket, int level, int optname, const void *optval, socklen_t optlen); // 设置 socket 参数

struct hostent *at_gethostbyname(const char *name); // 域名转 IP

int at_gethostbyname_r(const char *name, struct hostent *ret, char *buf, size_t buflen, struct hostent **result, int *h_errnop); // 多线程版本域名解析

int at_getaddrinfo(const char *nodename, const char *servname, const struct addrinfo *hints, struct addrinfo **res); // 获得远端地址，支持 IPv4/IPv6

void at_freeaddrinfo(struct addrinfo *ai); // 释放 getaddrinfo 申请的内存

struct at_socket *at_get_socket(int socket); // 根据句柄获得 socket 对象指针

#ifdef AT_USING_SOCKET_SERVER
struct at_socket *at_get_base_socket(int base_socket); // 服务器端专用，获得基础 socket 对象指针
#endif

#ifndef RT_USING_SAL
// 用宏将标准 BSD Socket API 映射到 AT 实现
#define socket(domain, type, protocol)                      at_socket(domain, type, protocol)
#define closesocket(socket)                                 at_closesocket(socket)
#define shutdown(socket, how)                               at_shutdown(socket, how)
#define bind(socket, name, namelen)                         at_bind(socket, name, namelen)
#define connect(socket, name, namelen)                      at_connect(socket, name, namelen)
#define sendto(socket, data, size, flags, to, tolen)        at_sendto(socket, data, size, flags, to, tolen)
#define send(socket, data, size, flags)                     at_send(socket, data, size, flags)
#define recvfrom(socket, mem, len, flags, from, fromlen)    at_recvfrom(socket, mem, len, flags, from, fromlen)
#define getsockopt(socket, level, optname, optval, optlen)  at_getsockopt(socket, level, optname, optval, optlen)
#define setsockopt(socket, level, optname, optval, optlen)  at_setsockopt(socket, level, optname, optval, optlen)

#define gethostbyname(name)                                 at_gethostbyname(name)
#define getaddrinfo(nodename, servname, hints, res)         at_getaddrinfo(nodename, servname, hints, res)
#define freeaddrinfo(ai)                                    at_freeaddrinfo(ai)

#endif /* RT_USING_SAL */

#ifdef __cplusplus
}
#endif

#endif /* AT_SOCKET_H__ */
