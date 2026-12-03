#ifndef READER_TOOL_HPP
#define READER_TOOL_HPP

#include<iostream>
#include<string>
#include<string_view>

namespace readTool {

    // read the content by trim valid length;
    std::string field(std::string_view line, int start, int end);
    // trim the space of the line's begin and end;
    std::string trim(std::string_view line);
    // read the integer value;
    int readInt(std::string_view line, int start, int end);
    // read the float value;
    double readDouble(std::string_view line, int start, int end);
    // read the text;
    std::string readText(std::string_view line, int start, int end);

}

#endif
