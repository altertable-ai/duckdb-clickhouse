#pragma once

#include "duckdb/function/table_function.hpp"

namespace duckdb {

//! Global state of a table function that does all of its work in one call. The flag cannot live in the bind data,
//! which every EXECUTE of a prepared statement shares
struct ClickhouseRunOnceState : public GlobalTableFunctionState {
	static unique_ptr<GlobalTableFunctionState> Init(ClientContext &context, TableFunctionInitInput &input) {
		return make_uniq<ClickhouseRunOnceState>();
	}
	//! True for the first call of an execution only
	static bool IsFirstCall(TableFunctionInput &input) {
		auto &state = input.global_state->Cast<ClickhouseRunOnceState>();
		auto first = !state.called;
		state.called = true;
		return first;
	}

private:
	bool called = false;
};

} // namespace duckdb
