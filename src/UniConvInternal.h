#ifndef UNICONV_INTERNAL_H_INCLUDED
#define UNICONV_INTERNAL_H_INCLUDED

#include <UniConv/UniConv.h>
#include <iconv.h>
#include <unordered_map>
#include <unordered_set>
#include <list>
#include <atomic>
#include <future>
#include <thread>
#include <queue>
#include <condition_variable>
#include <array>
#include <functional>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#elif defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#include <langinfo.h>
#include <locale.h>
#endif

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
    bool ParallelFor(size_t total_items, F&& task_func, size_t min_chunk_size = 1) {
        if (total_items == 0) return true;
        
        size_t num_threads = workers_.size();
        size_t chunk_size = (std::max)(min_chunk_size, (total_items + num_threads - 1) / num_threads);
        
        bool all_success = true;
        std::vector<std::future<void>> futures;
        try {
            futures.reserve((total_items + chunk_size - 1) / chunk_size);
            for (size_t start = 0; start < total_items; start += chunk_size) {
                size_t end = (std::min)(start + chunk_size, total_items);
                futures.emplace_back(Submit([&task_func, start, end]() {
                    task_func(start, end);
                }));
            }
        } catch (...) {
            all_success = false;
        }

        // get() waits for completion and propagates exceptions held by packaged_task.
        for (auto& future : futures) {
            try {
                future.get();
            } catch (...) {
                all_success = false;
            }
        }
        return all_success;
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
 * @details Shared by UniConv instances on the same thread, with at most 32
 * descriptors per thread. Descriptors are released on eviction or thread exit;
 * destroying an instance does not clear another instance's cached descriptors.
 */
struct ThreadLocalCache {
	// Iconv descriptor local cache (max 32 entries)
	static constexpr size_t LOCAL_CACHE_SIZE = 32;
	struct CacheKey {
		std::string from;
		std::string to;

		bool operator==(const CacheKey& other) const noexcept {
			return from == other.from && to == other.to;
		}
	};
	struct CacheKeyHash {
		size_t operator()(const CacheKey& key) const noexcept {
			const size_t from_hash = std::hash<std::string>{}(key.from);
			const size_t to_hash = std::hash<std::string>{}(key.to);
			return from_hash ^ (to_hash + static_cast<size_t>(0x9e3779b9) +
			                   (from_hash << 6) + (from_hash >> 2));
		}
	};
	
	// O(1) LRU cache implementation using list + unordered_map
	// - list maintains LRU order: front = oldest, back = most recently used
	// - map compares complete encoding names, so hash collisions cannot reuse
	//   a descriptor belonging to another encoding pair
	std::list<CacheKey> lru_order_;
	std::unordered_map<CacheKey, std::pair<IconvSharedPtr, std::list<CacheKey>::iterator>, CacheKeyHash> iconv_cache_;
	size_t eviction_count_ = 0;
	uint64_t total_hit_count_ = 0;
	
	// System encoding cache
	bool system_encoding_cached = false;
	std::string system_encoding;
	
	/**
	 * @brief Get or cache an iconv descriptor in thread-local storage
	 * @param fromcode Source encoding
	 * @param tocode Target encoding
	 * @return Cached or newly created iconv descriptor
	 * 
	 * Time complexity: O(1) average for all operations
	 * Cache keys retain both encoding names so a hash collision cannot cause
	 * descriptor reuse for a different encoding pair.
	 */
	IconvSharedPtr GetOrCreateIconvDescriptor(const char* fromcode,
	                                          const char* tocode, bool* cache_hit = nullptr) {
		CacheKey key{fromcode ? fromcode : "", tocode ? tocode : ""};
		// Check if already in cache - O(1)
		auto it = iconv_cache_.find(key);
		if (it != iconv_cache_.end()) {
			++total_hit_count_;
			if (cache_hit) *cache_hit = true;
			// Move to back of LRU list (most recently used) - O(1)
			lru_order_.splice(lru_order_.end(), lru_order_, it->second.second);
			return it->second.first;
		}
		if (cache_hit) *cache_hit = false;
		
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

	size_t Size() const noexcept {
		return iconv_cache_.size();
	}

	size_t EvictionCount() const noexcept {
		return eviction_count_;
	}

	uint64_t TotalHitCount() const noexcept {
		return total_hit_count_;
	}
	
private:
	/**
	 * @brief Evict the oldest (least recently used) entry - O(1)
	 */
	void EvictOldest() {
		if (lru_order_.empty()) return;
		
		// Front of list is the oldest entry - O(1)
		CacheKey oldest_key = lru_order_.front();
		
		// Remove from cache map - O(1)
		iconv_cache_.erase(oldest_key);
		
		// Remove from LRU list - O(1)
		lru_order_.pop_front();
		++eviction_count_;
	}
};

struct UniConv::Impl {
    mutable std::atomic<uint64_t> cacheHitCount{0};
    mutable std::atomic<uint64_t> cacheMissCount{0};
    mutable StringBufferPool stringBufferPool;
    mutable std::atomic<size_t> totalConversions{0};
    mutable std::atomic<size_t> poolCacheHits{0};
    mutable std::atomic<UniConv::ApiLayerMode> apiLayerMode{UniConv::ApiLayerMode::Convenience};
};

#endif
