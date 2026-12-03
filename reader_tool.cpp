#include<iostream>
#include<string>
#include<stdexcept>
#include<charconv>
#include<cstdlib>

#include "reader_tool.hpp"

namespace readTool {

    /*****************************************************************************
     * Name        : field
     * Description : read the content by trim valid length;
     * Parameters  :
     * Name                           |Da|Unit|Description
     * std::string_view line           I  N/A  string to read
     * int  start                      I  N/A  the start position of string
     * int  end                        I  N/A  the end position of string
     * Returned value (string)         O  N/A  Return the content of characters
     *                                 1 - > the string[0]
     *****************************************************************************/
    std::string field(std::string_view line, int start, int end){
        int length_s = line.size();
        if(line.empty() || start<1 || start>length_s || end<start){
            throw std::out_of_range("the got range is invalid!");
        }

        // get the actual length;
        int vaild_end = end>length_s? length_s : end;
        int vaild_len = vaild_end - start + 1;

        std::string result = static_cast<std::string>(line.substr(start-1,vaild_len));
        return result;
    }

    /*****************************************************************************
     * Name        : trim
     * Description : trim the space of the line's begin and end;
     * Parameters  :
     * Name                           |Da|Unit|Description
     * std::string_view line           I  N/A  string to trim
     * Returned value (string)         O  N/A  Return the content which is stripped the space of begin and end; 
     * 
     *****************************************************************************/
    std::string trim(std::string_view line){
        if(line.empty()){
            return std::string();   // 空串时 size()-1 会下溢,必须提前返回;
        }

        std::size_t start = 0;
        while(start<line.size() && std::isspace((static_cast<unsigned char>(line[start])))){
            start++;
        } 

        std::size_t end = line.size() - 1;
        while(end>start && std::isspace((static_cast<unsigned char>(line[end])))){
            end--;
        }
        
        return static_cast<std::string>(line.substr(start,end-start+1));
    }

    /*****************************************************************************
     * Name        : readInt
     * Description : the number part of a line;
     * Parameters  :
     * Name                           |Da|Unit|Description
     * std::string_view line           I  N/A  string to read
     * int  start                      I  N/A  the start position of string
     * int  end                        I  N/A  the end position of string
     * Returned value (int)            O  N/A  Return the numeric value of line
     *
     *****************************************************************************/
    int readInt(std::string_view line, int start, int end){
        std::string words = trim(field(line, start, end));
        if(words.empty()){
            throw std::invalid_argument("empty integer field");
        }

        for(char &c:words){
            if(c=='D' || c=='d'){
                c = 'e';
            }
        }

        int number = 0;
        auto start_ptr = words.data();
        auto end_ptr = words.data() + words.size();
        auto result = std::from_chars(start_ptr, end_ptr, number);

        // if conversion is fail
        if(result.ec!=std::errc{} || result.ptr != end_ptr){
            throw std::invalid_argument("invalid integer field: " + words);
        }

        return number;
    }

    /*****************************************************************************
     * Name        : readDouble
     * Description : the float value of a line;
     * Parameters  :
     * Name                           |Da|Unit|Description
     * std::string_view line           I  N/A  string to read
     * int  start                      I  N/A  the start position of string
     * int  end                        I  N/A  the end position of string
     * Returned value (double)            O  N/A  Return the float value of line
     *
     *****************************************************************************/
    double readDouble(std::string_view line, int start, int end){
        std::string words = trim(field(line, start, end));
        if(words.empty()){
            throw std::invalid_argument("empty floating-point field");
        }

        for(char &c:words){
            if(c=='D' || c=='d'){
                c = 'e';
            }
        }

        char* endPtr = nullptr;
        const double value = std::strtod(words.c_str(), &endPtr);

        // if conversion is fail
        if(endPtr == words.c_str() || *endPtr != '\0'){
            throw std::invalid_argument("invalid floating-point field: " + words);
        }

        return value;
    }

    /*****************************************************************************
     * Name        : readText
     * Description : read the content by trimming space;
     * Parameters  :
     * Name                           |Da|Unit|Description
     * std::string_view line           I  N/A  string to read
     * int  start                      I  N/A  the start position of string
     * int  end                        I  N/A  the end position of string
     * Returned value (string)         O  N/A  Return the trim content of characters
     *                                 1 - > the string[0]
     *****************************************************************************/
    std::string readText(std::string_view line, int start, int end){
        return trim(field(line, start, end));
    }

}