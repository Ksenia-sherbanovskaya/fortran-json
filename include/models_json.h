#pragma once 
#include <string>
#include <vector>
#include <iostream>
#include <cstdio>

class Json{
    public :
    enum Type{Null, Bool, Int, Str, Arr, Obj};

    Type t = Null;
    bool b = false;
    long long i = 0;
    std::string s;
    std::vector<Json>a;
    std::vector<std::string>keys;
    std::vector<Json> value;

    static Json S(const std::string& v ){Json j; j.t = Str; j.s = v; return j;}
    static Json N(long long v ){Json j; j.t = Int; j.i = v; return j;}
    static Json B(bool v ){Json j; j.t = Bool; j.b = v; return j;}
    static Json A() {Json j; j.t = Arr; return j;}
    static Json O() {Json j; j.t = Obj; return j;}

    Json& add_str(const std::string& k, Json v){
        keys.push_back(k);
        value.push_back(std::move(v));
        return *this;
    }
    Json& add_arr(Json v){
        a.push_back(std::move(v));
        return *this;

    }
    bool empty() const{
        if (t == Arr){
            return a.empty();
        }
        if (t == Obj){
            return keys.empty();
        }
        return false;
    }
    void dump(std::ostream& out, int indent = 0)const;
    private:
    static void padding(std::ostream& out, int n);
    static void esc(std::ostream& out, const std::string& v);
};
