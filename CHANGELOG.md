# 更新日志

## v5.0.0 (2026-12-24)

### 修复

- `ThreadPool::ParallelFor()` 现在通过 `future.get()` 观察 worker 异常，并处理任务提交阶段的异常。并行批处理在任务失败时返回 `InternalError` 或 `false`，避免异常被吞掉后报告成功。
- `IsAllAscii()` 改用 `memcpy` 读取 64 位块，消除未对齐访问和严格别名规则风险，兼容 ARM64 等平台。
- 缓冲池转换成功时复制结果并保留池内字符串容量，避免把池内 `std::string` 移走后丢失容量缓存。
- iconv 缓存使用完整的源编码和目标编码作为键，哈希碰撞不会复用错误的描述符。
- 编码名校验统一忽略大小写及连字符、下划线差异，并在传给 iconv 前规范化常见别名，例如 `Utf_8`。

- 将 `ConvertEncodingFast()` 的 iconv 描述符缓存统一为线程局部 LRU，避免多个线程同时操作同一个带有可变转换状态的 `iconv_t`。
- 返回值版、输出参数版、`string_view` 重载、内部转换以及串行/并行批处理共用描述符获取入口和 iconv 转换流程，消除重复查找与跨缓存回退。
- 输入消费完毕后执行 iconv flush，补齐 ISO-2022-JP 等状态编码的结束移位序列。
- 通过 RAII 在成功、非法序列、不完整序列和缓冲区扩容失败等退出路径重置描述符状态，防止上一轮转换污染后续缓存复用；无状态转换同样补齐结束序列。
- 销毁 UniConv 实例时不再清理同线程共享缓存，避免影响其他实例，并移除析构期间访问已销毁线程局部缓存的风险。
- POSIX 系统编码查询改用 `newlocale()` / `nl_langinfo_l()` 和 RAII 释放 locale，不再通过 `setlocale()` 修改进程全局 locale。

### 缓存与统计

- 保留 iconv 描述符缓存：每线程最多 32 个编码对，同线程不同实例共享，不同线程分别持有描述符；资源在 LRU 逐出或线程退出时释放。
- `UNICONV_NO_THREAD_LOCAL=ON` 使用函数内线程局部缓存以支持 DLL 构建，移除未使用的实例缓存和互斥锁辅助代码，并更新 CMake 选项说明。
- `GetPoolStatistics()` 的描述符命中、未命中及命中率按实例跨线程累计；缓存大小、逐出次数及平均命中次数来自当前线程共享缓存。并发读取时各计数独立采样，不构成同步快照。
- 保留大于 10 MiB 的预估输出缓冲区，10 MiB 阈值仅约束继续扩容，不截断已分配的大缓冲区。

### 构建与发布

- 将线程池、分层缓冲池、iconv 线程局部缓存、CPU 检测实现和实例统计迁移到 `src/UniConvInternal.h`，公共 `UniConv.h` 通过 PImpl 只保留公开 API 和状态句柄。
- 公共头文件不再包含 iconv、线程池、缓冲池和缓存实现所需的内部类型。直接使用 `ThreadPool`、`StringBufferPool` 或 `UniConvThreadPool` 的代码需要迁移到批处理 API。
- 修复 Windows x64 和 ARM64 GitHub Actions 示例构建，示例显式包含使用到的 `<chrono>`。
- 删除 `vcpkg-port/` 中的 port、manifests 和本地测试指南，清理 README 的 vcpkg 安装说明及 CMake 的 vcpkg 专用安装分支，停止维护本仓库的 vcpkg 发布支持。
- 移除不再使用的 parallel-hashmap（phmap）依赖，包括公共头文件引用、查找/下载配置、测试 include 路径和依赖头文件安装。
- 更新打包脚本，不再收集 phmap 源码与许可证，也不再生成 phmap 离线构建参数；同步更新依赖和发布文档。
- 保留 CMake 安装、FetchContent、源码集成和 GitHub Release 发布方式。

### 验证

- 新增状态编码连续转换、失败后恢复、多线程共享实例、串行/并行批处理、跨实例缓存生命周期、缓存命中统计及 locale 隔离回归测试。
- 新增 6 MiB UTF-8 输入转换为 12 MiB UTF-16LE 输出并往返校验的大缓冲区回归测试。
- macOS arm64 / AppleClang 21 下，系统 iconv 标量静态库、系统 iconv 标量动态库（`UNICONV_NO_THREAD_LOCAL=ON`）、FetchContent libiconv + SIMD 合并静态库三种配置均通过 291/291 项测试。
- ThreadSanitizer 对 12 项并发和缓存相关用例重复运行 10 轮，全部通过且未报告数据竞争。
- 合并静态库和动态库的 C++17/C++20 安装消费测试通过；本地安装包和完整源码包生成成功，确认不含 vcpkg port 或 phmap 文件。
- 本轮未验证 Windows/Linux 原生构建。

### 兼容性

- 公共转换 API 签名保持不变，但 UniConv 私有成员布局已变化；下游必须使用更新后的头文件重新编译，不保证与已有 v4.0.1 二进制的 ABI 兼容。
- 本版本包含公共头文件 PImpl 化，版本号提升到 5.0.0。

## v4.0.1 (2026-12-22)

### 构建与依赖
- libiconv-native 升级到 a898a1e：libcharset 直接编入 iconv，不再安装 `localcharset.h` 和独立 charset 库
- 改为链接公共目标 `Iconv::Iconv`，合并/依赖列表移除 `charset`
- `UniConvConfig.cmake` 修正 `Iconv::Iconv` 检测，移除无效的 ALIAS
- 打包时校验 libcharset 未泄漏到安装目录

### 平台
- 新增 Linux arm64、Windows arm64 预编译包
- 修复 MSVC ARM64 上无条件包含 x86 专用 `immintrin.h` 导致的编译失败

## v4.0.0 (2026-10-15)

### 编译期接口
- 新增只读宏 `UNICONV_CXX_STANDARD` 和 `UNICONV_HAS_CHAR8_T`
- 公共头文件在低于 C++17 时直接报错
- 修正 include guard、重复包含及 `UNICONV_NO_THREAD_LOCAL` 默认值
- 增加 C++17/C++20、`char8_t` 开关和混合标准契约测试

### 破坏性变更
- 删除无前缀宏 `CPP_STANDARD` 和 `current_cpp_standard()`
- 删除包含 `UniConv.h` 时自动执行的 MSVC `execution_character_set` pragma
- 不再屏蔽 MSVC C4819，源文件字符集由构建目标显式配置
- 不提供代码页常量、字面量包装或隐式 `char8_t` 到 `char` 的转换宏

## v3.1.0 (2026-01-07)

### 代码清理
- 移除 deprecated API：`IConvResult`、`StringResultToIConvResult()`、`IConvResultToStringResult()`
- 移除 deprecated 方法：返回 `IConvResult` 的 `ConvertEncoding()` 重载
- 移除 `ConvertEncodingFastWithHint()`：自动估算已足够高效
- 清理未使用的 include (`<iostream>`、`<fstream>`) 和生产代码中的调试输出

### 迁移指南

| 旧 API | 新 API |
|---------|--------|
| `IConvResult` | `StringResult` (`CompactResult<std::string>`) |
| `ConvertEncoding()` 返回 IConvResult | `ConvertEncodingFast()` 返回 StringResult |
| `ConvertEncodingFastWithHint()` | `ConvertEncodingFast()` |

## v3.0.0 (2026-01)

### 性能优化
- **快速路径**：同编码直接返回、ASCII 零开销传递
- **SIMD 加速**：可选 simdutf 集成，UTF-8/16 转换 4~12.5x 加速
- **O(1) LRU**：双向链表 + 哈希表实现常数时间缓存
- **FNV-1a 哈希键**：减少缓存键内存分配
- **分层缓冲池**：32×4KB + 8×64KB + 2×1MB 三级缓冲区
- **无锁线程池**：自适应并行策略
- **智能估算**：编码感知扩展因子

### 新特性
- 批量并行转换 API：`ConvertEncodingBatchParallel()`
- 零拷贝转换：`ConvertEncodingZeroCopy()`
- 实例化转换器：`UniConvInstance` 类
- CPU 优化信息：`CpuOptimization::GetInfo()`

## v2.0 (2025-12)

- 实现无锁并发缓存（parallel-hashmap）
- 添加零拷贝 BufferLease 机制
- 实现并行批处理 API
- 添加 string_view 重载
- 性能提升：单次转换 1.77x，批处理 1.94x

## v1.0

- 初始版本
- 基础编码转换功能
- 线程安全支持
