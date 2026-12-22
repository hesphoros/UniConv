# 更新日志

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
