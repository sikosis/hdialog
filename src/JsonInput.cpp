#include "JsonInput.h"

#include <fstream>
#include <string_view>

#include "DialogOptions.h"

namespace {

void SkipWhitespace(const std::string& input, size_t& position) {
	position = input.find_first_not_of(" \t\r\n", position);
	if (position == std::string::npos)
		position = input.size();
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool ReadHex(const std::string& input, size_t& position, unsigned& value) {
	value = 0;
	for (int index = 0; index < 4 && position < input.size(); index++) {
		const char digit = input[position++];
		value *= 16;
		if (digit >= '0' && digit <= '9')
			value += digit - '0';
		else if (digit >= 'a' && digit <= 'f')
			value += digit - 'a' + 10;
		else if (digit >= 'A' && digit <= 'F')
			value += digit - 'A' + 10;
		else
			return false;
		if (index == 3)
			return true;
	}
	return false;
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool ReadUnicode(const std::string& input, size_t& position, std::string& value) {
	unsigned code;
	if (!ReadHex(input, position, code) || code == 0)
		return false;
	if (code >= 0xd800 && code <= 0xdbff) {
		if (input.compare(position, 2, "\\u") != 0)
			return false;
		position += 2;
		unsigned low;
		if (!ReadHex(input, position, low) || low < 0xdc00 || low > 0xdfff)
			return false;
		code = 0x10000 + ((code - 0xd800) << 10) + (low - 0xdc00);
	} else if (code >= 0xdc00 && code <= 0xdfff)
		return false;

	if (code < 0x80) {
		value += static_cast<char>(code);
		return true;
	}
	const int shift = code < 0x800 ? 6 : code < 0x10000 ? 12 : 18;
	const unsigned prefix = shift == 6 ? 0xc0 : shift == 12 ? 0xe0 : 0xf0;
	value += static_cast<char>(prefix | (code >> shift));
	for (int offset = shift - 6; offset >= 0; offset -= 6)
		value += static_cast<char>(0x80 | ((code >> offset) & 0x3f));
	return true;
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool ReadString(const std::string& input, size_t& position, std::string& value) {
	if (position == input.size() || input[position++] != '"')
		return false;
	while (position < input.size()) {
		const unsigned char character = input[position++];
		if (character == '"')
			return true;
		if (character < 0x20)
			return false;
		if (character != '\\') {
			value += static_cast<char>(character);
			continue;
		}
		if (position == input.size())
			return false;
		switch (input[position++]) {
			case '"': value += '"'; break;
			case '\\': value += '\\'; break;
			case '/': value += '/'; break;
			case 'b': value += '\b'; break;
			case 'f': value += '\f'; break;
			case 'n': value += '\n'; break;
			case 'r': value += '\r'; break;
			case 't': value += '\t'; break;
			case 'u':
				if (!ReadUnicode(input, position, value))
					return false;
				break;
			default: return false;
		}
	}
	return false;
}
//---------------------------------------------------------------------------------------------------------------------------------//

} // namespace

bool DecodeJsonArguments(const std::string& input, std::vector<std::string>& arguments,
	std::string& error) {
	size_t position = 0;
	SkipWhitespace(input, position);
	error = "JSON input must be an array of argument strings without NUL characters";
	if (position == input.size() || input[position++] != '[')
		return false;
	SkipWhitespace(input, position);
	if (position < input.size() && input[position] != ']') {
		for (;;) {
			arguments.emplace_back();
			if (!ReadString(input, position, arguments.back()))
				return false;
			SkipWhitespace(input, position);
			if (position == input.size() || input[position] != ',')
				break;
			position++;
			SkipWhitespace(input, position);
		}
	}
	if (position == input.size() || input[position++] != ']')
		return false;
	SkipWhitespace(input, position);
	if (position != input.size())
		return false;

	error.clear();
	return true;
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool ParseJsonOptions(const std::string& input, DialogOptions& options,
	std::string& error) {
	std::vector<std::string> arguments = { "hdialog" };
	if (!DecodeJsonArguments(input, arguments, error))
		return false;

	std::vector<const char*> pointers;
	for (const std::string& argument : arguments)
		pointers.push_back(argument.c_str());
	error.clear();
	return ParseDialogOptions(static_cast<int>(pointers.size()), pointers.data(),
		options, error);
}
//---------------------------------------------------------------------------------------------------------------------------------//



bool ReadJsonArguments(const std::string& path, std::vector<std::string>& arguments,
	std::string& error) {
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
	return DecodeJsonArguments(input, arguments, error);
}
//---------------------------------------------------------------------------------------------------------------------------------//
