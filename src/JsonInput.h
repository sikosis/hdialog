#ifndef HDIALOG_JSON_INPUT_H
#define HDIALOG_JSON_INPUT_H

#include <string>
#include <vector>

struct DialogOptions;

bool ReadJsonArguments(const std::string& path, std::vector<std::string>& arguments,
	std::string& error);
bool ParseJsonOptions(const std::string& input, DialogOptions& options,
	std::string& error);

#endif
