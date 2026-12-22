/*****************************************************************************
*  UniConv
*  Copyright (C) 2025 hesphoros <hesphoros@gmail.com>
*
*  This file is part of UniConv.
*
*  Permission is hereby granted, free of charge, to any person obtaining a 
*  copy of this software and associated documentation files (the "Software"), 
*  to deal in the Software without restriction, including without limitation 
*  the rights to use, copy, modify, merge, publish, distribute, sublicense, 
*  and/or sell copies of the Software, and to permit persons to whom the 
*  Software is furnished to do so, subject to the following conditions:
*
*  The above copyright notice and this permission notice shall be included 
*  in all copies or substantial portions of the Software.
*
*  @file     UniConv.h
*  @brief    UniConv A c++ library for variable encoding conversion
*  @details  Unicode conversion library
*
*  @author   hesphoros
*  @email    hesphoros@gmail.com
*  @version  4.0.1
*  @date     2026/10/15
*  @license  MIT License
*---------------------------------------------------------------------------*
*  Remark         : None
*---------------------------------------------------------------------------*
*  Change History :
*  <Date>     | <Version> | <Author>       | <Description>
*  2025/03/10 | 1.0.0.1   | hesphoros      | Create file
*****************************************************************************/

#ifndef UNICONV_UNICONV_H_INCLUDED
#define UNICONV_UNICONV_H_INCLUDED

// Public compile-time detection macros are owned by UniConv and are read-only.
#if defined(UNICONV_CXX_STANDARD)
#error "UNICONV_CXX_STANDARD is defined by <UniConv/UniConv.h> and must not be predefined"
#else
#if defined(_MSC_VER) && defined(_MSVC_LANG)
#define UNICONV_CXX_STANDARD _MSVC_LANG
#elif defined(__cplusplus)
#define UNICONV_CXX_STANDARD __cplusplus
#else
#define UNICONV_CXX_STANDARD 0L
#endif
#endif

#if UNICONV_CXX_STANDARD < 201703L
#error "UniConv requires C++17 or later"
#endif

#if defined(UNICONV_HAS_CHAR8_T)
#error "UNICONV_HAS_CHAR8_T is defined by <UniConv/UniConv.h> and must not be predefined"
#else
#if defined(__cpp_char8_t) && __cpp_char8_t >= 201811L
#define UNICONV_HAS_CHAR8_T 1
#else
#define UNICONV_HAS_CHAR8_T 0
#endif
#endif

// Internal compiler, toolchain, and platform facts. These are not public API.
#if defined(__clang__)
#define UNICONV_DETAIL_COMPILER_CLANG 1
#else
#define UNICONV_DETAIL_COMPILER_CLANG 0
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#define UNICONV_DETAIL_COMPILER_MSVC_CL 1
#else
#define UNICONV_DETAIL_COMPILER_MSVC_CL 0
#endif

#if defined(__clang__) && defined(_MSC_VER)
#define UNICONV_DETAIL_COMPILER_CLANG_CL 1
#else
#define UNICONV_DETAIL_COMPILER_CLANG_CL 0
#endif

#if defined(__GNUC__) && !defined(__clang__)
#define UNICONV_DETAIL_COMPILER_GCC 1
#else
#define UNICONV_DETAIL_COMPILER_GCC 0
#endif

#if defined(__MINGW32__) || defined(__MINGW64__)
#define UNICONV_DETAIL_TOOLCHAIN_MINGW 1
#else
#define UNICONV_DETAIL_TOOLCHAIN_MINGW 0
#endif

#if defined(_WIN32)
#define UNICONV_DETAIL_PLATFORM_WINDOWS 1
#else
#define UNICONV_DETAIL_PLATFORM_WINDOWS 0
#endif

#if defined(__linux__)
#define UNICONV_DETAIL_PLATFORM_LINUX 1
#else
#define UNICONV_DETAIL_PLATFORM_LINUX 0
#endif

#if defined(__APPLE__)
#define UNICONV_DETAIL_PLATFORM_APPLE 1
#else
#define UNICONV_DETAIL_PLATFORM_APPLE 0
#endif

// iconv header - provided by libiconv-native (FetchContent) or system iconv
#include <iconv.h>

#include <string>
#include <string_view>
#include <charconv>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <cwchar>
#include <clocale>
#include <sstream>
#include <utility>
#include <vector>
#include <list>
#include <cerrno>
#include <cstring>
#include <system_error>
#include <mutex>
#include <memory>
#include <algorithm>
#include <parallel_hashmap/phmap.h>
#include <functional>
#include <cstdlib>
#include <type_traits>
#include <array>
#include <atomic>
#include <future>
#include <thread>
#include <queue>
#include <condition_variable>
#include <chrono>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#include <windows.h>
#elif defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#include <langinfo.h>
#endif


#ifdef _WIN32
    #ifdef UNICONV_DLL
        #define UNICONV_EXPORT __declspec(dllexport)
    #elif defined(UNICONV_DLL_IMPORT)
        #define UNICONV_EXPORT __declspec(dllimport)
    #else
        #define UNICONV_EXPORT
    #endif
    // MSVC error C2492: thread_local variables cannot have DLL interface
    // Automatically enable UNICONV_NO_THREAD_LOCAL when building as DLL on Windows
    #if defined(UNICONV_DLL) || defined(UNICONV_DLL_IMPORT)
        #ifndef UNICONV_NO_THREAD_LOCAL
            #define UNICONV_NO_THREAD_LOCAL 1
        #endif
    #endif
#else
    #define UNICONV_EXPORT
#endif

#if !defined(UNICONV_NO_THREAD_LOCAL)
    #define UNICONV_NO_THREAD_LOCAL 0
#endif

#if defined(_DEBUG) || !defined(NDEBUG)   // Debug Mode
#define UNICONV_DEBUG_MODE 1
#else                                     // Release Mode
#define UNICONV_DEBUG_MODE 0
#endif

//----------------------------------------------------------------------------------------------------------------------
// === Compile-Time Optimizations and Branch Prediction ===
//----------------------------------------------------------------------------------------------------------------------

// Branch prediction hints for better performance
#if defined(__GNUC__) || defined(__clang__)
    #define UNICONV_LIKELY(x)    __builtin_expect(!!(x), 1)
    #define UNICONV_UNLIKELY(x)  __builtin_expect(!!(x), 0)
	// Function attributes for compiler optimization hints:
    #define UNICONV_PURE         __attribute__((pure))  					// No side effects except memory reads, result depends only on inputs.
    #define UNICONV_CONST        __attribute__((const)) 					// Stronger than pure: result depends only on arguments (no memory reads).
    #define UNICONV_NOINLINE     __attribute__((noinline)) 					// Prevent compiler from inlining this function.
    #define UNICONV_ALWAYS_INLINE __attribute__((always_inline)) inline  	// Force inlining (even with -O0).
    #define UNICONV_HOT          __attribute__((hot)) 						// Function is executed often, optimize aggressively.
    #define UNICONV_COLD         __attribute__((cold))						// Function is rarely executed, optimize for size.
    #define UNICONV_FLATTEN      __attribute__((flatten))					// Inline all calls inside, create a single flat function body.
	// Hint CPU to prefetch memory into cache before it's actually needed.
	// addr      : memory address to prefetch
	// rw        : 0 = read (default), 1 = write
	// locality  : temporal locality (0-3), higher means data will be reused soon
	//   0 = no temporal locality (one-time use, evict quickly)
	//   3 = high temporal locality (keep in cache)
	// Example: UNICONV_PREFETCH(ptr, 0, 3);
	#define UNICONV_PREFETCH(addr, rw, locality) __builtin_prefetch((addr), (rw), (locality))

#elif defined(_MSC_VER)
    #define UNICONV_LIKELY(x)    (x)
    #define UNICONV_UNLIKELY(x)  (x)
    #define UNICONV_PURE
    #define UNICONV_CONST
    #define UNICONV_NOINLINE     __declspec(noinline)
    #define UNICONV_ALWAYS_INLINE __forceinline
    #define UNICONV_HOT
    #define UNICONV_COLD
    #define UNICONV_FLATTEN
    #if defined(_M_X64) || defined(_M_IX86) || defined(_M_ARM64EC)
        #define UNICONV_PREFETCH(addr, rw, locality) _mm_prefetch((const char*)(addr), _MM_HINT_T0)
        // Include intrinsics for prefetch
        #include <immintrin.h>
    #elif defined(_M_ARM64) || defined(_M_ARM)
        #include <intrin.h>
        #define UNICONV_PREFETCH(addr, rw, locality) __prefetch((const void*)(addr))
    #else
        #define UNICONV_PREFETCH(addr, rw, locality) ((void)(addr))
    #endif
#else
    #define UNICONV_LIKELY(x)    (x)
    #define UNICONV_UNLIKELY(x)  (x)
    #define UNICONV_PURE
    #define UNICONV_CONST
    #define UNICONV_NOINLINE
    #define UNICONV_ALWAYS_INLINE inline
    #define UNICONV_HOT
    #define UNICONV_COLD
    #define UNICONV_FLATTEN
    #define UNICONV_PREFETCH(addr, rw, locality) ((void)0)
#endif

// Fast math optimizations (use with caution)
#if defined(__GNUC__) || defined(__clang__)
    #define UNICONV_FAST_MATH __attribute__((optimize("fast-math")))
#else
    #define UNICONV_FAST_MATH
#endif

// Template SFINAE helper for conditional compilation
#define UNICONV_TEMPLATE_ENABLE_IF template<bool Condition = true> \
    std::enable_if_t<Condition, void>

// Loop optimization hints
#if defined(__clang__)
    #define UNICONV_UNROLL_LOOP(n) _Pragma("clang loop unroll_count(" #n ")")
    #define UNICONV_VECTORIZE_LOOP _Pragma("clang loop vectorize(enable)")
#elif defined(__GNUC__)
    #define UNICONV_STRINGIFY(x) #x
    #define UNICONV_PRAGMA(x) _Pragma(UNICONV_STRINGIFY(x))
    #define UNICONV_UNROLL_LOOP(n) UNICONV_PRAGMA(GCC unroll n)
    #define UNICONV_VECTORIZE_LOOP UNICONV_PRAGMA(GCC ivdep)
#else
    #define UNICONV_UNROLL_LOOP(n)
    #define UNICONV_VECTORIZE_LOOP
#endif

// Cache-friendly alignment
#define UNICONV_CACHE_ALIGNED alignas(64)
#define UNICONV_PAGE_ALIGNED alignas(4096)

// Compile-time string hashing for fast encoding lookup
namespace detail {

	/**
	 * @brief FNV-1a hash function for compile-time string hashing.
	 * @details This function used FNV-1a algorithm to compute a hash value for a given string at compile time.
	 * *        If the compiler supports "consteval", this function will be evaluated at compile time.
	 * @param str The input string to hash. Don't need "\0" terminator.
	 * @param len The length of the input string.
	 * @return 32-bit hash value.
	 * @note
	 * * Initial FNV offset basis: 2166136261
	 * * FNV prime: 16777619
	 * * algorithm reference: https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
	 * @see operator""_hash
	 *
	 * @code
	 * constexpr uint32_t hash1 = detail::fnv1a_hash("hello", 5); // Compute hash at compile time
	 * constexpr uint32_t hash2 = detail::fnv1a_hash(runtime_str.c_str(), runtime_str.size()); // Compute hash at runtime
	 * @endcode
	 */
    constexpr uint32_t fnv1a_hash(const char* str, size_t len) noexcept {
        uint32_t hash = 2166136261u;  // FNV-1a offset basis
        for (size_t i = 0; i < len; ++i) {
            hash ^= static_cast<uint32_t>(str[i]);  // XOR each byte
            hash *= 16777619u;  // Multiply by FNV prime
        }
        return hash;
    }

    /**
     * @brief 64-bit FNV-1a hash for runtime string hashing
     * @param str The input string
     * @param len The length of the string
     * @return 64-bit hash value
     */
    inline uint64_t fnv1a_hash64(const char* str, size_t len) noexcept {
        uint64_t hash = 14695981039346656037ULL;  // FNV-1a 64-bit offset basis
        for (size_t i = 0; i < len; ++i) {
            hash ^= static_cast<uint64_t>(static_cast<unsigned char>(str[i]));
            hash *= 1099511628211ULL;  // FNV-1a 64-bit prime
        }
        return hash;
    }

    /**
     * @brief Compute combined hash key for encoding pair (from -> to)
     * @param fromcode Source encoding name
     * @param from_len Length of source encoding name
     * @param tocode Target encoding name  
     * @param to_len Length of target encoding name
     * @return Combined 64-bit hash (high 32 bits: from, low 32 bits: to)
     * 
     * This eliminates string concatenation overhead in cache key generation.
     * Time complexity: O(from_len + to_len) with no memory allocation.
     */
    inline uint64_t MakeEncodingPairKey(const char* fromcode, size_t from_len,
                                         const char* tocode, size_t to_len) noexcept {
        // Use 64-bit hash combining both encodings
        // Start with from encoding hash
        uint64_t hash = fnv1a_hash64(fromcode, from_len);
        // Add separator and continue hashing with to encoding
        hash ^= static_cast<uint64_t>('>');
        hash *= 1099511628211ULL;
        // Continue hashing with to encoding
        for (size_t i = 0; i < to_len; ++i) {
            hash ^= static_cast<uint64_t>(static_cast<unsigned char>(tocode[i]));
            hash *= 1099511628211ULL;
        }
        return hash;
    }
	/**
     * @brief User-defined literal operator for computing FNV-1a hash values.
     *
     * Allows string literals to be converted into compile-time constant hash values
     * using the `_hash` suffix.
     *
     * @param str Pointer to the string literal data.
     * @param len Length of the string literal (excluding the null terminator).
     * @return A 32-bit unsigned integer representing the FNV-1a hash.
     *
     * @note
     * - Only works with string literals (evaluated at compile time).
     * - Useful in `switch` statements or constant expressions for mapping strings to IDs.
     *
     * @see fnv1a_hash
     *
     * @code
     * using namespace detail;
     *
     * Compile-time string hashing
     * constexpr uint32_t id = "hello"_hash;
     *
     *  Example: string-based switch using hashed cases
     * switch (command_id) {
     *     case "login"_hash:
     *         handle login
     *         break;
     *     case "logout"_hash:
     *         handle logout
     *         break;
     * }
     * @endcode
     */
    constexpr uint32_t operator""_hash(const char* str, size_t len) noexcept {
        return fnv1a_hash(str, len);
    }
}

//----------------------------------------------------------------------------------------------------------------------
// === High-Performance Error Handling System ===
//----------------------------------------------------------------------------------------------------------------------

// Lightweight error code enumeration, only 1 byte
enum class ErrorCode : uint8_t {
    Success                     = 0,  /*!< Success */
    InvalidParameter            = 1,  /*!< Invalid parameter */
    InvalidSourceEncoding       = 2,  /*!< Invalid source encoding */
    InvalidTargetEncoding       = 3,  /*!< Invalid target encoding */
    ConversionFailed            = 4,  /*!< Conversion failed */
    IncompleteSequence          = 5,  /*!< Incomplete multibyte sequence */
    InvalidSequence             = 6,  /*!< Invalid multibyte sequence */
    OutOfMemory                 = 7,  /*!< Out of memory */
    BufferTooSmall              = 8,  /*!< Buffer too small */
    FileNotFound                = 9,  /*!< File not found */
    FileReadError               = 10, /*!< File read error */
    FileWriteError              = 11, /*!< File write error */
    InternalError               = 12, /*!< Internal error */
    EncodingNotFound            = 13, /*!< Encoding not found */
    SystemError                 = 14, /*!< System error */
    InvalidNumber               = 15, /*!< Numeric syntax error */
    NumericOverflow             = 16, /*!< Numeric value is outside the target range */
    UnsupportedNumericBase      = 17  /*!< Integer base is not supported */
};

// Compile-time error message mapping, zero runtime overhead
namespace detail {
    constexpr const char* GetErrorMessage(ErrorCode code) noexcept {
        switch (code) {
            case ErrorCode::Success:                    return "Success";
            case ErrorCode::InvalidParameter:           return "Invalid parameter";
            case ErrorCode::InvalidSourceEncoding:      return "Invalid source encoding";
            case ErrorCode::InvalidTargetEncoding:      return "Invalid target encoding";
            case ErrorCode::ConversionFailed:           return "Conversion failed";
            case ErrorCode::IncompleteSequence:         return "Incomplete multibyte sequence";
            case ErrorCode::InvalidSequence:            return "Invalid multibyte sequence";
            case ErrorCode::OutOfMemory:                return "Out of memory";
            case ErrorCode::BufferTooSmall:             return "Buffer too small";
            case ErrorCode::FileNotFound:               return "File not found";
            case ErrorCode::FileReadError:              return "File read error";
            case ErrorCode::FileWriteError:             return "File write error";
            case ErrorCode::InternalError:              return "Internal error";
            case ErrorCode::EncodingNotFound:           return "Encoding not found";
            case ErrorCode::SystemError:                return "System error";
            case ErrorCode::InvalidNumber:              return "Invalid number";
            case ErrorCode::NumericOverflow:            return "Numeric overflow";
            case ErrorCode::UnsupportedNumericBase:     return "Unsupported numeric base";
            default:                                    return "Unknown error";
        }
    }
}

// 高性能CompactResult模板类
template<typename T>
class [[nodiscard]] CompactResult {
private:
    union {
        T                value_;
        ErrorCode   error_code_;
    };
    bool has_value_;  // 状态标志

public:
    // 成功构造 - 零开销
    explicit CompactResult(T&& value) noexcept(std::is_nothrow_move_constructible_v<T>)
        : value_(std::move(value)), has_value_(true) {}

    // 从const引用构造
    explicit CompactResult(const T& value) noexcept(std::is_nothrow_copy_constructible_v<T>)
        : value_(value), has_value_(true) {}

    // 错误构造 - 极小开销
    explicit CompactResult(ErrorCode error) noexcept
        : error_code_(error), has_value_(false) {}

    // 移动构造
    CompactResult(CompactResult&& other) noexcept
        : has_value_(other.has_value_) {
        if (has_value_) {
            new(&value_) T(std::move(other.value_));
        } else {
            error_code_ = other.error_code_;
        }
    }
    
    // 移动赋值
    CompactResult& operator=(CompactResult&& other) noexcept {
        if (this != &other) {
            if (has_value_) {
                value_.~T();
                has_value_ = false;  // 先清除标志确保状态一致
            }
            if (other.has_value_) {
                new(&value_) T(std::move(other.value_));
                has_value_ = true;  // 成功后才设置标志
            } else {
                error_code_ = other.error_code_;
            }
        }
        return *this;
    }
    
    // 拷贝构造
    CompactResult(const CompactResult& other) noexcept(std::is_nothrow_copy_constructible_v<T>)
        : has_value_(false) {  // 初始化为失败状态确保异常安全
        if (other.has_value_) {
            new(&value_) T(other.value_);  // 若抛异常，has_value_ 仍为 false，析构安全
            has_value_ = true;  // 成功后才设置标志
        } else {
            error_code_ = other.error_code_;
        }
    }
    
    // 拷贝赋值
    CompactResult& operator=(const CompactResult& other) noexcept(std::is_nothrow_copy_constructible_v<T>) {
        if (this != &other) {
            if (has_value_) {
                value_.~T();
                has_value_ = false;  // 先清除标志确保状态一致
            }
            if (other.has_value_) {
                new(&value_) T(other.value_);  // 若抛异常，对象处于清理后的有效状态
                has_value_ = true;  // 成功后才设置标志
            } else {
                error_code_ = other.error_code_;
            }
        }
        return *this;
    }
    
    ~CompactResult() {
        if (has_value_) {
            value_.~T();
        }
    }
    

    [[nodiscard]] UNICONV_ALWAYS_INLINE UNICONV_HOT
    bool IsSuccess() const noexcept {
        return UNICONV_LIKELY(has_value_);
    }
    
    
    UNICONV_ALWAYS_INLINE UNICONV_HOT
    explicit operator bool() const noexcept {
        return IsSuccess();
    }

    UNICONV_ALWAYS_INLINE UNICONV_HOT
    T&& GetValue() && noexcept {
        return std::move(value_);
    }

    UNICONV_ALWAYS_INLINE UNICONV_HOT
    const T& GetValue() const& noexcept {
        return value_; 
    }

    UNICONV_ALWAYS_INLINE UNICONV_HOT
    T& GetValue() & noexcept {
        return value_;
    }

    // 错误信息获取（编译时字符串，零分配）- 冷路径
    UNICONV_COLD constexpr const char* GetErrorMessage() const noexcept {
        return UNICONV_LIKELY(has_value_) ? "Success" : detail::GetErrorMessage(error_code_);
    }
    
    UNICONV_ALWAYS_INLINE ErrorCode GetErrorCode() const noexcept {
        return UNICONV_LIKELY(has_value_) ? ErrorCode::Success : error_code_;
    }
    
    // 提供默认值的安全访问 - 成功路径优化
    template<typename U>
    UNICONV_ALWAYS_INLINE T ValueOr(U&& default_value) const& {
        return UNICONV_LIKELY(has_value_) ? value_ : static_cast<T>(std::forward<U>(default_value));
    }
    
    template<typename U>
    UNICONV_ALWAYS_INLINE T ValueOr(U&& default_value) && {
        return UNICONV_LIKELY(has_value_) ? std::move(value_) : static_cast<T>(std::forward<U>(default_value));
    }
    
    // 静态工厂方法
    static CompactResult Success(T&& value) {
        return CompactResult(std::move(value));
    }
    
    static CompactResult Success(const T& value) {
        return CompactResult(value);
    }
    
    static CompactResult Failure(ErrorCode error) {
        return CompactResult(error);
    }
};

//----------------------------------------------------------------------------------------------------------------------
// Thread Pool ===
//----------------------------------------------------------------------------------------------------------------------

/**
 * @brief Thread pool for parallel batch processing
 * @details Provides efficient task scheduling with:
 *          - Pre-created worker threads (no creation overhead per batch)
 *          - Mutex + condition_variable task queue
 *          - Automatic thread count based on hardware
 *          - Support for waiting on specific task batches
 */
class ThreadPool {
public:
    /**
     * @brief Construct thread pool with specified number of workers
     * @param num_threads Number of worker threads (0 = hardware_concurrency)
     */
    explicit ThreadPool(size_t num_threads = 0) : stop_(false) {
        if (num_threads == 0) {
            num_threads = std::thread::hardware_concurrency();
            if (num_threads == 0) num_threads = 4;  // Fallback
        }
        
        workers_.reserve(num_threads);
        for (size_t i = 0; i < num_threads; ++i) {
            workers_.emplace_back([this] { WorkerLoop(); });
        }
    }
    
    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            stop_ = true;
        }
        condition_.notify_all();
        for (auto& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
    
    // Non-copyable, non-movable
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;
    
    /**
     * @brief Submit a task to the thread pool
     * @tparam F Callable type
     * @param task Task to execute
     * @return std::future for the task result
     */
    template<typename F>
    auto Submit(F&& task) -> std::future<decltype(task())> {
        using ReturnType = decltype(task());
        
        auto packaged_task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::forward<F>(task));
        
        std::future<ReturnType> future = packaged_task->get_future();
        
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            if (stop_) {
                throw std::runtime_error("ThreadPool is stopped");
            }
            tasks_.emplace([packaged_task]() { (*packaged_task)(); });
        }
        condition_.notify_one();
        
        return future;
    }
    
    /**
     * @brief Execute tasks in parallel and wait for completion
     * @tparam F Callable type (void(size_t start, size_t end))
     * @param total_items Total number of items to process
     * @param task_func Function to call with (start_idx, end_idx) range
     * @param min_chunk_size Minimum items per chunk (default: 1)
     */
    template<typename F>
    void ParallelFor(size_t total_items, F&& task_func, size_t min_chunk_size = 1) {
        if (total_items == 0) return;
        
        size_t num_threads = workers_.size();
        size_t chunk_size = (std::max)(min_chunk_size, (total_items + num_threads - 1) / num_threads);
        
        std::vector<std::future<void>> futures;
        futures.reserve((total_items + chunk_size - 1) / chunk_size);
        
        for (size_t start = 0; start < total_items; start += chunk_size) {
            size_t end = (std::min)(start + chunk_size, total_items);
            futures.emplace_back(Submit([&task_func, start, end]() {
                task_func(start, end);
            }));
        }
        
        // Wait for all tasks to complete
        for (auto& future : futures) {
            future.wait();
        }
    }
    
    /**
     * @brief Get number of worker threads
     */
    [[nodiscard]] size_t GetThreadCount() const noexcept {
        return workers_.size();
    }
    
    /**
     * @brief Get number of pending tasks
     */
    [[nodiscard]] size_t GetPendingTaskCount() const noexcept {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        return tasks_.size();
    }

private:
    void WorkerLoop() {
        while (true) {
            std::function<void()> task;
            
            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                condition_.wait(lock, [this] { return stop_ || !tasks_.empty(); });
                
                if (stop_ && tasks_.empty()) {
                    return;
                }
                
                task = std::move(tasks_.front());
                tasks_.pop();
            }
            
            task();
        }
    }
    
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    mutable std::mutex queue_mutex_;
    std::condition_variable condition_;
    bool stop_;
};

/**
 * @brief Singleton thread pool for UniConv parallel operations
 * @details Provides a shared thread pool instance for all UniConv parallel batch operations.
 *          Uses lazy initialization to avoid overhead if parallel operations are never used.
 */
class UniConvThreadPool {
public:
    /**
     * @brief Get singleton thread pool instance
     */
    static ThreadPool& GetInstance() {
        static ThreadPool instance;
        return instance;
    }
    
    /**
     * @brief Get singleton with specific thread count (first call only)
     * @param num_threads Desired thread count
     * @note Thread count is only applied on first call; subsequent calls return existing pool
     */
    static ThreadPool& GetInstance(size_t num_threads) {
        static ThreadPool instance(num_threads);
        return instance;
    }
    
    // Prevent instantiation
    UniConvThreadPool() = delete;
};

/**
 * @brief Adaptive parallel execution policy
 * @details Determines optimal parallelization strategy based on workload characteristics
 */
struct AdaptiveParallelPolicy {
    static constexpr size_t SERIAL_THRESHOLD_ITEMS = 10;        // Items below this: always serial
    static constexpr size_t SERIAL_THRESHOLD_BYTES = 10 * 1024; // Bytes below this: always serial
    static constexpr size_t LIGHT_PARALLEL_BYTES = 100 * 1024;  // Bytes below this: use 2 threads
    
    /**
     * @brief Determine recommended thread count based on workload
     * @param num_items Number of items to process
     * @param total_bytes Total bytes to process
     * @param max_threads Maximum available threads
     * @return Recommended thread count (0 = use serial processing)
     */
    static size_t GetRecommendedThreads(size_t num_items, size_t total_bytes, size_t max_threads) noexcept {
        // Too few items: serial
        if (num_items < SERIAL_THRESHOLD_ITEMS) {
            return 0;
        }
        
        // Small data: serial
        if (total_bytes < SERIAL_THRESHOLD_BYTES) {
            return 0;
        }
        
        // Medium data: light parallel
        if (total_bytes < LIGHT_PARALLEL_BYTES) {
            return (std::min)(size_t(2), max_threads);
        }
        
        // Large data: full parallel, but don't over-subscribe
        return (std::min)(max_threads, num_items);
    }
    
    /**
     * @brief Check if workload should use serial processing
     */
    static bool ShouldUseSerial(size_t num_items, size_t total_bytes) noexcept {
        return num_items < SERIAL_THRESHOLD_ITEMS || total_bytes < SERIAL_THRESHOLD_BYTES;
    }
};

//----------------------------------------------------------------------------------------------------------------------
// === CPU Optimization Detection  ===
//----------------------------------------------------------------------------------------------------------------------

/**
 * @brief Runtime CPU feature and optimization detection
 * @details Detects available SIMD instructions and system characteristics
 *          for optimal algorithm selection at runtime.
 */
struct CpuOptimizationInfo {
    // SIMD capabilities
    bool has_sse2 = false;       ///< SSE2 support (x86/x64 baseline)
    bool has_sse4_1 = false;     ///< SSE4.1 support
    bool has_sse4_2 = false;     ///< SSE4.2 support
    bool has_avx = false;        ///< AVX support
    bool has_avx2 = false;       ///< AVX2 support (256-bit SIMD)
    bool has_avx512f = false;    ///< AVX-512 Foundation support
    bool has_neon = false;       ///< ARM NEON support
    
    // System characteristics
    size_t cache_line_size = 64; ///< L1 cache line size (bytes)
    size_t l1_cache_size = 0;    ///< L1 data cache size (bytes, 0 if unknown)
    size_t l2_cache_size = 0;    ///< L2 cache size (bytes, 0 if unknown)
    size_t page_size = 4096;     ///< Memory page size (bytes)
    size_t hardware_threads = 0; ///< Number of hardware threads
    
    // Feature summary
    bool has_simd() const noexcept { return has_sse2 || has_neon; }
    bool has_fast_simd() const noexcept { return has_avx2 || has_neon; }
    
    /**
     * @brief Get recommended SIMD width in bytes
     */
    size_t GetSimdWidth() const noexcept {
        if (has_avx512f) return 64;
        if (has_avx2 || has_avx) return 32;
        if (has_sse2 || has_neon) return 16;
        return 8;  // Scalar fallback
    }
};

/**
 * @brief Singleton accessor for CPU optimization info
 * @details Detects CPU features once at first call and caches the result.
 */
class CpuOptimization {
public:
    /**
     * @brief Get cached CPU optimization info
     * @return Reference to CpuOptimizationInfo structure
     */
    static const CpuOptimizationInfo& GetInfo() noexcept {
        static CpuOptimizationInfo info = Detect();
        return info;
    }
    
    /**
     * @brief Check if simdutf acceleration is available
     */
    static bool HasSimdUtf() noexcept {
#ifdef UNICONV_HAS_SIMDUTF
        return true;
#else
        return false;
#endif
    }
    
    /**
     * @brief Get a human-readable summary of available optimizations
     */
    static std::string GetOptimizationSummary() {
        const auto& info = GetInfo();
        std::ostringstream oss;
        oss << "UniConv Optimization Info:\n";
        oss << "  Hardware threads: " << info.hardware_threads << "\n";
        oss << "  SIMD width: " << info.GetSimdWidth() << " bytes\n";
        oss << "  SSE2: " << (info.has_sse2 ? "Yes" : "No") << "\n";
        oss << "  SSE4.2: " << (info.has_sse4_2 ? "Yes" : "No") << "\n";
        oss << "  AVX2: " << (info.has_avx2 ? "Yes" : "No") << "\n";
        oss << "  AVX-512: " << (info.has_avx512f ? "Yes" : "No") << "\n";
        oss << "  NEON: " << (info.has_neon ? "Yes" : "No") << "\n";
        oss << "  simdutf: " << (HasSimdUtf() ? "Enabled" : "Disabled") << "\n";
        oss << "  Cache line: " << info.cache_line_size << " bytes\n";
        oss << "  Page size: " << info.page_size << " bytes\n";
        return oss.str();
    }

private:
    static CpuOptimizationInfo Detect() noexcept {
        CpuOptimizationInfo info;
        
        // Hardware threads
        info.hardware_threads = std::thread::hardware_concurrency();
        if (info.hardware_threads == 0) info.hardware_threads = 4;
        
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
        // Windows x86/x64: use __cpuid
        int cpu_info[4] = {0};
        __cpuid(cpu_info, 0);
        int max_id = cpu_info[0];
        
        if (max_id >= 1) {
            __cpuid(cpu_info, 1);
            info.has_sse2 = (cpu_info[3] & (1 << 26)) != 0;
            info.has_sse4_1 = (cpu_info[2] & (1 << 19)) != 0;
            info.has_sse4_2 = (cpu_info[2] & (1 << 20)) != 0;
            info.has_avx = (cpu_info[2] & (1 << 28)) != 0;
        }
        
        if (max_id >= 7) {
            __cpuidex(cpu_info, 7, 0);
            info.has_avx2 = (cpu_info[1] & (1 << 5)) != 0;
            info.has_avx512f = (cpu_info[1] & (1 << 16)) != 0;
        }
        
        // Get cache line size
        __cpuid(cpu_info, 0x80000006);
        info.cache_line_size = cpu_info[2] & 0xFF;
        if (info.cache_line_size == 0) info.cache_line_size = 64;
        
        // Windows page size
        SYSTEM_INFO sys_info;
        GetSystemInfo(&sys_info);
        info.page_size = sys_info.dwPageSize;
        
#elif defined(__GNUC__) && (defined(__x86_64__) || defined(__i386__))
        // GCC/Clang x86/x64: use __builtin_cpu_supports
        info.has_sse2 = __builtin_cpu_supports("sse2");
        info.has_sse4_1 = __builtin_cpu_supports("sse4.1");
        info.has_sse4_2 = __builtin_cpu_supports("sse4.2");
        info.has_avx = __builtin_cpu_supports("avx");
        info.has_avx2 = __builtin_cpu_supports("avx2");
        info.has_avx512f = __builtin_cpu_supports("avx512f");
        
        // Linux page size
        #ifdef __linux__
        info.page_size = sysconf(_SC_PAGESIZE);
        #endif
        
#elif defined(__ARM_NEON) || defined(__aarch64__)
        // ARM: NEON is baseline for AArch64
        info.has_neon = true;
        
        #ifdef __linux__
        info.page_size = sysconf(_SC_PAGESIZE);
        #endif
#endif
        
        return info;
    }
    
    CpuOptimization() = delete;
};

/**
 * @brief High-performance tiered string buffer pool
 * @details Provides three tiers of buffer sizes optimized for different use cases:
 *          - Small (4KB): High-frequency small string conversions
 *          - Medium (64KB): Typical file and document processing
 *          - Large (1MB): Large file and batch processing
 * 
 * Lock-free design using atomic compare-exchange for buffer acquisition.
 */
class StringBufferPool {
private:
    // Buffer tier constants
    static constexpr size_t SMALL_BUFFER_SIZE   = 4096;       // 4KB
    static constexpr size_t MEDIUM_BUFFER_SIZE  = 65536;      // 64KB
    static constexpr size_t LARGE_BUFFER_SIZE   = 1048576;    // 1MB
    
    // Pool sizes per tier (balanced for memory vs concurrency)
    static constexpr size_t SMALL_POOL_SIZE  = 32;  // High frequency, more buffers
    static constexpr size_t MEDIUM_POOL_SIZE = 8;   // Medium frequency
    static constexpr size_t LARGE_POOL_SIZE  = 2;   // Low frequency, large memory footprint
    
    // Legacy constant for compatibility
    static constexpr size_t POOL_SIZE = SMALL_POOL_SIZE;
    
    struct Buffer {
        std::string        data;
        std::atomic<bool>  in_use{false};
        size_t             tier_size;  // Pre-allocated tier size

        explicit Buffer(size_t reserve_size = SMALL_BUFFER_SIZE) : tier_size(reserve_size) {
            data.reserve(reserve_size);
        }
    };
    
    // Tiered buffer arrays
    std::array<Buffer, SMALL_POOL_SIZE>  small_buffers_;
    std::array<Buffer, MEDIUM_POOL_SIZE> medium_buffers_;
    std::array<Buffer, LARGE_POOL_SIZE>  large_buffers_;
    
    // Per-tier round-robin indices
    std::atomic<size_t> small_next_index_{0};
    std::atomic<size_t> medium_next_index_{0};
    std::atomic<size_t> large_next_index_{0};
    
    // Legacy member for compatibility
    std::array<Buffer, SMALL_POOL_SIZE>& buffers_ = small_buffers_;
    std::atomic<size_t>& next_index_ = small_next_index_;

public:
    /**
     * @brief Buffer tier enumeration
     */
    enum class Tier { Small, Medium, Large };
    
    /**
     * @brief Initialize tiered buffer pool with pre-allocated buffers
     */
    StringBufferPool() {
        // Initialize medium and large buffers with appropriate sizes
        for (auto& buf : medium_buffers_) {
            buf.tier_size = MEDIUM_BUFFER_SIZE;
            buf.data.reserve(MEDIUM_BUFFER_SIZE);
        }
        for (auto& buf : large_buffers_) {
            buf.tier_size = LARGE_BUFFER_SIZE;
            buf.data.reserve(LARGE_BUFFER_SIZE);
        }
        // Small buffers are initialized with default constructor (4KB)
        for (auto& buf : small_buffers_) {
            buf.tier_size = SMALL_BUFFER_SIZE;
        }
    }
    
    // RAII缓冲区lease类
    class BufferLease {
        Buffer*           buffer_;
        StringBufferPool* pool_;
        bool              is_from_pool_;   // 标记是否来自池（用于统计）
        bool              is_emergency_;   // 标记是否是 emergency_buffer（不能 delete）

    public:
        BufferLease(Buffer* buf, StringBufferPool* pool, bool from_pool = true, bool is_emergency = false) noexcept
            : buffer_(buf), pool_(pool), is_from_pool_(from_pool), is_emergency_(is_emergency) {}

        ~BufferLease() noexcept {
            if (buffer_) {
                if (is_from_pool_) {
                    // 从池中获取的缓冲区，清理并标记为可用
                    buffer_->data.clear();
                    buffer_->in_use.store(false, std::memory_order_release);
                } else if (is_emergency_) {
                    // emergency_buffer 是 static thread_local，只清理不 delete
                    buffer_->data.clear();
                    buffer_->in_use.store(false, std::memory_order_release);
                } else {
                    // 临时分配的缓冲区，必须释放内存
                    delete buffer_;
                }
            }
        }

        // 移动构造和赋值
        BufferLease(BufferLease&& other) noexcept
            : buffer_(other.buffer_), pool_(other.pool_), is_from_pool_(other.is_from_pool_), is_emergency_(other.is_emergency_) {
            other.buffer_ = nullptr;
        }

        BufferLease& operator=(BufferLease&& other) noexcept {
            if (this != &other) {
                if (buffer_) {
                    if (is_from_pool_) {
                        buffer_->data.clear();
                        buffer_->in_use.store(false, std::memory_order_release);
                    } else if (is_emergency_) {
                        buffer_->data.clear();
                        buffer_->in_use.store(false, std::memory_order_release);
                    } else {
                        delete buffer_;  // 释放临时分配的内存
                    }
                }
                buffer_ = other.buffer_;
                pool_ = other.pool_;
                is_from_pool_ = other.is_from_pool_;
                is_emergency_ = other.is_emergency_;
                other.buffer_ = nullptr;
            }
            return *this;
        }

        // 禁用拷贝
        BufferLease(const BufferLease&) = delete;
        BufferLease& operator=(const BufferLease&) = delete;

        // 获取缓冲区引用
        [[nodiscard]] std::string& get() noexcept {
            return buffer_->data;
        }

        [[nodiscard]] const std::string& get() const noexcept {
            return buffer_->data;
        }

        // 检查是否有效
        [[nodiscard]] bool valid() const noexcept {
            return buffer_ != nullptr;
        }
        
        // 检查是否来自池（用于统计）
        [[nodiscard]] bool is_from_pool() const noexcept {
            return is_from_pool_;
        }
        
        /**
         * @brief Move buffer content to output parameter (zero-copy)
         * @param output Output string to receive the buffer content
         */
        void move_to(std::string& output) noexcept {
            if (buffer_) {
                output = std::move(buffer_->data);
                buffer_->data.clear();  // Clear for next use
            }
        }
        
        /**
         * @brief Swap buffer content with output parameter (zero-copy)
         * @param output Output string to swap with buffer content
         */
        void swap_to(std::string& output) noexcept {
            if (buffer_) {
                output.swap(buffer_->data);
                buffer_->data.clear();  // Clear for next use
            }
        }
    };

private:
    /**
     * @brief Try to acquire a buffer from a specific tier
     * @tparam N Pool size
     * @param buffers Buffer array
     * @param next_index Atomic index counter
     * @return BufferLease if successful, nullptr otherwise
     */
    template<size_t N>
    [[nodiscard]] Buffer* TryAcquireFromTier(
        std::array<Buffer, N>& buffers,
        std::atomic<size_t>& next_index) noexcept 
    {
        constexpr int max_attempts = static_cast<int>(N * 2);
        
        for (int attempt = 0; attempt < max_attempts; ++attempt) {
            size_t index = next_index.fetch_add(1, std::memory_order_relaxed) % N;
            
            bool expected = false;
            if (buffers[index].in_use.compare_exchange_weak(
                    expected, true, std::memory_order_acquire)) {
                buffers[index].data.clear();
                return &buffers[index];
            }
        }
        return nullptr;
    }

public:
    /**
     * @brief Acquire buffer with size hint - chooses appropriate tier
     * @param hint_size Expected buffer size needed
     * @return BufferLease for the acquired buffer
     * 
     * Tier selection:
     * - hint_size <= 4KB  → Small tier (32 buffers)
     * - hint_size <= 64KB → Medium tier (8 buffers)
     * - hint_size > 64KB  → Large tier (2 buffers)
     */
    [[nodiscard]] UNICONV_HOT BufferLease acquire(size_t hint_size) noexcept {
        Buffer* buf = nullptr;
        
        // Select tier based on size hint
        if (hint_size <= SMALL_BUFFER_SIZE) {
            buf = TryAcquireFromTier(small_buffers_, small_next_index_);
            // Fallback to medium if small is exhausted
            if (!buf) buf = TryAcquireFromTier(medium_buffers_, medium_next_index_);
        } 
        else if (hint_size <= MEDIUM_BUFFER_SIZE) {
            buf = TryAcquireFromTier(medium_buffers_, medium_next_index_);
            // Fallback to large if medium is exhausted
            if (!buf) buf = TryAcquireFromTier(large_buffers_, large_next_index_);
        } 
        else {
            buf = TryAcquireFromTier(large_buffers_, large_next_index_);
        }
        
        if (buf) {
            // Ensure buffer has adequate capacity
            if (buf->data.capacity() < hint_size) {
                try {
                    buf->data.reserve(hint_size);
                } catch (...) {
                    // Release buffer and fall through to temp allocation
                    buf->in_use.store(false, std::memory_order_release);
                    buf = nullptr;
                }
            }
            if (buf) return BufferLease(buf, this, true);
        }
        
        // Fallback: allocate temporary buffer (rare case)
        Buffer* temp = new (std::nothrow) Buffer(hint_size);
        if (temp) {
            temp->in_use.store(true);
            return BufferLease(temp, nullptr, false, false);
        }
        
        // Last resort: thread-local static buffer (cannot be deleted!)
        static thread_local Buffer emergency_buffer(SMALL_BUFFER_SIZE);
        emergency_buffer.data.clear();
        if (hint_size > emergency_buffer.data.capacity()) {
            try { emergency_buffer.data.reserve(hint_size); } catch (...) {}
        }
        emergency_buffer.in_use.store(true);
        return BufferLease(&emergency_buffer, nullptr, false, true);  // is_emergency = true
    }

    /**
     * @brief Acquire buffer without size hint (defaults to small tier)
     * @return BufferLease for the acquired buffer
     * 
     * For backward compatibility with existing code.
     */
    [[nodiscard]] UNICONV_HOT UNICONV_FLATTEN BufferLease acquire() noexcept {
        return acquire(SMALL_BUFFER_SIZE);
    }

    /**
     * @brief Get number of active buffers across all tiers
     */
    [[nodiscard]] size_t GetActiveBuffers() const noexcept {
        size_t count = 0;
        for (const auto& buffer : small_buffers_) {
            if (buffer.in_use.load(std::memory_order_relaxed)) ++count;
        }
        for (const auto& buffer : medium_buffers_) {
            if (buffer.in_use.load(std::memory_order_relaxed)) ++count;
        }
        for (const auto& buffer : large_buffers_) {
            if (buffer.in_use.load(std::memory_order_relaxed)) ++count;
        }
        return count;
    }
    
    /**
     * @brief Get tier-specific statistics
     */
    struct TierStats {
        size_t small_active;
        size_t medium_active;
        size_t large_active;
        size_t total_capacity;  // Total pre-allocated memory
    };
    
    [[nodiscard]] TierStats GetTierStatistics() const noexcept {
        TierStats stats{};
        for (const auto& buf : small_buffers_) {
            if (buf.in_use.load(std::memory_order_relaxed)) ++stats.small_active;
        }
        for (const auto& buf : medium_buffers_) {
            if (buf.in_use.load(std::memory_order_relaxed)) ++stats.medium_active;
        }
        for (const auto& buf : large_buffers_) {
            if (buf.in_use.load(std::memory_order_relaxed)) ++stats.large_active;
        }
        stats.total_capacity = SMALL_POOL_SIZE * SMALL_BUFFER_SIZE 
                             + MEDIUM_POOL_SIZE * MEDIUM_BUFFER_SIZE 
                             + LARGE_POOL_SIZE * LARGE_BUFFER_SIZE;
        return stats;
    }
};

// std::string特化版本，进一步优化内存使用和性能
template<>
class [[nodiscard]] CompactResult<std::string> {
private:
    std::string                        value_;
    ErrorCode                     error_code_;

    // SSO优化：利用标准库的小字符串优化
    static constexpr size_t SSO_THRESHOLD = 23;  // 大多数标准库的SSO阈值

public:
    // 基础构造函数
    explicit CompactResult(std::string&& value) noexcept
        : value_(std::move(value)), error_code_(ErrorCode::Success) {}

    explicit CompactResult(const std::string& value) 
        : value_(value), error_code_(ErrorCode::Success) {}

    explicit CompactResult(ErrorCode error) noexcept 
        : error_code_(error) {}

    // 预留容量构造（避免后续扩容）
    static CompactResult WithReservedCapacity(size_t capacity) noexcept {
        CompactResult result(ErrorCode::Success);
        try {
            result.value_.reserve(capacity);
        } catch (...) {
            return CompactResult(ErrorCode::OutOfMemory);
        }
        return result;
    }

    // 就地构造，避免临时对象
    template<typename... Args>
    static CompactResult EmplaceSuccess(Args&&... args) noexcept {
        try {
            CompactResult result(ErrorCode::Success);
            // Construct string by concatenating all arguments
            std::ostringstream oss;
            (oss << ... << args);
            result.value_ = oss.str();
            return result;
        } catch (...) {
            return CompactResult(ErrorCode::OutOfMemory);
        }
    }


    static CompactResult FromCString(const char* str, size_t len) noexcept {
        if (!str) {
            return CompactResult(ErrorCode::InvalidParameter);
        }
        try {
            return CompactResult(std::string(str, len));
        } catch (...) {
            return CompactResult(ErrorCode::OutOfMemory);
        }
    }

    // 默认移动和拷贝（编译器优化友好）
    CompactResult(CompactResult&&) noexcept = default;
    CompactResult& operator=(CompactResult&&) noexcept = default;
    CompactResult(const CompactResult&) = default;
    CompactResult& operator=(const CompactResult&) = default;

    // 超快速成功检查 - 热路径优化，预测成功情况更常见
    [[nodiscard]] UNICONV_ALWAYS_INLINE UNICONV_HOT
    bool IsSuccess() const noexcept {
        return UNICONV_LIKELY(error_code_ == ErrorCode::Success);
    }

    UNICONV_ALWAYS_INLINE UNICONV_HOT
    explicit operator bool() const noexcept {
        return IsSuccess();
    }

    [[nodiscard]] UNICONV_ALWAYS_INLINE UNICONV_HOT
    std::string&& GetValue() && noexcept {
        return std::move(value_);
    }

    [[nodiscard]] UNICONV_ALWAYS_INLINE UNICONV_HOT
    const std::string& GetValue() const& noexcept {
        return value_;
    }

    [[nodiscard]] UNICONV_ALWAYS_INLINE UNICONV_HOT
    std::string& GetValue() & noexcept {
        return value_;
    }
    
    // 高性能追加操作（避免多次分配）- 热路径优化
    UNICONV_ALWAYS_INLINE UNICONV_HOT
    void AppendUnsafe(const char* data, size_t len) noexcept {
        // 注意：调用者必须确保对象处于成功状态
        // 预取数据以提升缓存性能
        UNICONV_PREFETCH(data, 0, 1);
        value_.append(data, len);
    }
    
    UNICONV_ALWAYS_INLINE UNICONV_HOT
    void AppendUnsafe(std::string_view sv) noexcept {
        UNICONV_PREFETCH(sv.data(), 0, 1);
        value_.append(sv);
    }
    
    // 获取可写缓冲区（高级用法）- 预测成功路径
    UNICONV_HOT char* GetWritableBuffer(size_t size) {
        if (UNICONV_UNLIKELY(error_code_ != ErrorCode::Success)) {
            return nullptr;
        }
        try {
            value_.resize(size);
            return value_.data();
        } catch (...) {
            error_code_ = ErrorCode::OutOfMemory;
            return nullptr;
        }
    }
    
    // 预留更多容量 - 预测成功情况
    UNICONV_ALWAYS_INLINE bool Reserve(size_t capacity) noexcept {
        if (UNICONV_UNLIKELY(error_code_ != ErrorCode::Success)) {
            return false;
        }
        try {
            value_.reserve(capacity);
            return true;
        } catch (...) {
            error_code_ = ErrorCode::OutOfMemory;
            return false;
        }
    }

    // 获取当前容量和大小 - 热路径优化
    [[nodiscard]] UNICONV_ALWAYS_INLINE UNICONV_HOT
    size_t GetCapacity() const noexcept {
        return value_.capacity();
    }

    [[nodiscard]] UNICONV_ALWAYS_INLINE UNICONV_HOT
    size_t GetSize() const noexcept {
        return value_.size();
    }
    
    // 检查是否使用了SSO
    [[nodiscard]] bool IsSmallString() const noexcept {
        return value_.size() <= SSO_THRESHOLD;
    }
    
    // 错误处理
    [[nodiscard]] ErrorCode GetErrorCode() const noexcept { 
        return error_code_; 
    }
    
    [[nodiscard]] constexpr const char* GetErrorMessage() const noexcept {
        return error_code_ == ErrorCode::Success ? "Success" : detail::GetErrorMessage(error_code_);
    }
    
    // 提供默认值的安全访问
    template<typename U>
    [[nodiscard]] std::string ValueOr(U&& default_value) const& {
        return IsSuccess() ? value_ : std::string(std::forward<U>(default_value));
    }
    
    template<typename U>
    [[nodiscard]] std::string ValueOr(U&& default_value) && {
        return IsSuccess() ? std::move(value_) : std::string(std::forward<U>(default_value));
    }
    
    // 静态工厂方法
    static CompactResult Success(std::string&& value) noexcept {
        return CompactResult(std::move(value));
    }
    
    static CompactResult Success(const std::string& value) {
        return CompactResult(value);
    }
    
    static CompactResult Failure(ErrorCode error) noexcept {
        return CompactResult(error);
    }
};

// 便利的类型别名
using StringResult      = CompactResult<std::string>;
using StringViewResult  = CompactResult<std::string_view>;
using IntResult         = CompactResult<int>;
using BoolResult        = CompactResult<bool>;
using U16StringResult    = CompactResult<std::u16string>;
using U32StringResult    = CompactResult<std::u32string>;
using WideStringResult   = CompactResult<std::wstring>;
using Int32Result        = CompactResult<std::int32_t>;
using Int64Result        = CompactResult<std::int64_t>;
using FloatResult         = CompactResult<float>;
using DoubleResult        = CompactResult<double>;

/**
 * @brief Integer base selection for the native numeric parser.
 * @note Only decimal and hexadecimal syntax are supported.  Auto recognizes
 *       a leading 0x/0X prefix and otherwise uses decimal.
 */
enum class IntegerBase : std::uint8_t {
    Auto = 0,
    Decimal = 10,
    Hexadecimal = 16
};

struct IntegerParseOptions {
    IntegerBase base = IntegerBase::Auto;
};

/**
 * @brief Options controlling floating-point parsing.
 * @details Parsing accepts ASCII decimal notation, including an optional
 *          exponent. Whitespace and non-finite spellings are rejected unless
 *          explicitly enabled.
 */
struct FloatingParseOptions {
    bool allow_non_finite = false;
};

/**
 * @brief Options controlling locale-independent floating-point formatting.
 * @details A negative precision requests the shortest round-trip form.
 */
struct FloatingFormatOptions {
    std::chars_format format = std::chars_format::general;
    int precision = -1;
    bool allow_non_finite = true;
};

//----------------------------------------------------------------------------------------------------------------------

template <typename T>
class Singleton {
protected:

	Singleton() = default;
	Singleton(const Singleton<T>&) = delete;
	Singleton& operator=(const Singleton<T>& st) = delete;

	static std::shared_ptr<T> _instance;
public:
	static std::shared_ptr<T> GetInstance() {
		static std::once_flag s_flag;
		std::call_once(s_flag, [&]() {
			_instance = std::shared_ptr<T>(new T);
			});

		return _instance;
	}
	~Singleton() = default;
};

template <typename T>
std::shared_ptr<T> Singleton<T>::_instance = nullptr;




// 前向声明
enum class ErrorCode : uint8_t;
template<typename T> class CompactResult;

class UNICONV_EXPORT UniConv
{

private:
	/**
	 * @brief Custom deleter for iconv_t to ensure proper cleanup.
	 * @details This deleter will be used with std::shared_ptr to manage the iconv_t resource.
	 * The deleter handles the special case where iconv_t might be (iconv_t)(-1) on error.
	 * 
	 * Cross-platform considerations:
	 * - On most platforms, iconv_t is defined as void*
	 * - iconv_open() returns (iconv_t)(-1) on error
	 * - Using void* with custom deleter provides maximum compatibility
	 * 
	 * @note Thread-safe and exception-safe RAII wrapper
	 */
	struct IconvDeleter {
		void operator()(void* cd) const noexcept {
			if (cd && cd != reinterpret_cast<void*>(-1)) {
				iconv_close(reinterpret_cast<iconv_t>(cd));
			}
		}
	};

	/**
	 * @brief Type alias for a shared pointer to iconv_t with custom deleter.
	 * @details Uses std::shared_ptr<void> for maximum cross-platform compatibility.
	 * The custom deleter ensures proper cleanup via iconv_close().
	 * 
	 * Platform compatibility:
	 * - Works on Windows, Linux, macOS, and other POSIX systems
	 * - Handles the special error value (iconv_t)(-1) correctly
	 * - Type-safe through custom deleter functor
	 * 
	 * @see IconvDeleter
	 * @see GetIconvDescriptor
	 */
	using IconvSharedPtr = std::shared_ptr<void>;

	//----------------------------------------------------------------------------------------------------------------------
	// === Thread Local Cache Structure ===
	//----------------------------------------------------------------------------------------------------------------------
	/**
	 * @brief Thread-local cache structure for high-performance conversions
	 * @details Reduces contention on global caches and improves multi-threaded performance
	 */
	struct ThreadLocalCache {
		// Iconv descriptor local cache (max 32 entries)
		static constexpr size_t LOCAL_CACHE_SIZE = 32;
		
		// O(1) LRU cache implementation using list + unordered_map
		// - list maintains LRU order: front = oldest, back = most recently used
		// - map stores uint64_t hash key -> (descriptor, list iterator) for O(1) lookup
		// - Using uint64_t keys eliminates string allocation/concatenation overhead
		std::list<uint64_t> lru_order_;
		std::unordered_map<uint64_t, std::pair<IconvSharedPtr, std::list<uint64_t>::iterator>> iconv_cache_;
		
		// System encoding cache
		bool system_encoding_cached = false;
		std::string system_encoding;
		
		/**
		 * @brief Get or cache an iconv descriptor in thread-local storage
		 * @param key Pre-computed 64-bit hash key from MakeEncodingPairKey()
		 * @param fromcode Source encoding
		 * @param tocode Target encoding
		 * @return Cached or newly created iconv descriptor
		 * 
		 * Time complexity: O(1) average for all operations
		 * Memory: No string allocation for cache key
		 */
		IconvSharedPtr GetOrCreateIconvDescriptor(uint64_t key, const char* fromcode, const char* tocode) {
			// Check if already in cache - O(1)
			auto it = iconv_cache_.find(key);
			if (it != iconv_cache_.end()) {
				// Move to back of LRU list (most recently used) - O(1)
				lru_order_.splice(lru_order_.end(), lru_order_, it->second.second);
				return it->second.first;
			}
			
			// Create new descriptor
			iconv_t cd = iconv_open(tocode, fromcode);
			if (cd == reinterpret_cast<iconv_t>(-1)) {
				return nullptr;
			}
			
			// Create shared_ptr with custom deleter (cross-platform safe)
			auto descriptor = std::shared_ptr<void>(static_cast<void*>(cd), IconvDeleter());
			
			// Check cache size and evict oldest if necessary - O(1)
			if (iconv_cache_.size() >= LOCAL_CACHE_SIZE) {
				EvictOldest();
			}
			
			// Insert into LRU list (at back = most recently used) - O(1)
			lru_order_.push_back(key);
			auto list_it = std::prev(lru_order_.end());
			
			// Insert into cache map - O(1)
			iconv_cache_[key] = std::make_pair(descriptor, list_it);
			
			return descriptor;
		}
		
	private:
		/**
		 * @brief Evict the oldest (least recently used) entry - O(1)
		 */
		void EvictOldest() {
			if (lru_order_.empty()) return;
			
			// Front of list is the oldest entry - O(1)
			uint64_t oldest_key = lru_order_.front();
			
			// Remove from cache map - O(1)
			iconv_cache_.erase(oldest_key);
			
			// Remove from LRU list - O(1)
			lru_order_.pop_front();
		}
	};

	/**
	 * @brief Get reference to the appropriate cache (thread-local or instance-level)
	 * @return Reference to ThreadLocalCache
	 * @details In UNICONV_NO_THREAD_LOCAL mode, use a DLL-safe function-local thread_local cache.
	 * Otherwise returns class-level thread-local cache for better multi-threading performance.
	 */
	inline ThreadLocalCache& GetCache() const noexcept {
#if UNICONV_NO_THREAD_LOCAL
		return GetDllThreadLocalCache();
#else
		return t_cache;
#endif
	}

#if UNICONV_NO_THREAD_LOCAL
	static ThreadLocalCache& GetDllThreadLocalCache() noexcept;
#endif

	/**
	 * @brief Get cache with lock (for UNICONV_NO_THREAD_LOCAL mode)
	 * @details Legacy helper retained for compatibility.
	 */
#if UNICONV_NO_THREAD_LOCAL
	inline std::unique_lock<std::mutex> GetCacheLock() const noexcept {
		return std::unique_lock<std::mutex>(m_instanceCache.mutex);
	}
#endif

	/**
	 * @struct EncodingInfo
	 * @brief Structure to hold encoding information.
	 * @details This structure holds information about a specific text encoding.
	 */
	struct EncodingInfo
	{
		std::string dotNetName;  /*!< .NET encoding name */
		std::string extra_info;	 /*!< Extra information */
	};

public:

	/**
	 * @brief Set the default encoding for conversions.
	 * @param encoding The encoding to set as default (e.g., "UTF-8", "ISO-8859-1").
	 * @note If not set, the system's default encoding will be used.
	 */
	void SetDefaultEncoding(const std::string& encoding) noexcept;

	//---------------------------------------------------------------------------
	// Bom encodings @{
	//---------------------------------------------------------------------------
		/**
		 * @brief Enumeration representing different Byte Order Mark (BOM) encodings
		 *
		 * This enum class defines the various BOM (Byte Order Mark) encoding types
		 * that can be detected or used in Unicode text processing. BOM is a special
		 * marker at the beginning of a text file that indicates the encoding format
		 * and byte order of the text.
		 *
		 * @note This is a scoped enumeration (enum class) to prevent name collisions
		 *       and provide type safety.
		 */
	enum class BomEncoding {
		None,
		UTF8,
		UTF16_LE,
		UTF16_BE,
		UTF32_LE,
		UTF32_BE
	};
	//---------------------------------------------------------------------------
	// @} End of Bom encoding
	//---------------------------------------------------------------------------



	//---------------------------------------------------------------------------
	// Supported encodings @{
	//---------------------------------------------------------------------------
        /**
         * @enum Encoding
         * @brief Enumeration of supported encoding types
         * @details
         * This enumeration defines all supported encoding types.
         * Enumeration values ​​are automatically generated by including the "encodings.inc" file.
         * Each enumeration member represents an encoding method.
         * Its order and content are consistent with the "encodings.inc" file .
         * The last member count is used to indicate the number of encoding types.
         * @see https://learn.microsoft.com/zh-cn/windows/win32/intl/code-page-identifiers
        */
        enum class Encoding : int {
        #define X(name, str) name,
        	#include "encodings.inc"
        #undef X
        count
        };
	//---------------------------------------------------------------------------
	//@} End of Supported encodings
	//---------------------------------------------------------------------------

	static constexpr const char* ENC_UTF8      = "UTF-8";
	static constexpr const char* ENC_UTF16LE   = "UTF-16LE";
	static constexpr const char* ENC_UTF16BE   = "UTF-16BE";
	static constexpr const char* ENC_UTF32LE   = "UTF-32LE";
#if defined(_WIN32)
	static constexpr const char* ENC_WCHAR     = "UTF-16LE";
#else
	static constexpr const char* ENC_WCHAR     = "UTF-32LE";
#endif

	~UniConv() {
		// clean iconv cache
		CleanupIconvCache();
	}
/** Test Success */
/***************************************************************************/
/*========================= Get current encoding ==========================*/
/***************************************************************************/
	/**
	 * @brief Get current system encoding.
	 * @return A string representing the current system encoding.
	 * @retval "UTF-8" if the system encoding is UTF-8.
	 * @retval "UTF-16LE" if the system encoding is UTF-16LE.
	 * @note finished test on windows
	 */
	static std::string     GetCurrentSystemEncoding() noexcept;


	/**
	 * @brief Get current system encoding code page.
	 * @return The code page of the current system encoding.
	 * @retval 0 if the code page cannot be determined.
	 * @retval -1  it not on windows or Linux
	 * @note finished test on windows
	 */
	static std::uint16_t   GetCurrentSystemEncodingCodePage() noexcept;

	/**
	 * @brief Get the encoding name by code page.
	 * @param  codePage The code page to look up.
	 * @return The name of the encoding corresponding to the given code page.
	 * @retval std::string
	 * @note finished test on windows
	 */
	static std::string     GetEncodingNameByCodePage(std::uint16_t codePage) noexcept;

/***************************************************************************/
/*=================== Locale <-> UTF-8 Conversion Interface =========================*/
/***************************************************************************/
	/**
	 * @brief Convert a string from system locale encoding to UTF-8 string
	 * @param  input System locale encoding input string
	 * @return Converted UTF-8 string
	 * @todo test
	 */
	std::string ToUtf8FromLocale(const std::string& input);

	/**
	 * @brief Convert a C string from system locale encoding to UTF-8 string
	 * @param  input System locale encoding C string
	 * @return Converted UTF-8 string
	 * @todo test
	 */
	std::string ToUtf8FromLocale(const char* input);

	/**
	 * @brief Convert UTF-8 string to system locale encoding string
	 * @param  input UTF-8 encoded input string
	 * @return Converted system locale encoding string
	 */
	std::string ToLocaleFromUtf8(const std::string& input);

	/**
	 * @brief Convert UTF-8 C string to system locale encoding string
	 * @param  input UTF-8 encoded C string
	 * @return Converted system locale encoding string
	 */
	std::string ToLocaleFromUtf8(const char* input);

/***************************************************************************/
/*=================== Locale convert to UTF-16 (LE BE) ====================*/
/***************************************************************************/
	/**
	 * @brief Convert a string from the current locale encoding to UTF-16LE.
	 * @param  input The input string to be converted.
	 * @return The converted string in UTF-16LE encoding.
	 */
	std::u16string ToUtf16LEFromLocale(const std::string& input);

	/**
	 * @brief Convert a C-style string from the current locale encoding to UTF-16LE.
	 * @param input The C-style string to be converted.
	 * @return The converted string in UTF-16LE encoding.
	 */
	std::u16string ToUtf16LEFromLocale(const char* input);
	/**
	 * @brief Convert a string from the current locale encoding to UTF-16BE.
	 * @param  input The input string to be converted.
	 * @return The converted string in UTF-16BE encoding.
	 */
	std::u16string ToUtf16BEFromLocale(const std::string& input);
	/**
	 * @brief Convert a C-style string from the current locale encoding to UTF-16BE.
	 * @param input The C-style string to be converted.
	 * @return The converted string in UTF-16BE encoding.
	 */
	std::u16string ToUtf16BEFromLocale(const char* input);


/***************************************************************************/
/*========================== UTF-16 BE To Locale ==========================*/
/***************************************************************************/
	/**
	 * @brief Convert a UTF-16BE encoded string to the current locale encoding.
	 * @param  input The UTF-16BE encoded string to be converted.
	 * @return The converted string in the current locale encoding.
	 */
	std::string ToLocaleFromUtf16BE(const std::u16string& input);

	/**
	 * @brief Convert a C-style UTF-16BE string to the current locale encoding.
	 * @param input The C-style UTF-16BE string to be converted.
	 * @return The converted string in the current locale encoding.
	 */
	std::string ToLocaleFromUtf16BE(const char16_t* input);


/***************************************************************************/
/*======================== UTF-16 (LE BE) To UTF-8 ========================*/
/***************************************************************************/
	/**
	 * @brief Convert a UTF-16LE string to UTF-8.
	 * @param input The UTF-16LE string to be converted.
	 * @return The converted string in UTF-8 encoding.
	 */
	std::string ToUtf8FromUtf16LE(const std::u16string& input);

	// Overload with length parameter
	std::string ToUtf8FromUtf16LE(const char16_t* input, size_t len);

	/**
	 * @brief Convert a C-style UTF-16LE string to UTF-8.
	 * @param input The C-style UTF-16LE string to be converted.
	 * @return The converted string in UTF-8 encoding.
	 */
	std::string ToUtf8FromUtf16LE(const char16_t* input);

	/**
	 * @brief Convert a UTF-16BE string to UTF-8.
	 * @param sInput The UTF-16BE string to be converted.
	 * @return The converted string in UTF-8 encoding.
	 * @retval val std::string
	 */
	/**
	 * @brief
	 * @param  input UTF-16BE
	 * @return
	 */
	std::string ToUtf8FromUtf16BE(const std::u16string& input);

	std::string ToUtf8FromUtf16BE(const char16_t* input, size_t len);

	/**
	 * @brief Convert a C-style UTF-16BE string to UTF-8.
	 * @param sInput The C-style UTF-16BE string to be converted.
	 * @return The converted string in UTF-8 encoding.
	 * @retval val std::string
	 */
	/**
	 * @brief UTF-16BE -8
	 * @param  input UTF-16BE C
	 * @return
	 */
	std::string ToUtf8FromUtf16BE(const char16_t* input);

/***************************************************************************/
/*========================== UTF-8 To UTF16(LE BE) ========================*/
/***************************************************************************/
	/**
	 * @brief Convert a UTF-8 string to UTF-16LE.
	 * @param sInput The UTF-8 string to be converted.
	 * @return The converted string in UTF-16LE encoding.
	 * @retval val std::u16string
	 */
	/**
	 * @brief
	 * @param  input UTF-8
	 * @return
	 */
	std::u16string ToUtf16LEFromUtf8(const std::string& input);

	/**
	 * @brief Convert a C-style UTF-8 string to UTF-16LE.
	 * @param sInput The C-style UTF-8 string to be converted.
	 * @return The converted string in UTF-16LE encoding.
	 * @retval val std::u16string
	 */
	/**
	 * @brief
	 * @param  input UTF-8 C
	 * @return
	 */
	std::u16string ToUtf16LEFromUtf8(const char* input);

	/**
	 * @brief Convert a UTF-8 string to UTF-16BE.
	 * @param sInput The UTF-8 string to be converted.
	 * @return The converted string in UTF-16BE encoding.
	 * @retval val std::u16string
	 */
	/**
	 * @brief
	 * @param  input UTF-8
	 */
	std::u16string ToUtf16BEFromUtf8(const std::string& input);

	/**
	 * @brief Convert a C-style UTF-8 string to UTF-16BE.
	 * @param sInput The C-style UTF-8 string to be converted.
	 * @return The converted string in UTF-16BE encoding.
	 * @retval val std::u16string
	 */
	/**
	 * @brief
	 * @param  input UTF-8 C
	 * @return
	 */
	std::u16string ToUtf16BEFromUtf8(const char* input);

/***************************************************************************/
/*====================== UTF16 LE BE <-> UTF16 LE BE ======================*/
/***************************************************************************/

	/**
	 * @brief Convert a UTF-16LE string to UTF-16BE.
	 * @param sInput The UTF-16LE string to be converted.
	 * @return The converted string in UTF-16BE encoding.
	 * @retval val std::u16string
	 */
	/**
	 * @brief Utf16le to utf16be
	 * @param  input UTF-16LE
	 * @return
	 */
	std::u16string ToUtf16BEFromUtf16LE(const std::u16string& input);

	/**
	 * @brief Convert a C-style UTF-16LE string to UTF-16BE.
	 * @param sInput The C-style UTF-16LE string to be converted.
	 * @return The converted string in UTF-16BE encoding.
	 * @retval val std::u16string
	 */
	/**
	 * @brief
	 * @param  input UTF-16LE C
	 * @return
	 */
	std::u16string ToUtf16BEFromUtf16LE(const char16_t* input);

	/**
	 * @brief Convert a UTF-16BE string to UTF-16LE.
	 * @param sInput The UTF-16BE string to be converted.
	 * @return The converted string in UTF-16LE encoding.
	 * @retval val std::u16string
	 */
	/**
	 * @brief
	 * @param  input UTF-16BE
	 * @return
	 */
	std::u16string ToUtf16LEFromUtf16BE(const std::u16string& input);

	/**
	 * @brief Convert a C-style UTF-16BE string to UTF-16LE.
	 * @param sInput The C-style UTF-16BE string to be converted.
	 * @return The converted string in UTF-16LE encoding.
	 * @retval val std::u16string
	 */
	/**
	 * @brief
	 * @param  input UTF-16BE C
	 * @return
	 */
	std::u16string ToUtf16LEFromUtf16BE(const char16_t* input);

	//----------------------------------------------------------------------------------------------------------------------
	// === Enhanced convenience methods with detailed error handling ===
	//----------------------------------------------------------------------------------------------------------------------

	/**
	 * @brief Convert from system locale encoding to UTF-8 with detailed error handling
	 * @param input System locale encoded input string
	 * @return CompactResult<std::string> with conversion result or error details
	 */
	CompactResult<std::string> ToUtf8FromLocaleEx(const std::string& input);

	/**
	 * @brief Convert from UTF-8 to system locale encoding with detailed error handling
	 * @param input UTF-8 encoded input string
	 * @return CompactResult<std::string> with conversion result or error details
	 */
	CompactResult<std::string> ToLocaleFromUtf8Ex(const std::string& input);

	/**
	 * @brief Convert from system locale to UTF-16LE with detailed error handling
	 * @param input System locale encoded input string
	 * @return CompactResult<std::u16string> with conversion result or error details
	 */
	CompactResult<std::u16string> ToUtf16LEFromLocaleEx(const std::string& input);

	/**
	 * @brief Convert from system locale to UTF-16BE with detailed error handling
	 * @param input System locale encoded input string
	 * @return CompactResult<std::u16string> with conversion result or error details
	 */
	CompactResult<std::u16string> ToUtf16BEFromLocaleEx(const std::string& input);

	/**
	 * @brief Convert from UTF-16LE to UTF-8 with detailed error handling
	 * @param input UTF-16LE encoded input string
	 * @return CompactResult<std::string> with conversion result or error details
	 */
	CompactResult<std::string> ToUtf8FromUtf16LEEx(const std::u16string& input);

	/**
	 * @brief Convert from UTF-16BE to UTF-8 with detailed error handling
	 * @param input UTF-16BE encoded input string
	 * @return CompactResult<std::string> with conversion result or error details
	 */
	CompactResult<std::string> ToUtf8FromUtf16BEEx(const std::u16string& input);

	/**
	 * @brief Convert from UTF-32LE to UTF-8 with detailed error handling
	 * @param input UTF-32LE encoded input string
	 * @return CompactResult<std::string> with conversion result or error details
	 */
	CompactResult<std::string> ToUtf8FromUtf32LEEx(const std::u32string& input);

	/**
	 * @brief Convert from UTF-8 to UTF-32LE with detailed error handling
	 * @param input UTF-8 encoded input string
	 * @return CompactResult<std::u32string> with conversion result or error details
	 */
	CompactResult<std::u32string> ToUtf32LEFromUtf8Ex(const std::string& input);

	/**
	 * @brief Convert from UTF-16LE to UTF-32LE with detailed error handling
	 * @param input UTF-16LE encoded input string
	 * @return CompactResult<std::u32string> with conversion result or error details
	 */
	CompactResult<std::u32string> ToUtf32LEFromUtf16LEEx(const std::u16string& input);

	/**
	 * @brief Convert from UTF-16BE to UTF-32LE with detailed error handling
	 * @param input UTF-16BE encoded input string
	 * @return CompactResult<std::u32string> with conversion result or error details
	 */
	CompactResult<std::u32string> ToUtf32LEFromUtf16BEEx(const std::u16string& input);

	/**
	 * @brief Convert from UTF-16BE to UTF-16LE with detailed error handling
	 * @param input UTF-16BE encoded input string
	 * @return CompactResult<std::u16string> with conversion result or error details
	 */
	CompactResult<std::u16string> ToUtf16LEFromUtf16BEEx(const std::u16string& input);

	/**
	 * @brief Convert from UTF-16LE to UTF-16BE with detailed error handling
	 * @param input UTF-16LE encoded input string
	 * @return CompactResult<std::u16string> with conversion result or error details
	 */
	CompactResult<std::u16string> ToUtf16BEFromUtf16LEEx(const std::u16string& input);

	/**
	 * @brief Convert from locale to wide string with detailed error handling
	 * @param input System locale encoded input string
	 * @return CompactResult<std::wstring> with conversion result or error details
	 */
	CompactResult<std::wstring> ToWideStringFromLocaleEx(const std::string& input);

	/**
	 * @brief Convert from wide string to locale with detailed error handling
	 * @param input Wide string input
	 * @return CompactResult<std::string> with conversion result or error details
	 */
	CompactResult<std::string> ToLocaleFromWideStringEx(const std::wstring& input);

	/**
	 * @brief Convert from UCS-4 (wstring) to UTF-8 with detailed error handling
	 * @param input UCS-4 (wstring) encoded input
	 * @return CompactResult<std::string> with conversion result or error details
	 */
	CompactResult<std::string> ToUtf8FromUcs4Ex(const std::wstring& input);

	/**
	 * @brief Convert from UTF-8 to UCS-4 (wstring) with detailed error handling
	 * @param input UTF-8 encoded input string
	 * @return CompactResult<std::wstring> with conversion result or error details
	 */
	CompactResult<std::wstring> ToUcs4FromUtf8Ex(const std::string& input);

	/**
	 * @brief Convert from UTF-16LE u16string to wide string with detailed error handling
	 * @param input UTF-16LE u16string input
	 * @return CompactResult<std::wstring> with conversion result or error details
	 */
	CompactResult<std::wstring> ToWStringFromU16StringEx(const std::u16string& input);

/***************************************************************************/
/*========================= string <-> wstring ============================*/
/***************************************************************************/

	/**
	 * @brief Convert a locale string to a wide string.
	 * @param input The input locale string to be converted.
	 * @return The converted wide string.
	 */
	std::wstring         ToWideStringFromLocale(const std::string& input);

	/**
	 * @brief Convert a C-style locale string to a wide string.
	 * @param input The C-style locale string to be converted.
	 * @return The converted wide string.
	 */
	std::wstring         ToWideStringFromLocale(const char* input);

	/**
	 * @brief Convert a wide string to a string in the current locale encoding.
	 * @param input The wide string to be converted.
	 * @return The converted string in the current locale encoding.
	 */
	std::string          ToLocaleFromWideString(const std::wstring& input);

	/**
	 * @brief Convert a C-style wide string to a string in the current locale encoding.
	 * @param input The C-style wide string to be converted.
	 * @return The converted string in the current locale encoding.
	 */
	std::string          ToLocaleFromWideString(const wchar_t* input);

/***************************************************************************/
/*===================== UTF16 <-> Local Encoding =======================*/
/***************************************************************************/
	/**
	 * @brief Convert UTF-16LE string to local encoding.
	 * @param input UTF-16LE string to convert.
	 * @return Converted string in local encoding.
	 */
	std::string ToLocaleFromUtf16LE(const std::u16string& input);

	/**
	 * @brief Convert UTF-16LE C-style string to local encoding.
	 * @param input UTF-16LE C-style string to convert.
	 * @return Converted string in local encoding.
	 */
	std::string ToLocaleFromUtf16LE(const char16_t* input);

/***************************************************************************/
/*=========================== UTF32 <=> other ============================*/
/***************************************************************************/
	/**
	 * @brief Convert a UTF-32 string to UTF-8.
	 * @param sInput The UTF-32 string to be converted.
	 * @return The converted UTF-8 string.
	 * @retval val std::string
	 */
	std::string          ToUtf8FromUtf32LE(const std::u32string& sInput);
	std::string          ToUtf8FromUtf32LE(const char32_t* sInput);


	/**
	 * @brief Convert a UTF-32 string to UTF-16LE.
	 * @param sInput The UTF-32 string to be converted.
	 * @return The converted UTF-16LE string.
	 * @retval val std::u16string
	 */
	std::u16string       ToUtf16LEFromUtf32LE(const std::u32string& sInput);
	std::u16string       ToUtf16LEFromUtf32LE(const char32_t* sInput);

	/**
	 * @brief Convert a UTF-32LE string to UTF-16BE.
	 * @param input The UTF-32LE string to be converted.
	 * @return The converted UTF-16BE string.
	 */
	std::u16string       ToUtf16BEFromUtf32LE(const std::u32string& input);
	std::u16string       ToUtf16BEFromUtf32LE(const char32_t* input);



	/**
	 * @brief Convert UTF-8 string to UTF-32LE.
	 * @param input The UTF-8 string to be converted.
	 * @return The converted UTF-32LE string.
	 */
	std::u32string       ToUtf32LEFromUtf8(const std::string& input);
	std::u32string       ToUtf32LEFromUtf8(const char* input);



	/**
	 * @brief Convert a UTF-16LE string to UTF-32LE.
	 * @param input The UTF-16LE string to be converted.
	 * @return The converted UTF-32LE string.
	 */
	std::u32string       ToUtf32LEFromUtf16LE(const std::u16string& input);
	std::u32string       ToUtf32LEFromUtf16LE(const char16_t* input);



	/**
	 * @brief Convert a UTF-16BE string to UTF-32LE.
	 * @param input The UTF-16BE string to be converted.
	 * @return The converted UTF-32LE string.
	 */
	std::u32string       ToUtf32LEFromUtf16BE(const std::u16string& input);
	std::u32string       ToUtf32LEFromUtf16BE(const char16_t* input);



    /**
     * @brief Convert a UCS-4 (std::wstring, platform dependent) string to UTF-8 encoded std::string.
     * @details This function converts a wide string (std::wstring), which is typically UCS-4 on Linux (wchar_t = 4 bytes)
     *          and UTF-16 on Windows (wchar_t = 2 bytes), to a UTF-8 encoded std::string.
     *          The conversion assumes the input is UCS-4 (i.e., each wchar_t is a Unicode code point).
     * @param input The input wide string (UCS-4 encoded).
     * @return The converted UTF-8 encoded string.
     */
	std::string          ToUtf8FromUcs4(const std::wstring& input);

	/**
	 * @brief Convert UTF-8 string to UCS-4 (std::wstring, platform dependent).
	 * @param input The input UTF-8 encoded string.
	 * @return The converted wide string (UCS-4 encoded).
	 */
	std::wstring         ToUcs4FromUtf8(const std::string& input);


	/**
	 * @brief Convert a UTF-16LE u16string to a wide string.
	 * @param input The UTF-16LE u16string to convert.
	 * @return The converted wide string.
	 */
	std::wstring         ToWStringFromU16String(const std::u16string& input);

	/**
	 * @brief Convert a UTF-16LE C-style u16string to a wide string.
	 * @param input The UTF-16LE C-style u16string to convert.
	 * @return The converted wide string.
	 */
	std::wstring         ToWStringFromU16String(const char16_t* input);

	//----------------------------------------------------------------------------------------------------------------------
	// === Native integer parsing and formatting ===
	//----------------------------------------------------------------------------------------------------------------------
	// These APIs parse/format ASCII numeric text and do not consult the process
	// locale.  The explicit-length pointer overloads are binary-safe; the
	// pointer-only overloads are NUL-terminated convenience wrappers.
	using IntegerBase = ::IntegerBase;
	using IntegerParseOptions = ::IntegerParseOptions;

	static Int32Result ParseInt32(std::string_view input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(std::string_view input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(std::u16string_view input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(std::u16string_view input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(std::u32string_view input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(std::u32string_view input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(std::wstring_view input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(std::wstring_view input,
	                              IntegerParseOptions options = {}) noexcept;

	static Int32Result ParseInt32(const char* input,
	                              size_t code_units,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(const char* input,
	                              size_t code_units,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(const char16_t* input,
	                              size_t code_units,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(const char16_t* input,
	                              size_t code_units,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(const char32_t* input,
	                              size_t code_units,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(const char32_t* input,
	                              size_t code_units,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(const wchar_t* input,
	                              size_t code_units,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(const wchar_t* input,
	                              size_t code_units,
	                              IntegerParseOptions options = {}) noexcept;

	static Int32Result ParseInt32(const char* input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(const char* input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(const char16_t* input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(const char16_t* input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(const char32_t* input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(const char32_t* input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int32Result ParseInt32(const wchar_t* input,
	                              IntegerParseOptions options = {}) noexcept;
	static Int64Result ParseInt64(const wchar_t* input,
	                              IntegerParseOptions options = {}) noexcept;

	static StringResult ToStringFromInt32(std::int32_t value) noexcept;
	static StringResult ToStringFromInt64(std::int64_t value) noexcept;
	static U16StringResult ToUtf16StringFromInt32(std::int32_t value) noexcept;
	static U16StringResult ToUtf16StringFromInt64(std::int64_t value) noexcept;
	static U32StringResult ToUtf32StringFromInt32(std::int32_t value) noexcept;
	static U32StringResult ToUtf32StringFromInt64(std::int64_t value) noexcept;
	static WideStringResult ToWideStringFromInt32(std::int32_t value) noexcept;
	static WideStringResult ToWideStringFromInt64(std::int64_t value) noexcept;

	static ErrorCode ToStringFromInt32(std::int32_t value, std::string& output) noexcept;
	static ErrorCode ToStringFromInt64(std::int64_t value, std::string& output) noexcept;
	static ErrorCode ToUtf16StringFromInt32(std::int32_t value, std::u16string& output) noexcept;
	static ErrorCode ToUtf16StringFromInt64(std::int64_t value, std::u16string& output) noexcept;
	static ErrorCode ToUtf32StringFromInt32(std::int32_t value, std::u32string& output) noexcept;
	static ErrorCode ToUtf32StringFromInt64(std::int64_t value, std::u32string& output) noexcept;
	static ErrorCode ToWideStringFromInt32(std::int32_t value, std::wstring& output) noexcept;
	static ErrorCode ToWideStringFromInt64(std::int64_t value, std::wstring& output) noexcept;

	//----------------------------------------------------------------------------------------------------------------------
	// === Native floating-point parsing and formatting ===
	//----------------------------------------------------------------------------------------------------------------------
	using FloatingParseOptions = ::FloatingParseOptions;
	using FloatingFormatOptions = ::FloatingFormatOptions;

	static FloatResult ParseFloat(std::string_view input,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(std::string_view input,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(std::u16string_view input,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(std::u16string_view input,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(std::u32string_view input,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(std::u32string_view input,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(std::wstring_view input,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(std::wstring_view input,
	                                FloatingParseOptions options = {}) noexcept;

	static FloatResult ParseFloat(const char* input, size_t code_units,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(const char* input, size_t code_units,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(const char16_t* input, size_t code_units,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(const char16_t* input, size_t code_units,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(const char32_t* input, size_t code_units,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(const char32_t* input, size_t code_units,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(const wchar_t* input, size_t code_units,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(const wchar_t* input, size_t code_units,
	                                FloatingParseOptions options = {}) noexcept;

	static FloatResult ParseFloat(const char* input,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(const char* input,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(const char16_t* input,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(const char16_t* input,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(const char32_t* input,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(const char32_t* input,
	                                FloatingParseOptions options = {}) noexcept;
	static FloatResult ParseFloat(const wchar_t* input,
	                              FloatingParseOptions options = {}) noexcept;
	static DoubleResult ParseDouble(const wchar_t* input,
	                                FloatingParseOptions options = {}) noexcept;

	static StringResult ToStringFromFloat(float value,
	                                      FloatingFormatOptions options = {}) noexcept;
	static StringResult ToStringFromDouble(double value,
	                                       FloatingFormatOptions options = {}) noexcept;
	static U16StringResult ToUtf16StringFromFloat(float value,
	                                              FloatingFormatOptions options = {}) noexcept;
	static U16StringResult ToUtf16StringFromDouble(double value,
	                                               FloatingFormatOptions options = {}) noexcept;
	static U32StringResult ToUtf32StringFromFloat(float value,
	                                              FloatingFormatOptions options = {}) noexcept;
	static U32StringResult ToUtf32StringFromDouble(double value,
	                                               FloatingFormatOptions options = {}) noexcept;
	static WideStringResult ToWideStringFromFloat(float value,
	                                             FloatingFormatOptions options = {}) noexcept;
	static WideStringResult ToWideStringFromDouble(double value,
	                                              FloatingFormatOptions options = {}) noexcept;

	static ErrorCode ToStringFromFloat(float value, std::string& output,
	                                   FloatingFormatOptions options = {}) noexcept;
	static ErrorCode ToStringFromDouble(double value, std::string& output,
	                                    FloatingFormatOptions options = {}) noexcept;
	static ErrorCode ToUtf16StringFromFloat(float value, std::u16string& output,
	                                        FloatingFormatOptions options = {}) noexcept;
	static ErrorCode ToUtf16StringFromDouble(double value, std::u16string& output,
	                                         FloatingFormatOptions options = {}) noexcept;
	static ErrorCode ToUtf32StringFromFloat(float value, std::u32string& output,
	                                        FloatingFormatOptions options = {}) noexcept;
	static ErrorCode ToUtf32StringFromDouble(double value, std::u32string& output,
	                                         FloatingFormatOptions options = {}) noexcept;
	static ErrorCode ToWideStringFromFloat(float value, std::wstring& output,
	                                       FloatingFormatOptions options = {}) noexcept;
	static ErrorCode ToWideStringFromDouble(double value, std::wstring& output,
	                                        FloatingFormatOptions options = {}) noexcept;

	//----------------------------------------------------------------------------------------------------------------------
	// === Native UTF-8/UTF-16 fast conversion ===
	//----------------------------------------------------------------------------------------------------------------------
	/**
	 * @brief Convert UTF-8 to native UTF-16 code units with validation.
	 * @details The result is a sequence of host-endian char16_t code units;
	 *          it is not a UTF-16LE/UTF-16BE byte buffer. The implementation
	 *          uses simdutf when enabled and the validated scalar path otherwise.
	 */
	static U16StringResult ToUtf16FromUtf8Fast(std::string_view input) noexcept;
	static StringResult ToUtf8FromUtf16Fast(std::u16string_view input) noexcept;

	/** @brief Output-parameter overloads, retaining the caller's capacity. */
	static ErrorCode ToUtf16FromUtf8Fast(std::string_view input,
	                                     std::u16string& output) noexcept;
	static ErrorCode ToUtf8FromUtf16Fast(std::u16string_view input,
	                                     std::string& output) noexcept;

	/** @brief Explicit-length pointer overloads (bytes/code units, respectively). */
	static U16StringResult ToUtf16FromUtf8Fast(const char* input,
	                                           size_t byte_count) noexcept;
	static StringResult ToUtf8FromUtf16Fast(const char16_t* input,
	                                        size_t code_unit_count) noexcept;
	static ErrorCode ToUtf16FromUtf8Fast(const char* input,
	                                     size_t byte_count,
	                                     std::u16string& output) noexcept;
	static ErrorCode ToUtf8FromUtf16Fast(const char16_t* input,
	                                     size_t code_unit_count,
	                                     std::string& output) noexcept;

	/** @brief NUL-terminated pointer convenience overloads. */
	static U16StringResult ToUtf16FromUtf8Fast(const char* input) noexcept;
	static StringResult ToUtf8FromUtf16Fast(const char16_t* input) noexcept;
	static ErrorCode ToUtf16FromUtf8Fast(const char* input,
	                                     std::u16string& output) noexcept;
	static ErrorCode ToUtf8FromUtf16Fast(const char16_t* input,
	                                     std::string& output) noexcept;

	/**
	 * @brief Encoding to string
	 *
	 */
	static std::string ToString(UniConv::Encoding enc) noexcept;

	//----------------------------------------------------------------------------------------------------------------------
	// === API Layer Mode Control ===
	//----------------------------------------------------------------------------------------------------------------------
	/**
	 * @brief API layer mode for conversion behavior
	 * @details
	 * - Convenience: default mode, uses internal caches/pools for ease of use.
	 * - Stateless: no implicit shared cache usage on conversion hot paths.
	 */
	enum class ApiLayerMode : uint8_t {
		Convenience = 0,
		Stateless = 1
	};

	/**
	 * @brief Set API layer mode
	 * @param mode Desired API layer mode
	 */
	void SetApiLayerMode(ApiLayerMode mode) noexcept;

	/**
	 * @brief Get current API layer mode
	 */
	[[nodiscard]] ApiLayerMode GetApiLayerMode() const noexcept;

	//----------------------------------------------------------------------------------------------------------------------
	// === Stateless Performance Layer (No Shared Cache/Pool) ===
	//----------------------------------------------------------------------------------------------------------------------
	/**
	 * @brief Stateless conversion with caller-provided output buffer
	 * @details Does not use internal shared descriptor cache or shared string buffer pool.
	 */
	bool ConvertEncodingStateless(const std::string& input, const char* fromEncoding, const char* toEncoding, std::string& output) noexcept;
	ErrorCode ConvertEncodingStatelessFast(const std::string& input, const char* fromEncoding, const char* toEncoding, std::string& output) noexcept;
	bool ConvertEncodingStateless(std::string_view input, const char* fromEncoding, const char* toEncoding, std::string& output) noexcept;
	ErrorCode ConvertEncodingStatelessFast(std::string_view input, const char* fromEncoding, const char* toEncoding, std::string& output) noexcept;

	//----------------------------------------------------------------------------------------------------------------------
	// === Zero-Copy Output Parameter API (High Performance) 
	//----------------------------------------------------------------------------------------------------------------------
	/**
	 * @brief Core conversion with output parameter (zero-copy, memory reuse)
	 * @param input Input string data
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @param output Output string (caller-provided, memory reused)
	 * @return true on success, false on failure
	 * @note For detailed error reporting, use ConvertEncodingFast() which returns ErrorCode
	 */
	bool ConvertEncoding(const std::string& input, const char* fromEncoding, const char* toEncoding, std::string& output) noexcept;
	
	/**
	 * @brief High-performance conversion with output parameter
	 * @param input Input string data
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @param output Output string (caller-provided, memory reused)
	 * @return ErrorCode indicating success or failure type
	 */
	ErrorCode ConvertEncodingFast(const std::string& input, const char* fromEncoding, const char* toEncoding, std::string& output) noexcept;
	
	// UTF-8 Conversion Series (output parameter versions for buffer reuse)
	bool ToUtf8FromLocale(const std::string& input, std::string& output) noexcept;
	bool ToLocaleFromUtf8(const std::string& input, std::string& output) noexcept;
	bool ToUtf8FromUtf16LE(const std::u16string& input, std::string& output) noexcept;
	bool ToUtf8FromUtf16BE(const std::u16string& input, std::string& output) noexcept;
	bool ToUtf8FromUtf32LE(const std::u32string& input, std::string& output) noexcept;
	
	// UTF-16 Conversion Series (output parameter versions for buffer reuse)
	bool ToUtf16LEFromUtf8(const std::string& input, std::u16string& output) noexcept;
	bool ToUtf16BEFromUtf8(const std::string& input, std::u16string& output) noexcept;
	bool ToUtf16LEFromLocale(const std::string& input, std::u16string& output) noexcept;
	bool ToUtf16BEFromLocale(const std::string& input, std::u16string& output) noexcept;
	bool ToUtf16BEFromUtf16LE(const std::u16string& input, std::u16string& output) noexcept;
	bool ToUtf16LEFromUtf16BE(const std::u16string& input, std::u16string& output) noexcept;
	
	// UTF-32 Conversion Series (output parameter versions for buffer reuse)
	bool ToUtf32LEFromUtf8(const std::string& input, std::u32string& output) noexcept;
	bool ToUtf32LEFromUtf16LE(const std::u16string& input, std::u32string& output) noexcept;
	bool ToUtf32LEFromUtf16BE(const std::u16string& input, std::u32string& output) noexcept;
	
	// Locale Conversion Series (output parameter versions for buffer reuse)
	bool ToLocaleFromUtf16LE(const std::u16string& input, std::string& output) noexcept;
	bool ToLocaleFromUtf16BE(const std::u16string& input, std::string& output) noexcept;
	bool ToLocaleFromWideString(const std::wstring& input, std::string& output) noexcept;
	
	// UTF-32 <-> UTF-16 Conversion Series (output parameter versions)
	bool ToUtf16LEFromUtf32LE(const std::u32string& input, std::u16string& output) noexcept;
	bool ToUtf16BEFromUtf32LE(const std::u32string& input, std::u16string& output) noexcept;

	// UCS-4 Conversion Series (output parameter versions)
	bool ToUtf8FromUcs4(const std::wstring& input, std::string& output) noexcept;
	bool ToUcs4FromUtf8(const std::string& input, std::wstring& output) noexcept;

	// Wide String Series (output parameter versions for buffer reuse)
	bool ToWideStringFromLocale(const std::string& input, std::wstring& output) noexcept;
	bool ToWStringFromU16String(const std::u16string& input, std::wstring& output) noexcept;
	
	/**
	 * @brief Batch encoding conversion with output parameter (zero-copy, memory reuse)
	 * @param inputs Input string list
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @param outputs Output string list (caller-provided, memory reused)
	 * @return true if all conversions succeeded, false if any failed
	 * @note outputs will be resized to match inputs.size()
	 */
	bool ConvertEncodingBatch(
		const std::vector<std::string>& inputs,
		const char* fromEncoding,
		const char* toEncoding,
		std::vector<std::string>& outputs) noexcept;

	//----------------------------------------------------------------------------------------------------------------------
	// === string_view Input Overloads (Zero-Allocation) ===
	//----------------------------------------------------------------------------------------------------------------------
	/**
	 * @brief Core conversion with string_view input and output parameter
	 * @param input Input string view (zero-allocation)
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @param output Output string (caller-provided, memory reused)
	 * @return true on success, false on failure
	 * @note Avoids temporary string construction for string literals and substrings
	 * @note For detailed error reporting, use ConvertEncodingFast() which returns ErrorCode
	 */
	bool ConvertEncoding(std::string_view input, const char* fromEncoding, const char* toEncoding, std::string& output) noexcept;
	
	/**
	 * @brief High-performance conversion with string_view input
	 * @param input Input string view
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @param output Output string (caller-provided)
	 * @return ErrorCode indicating success or failure type
	 */
	ErrorCode ConvertEncodingFast(std::string_view input, const char* fromEncoding, const char* toEncoding, std::string& output) noexcept;
	
	// string_view input overloads (output parameter versions for buffer reuse)
	bool ToUtf8FromLocale(std::string_view input, std::string& output) noexcept;
	bool ToLocaleFromUtf8(std::string_view input, std::string& output) noexcept;
	bool ToUtf16LEFromUtf8(std::string_view input, std::u16string& output) noexcept;
	bool ToUtf16BEFromUtf8(std::string_view input, std::u16string& output) noexcept;
	bool ToUtf32LEFromUtf8(std::string_view input, std::u32string& output) noexcept;
	bool ToUtf16LEFromLocale(std::string_view input, std::u16string& output) noexcept;
	bool ToUtf16BEFromLocale(std::string_view input, std::u16string& output) noexcept;

	//----------------------------------------------------------------------------------------------------------------------
	// === High-Performance Methods using CompactResult ===
	//----------------------------------------------------------------------------------------------------------------------

	/**
	 * @brief High-performance encoding conversion using CompactResult
	 * @param input Input string data
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @return CompactResult containing converted string or error
	 */
	UNICONV_HOT StringResult ConvertEncodingFast(const std::string& input,const char* fromEncoding,const char* toEncoding) noexcept;

	/**
	 * @brief Fast encoding name lookup by codepage (zero-allocation)
	 * @param codepage The codepage to lookup
	 * @return Pointer to encoding name, or nullptr if not found
	 */
	UNICONV_HOT UNICONV_PURE const char* GetEncodingNamePtr(int codepage) noexcept;

	/**
	 * @brief Fast encoding name lookup using CompactResult
	 * @param codepage The codepage to lookup
	 * @return CompactResult containing encoding name or error
	 */
	UNICONV_HOT UNICONV_PURE StringViewResult GetEncodingNameFast(int codepage) noexcept;

	/**
	 * @brief Fast system codepage retrieval
	 * @return CompactResult containing system codepage or error
	 */
	UNICONV_HOT IntResult GetSystemCodePageFast() noexcept;

	//----------------------------------------------------------------------------------------------------------------------
	// === Batch and Parallel Processing Methods ===
	//----------------------------------------------------------------------------------------------------------------------

	/**
	 * @brief Batch encoding conversion with detailed error handling
	 * @param inputs Input string list
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @return Conversion result list
	 */
	UNICONV_FLATTEN std::vector<StringResult> ConvertEncodingBatch(const std::vector<std::string>& inputs,const char* fromEncoding,const char* toEncoding) noexcept;

	/**
	 * @brief Parallel batch encoding conversion (return value version)
	 * @param inputs Input string list
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @param numThreads Number of threads to use (0 = auto-detect)
	 * @return Conversion result list
	 * @note Uses multi-threading for improved performance on large batches
	 */
	UNICONV_FLATTEN std::vector<StringResult> ConvertEncodingBatchParallel(
		const std::vector<std::string>& inputs,
		const char* fromEncoding,
		const char* toEncoding,
		size_t numThreads = 0) noexcept;

	/**
	 * @brief Parallel batch encoding conversion (output parameter version)
	 * @param inputs Input string list
	 * @param fromEncoding Source encoding name
	 * @param toEncoding Target encoding name
	 * @param outputs Output string vector (will be resized)
	 * @param numThreads Number of threads to use (0 = auto-detect)
	 * @return true if all conversions succeeded, false if any failed
	 * @note Uses multi-threading for improved performance on large batches
	 */
	bool ConvertEncodingBatchParallel(
		const std::vector<std::string>& inputs,
		const char* fromEncoding,
		const char* toEncoding,
		std::vector<std::string>& outputs,
		size_t numThreads = 0) noexcept;

	//---------------------------------------------------------------------------
	// Pool Statistics @{
	//---------------------------------------------------------------------------
		/**
		 * @brief Get statistics about the internal buffer pool and iconv cache.
		 * @return Pool statistics
		 * @struct PoolStats
		 */
		struct PoolStats {
			size_t                    active_buffers;  // StringBufferPool active buffer count
			size_t                 total_conversions;  // Total conversion count
			size_t                        cache_hits;  // Buffer pool cache hit count
			double                          hit_rate;  // Buffer pool hit rate
			size_t                  iconv_cache_size;  // iconv descriptor cache size
			size_t                  iconv_cache_hits;  // iconv cache hit count
			size_t                iconv_cache_misses;  // iconv cache miss count
			size_t             iconv_cache_evictions;  // iconv cache eviction count
			double              iconv_cache_hit_rate;  // iconv cache hit rate
			double               iconv_avg_hit_count;  // iconv average hit count
		};
		PoolStats GetPoolStatistics() const;
	//---------------------------------------------------------------------------
	// @} End of Pool Statistics
	//---------------------------------------------------------------------------
private:

	//----------------------------------------------------------------------------------------------------------------------
	// Private members @{
	//----------------------------------------------------------------------------------------------------------------------
	static const std::unordered_map<std::uint16_t,EncodingInfo>  m_encodingMap;                /*!< Encoding map           */
	static const std::unordered_map<std::string,std::uint16_t>   m_encodingToCodePageMap;      /*!< Iconv code page map    */

	// Concurrent LRU-like cache for iconv descriptors using parallel-hashmap
	struct IconvCacheEntry {
		IconvSharedPtr                         descriptor;
		mutable std::atomic<uint64_t>  last_used{0};     // 最后使用时间戳
		mutable std::atomic<uint32_t>  hit_count{0};     // 命中次数

		IconvCacheEntry() = default;

		IconvCacheEntry(IconvSharedPtr desc) : descriptor(std::move(desc)) {
			last_used.store(GetCurrentTimestamp(), std::memory_order_relaxed);
		}

		// 复制构造函数
		IconvCacheEntry(const IconvCacheEntry& other) : descriptor(other.descriptor) {
			last_used.store(other.last_used.load(), std::memory_order_relaxed);
			hit_count.store(other.hit_count.load(), std::memory_order_relaxed);
		}

		// 移动构造函数
		IconvCacheEntry(IconvCacheEntry&& other) noexcept : descriptor(std::move(other.descriptor)) {
			last_used.store(other.last_used.load(), std::memory_order_relaxed);
			hit_count.store(other.hit_count.load(), std::memory_order_relaxed);
		}

		// 复制赋值运算符
		IconvCacheEntry& operator=(const IconvCacheEntry& other) {
			if (this != &other) {
				descriptor = other.descriptor;
				last_used.store(other.last_used.load(), std::memory_order_relaxed);
				hit_count.store(other.hit_count.load(), std::memory_order_relaxed);
			}
			return *this;
		}

		// 移动赋值运算符
		IconvCacheEntry& operator=(IconvCacheEntry&& other) noexcept {
			if (this != &other) {
				descriptor = std::move(other.descriptor);
				last_used.store(other.last_used.load(), std::memory_order_relaxed);
				hit_count.store(other.hit_count.load(), std::memory_order_relaxed);
			}
			return *this;
		}

		static uint64_t GetCurrentTimestamp() noexcept {
			return static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
		}

		void UpdateAccess() const noexcept {
			last_used.store(GetCurrentTimestamp(), std::memory_order_relaxed);
			hit_count.fetch_add(1, std::memory_order_relaxed);
		}
	};

	// Concurrent parallel hash map for iconv descriptor cache (thread-safe sharded locking)
	// Using uint64_t keys (pre-computed hash) instead of std::string for:
	// - No string allocation/copy on each lookup
	// - Faster hash computation (identity hash)
	// - Reduced memory usage per entry
	mutable phmap::parallel_flat_hash_map<uint64_t, IconvCacheEntry,
		phmap::priv::hash_default_hash<uint64_t>,
		phmap::priv::hash_default_eq<uint64_t>,
		phmap::priv::Allocator<phmap::priv::Pair<const uint64_t, IconvCacheEntry>>,
		4,  // 4-way parallel (16 submaps for better concurrency)
		std::mutex> m_iconvDescriptorCacheMap;    /*!< Concurrent iconv descriptor cache with LRU */
	static constexpr size_t                                      MAX_CACHE_SIZE = 128;         /*!< Increased cache size for better hit rate */
	mutable std::atomic<uint64_t>                                m_cacheHitCount{0};           /*!< Cache hit statistics */
	mutable std::atomic<uint64_t>                                m_cacheMissCount{0};          /*!< Cache miss statistics */
	mutable std::atomic<uint64_t>                                m_cacheEvictionCount{0};      /*!< Cache eviction statistics */
	static const  std::string                                    m_encodingNames[];            /*!< Encoding map           */
	static std::string                                           m_defaultEncoding;            /*!< Current encoding       */
	// 高性能字符串缓冲池
	mutable StringBufferPool                                     m_stringBufferPool;           /*!< String buffer pool for fast conversions */
	// 性能统计（调试和优化用）
	mutable std::atomic<size_t>                                  m_totalConversions{0};        /*!< Total conversion count */
	mutable std::atomic<size_t>                                  m_poolCacheHits{0};           /*!< Pool cache hit count   */
	mutable std::atomic<ApiLayerMode>                            m_apiLayerMode{ApiLayerMode::Convenience}; /*!< API layer mode */
	
#if UNICONV_NO_THREAD_LOCAL
	// When thread_local is disabled (e.g., in DLL builds), use instance member with mutex protection
	struct InstanceCache {
		mutable std::mutex mutex;
		ThreadLocalCache cache;
	};
	mutable InstanceCache                                        m_instanceCache;              /*!< Instance-level cache with mutex protection (non-thread-local) */
#else
	// Thread-local cache instance for improved multi-threaded performance
	static thread_local ThreadLocalCache                         t_cache;                      /*!< Thread-local cache for iconv descriptors and temp buffers */
#endif
	//----------------------------------------------------------------------------------------------------------------------
	/// @} ! Private members
	//----------------------------------------------------------------------------------------------------------------------

private:

	//----------------------------------------------------------------------------------------------------------------------
	// === High-Performance Internal Methods ===
	//----------------------------------------------------------------------------------------------------------------------

	/**
	 * @brief 智能估算输出缓冲区大小
	 * @param input_size 输入数据大小
	 * @param from_encoding 源编码
	 * @param to_encoding 目标编码
	 * @return 估算的输出大小
	 */
	static size_t EstimateOutputSize(size_t input_size, const char* from_encoding, const char* to_encoding) noexcept;
	static size_t EstimateOutputSizeById(size_t input_size, uint8_t from_id, uint8_t to_id) noexcept;

	/**
	 * @brief 快速检查编码名称是否有效
	 * @param encoding 编码名称
	 * @return 如果编码名称有效则返回true
	 */
	static bool IsValidEncodingName(const char* encoding) noexcept;

	/**
	 * @brief 获取编码的字节倍数系数
	 * @param encoding 编码名称
	 * @return 最大字节倍数
	 */
	static constexpr int GetEncodingMultiplier(const char* encoding) noexcept;

	/**
	 * @brief 内部高性能转换实现
	 * @param input 输入数据
	 * @param fromEncoding 源编码
	 * @param toEncoding 目标编码
	 * @param buffer_lease 缓冲区租用器
	 * @param estimated_size 预估大小
	 * @return 转换结果
	 */
	UNICONV_HOT UNICONV_FLATTEN StringResult ConvertEncodingInternal(const std::string& input,const char* fromEncoding,const char* toEncoding,StringBufferPool::BufferLease& buffer_lease,size_t estimated_size) noexcept;

	/**
	 * @brief Get the iconv descriptor.
	 * @param fromcode The source encoding.
	 * @param tocode The target encoding.
	 * @return The iconv descriptor as an IconvSharedPtr.
	 */
	UNICONV_HOT IconvSharedPtr                GetIconvDescriptor(const char* fromcode, const char* tocode);
	void                                      EvictLRUCacheEntries();
	void                                      CleanupIconvCache();

	std::pair<BomEncoding, std::string_view>  DetectAndRemoveBom(const std::string_view& data);
	std::pair<BomEncoding, std::wstring_view> DetectAndRemoveBom(const std::wstring_view& data);

	/**
	 * @brief Type-safe conversion helper: Convert character string to byte string
	 * @tparam CharT Character type (char16_t, char32_t, wchar_t)
	 * @param input Input character string
	 * @return Byte string representation
	 * @details Uses memcpy for safe byte-level copy, avoiding reinterpret_cast issues
	 */
	template<typename CharT>
	static std::string ToByteString(const std::basic_string<CharT>& input) {
		static_assert(sizeof(CharT) >= 1, "Character type must be at least 1 byte");
		
		std::string result;
		const size_t byte_size = input.size() * sizeof(CharT);
		result.resize(byte_size);
		
		if (!input.empty()) {
			std::memcpy(result.data(), input.data(), byte_size);
		}
		
		return result;
	}

	/**
	 * @brief Type-safe conversion helper: Convert byte string to character string
	 * @tparam CharT Target character type (char16_t, char32_t, wchar_t)
	 * @param bytes Input byte string
	 * @return Character string or empty on size mismatch
	 * @throws std::invalid_argument if byte size is not aligned to CharT size
	 * @details Uses memcpy for safe byte-level copy with alignment validation
	 */
	template<typename CharT>
	static std::basic_string<CharT> FromByteString(const std::string& bytes) {
		static_assert(sizeof(CharT) >= 1, "Character type must be at least 1 byte");
		
		// Validate alignment
		if (bytes.size() % sizeof(CharT) != 0) {
			return std::basic_string<CharT>{};  // Return empty on misalignment
		}
		
		std::basic_string<CharT> result;
		const size_t char_count = bytes.size() / sizeof(CharT);
		result.resize(char_count);
		
		if (!bytes.empty()) {
			std::memcpy(result.data(), bytes.data(), bytes.size());
		}
		
		return result;
	}

	/**
	 * @brief Safe reinterpret with alignment check
	 * @tparam To Target type
	 * @tparam From Source type
	 * @param ptr Source pointer
	 * @param count Number of elements
	 * @return Target pointer or nullptr if misaligned
	 */
	template<typename To, typename From>
	static const To* SafeReinterpret(const From* ptr, size_t count) {
		if (!ptr || count == 0) return nullptr;
		
		// Check alignment
		if (reinterpret_cast<uintptr_t>(ptr) % alignof(To) != 0) {
			return nullptr;  // Misaligned
		}
		
		// Check size
		if ((count * sizeof(From)) % sizeof(To) != 0) {
			return nullptr;  // Size mismatch
		}
		
		return reinterpret_cast<const To*>(ptr);
	}

public:
	/**
	 * @brief Default constructor - creates a new UniConv instance
	 * @details Allows creating multiple independent UniConv instances.
	 * Each instance has its own iconv descriptor cache and configuration.
	 * 
	 * Example (stack allocation):
	 * @code
	 * UniConv converter;
	 * auto result = converter.ConvertEncodingFast("hello", "UTF-8", "UTF-16LE");
	 * @endcode
	 * 
	 * @note For heap allocation with automatic cleanup, use Create() method.
	 * @see Create()
	 */
	UniConv() { }

	/**
	 * @brief Factory method to create a new UniConv instance
	 * @return std::unique_ptr<UniConv> A new UniConv instance wrapped in unique_ptr
	 * @details Provides explicit instance creation with RAII semantics.
	 * This is the recommended way to create instances with automatic cleanup.
	 * 
	 * Example (recommended):
	 * @code
	 * auto converter = UniConv::Create();
	 * auto result = converter->ConvertEncodingFast("hello", "UTF-8", "UTF-16LE");
	 * @endcode
	 * 
	 * Benefits:
	 * - Automatic memory management via unique_ptr
	 * - Each instance is independent with its own cache
	 * - Better testability and flexibility
	 * - Thread-safe when each thread has its own instance
	 * 
	 * @note Each instance maintains its own internal state and caches.
	 */
	static std::unique_ptr<UniConv> Create() {
		return std::unique_ptr<UniConv>(new UniConv());
	}

	/**
	 * @brief Get a thread-local UniConv instance (zero creation overhead after first call)
	 * @return Reference to a thread-local UniConv instance
	 * @details Each thread gets its own instance, initialized lazily on first access.
	 * Subsequent calls within the same thread return immediately (~0ns).
	 *
	 * Example:
	 * @code
	 * auto& conv = UniConv::ThreadLocal();
	 * auto result = conv.ConvertEncodingFast("hello", "UTF-8", "UTF-16LE");
	 * @endcode
	 *
	 * @note The instance lifetime is tied to the thread. Do not store the reference
	 *       across thread boundaries. For cross-thread sharing, use Create() instead.
	 */
	static UniConv& ThreadLocal() noexcept {
		thread_local UniConv instance;
		return instance;
	}

private:
	// Delete copy constructor and assignment operator to prevent accidental copying
	UniConv(const UniConv&) = delete;
	UniConv& operator=(const UniConv&) = delete;
};

#endif // UNICONV_UNICONV_H_INCLUDED

