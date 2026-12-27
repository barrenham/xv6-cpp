module xv.fs:cache_api;

import :cache;
import :lru;

namespace xv::fs
{
using xv::fs::BlockCache;
using xv::fs::Buffer;
using xv::fs::BlockHandle;
using xv::fs::CacheStatistics;
using xv::fs::cache;
using xv::fs::initialize_cache;
using xv::fs::LruBlockCache;
}
