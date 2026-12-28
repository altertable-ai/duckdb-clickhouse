#include "clickhouse_utils.hpp"

#include "duckdb/common/string_util.hpp"
#include "duckdb/main/client_context.hpp"
#include "duckdb/main/config.hpp"

namespace duckdb {

static string QuoteWith(const string &text, char quote) {
	string result;
	result.reserve(text.size() + 2);
	result += quote;
	for (auto c : text) {
		if (c == '\\' || c == quote) {
			result += '\\';
		}
		result += c;
	}
	result += quote;
	return result;
}

string ClickhouseUtils::QuoteIdentifier(const string &identifier) {
	return QuoteWith(identifier, '`');
}

string ClickhouseUtils::QualifiedName(const string &database, const string &table) {
	return QuoteIdentifier(database) + "." + QuoteIdentifier(table);
}

string ClickhouseUtils::QuoteLiteral(const string &literal) {
	return QuoteWith(literal, '\'');
}

string ClickhouseUtils::StripTrailingSemicolons(string sql) {
	StringUtil::RTrim(sql);
	while (!sql.empty() && sql.back() == ';') {
		sql.pop_back();
		StringUtil::RTrim(sql);
	}
	return sql;
}

Value ClickhouseUtils::GetSetting(ClientContext &context, const Identifier &name) {
	Value value;
	context.TryGetCurrentSetting(name, value);
	if (value.IsNull()) {
		ExtensionOption option;
		DBConfig::GetConfig(context).TryGetExtensionOption(name, option);
		value = option.default_value;
	}
	return value;
}

optional_idx ClickhouseUtils::TimestampPrecision(const LogicalType &type) {
	switch (type.id()) {
	case LogicalTypeId::TIMESTAMP_SEC:
		return 0;
	case LogicalTypeId::TIMESTAMP_MS:
		return 3;
	case LogicalTypeId::TIMESTAMP:
	case LogicalTypeId::TIMESTAMP_TZ:
		return 6;
	case LogicalTypeId::TIMESTAMP_NS:
		return 9;
	default:
		return optional_idx();
	}
}

int64_t ClickhouseUtils::PowerOfTen(idx_t exponent) {
	int64_t result = 1;
	for (idx_t i = 0; i < exponent; i++) {
		result *= 10;
	}
	return result;
}

int64_t ClickhouseUtils::ScaleTicks(int64_t ticks, idx_t from_precision, idx_t to_precision) {
	if (from_precision == to_precision) {
		return ticks;
	}
	if (from_precision < to_precision) {
		return ticks * PowerOfTen(to_precision - from_precision);
	}
	auto divisor = PowerOfTen(from_precision - to_precision);
	auto result = ticks / divisor;
	if (ticks % divisor != 0 && ticks < 0) {
		result -= 1;
	}
	return result;
}

} // namespace duckdb
