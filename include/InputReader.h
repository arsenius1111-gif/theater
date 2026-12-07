#ifndef THEATER_INPUT_READER_H
#define THEATER_INPUT_READER_H

#include <string_view>

namespace InputReader {

bool readInteger(int& value, std::string_view context);

}

#endif