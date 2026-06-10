# IPBufScan: 大规模 IP 端口扫描器

版本 1.6.0

这是一款互联网级端口扫描器。它可以在不到 5 分钟的时间内扫描整个互联网，
从单机单发送 1000 万数据包/秒。

它的使用方式（参数、输出）与著名的端口扫描器 `nmap` 类似。
如有疑问，可以尝试 nmap 的功能——支持大规模扫描多台机器的功能会被保留，
而针对单台机器的深度扫描功能则不会。

在内部，它使用异步传输方式，类似于 `scanrand`、`unicornscan` 和 `ZMap` 等端口扫描器。
它更加灵活，支持任意端口和地址范围。

注意：ipbufscan 使用自己的 **ad hoc TCP/IP 协议栈**。除简单端口扫描外的任何操作
都可能与本地 TCP/IP 协议栈冲突。这意味着你需要使用 `--src-ip` 选项从不同的 IP 地址运行，
或者使用 `--src-port` 配置 ipbufscan 使用的源端口，然后配置内部防火墙（如 `pf` 或 `iptables`）
将这些端口从操作系统中隔离。

这是一个免费工具，但请考虑资助其开发：
比特币钱包地址：129SuoHFW9PRJ2Vwo196By3JVqgNtPgPfE


# 编译构建

在 Debian/Ubuntu 上，按以下步骤操作。它实际上没有其他依赖，只需要 C 编译器（如 `gcc`
或 `clang`）。

	sudo apt-get --assume-yes install git make gcc
	git clone https://github.com/ipbuf/ipbufscan.git
	cd ipbufscan
	make

这会将程序放在 `ipbufscan/bin` 子目录中。
在 Linux 上安装运行：

    make install

源代码由很多小文件组成，因此使用多线程编译会快得多。这需要在 Raspberry Pi
上占用超过 2GB 内存（会崩溃），所以你可能需要使用较小的线程数，如 `-j4` 而不是
所有可用线程。

	make -j

虽然 Linux 是主要目标平台，但该代码在其他系统上也能良好运行（Windows、Mac OS X 等）。
以下是一些额外的编译信息：

  * Windows + Visual Studio：使用 VS10 项目
  * Windows + MingGW：直接输入 `make`
  * Windows + cygwin：不支持
  * Mac OS X + XCode：使用 XCode4 项目
  * Mac OS X + 命令行：直接输入 `make`
  * FreeBSD：输入 `gmake`
  * 其他系统：尝试将所有文件编译在一起，`cc src/*.c -o bin/ipbufscan`

在 macOS 上，x86 二进制文件在 ARM 模拟下运行速度同样很快。

# 使用方法

使用方法与 `nmap` 类似。扫描网段的某些端口：

	# ipbufscan -p80,8000-8100 10.0.0.0/8 2603:3001:2d00:da00::/112

这将：
* 扫描 `10.x.x.x` 子网和 `2603:3001:2d00:da00::x` 子网
* 扫描两个子网上的端口 80 和 8000-8100 范围，共 102 个端口
* 输出打印到 `<stdout>`，可以重定向到文件

要查看完整的选项列表，请使用 `--echo` 功能。这会输出当前配置并退出。
此输出可以作为程序的输入：

	# ipbufscan -p80,8000-8100 10.0.0.0/8 2603:3001:2d00:da00::/112 --echo > xxx.conf
	# ipbufscan -c xxx.conf --rate 1000


## Banner 检测

Ipbufscan 不仅可以检测端口是否开放。它还可以完成 TCP 连接并与该端口上的
应用程序交互，以获取简单的 "banner" 信息。

Ipbufscan 支持以下协议的 banner 检测：
  * FTP
  * HTTP
  * IMAP4
  * memcached
  * POP3
  * SMTP
  * SSH
  * SSL
  * SMBv1
  * SMBv2
  * Telnet
  * RDP
  * VNC
  * Redis
  * MySQL
  * MSSQL

这样做的问题是 ipbufscan 有自己的 TCP/IP 协议栈，与运行它的系统分离。
当本地系统收到来自目标探测的 SYN-ACK 时，它会用 RST 数据包响应，
在 ipbufscan 获取 banner 之前终止连接。

防止这种情况的最简单方法是给 ipbufscan 分配一个单独的 IP 地址。
示例如下：

	# ipbufscan 10.0.0.0/8 -p80 --banners --source-ip 192.168.1.200
    # ipbufscan 2a00:1450:4007:810::/112 -p80 --banners --source-ip 2603:3001:2d00:da00:91d7:b54:b498:859d

你选择的地址必须在本地子网上，且不能被其他系统使用。Ipbufscan 会警告你
犯了错误，但你可能已经搞乱了另一台机器的通信好几分钟，所以要小心。

在某些情况下（如 WiFi），这可能不可行。在这种情况下，你可以使用防火墙
阻止 ipbufscan 使用的端口。这样可以防止本地 TCP/IP 协议栈看到数据包，
但 ipbufscan 仍然可以看到，因为它绕过了本地协议栈。在 Linux 上，示例如下：

	# iptables -A INPUT -p tcp --dport 61000 -j DROP
	# ipbufscan 10.0.0.0/8 -p80 --banners --source-port 61000

你可能想选择不与 Linux 可能会选择的源端口冲突的端口。你可以查看 Linux
使用的范围，并通过查看以下文件来重新配置该范围：

    /proc/sys/ipv4/ip_local_port_range

在最新版 Kali Linux（2018年8月）中，该范围是 32768 到 60999，
所以你应该选择 32768 以下或 61000 及以上的端口。

`iptables` 规则仅在下次重启前有效。你需要查找如何根据你的发行版保存配置，
例如使用 `iptables-save` 和/或 `iptables-persistent`。

在 Mac OS X 和 BSD 上，有类似的步骤。要找出要避免的范围，
请使用以下命令：

    # sysctl net.inet.ip.portrange.first net.inet.ip.portrange.last

在 FreeBSD 和旧版 MacOS 上，使用 `ipfw` 命令：

	# sudo ipfw add 1 deny tcp from any to any 40000 in
	# ipbufscan 10.0.0.0/8 -p80 --banners --source-port 40000

在新版 MacOS 和 OpenBSD 上，使用 `pf` 数据包过滤工具。
编辑文件 `/etc/pf.conf` 添加如下行：

    block in proto tcp from any to any port 40000
    
然后运行以下命令启用防火墙：
    
    # pfctl -E    

如果防火墙已经在运行，则重启或使用以下命令重新加载规则：

    # pfctl -f /etc/pf.conf

Windows 不会响应 RST 数据包，因此这些技术都不需要。但是，
ipbufscan 仍然设计为使用自己的 IP 地址效果最佳，所以在可能的情况下
你应该这种方式运行，即使不是严格必要的。

其他检测（如 `--heartbleed` 检测）也需要同样的设置，
这只是 banner 检测的一种形式。


## 如何扫描整个互联网

虽然对较小的内部网络有用，但该程序真正设计目标是整个互联网。可能看起来像这样：

	# ipbufscan 0.0.0.0/0 -p0-65535

扫描整个互联网是不好的。一方面，互联网的某些部分对被扫描反应不佳。
另一方面，一些网站会追踪扫描并将你添加到禁止列表，这将使你被有用的
互联网部分屏蔽。因此，你需要排除很多范围。要加入黑名单或排除范围，
使用以下语法：

	# ipbufscan 0.0.0.0/0 -p0-65535 --excludefile exclude.txt

这只是将结果打印到命令行。你可能希望将它们保存到文件中。所以你需要：

	# ipbufscan 0.0.0.0/0 -p0-65535 -oX scan.xml

这会将结果保存到 XML 文件中，让你轻松地将结果倒入数据库。

但这只会以默认的 100 数据包/秒速率运行，这将永远扫描完互联网。
所以你需要加速：

	# ipbufscan 0.0.0.0/0 -p0-65535 --max-rate 100000

这将速率提高到 100,000 数据包/秒，扫描整个互联网（减去排除项）
每个端口大约需要 10 小时（扫描所有端口需要 655,360 小时）。

注意这个命令行中都是 `nmap` 兼容的选项。此外，为你设置了
"隐形" nmap 兼容选项：`-sS -Pn -n --randomize-hosts --send-eth`。
同样，XML 文件格式也受 nmap 启发。当然，有很多差异，
因为程序的*异步*特性导致了根本不同的方法。

上述命令行有点麻烦。与其把一切都放在命令行上，不如将其存储在文件中。
上述设置如下所示：

	# My Scan
	rate =  100000.00
	output-format = xml
	output-status = all
	output-filename = scan.xml
	ports = 0-65535
	range = 0.0.0.0-255.255.255.255
	excludefile = exclude.txt

要使用此配置文件，使用 `-c`：

	# ipbufscan -c myscan.conf

这也在重复扫描时更方便。

默认情况下，ipbufscan 首先加载配置文件
`/etc/ipbufscan/ipbufscan.conf`。之后的任何配置参数都会覆盖此默认
配置文件中的内容。这是我放置 "excludefile" 参数的地方，这样我就不会忘记它。
它会自动工作。


## 获取输出

默认情况下，ipbufscan 生成相当大的文本文件，但很容易将它们转换成
其他格式。支持多种输出格式：

1. **xml**：使用参数 `-oX <filename>`。
	或者使用参数 `--output-format xml` 和 `--output-filename <filename>`。

2. **binary**：这是 ipbufscan 内置格式。它生成的文件小得多，
所以当我扫描互联网时磁盘不会填满。但需要解析它们。
命令行选项 `--readscan` 可以读取二进制扫描文件。
将 `--readscan` 与 `-oX` 选项一起使用会产生结果文件的 XML 版本。

3. **grepable**：这是 Nmap -oG 输出的实现，可以被命令行工具轻松解析。
使用参数 `-oG <filename>`。或者使用参数 `--output-format grepable` 和
`--output-filename <filename>`。

4. **json**：以 JSON 格式保存结果。使用参数 `-oJ <filename>`。
	或者使用参数 `--output-format json` 和 `--output-filename <filename>`。

5. **ndjson**：换行分隔的 JSON 格式，用于流式输出。
    使用参数 `--output-format ndjson` 和 `--output-filename <filename>`。

6. **list**：简单列表，每行一个主机和端口对。
使用参数 `-oL <filename>`。或者使用参数 `--output-format list` 和
`--output-filename <filename>`。格式如下：

	```
	<端口状态> <协议> <端口号> <IP 地址> <POSIX 时间戳>
	open tcp 80 XXX.XXX.XXX.XXX 1390380064
	```

7. **html**：用于在浏览器中查看扫描结果的 HTML 报告格式。


## 数据库输出支持

IPBufScan 支持直接将扫描结果输出到 SQL 数据库和 Redis。

### 支持的数据库
- **MySQL** - 企业数据库服务器
- **MSSQL** - Microsoft SQL Server
- **SQLite** - 轻量级文件数据库（无外部依赖）
- **Redis** - 内存数据存储（tcp/6379）

### 配置
通过 URL 字符串格式连接数据库：
- MySQL: `mysql://user:pass@host:port/db`
- MSSQL: `mssql://user:pass@host:port/db`
- SQLite: `sqlite:path-to-db-file`
- Redis: `redis://host:port` 或 `redis://password@host:port`

### 使用示例

```bash
# MySQL 输出
ipbufscan 10.0.0.0/8 -p80,443 -oS mysql://root:password@localhost:3306/ipbufscan

# MSSQL 输出
ipbufscan 10.0.0.0/8 -p80,443 -oS mssql://sa:password@localhost:1433/ipbufscan

# SQLite 输出（最简单，无需服务器）
ipbufscan 10.0.0.0/8 -p80,443 -oS sqlite:scan_results.db

# Redis 输出
ipbufscan 10.0.0.0/8 -p80,443 -oS redis://localhost:6379
ipbufscan 10.0.0.0/8 -p80,443 -oS redis://password@localhost:6379
```

### 数据库表结构

三种 SQL 数据库使用相同的表结构：
```sql
CREATE TABLE IF NOT EXISTS scan_results (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    ip VARCHAR(45) NOT NULL,
    port INTEGER NOT NULL,
    protocol VARCHAR(10) NOT NULL,
    status VARCHAR(20) NOT NULL,
    reason VARCHAR(100),
    ttl INTEGER,
    timestamp INTEGER NOT NULL,
    service_name VARCHAR(50),
    banner TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_ip (ip),
    INDEX idx_port (port),
    INDEX idx_timestamp (timestamp)
);
```

Redis 将数据存储为 Hash，键模式为 `ipbufscan:results`，包含：
- `count` - 扫描结果总数
- `results` - 所有扫描结果的 JSON 数组

### 依赖项
- **SQLite**：使用 SQLite amalgamation（单文件，公共领域）
- **MySQL**：链接时需要 `-lmysqlclient`
- **MSSQL**：链接时需要 FreeTDS/ODBC 库
- **Redis**：链接时需要 hiredis 库


## 与 Nmap 的比较

在合理的情况下，我们尽一切努力使程序熟悉 `nmap` 用户，
尽管它们本质上不同。Ipbufscan 针对大范围扫描大量机器进行了优化，
而 nmap 专为单台机器或小范围的深度扫描而设计。

两个重要区别是：

* 没有默认扫描端口，必须指定 `-p <端口>`
* 目标主机是 IP 地址或简单范围，不是 DNS 名称，
  也不是 `nmap` 可以使用的花哨子网范围（如 `10.0.0-255.0-255`）。

你可以将 `ipbufscan` 视为永久启用了以下设置：
* `-sS`：只做 SYN 扫描（目前是这样，将来会改变）
* `-Pn`：不会先 ping 主机，这对异步操作至关重要
* `-n`：不进行 DNS 解析
* `--randomize-hosts`：扫描完全随机，始终如此，你无法更改
* `--send-eth`：使用原始 `libpcap` 发送

如果你想要 nmap 兼容设置的列表，使用以下命令：

	# ipbufscan --nmap


## 传输速率（重要！！）

这个程序发送数据包非常快。在 Windows 或虚拟机上，
可以达到 300,000 数据包/秒。在 Linux（无虚拟化）上可达
160 万数据包/秒。这足以熔化大多数网络。

注意它只会熔化你自己的网络。它随机化目标 IP 地址，
所以不应该压垮任何远程网络。

默认情况下，速率设置为 100 数据包/秒。要提高到百万，
使用类似 `--rate 1000000`。

扫描 IPv4 互联网时，你将扫描很多子网，因此即使有
很高的数据包发出率，每个目标子网将收到很低的传入数据包速率。

然而，使用 IPv6 扫描，你将倾向于关注一个拥有数十亿地址的
单一目标子网。因此，你的默认行为将压垮目标网络。
网络经常在 ipbufscan 可以产生的负载下崩溃。


# 设计

本节描述程序的主要设计问题。


## 代码布局

文件 `main.c` 包含 `main()` 函数，正如你所期望的。它还包含
`transmit_thread()` 和 `receive_thread()` 函数。这些函数被故意
扁平化并大量注释，这样你只需逐行查看每个函数即可阅读程序的设计。


## 异步

这是一个*异步*设计。换句话说，它对于 `nmap` 就像 `nginx`
网络服务器对于 Apache。它有独立的发送和接收线程，彼此之间
基本独立。这与 `scanrand`、`unicornscan` 和 `ZMap` 中发现的设计相同。

因为它是异步的，它以底层数据包传输允许的速度运行。


## 随机化

Ipbufscan 与其他扫描器的关键区别在于它随机化目标的方式。

基本原则是有一个从零开始的单一索引变量，每发送一个探测就增加一。
在 C 代码中，这表示为：

    for (i = 0; i < range; i++) {
        scan(i);
    }

我们必须将索引转换为 IP 地址。假设你想扫描所有"私有"IP 地址。
这将是一个范围表，如：

    192.168.0.0/16
    10.0.0.0/8
    172.16.0.0/12

在这个例子中，前 64k 索引附加到 192.168.x.x 形成目标地址。
然后，下 1600 万附加到 10.x.x.x。范围内的剩余索引应用于 172.16.x.x。

在这个例子中，我们只有三个范围。扫描整个互联网时，
实际上有 100 多个范围。这是因为你必须加入黑名单或排除很多子范围。
这将所需范围分成数百个较小的范围。

这导致了代码中最慢的部分之一。我们以每秒 1000 万数据包的速度传输，
必须为每个探测将索引变量转换为 IP 地址。我们通过在少量内存中
进行"二分搜索"来解决这个问题。在这个数据包速率下，
缓存效率开始支配算法效率。从理论上讲有很多更高效的技术，
但它们都需要太多内存，实际上反而更慢。

我们将从索引转换为 IP 地址的函数称为 `pick()` 函数。使用如下：

    for (i = 0; i < range; i++) {
        ip = pick(addresses, i);
        scan(ip);
    }

IPBufScan 不仅支持 IP 地址范围，还支持端口范围。这意味着我们需要
从索引变量中选择 IP 地址和端口。这相当简单：

    range = ip_count * port_count;
    for (i = 0; i < range; i++) {
        ip   = pick(addresses, i / port_count);
        port = pick(ports,     i % port_count);
        scan(ip, port);
    }

这导致了代码中另一个昂贵的部分。除法/取模指令在 x86 CPU 上
大约需要 90 个时钟周期，或 30 纳秒。当以每秒 1000 万数据包的
速率传输时，每个数据包只有 100 纳秒。我看不到更好的优化方法。
幸运的是，这两个操作可以同时执行，因此如上所示执行两个操作
并不比执行一个更昂贵。

实际上，上述性能问题有一些简单的优化，但它们都依赖于 `i++`，
即索引变量通过扫描一个一个增加。实际上，我们需要随机化这个变量。
我们需要随机化我们扫描的 IP 地址顺序，否则我们会严重破坏
不是为这种速度构建的目标网络。我们需要将流量均匀分布在目标上。

我们随机化的方式是对索引变量进行加密。根据定义，加密是随机的，
并在原始索引变量和输出之间创建一对一的映射。这意味着当我们
线性遍历范围时，输出 IP 地址是完全随机的。在代码中，如下所示：

    range = ip_count * port_count;
    for (i = 0; i < range; i++) {
        x = encrypt(i);
        ip   = pick(addresses, x / port_count);
        port = pick(ports,     x % port_count);
        scan(ip, port);
    }

这也有一个主要成本。因为范围是一个不可预测的大小而不是
一个漂亮的偶数 2 的幂，我们不能使用廉价的二进制技术如 AND (&) 和 XOR (^)。
相反，我们必须使用昂贵的操作如 MODULUS (%)。在我目前的基准测试中，
加密变量需要 40 纳秒。

这种架构允许很多酷炫的功能。例如，它支持"分片"。
你可以设置 5 台机器，每台执行扫描的 1/5 或 `range / shard_count`。
分片可以是多台机器，也可以是同一台机器上的多个网络适配器，
甚至是同一网络适配器上的多个 IP 源地址。

或者，你可以使用加密函数的 'seed' 或 'key'，这样每次扫描都会
得到不同的顺序，如 `x = encrypt(seed, i)`。

我们也可以通过退出程序来暂停扫描，只需记住当前的 `i` 值，
然后稍后重新启动。我在开发中经常这样做。我发现我的互联网扫描
出了问题，所以我按 <ctrl-c> 停止扫描，然后在修复 bug 后重新启动。

另一个功能是重传/重试。数据包有时会在互联网上丢弃，
所以你可以连续发送两个数据包。然而，丢弃一个数据包的东西
可能会丢弃紧随其后的数据包。因此，你想在大约 1 秒后发送副本。
这很简单。我们已经有一个 'rate' 变量，即我们传输的每秒数据包速率，
所以重传函数就是使用 `i + rate` 作为索引。将来某天我要做一项
关于互联网的研究，区分"连续"、"1 秒"、"10 秒"和"1 分钟"
重传，看看是否有什么东西被丢弃有什么不同。


## C10 可扩展性

异步技术被称为解决 "c10k 问题"的方案。Ipbufscan 设计用于
下一个可扩展性级别，即 "C10M 问题"。

C10M 解决方案是绕过内核。Ipbufscan 中有三种主要的内核绕过：
* 自定义网络驱动程序
* 用户态 TCP 协议栈
* 用户态同步

IPBufScan 可以使用 PF_RING DNA 驱动程序。该驱动程序将数据包
直接从用户态内存 DMA 到网络驱动程序，零内核参与。
这允许软件，即使 CPU 较慢，也能以硬件允许的最大速率传输数据包。
如果你在一台计算机中放入 8 块 10Gbps 网卡，
这意味着它可以以每秒 1 亿数据包的速度传输。

Ipbufscan 有自己的内置 TCP 协议栈，用于从 TCP 连接中获取 banner。
这意味着它可以轻松支持 1000 万个并发 TCP 连接，假设计算机有足够的内存。

IPBufScan 没有"互斥锁"。现代互斥锁（又名 futexes）大多是用户态的，
但它们有两个问题。第一个问题是它们导致缓存行在 CPU 之间快速来回弹跳。
第二个问题是当有竞争时，它们会进行系统调用进入内核，这会杀死性能。
程序快速路径上的互斥锁会严重限制可扩展性。相反，IPBufScan 使用"环形"
来同步事物，例如当用户态 TCP 协议栈在接收线程中需要传输数据包时，
不会干扰发送线程。


## 可移植性

该代码在 Linux、Windows 和 Mac OS X 上运行良好。所有重要部分都是
标准 C（C90）。因此，它可以在 Microsoft 编译器的 Visual Studio、
Mac OS X 上的 Clang/LLVM 编译器和 Linux 上的 GCC 上编译。

Windows 和 Mac 没有针对数据包传输进行调优，只能达到约 300,000
数据包/秒，而 Linux 可以达到 1,500,000 数据包/秒。这可能比你想要的快。


## 安全代码

该项目使用安全函数如 `strcpy_s()` 而不是不安全函数如 `strcpy()`。

该项目有自动化单元回归测试（`make regress`）。


## 兼容性

在使输入/输出看起来像 `nmap` 方面付出了很多努力，
每个做端口扫描的人都（或应该）熟悉 `nmap`。


## IPv6 和 IPv4 共存

IPBufScan 支持 IPv6，但没有特殊模式，两种协议同时支持。
（没有 `-6` 选项——它始终可用）。

在任何你看到的 ipbufscan 用法示例中，
只需在你看到 IPv4 地址的地方放置 IPv6 地址。你可以在同一次扫描中
同时包含 IPv4 和 IPv6 地址。输出在适当的位置包含相应地址，
没有特殊标记。

请记住，IPv6 地址空间非常大。你可能不想扫描大范围，
除非可能是通过 DHCPv6 分配的前 64k 地址的子网。

相反，你可能想扫描存储在文件中的大地址列表（`--include-file filename.txt`），
这些地址来自其他来源。与其他任何地方一样，此文件可以同时包含
IPv4 和 IPv6 地址。我使用的测试文件包含 800 万个地址。
这种大小的文件在启动时需要几秒钟读取（ipbufscan 在扫描前对地址进行
排序并删除重复项）。

请记住，ipbufscan 有自己的网络协议栈。因此，运行 ipbufscan 的
本地机器不需要启用 IPv6——尽管本地网络需要能够路由 IPv6 数据包。


## PF_RING

要超过 200 万数据包/秒，你需要 Intel 10Gbps 以太网适配器和
称为 ["PF_RING ZC" 的特殊驱动程序，来自 ntop](http://www.ntop.org/products/packet-capture/pf_ring/pf_ring-zc-zero-copy/)。
IPBufScan 无需重新构建即可使用 PF_RING。要使用 PF_RING，
你需要构建以下组件：

  * `libpfring.so`（安装在 /usr/lib/libpfring.so）
  * `pf_ring.ko`（他们的内核驱动程序）
  * `ixgbe.ko`（他们的 Intel 10Gbps 以太网驱动程序版本）

你不需要构建他们的 `libpcap.so` 版本。

当 IPBufScan 检测到适配器名称类似于 `zc:enp1s0` 而不是
`enp1s0` 时，它会自动切换到 PF_RING ZC 模式。

更详细的讨论可以在 **PoC||GTFO 0x15** 中找到。


## 回归测试

该项目包含内置单元测试：

    $ make test
    bin/ipbufscan --selftest
    selftest: success!

这测试了代码中的很多棘手部分。你应该在构建后执行此操作。


## 性能测试

要测试性能，请对丢弃地址运行类似以下操作，
以避免过载本地路由器：

    $ bin/ipbufscan 0.0.0.0/4 -p80 --rate 100000000 --router-mac 66-55-44-33-22-11

这个假的 `--router-mac` 将数据包保持在本地网段，
这样它们就不会发送到互联网。

你也可以在"离线"模式下测试，这是程序的运行速度，
没有传输开销：

    $ bin/ipbufscan 0.0.0.0/4 -p80 --rate 100000000 --offline
    
第二个基准测试大致显示了如果使用 PF_RING（开销接近零）
程序将运行的速度。

顺便说一句，随机化算法大量使用"整数运算"，
这是 CPU 上长期以来缓慢的操作。现代 CPU 将执行此计算的速度
提高了一倍，使 `ipbufscan` 更快。


# 安全

## 安全联系方式
- 邮箱：80755210@qq.com
- Twitter：@WEB_IPBUF

## 赏金
我提供 100 美元的赏金，可用现金或比特币支付，用于安全漏洞。
这主要用于远程漏洞，例如目标能够缓冲区溢出扫描器，甚至导致其崩溃。

但我也会考虑其他漏洞。Kali 是否带有 suid 交付且存在预加载 bug？
这不是代码中的真正漏洞，但如果是，我可以修复，我会考虑为此支付赏金。

## 披露政策
如果你有漏洞，就直接公布。也请将信息发送到上述联系方式。

我可能会在一个月左右修复它。这真的不是被大量使用的软件，
所以我在这一点上很松懈。

## 已知漏洞
目前没有报告的漏洞。

## 威胁模型
主要威胁来自互联网上恶意目标发回的响应：
* 利用缓冲区溢出漏洞
* 欺骗数据包试图给出欺诈性扫描结果（使用我们的 SYN cookies 缓解）
* 洪水数据包试图超载带宽/存储
* 坏数据，如损坏的 banner 或 DNS 名称，试图利用下游消费者的
  恶意 html 或脚本标签。

次要威胁来自程序的使用。例如，当在命令行上输入错误参数时，
程序会将其打印回友好的错误消息。这对于应该以 `root` 运行的
命令行程序来说没问题，但如果有人试图将其变成可脚本化的服务，
这就成了潜在漏洞。


# 作者

此工具由 IPBUF 创建：
邮箱：80755210@qq.com
Twitter：@WEB_IPBUF
