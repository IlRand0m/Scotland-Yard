#pragma once
#include <optional>

#include "TableData.h"
#include "TableWriter.h"


class ProbeResult {
public:
	std::optional<TableData> data;
	TableWriter writer;
};
