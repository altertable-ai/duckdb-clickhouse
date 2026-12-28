#include "storage/clickhouse_clear_cache.hpp"

#include "clickhouse_run_once.hpp"
#include "duckdb/main/attached_database.hpp"
#include "duckdb/main/database_manager.hpp"
#include "storage/clickhouse_catalog.hpp"

namespace duckdb {

static unique_ptr<FunctionData> ClearCacheBind(ClientContext &context, TableFunctionBindInput &input,
                                               vector<LogicalType> &return_types, vector<Identifier> &names) {
	return_types.push_back(LogicalType::BOOLEAN);
	names.emplace_back("Success");
	return make_uniq<TableFunctionData>();
}

static void ClearCacheFunction(ClientContext &context, TableFunctionInput &data_p, DataChunk &output) {
	if (!ClickhouseRunOnceState::IsFirstCall(data_p)) {
		return;
	}
	auto databases = DatabaseManager::Get(context).GetDatabases(context);
	for (auto &database : databases) {
		auto &catalog = database->GetCatalog();
		if (catalog.GetCatalogType() != ClickhouseCatalog::CATALOG_TYPE) {
			continue;
		}
		catalog.Cast<ClickhouseCatalog>().ClearCache();
	}
}

ClickhouseClearCacheFunction::ClickhouseClearCacheFunction()
    : TableFunction("clickhouse_clear_cache", {}, ClearCacheFunction, ClearCacheBind, ClickhouseRunOnceState::Init) {
}

} // namespace duckdb
