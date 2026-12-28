#pragma once

#include "clickhouse_types.hpp"
#include "duckdb/common/identifier.hpp"
#include "duckdb/common/optional_idx.hpp"
#include "duckdb/common/optional_ptr.hpp"
#include "duckdb/function/table_function.hpp"
#include "storage/clickhouse_connection_pool.hpp"

namespace duckdb {

struct ClickhouseScanBindData : public TableFunctionData {
	//! Pool of the attached catalog, or a private pool for clickhouse_scan() without ATTACH
	shared_ptr<ClickhouseConnectionPool> pool;
	//! The catalog entry backing this scan (attached tables only; null for clickhouse_scan() /
	//! clickhouse_query()). Required for get_table_entry so that LogicalGet::GetTable()
	//! resolves, which UPDATE/DELETE's binder needs before it will even consider planning a write.
	//! A raw pointer (not optional_ptr) so it stays dereferenceable to a non-const TableCatalogEntry&.
	TableCatalogEntry *table_entry = nullptr;
	//! Keeps table_entry alive for as long as this bind data does: the schema entry it belongs to, which
	//! owns the table set, which owns table_entry. clickhouse_clear_cache() drops the catalog's own
	//! reference to the schema, so without this one a plan bound before the clear (a PREPARE, a view, a
	//! cached plan) would be left with a dangling table_entry. Null for clickhouse_scan() /
	//! clickhouse_query(), which have no catalog entry to begin with.
	shared_ptr<CatalogEntry> lifetime;
	//! Scanned table (attached tables and clickhouse_scan)
	string database;
	string table;
	//! Wrapped query (clickhouse_query); when set, database/table are unused
	string query;
	vector<ClickhouseColumnInfo> columns;
	optional_idx approx_rows;
	//! ch_filter_pushdown at bind time
	bool filter_pushdown = true;
	//! Filled by ClickhouseOptimizer, e.g. " ORDER BY `n` DESC NULLS LAST" and " LIMIT 3"
	string order_by_clause;
	string limit_clause;
	//! SQL sent to ClickHouse for the latest execution of this bind (set in init_global). Mutable so
	//! to_string can surface it after EXPLAIN ANALYZE; DuckDB 2.0 dropped dynamic_to_string.
	mutable string last_sql;

	//! The table column `column_id`, if filters on it may be pushed into ClickHouse; null otherwise (virtual columns
	//! included)
	optional_ptr<const ClickhouseColumnInfo> GetFilterableColumn(column_t column_id) const;

	unique_ptr<FunctionData> Copy() const override;
	bool Equals(const FunctionData &other) const override;
};

class ClickhouseScanFunction : public TableFunction {
public:
	ClickhouseScanFunction();

	//! Installs the scan callbacks shared by clickhouse_scan and clickhouse_query
	static void SetScanCallbacks(TableFunction &function);
	//! The ClickHouse query for the projected columns, pushed-down filters and ORDER BY / LIMIT
	static string BuildQuery(const ClickhouseScanBindData &bind_data, const vector<column_t> &column_ids,
	                         optional_ptr<TableFilterSet> filters);
	//! Sets the columns of `bind_data`, and the matching return types and names, from the result of a query whose
	//! first two columns are the name and the ClickHouse type of each column
	static void BindColumns(ClickhouseScanBindData &bind_data, const vector<clickhouse::Block> &blocks,
	                        vector<LogicalType> &return_types, vector<Identifier> &names);
	static bool IsClickhouseScan(const Identifier &function_name);
	//! ch_filter_pushdown
	static bool FilterPushdownEnabled(ClientContext &context);
};

//! clickhouse_query('<attached database>', '<ClickHouse SQL>')
class ClickhouseQueryFunction : public TableFunction {
public:
	ClickhouseQueryFunction();
};

} // namespace duckdb
