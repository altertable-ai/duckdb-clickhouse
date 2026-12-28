#include "storage/clickhouse_connection_pool.hpp"

#include "clickhouse_utils.hpp"
#include "duckdb/common/exception.hpp"

namespace duckdb {

ClickhouseConnectionPool::ClickhouseConnectionPool(ClickhouseConnectionConfig config_p, ClickhouseTimeouts timeouts_p,
                                                   dbconnector::pool::ConnectionPoolConfig pool_config)
    : dbconnector::pool::ConnectionPool<ClickhouseConnection>(pool_config), config(std::move(config_p)),
      timeouts(timeouts_p) {
}

ClickhousePoolConnection ClickhouseConnectionPool::GetConnection() {
	return Acquire();
}

std::unique_ptr<ClickhouseConnection> ClickhouseConnectionPool::CreateNewConnection() {
	return ClickhouseConnection::Open(config, timeouts);
}

bool ClickhouseConnectionPool::CheckConnectionHealthy(ClickhouseConnection &connection) {
	return connection.IsHealthy();
}

void ClickhouseConnectionPool::ResetConnection(ClickhouseConnection &connection) {
	// nothing to reset: a healthy connection is idle, and queries leave no session state behind
}

bool ClickhouseConnectionPool::TryRecoverConnection(ClickhouseConnection &connection) {
	connection.Cancel();
	return connection.IsHealthy();
}

dbconnector::pool::ConnectionPoolConfig ClickhouseConnectionPool::PoolConfigFromContext(ClientContext &context) {
	dbconnector::pool::ConnectionPoolConfig result;
	auto acquire_mode = ClickhouseUtils::GetSetting(context, "ch_pool_acquire_mode").ToString();
	try {
		result.acquire_mode = dbconnector::pool::AcquireModeHelpers::FromString(acquire_mode);
	} catch (std::exception &ex) {
		throw InvalidInputException("Invalid ch_pool_acquire_mode \"%s\": expected force, wait or try", acquire_mode);
	}
	result.max_connections = ClickhouseUtils::GetSetting(context, "ch_pool_max_connections").GetValue<uint64_t>();
	result.wait_timeout_millis =
	    ClickhouseUtils::GetSetting(context, "ch_pool_wait_timeout_millis").GetValue<uint64_t>();
	result.idle_timeout_millis =
	    ClickhouseUtils::GetSetting(context, "ch_pool_idle_timeout_millis").GetValue<uint64_t>();
	return result;
}

} // namespace duckdb
