add_subdirectory(storage)

add_library(
  clickhouse_ext OBJECT
  clickhouse_connection.cpp
  clickhouse_connection_config.cpp
  clickhouse_conversion.cpp
  clickhouse_ddl_types.cpp
  clickhouse_error_codes.cpp
  clickhouse_execute.cpp
  clickhouse_expression.cpp
  clickhouse_filter_pushdown.cpp
  clickhouse_query.cpp
  clickhouse_scanner.cpp
  clickhouse_scanner_extension.cpp
  clickhouse_secrets.cpp
  clickhouse_type_mapping_function.cpp
  clickhouse_types.cpp
  clickhouse_utils.cpp
  clickhouse_writer.cpp)

set(ALL_OBJECT_FILES
    ${ALL_OBJECT_FILES} $<TARGET_OBJECTS:clickhouse_ext>
    PARENT_SCOPE)
