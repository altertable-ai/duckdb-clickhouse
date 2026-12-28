#pragma once

#include "duckdb/common/common.hpp"
#include "duckdb/common/identifier.hpp"
#include "duckdb/common/optional_idx.hpp"
#include "duckdb/common/types/value.hpp"

namespace duckdb {
class ClientContext;

class ClickhouseUtils {
public:
	//! Quotes an identifier with backticks, escaping backslashes and backticks
	static string QuoteIdentifier(const string &identifier);
	static string QuoteIdentifier(const Identifier &identifier) {
		return QuoteIdentifier(identifier.GetIdentifierName());
	}
	//! `database`.`table`, both quoted with QuoteIdentifier()
	static string QualifiedName(const string &database, const string &table);
	static string QualifiedName(const Identifier &database, const Identifier &table) {
		return QualifiedName(database.GetIdentifierName(), table.GetIdentifierName());
	}
	static string QualifiedName(const Identifier &database, const string &table) {
		return QualifiedName(database.GetIdentifierName(), table);
	}
	static string QualifiedName(const string &database, const Identifier &table) {
		return QualifiedName(database, table.GetIdentifierName());
	}
	//! Quotes a string literal with single quotes, escaping backslashes and single quotes
	static string QuoteLiteral(const string &literal);
	static string QuoteLiteral(const Identifier &literal) {
		return QuoteLiteral(literal.GetIdentifierName());
	}
	//! Removes trailing whitespace and semicolons, which the native protocol does not accept
	static string StripTrailingSemicolons(string sql);
	//! The current value of the extension setting `name`; its registered default when it was SET to NULL. Never NULL
	static Value GetSetting(ClientContext &context, const Identifier &name);
	//! Decimal digits of a second in the int64 ticks of a DuckDB TIMESTAMP type; invalid for any other type
	static optional_idx TimestampPrecision(const LogicalType &type);
	//! 10^exponent (exponent <= 18)
	static int64_t PowerOfTen(idx_t exponent);
	//! Rescales ticks between decimal precisions, flooring when precision is lost
	static int64_t ScaleTicks(int64_t ticks, idx_t from_precision, idx_t to_precision);
};

} // namespace duckdb
