#include <fstream>
#include <iostream>
#include <string>

#include "DialogApplication.h"
#include "DialogOptions.h"
#include "JsonInput.h"
#include "JsonOutput.h"

namespace {

bool ParseOptions(int count, char** arguments, DialogOptions& options,
	std::string& error) {
	const std::string first = count > 1 ? arguments[1] : "";
	if (first != "--jsonfile" && first.rfind("--jsonfile=", 0) != 0)
		return ParseDialogOptions(count, arguments, options, error);

	const bool separate = first == "--jsonfile";
	if (count != (separate ? 3 : 2)) {
		error = "--jsonfile requires one path and cannot be combined with other arguments";
		return false;
	}
	const std::string path = separate ? arguments[2] : first.substr(11);
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		error = "cannot open JSON file: " + path;
		return false;
	}
	std::string input;
	char buffer[4096];
	while (file.read(buffer, sizeof(buffer)))
		input.append(buffer, sizeof(buffer));
	input.append(buffer, file.gcount());
	if (file.bad() || !file.eof()) {
		error = "cannot read JSON file: " + path;
		return false;
	}
	return ParseJsonOptions(input, options, error);
}
//---------------------------------------------------------------------------------------------------------------------------------//

} // namespace

int
main(int argumentCount, char** arguments)
{
	DialogOptions options;
	std::string error;
	if (!ParseOptions(argumentCount, arguments, options, error)) {
		std::cerr << "hdialog: " << error << "\n\n";
		PrintUsage(std::cerr, arguments[0]);
		return 64;
	}
	if (options.showHelp) {
		PrintUsage(std::cout, arguments[0]);
		return 0;
	}

	DialogApplication application(options);
	application.Run();
	if (application.Result() == 0 && options.jsonOutput) {
		std::cout << FormatJsonOutput(application.Fields(),
			!options.inputLabel.empty(), application.Input(),
			!options.checkboxLabel.empty(), application.CheckboxChecked(),
			!options.selectionItems.empty(), application.Selection(),
			options.filePicker || options.folderPicker,
			application.Path()) << '\n';
		return application.Result();
	}
	if (application.Result() == 0 && !options.inputLabel.empty())
		std::cout << application.Input() << '\n';
	if (application.Result() == 0) {
		for (const auto& field : application.Fields())
			std::cout << field.first << '=' << field.second << '\n';
	}
	if (application.Result() == 0 && !options.checkboxLabel.empty()) {
		std::cout << "checked="
			<< (application.CheckboxChecked() ? "true" : "false") << '\n';
	}
	if (application.Result() == 0 && !options.selectionItems.empty())
		std::cout << "selection=" << application.Selection() << '\n';
	if (application.Result() == 0
		&& (options.filePicker || options.folderPicker)) {
		std::cout << "path=" << application.Path() << '\n';
	}
	return application.Result();
}
//---------------------------------------------------------------------------------------------------------------------------------//
