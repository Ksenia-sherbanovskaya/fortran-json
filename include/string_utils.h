#pragma once
#include <string>
#include <vector>
#include <utility>

struct norm{
    std::string orig,low;

};

struct oneOperation{
    int line = 0;
    int endline =0;
    std::string flag;
    std::string text;

};

struct stats{
    int total = 0;
    int blank=0;
    int comment =0;
    int directiv =0;

};
norm normalize(const std::string& s);
std::string lower(std::string s);
std::string ltrim(const std::string& s);
std::string rtrim(const std::string& s);
std::string trim(const std::string& s);

bool stringStartWith(const std::string& s, const std::string& p);
size_t closing_parentheses(const std::string& s, size_t open);

std::vector<std::pair<size_t,size_t>> splitTop(
    const std::string& s,
    size_t b,
    size_t e,
    char sep
);
std::vector<std::string> splitSemis(const std::string& s);
bool isAassignment(const std::string& s);

std::string stripComment(const std::string& s);

std::vector<oneOperation> readFree(const std::vector<std::string>& L, stats& st);

std::vector<oneOperation> readFixed(const std::vector<std::string>& L, stats& st, bool col72);
