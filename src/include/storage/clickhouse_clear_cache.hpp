#pragma once

#include "duckdb/function/table_function.hpp"

namespace duckdb {

//! clickhouse_clear_cache(): drops the cached databases, tables and columns of every attached ClickHouse database
class ClickhouseClearCacheFunction : public TableFunction {
public:
	ClickhouseClearCacheFunction();
};

} // namespace duckdb
