#include "string_utils.h"
#include <cctype>
#include <algorithm>

std::string lower(std::string s){
    for (auto& x : s)
    x =(char)std::tolower((unsigned char)x);
    return s;
}
std:: string ltrim(const std::string& s){
    size_t b  = 0;
    while(b<s.size() && std::isspace((unsigned char)s[b]))b++;
    return s.substr(b);

}

std::string rtrim(const std::string& s){
    size_t x = s.size();
    while (x>0 && std::isspace((unsigned char)s[x-1]))x--;
    return s.substr(0,x);
}

std:: string trim(const std::string& s){
    return ltrim(rtrim(s));
}

bool stringStartWith(const std::string& s, const std::string& p){
    if(p.size()>s.size()) return false;
    return s.compare(0,p.size(),p) == 0;
}

size_t closing_parentheses(const std:: string& s, size_t open){
    int d = 0;
    for (size_t i = open; i<s.size(); ++i){
        if (s[i] == '(') d++;
        else if (s[i] == ')'){
            if (--d == 0) return i;
        }
    }
    return std::string::npos;
}
std::vector<std::pair<size_t,size_t>> splitTop(
    const std::string& s, size_t b, size_t e, char sep

){
    std:: vector<std::pair<size_t,size_t>> r;
    int d =0;
    size_t st = b;
    for (size_t i =b; i<e; ++i){
        char c = s[i];
        if (c == '(' || c == '[') d++ ;
        else if (c == ')' || c == ']') d-- ; 
        else if (c == sep && d == 0){
            r.push_back({st,i});
            st = i +1;

        }

    }
    r.push_back({st,e});
    return r;
}

// Убрать комментарий с конца строки.
std::string stripComment(const std::string& s) {
    char q = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (q) {
            if (c == q) q = 0;
        } else if (c == '\'' || c == '"') {
            q = c;
        } else if (c == '!') {
            return s.substr(0, i);
        }
    }
    return s;
}


std::vector<std::string> splitSemis(const std::string& s) {
    std::vector<std::string> r;
    std::string cur;
    char q = 0;
    for (char c : s) {
        if (q) {
            cur += c;
            if (c == q) q = 0;
        } else if (c == '\'' || c == '"') {
            q = c;
            cur += c;
        } else if (c == ';') {
            r.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    r.push_back(cur);
    return r;
}


norm normalize(const std::string& s) {
    norm n;
    char q = 0;
    bool prevSpace = true;

    for (char c : s) {
        if (q) {
            n.orig += c;
            n.low += (c == q ? c : '_');
            if (c == q) q = 0;
            continue;
        }
        if (c == '\'' || c == '"') {
            q = c;
            n.orig += c;
            n.low += c;
            prevSpace = false;
            continue;
        }
        if (std::isspace((unsigned char)c)) {
            if (!prevSpace) {
                n.orig += ' ';
                n.low += ' ';
            }
            prevSpace = true;
            continue;
        }
        n.orig += c;
        n.low += (char)std::tolower((unsigned char)c);
        prevSpace = false;
    }
    while (!n.low.empty() && n.low.back() == ' ') {
        n.low.pop_back();
        n.orig.pop_back();
    }
    return n;
}



bool isAassignment(const std::string& s) {
    int d = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '(' || c == '[') d++;
        else if (c == ')' || c == ']') d--;

                else if (c == '=' && d == 0) {
            char p  = i ? s[i - 1] : 0;
            char nx = i + 1 < s.size() ? s[i + 1] : 0;
            if (nx == '=') { i++; continue; }
            if (p == '=') continue;
            if (p == '<' && i >= 2 && s[i - 2] == '<') return true;
            if (p == '>' && i >= 2 && s[i - 2] == '>') return true;
            if (p == '<' || p == '>' || p == '/') continue;
            return true;
        }
    }
    return false;
}




std::vector<oneOperation> readFree(const std::vector<std::string>& L, stats& st) {
    std::vector<oneOperation> out;
    size_t n = L.size();

    for (size_t i = 0; i < n; ++i) {
        const std::string& ln = L[i];
        st.total++;

        std::string tr = trim(ln);
        if (tr.empty()) { st.blank++; continue; }
        if (tr[0] == '!') { st.comment++; continue; }
        if (ln[0] == '#') { st.directiv++; continue; }

        int start = (int)i + 1;
        std::string cur = rtrim(stripComment(ln));

        while (!cur.empty() && cur.back() == '&') {
            cur.pop_back();
            size_t j = i + 1;
            while (j < n) {
                std::string t = trim(L[j]);
                if (t.empty()) { st.total++; st.blank++; j++; continue; }
                if (t[0] == '!') { st.total++; st.comment++; j++; continue; }
                break;
            }
            if (j >= n) break;
            st.total++;
            i = j;
            std::string nx = ltrim(stripComment(L[j]));
            if (!nx.empty() && nx[0] == '&') nx.erase(0, 1);
            cur = rtrim(cur + nx);
        }

        int end = (int)i + 1;
        for (auto& part : splitSemis(cur)) {
            if (!trim(part).empty()) {
                out.push_back({start, end, " ", part});
            }
        }
    }
    return out;
}

std::vector<oneOperation> readFixed(const std::vector<std::string>& L, stats& st, bool col72) {
    std::vector<oneOperation> out;
    oneOperation cur;
    bool active = false;

    auto flush = [&]() {
        if (!active) return;
        if (!trim(cur.text).empty()) {
            for (auto& p : splitSemis(cur.text)) {
                if (!trim(p).empty()) {
                    oneOperation r = cur;
                    r.text = p;
                    out.push_back(r);
                }
            }
        }
        active = false;
    };

    for (size_t i = 0; i < L.size(); ++i) {
        const std::string& ln = L[i];
        st.total++;

        if (trim(ln).empty()) { st.blank++; continue; }

        char c = ln[0];
        if (c == 'c' || c == 'C' || c == '*' || c == '!' || c == 'd' || c == 'D') {
            st.comment++;
            continue;
        }
        if (c == '#') { st.directiv++; continue; }

        std::string f = ln;
        if (col72
&& f.size() > 72) f.resize(72);

        bool contMark = f.size() > 5 && f[5] != ' ' && f[5] != '0' && trim(f.substr(0, 5)).empty();

        if (contMark && active) {
            cur.text += stripComment(f.substr(6));
            cur.endline = (int)i + 1;
            continue;
        }

        std::string body = f.size() > 6 ? f.substr(6) : " ";

        if (trim(f.substr(0, std::min<size_t>(5, f.size()))).empty() &&
            ltrim(body).rfind("!", 0) == 0) {
            st.comment++;
            continue;
        }

        flush();
        active = true;
        cur = oneOperation{};
        cur.line = cur.endline = (int)i + 1;
        cur.flag = trim(f.substr(0, std::min<size_t>(5, f.size())));
        cur.text = stripComment(body);
    }

    flush();
    return out;
}

