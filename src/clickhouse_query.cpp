#include "clickhouse_scanner.hpp"
#include "clickhouse_utils.hpp"
#include "duckdb/common/exception.hpp"
#include "duckdb/common/exception/binder_exception.hpp"
#include "duckdb/common/string_util.hpp"
#include "duckdb/common/unordered_set.hpp"
#include "storage/clickhouse_catalog.hpp"

namespace duckdb {

static bool IsIdentifierCharacter(char c) {
	return StringUtil::CharacterIsAlphaNumeric(c) || c == '_';
}

//! The start of the identifier ending at `end`, or `end` itself when the character before it is not part of
//! one
static idx_t IdentifierStart(const string &sql, idx_t end) {
	auto start = end;
	while (start > 0 && IsIdentifierCharacter(sql[start - 1])) {
		start--;
	}
	return start;
}

//! Whether sql ends in a `FORMAT <identifier>` clause. ClickHouse accepts FORMAT only on the outermost
//! query, and every query given to clickhouse_query is wrapped (in `DESCRIBE TABLE (...)` here, in a
//! subquery in ClickhouseScanFunction::BuildQuery), so such a query cannot be run at all -- rejecting it
//! with an explanation beats the bare SYNTAX_ERROR the server would otherwise report. Only a bare trailing
//! identifier counts, so the word inside a string literal (`SELECT 'FORMAT JSON'`, which ends in a quote)
//! or a function call (`SELECT format('{}', 1)`, which ends in a paren) is not mistaken for a clause.
static bool HasTrailingFormatClause(const string &sql) {
	auto format_name_start = IdentifierStart(sql, sql.size());
	if (format_name_start == sql.size() || format_name_start == 0) {
		return false;
	}
	auto keyword_end = format_name_start;
	while (keyword_end > 0 && StringUtil::CharacterIsSpace(sql[keyword_end - 1])) {
		keyword_end--;
	}
	if (keyword_end == format_name_start) {
		return false;
	}
	auto keyword_start = IdentifierStart(sql, keyword_end);
	return StringUtil::CIEquals(sql.substr(keyword_start, keyword_end - keyword_start), "FORMAT");
}

//! Unlike clickhouse_scan(), this needs no enable_external_access check: it can only reach the connection
//! pool of an already attached ClickHouse catalog, which ClickhouseAttach only creates when the setting
//! allows it.
static unique_ptr<FunctionData> ClickhouseQueryBind(ClientContext &context, TableFunctionBindInput &input,
                                                    vector<LogicalType> &return_types, vector<Identifier> &names) {
	if (input.inputs[0].IsNull() || input.inputs[1].IsNull()) {
		throw BinderException("Parameters to clickhouse_query cannot be NULL");
	}
	auto database_name = StringValue::Get(input.inputs[0]);
	auto &catalog = ClickhouseCatalog::GetAttachedDatabase(context, database_name, "clickhouse_query");

	auto result = make_uniq<ClickhouseScanBindData>();
	result->pool = catalog.GetConnectionPoolPtr();
	result->query = ClickhouseUtils::StripTrailingSemicolons(StringValue::Get(input.inputs[1]));
	if (result->query.empty()) {
		throw BinderException("clickhouse_query: the query cannot be empty");
	}
	if (HasTrailingFormatClause(result->query)) {
		throw BinderException("clickhouse_query: the query cannot end in a FORMAT clause -- it is wrapped in a "
		                      "subquery, where ClickHouse does not accept one. Remove the clause and let DuckDB "
		                      "format the result");
	}
	result->filter_pushdown = ClickhouseScanFunction::FilterPushdownEnabled(context);

	// DESCRIBE gives the result columns without running the query; the newlines keep a trailing line
	// comment in the query from commenting out the closing paren
	auto connection = result->pool->GetConnection();
	ClickhouseScanFunction::BindColumns(*result, connection->Query("DESCRIBE TABLE (\n" + result->query + "\n)"),
	                                    return_types, names);
	if (result->columns.empty()) {
		throw BinderException("clickhouse_query: the query does not return any columns");
	}
	unordered_set<string> seen_names;
	for (auto &column : result->columns) {
		if (!seen_names.insert(column.name).second) {
			throw BinderException("clickhouse_query: the query returns more than one column named \"%s\"; give "
			                      "its columns unique aliases",
			                      column.name);
		}
	}
	return std::move(result);
}

ClickhouseQueryFunction::ClickhouseQueryFunction()
    : TableFunction("clickhouse_query", {LogicalType::VARCHAR, LogicalType::VARCHAR}, nullptr, ClickhouseQueryBind) {
	ClickhouseScanFunction::SetScanCallbacks(*this);
}

} // namespace duckdb
