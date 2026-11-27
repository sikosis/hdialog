#ifndef HDIALOG_JSON_INPUT_H
#define HDIALOG_JSON_INPUT_H

#include <string>

struct DialogOptions;

bool ParseJsonOptions(const std::string& input, DialogOptions& options,
	std::string& error);

#endif
