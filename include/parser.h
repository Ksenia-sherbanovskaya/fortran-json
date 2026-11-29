#pragma once 
#include <string> 
#include <regex>
#include "model.h"
#include "string_utils.h"
#include <vector>
#include <map>
#include <memory>
#include "models_json.h"
#include <cctype>
#include<algorithm>
#include "ast.h"
#include<cstring>
#include <iostream>

bool parserDecl(const norm& n, decl& d);

class Parser{
public:
    scope root;
    scope* cur = &root;
    std::vector<std::string> warnings;
    std::vector<std::string> includes;
    int nStatements =0;
    int lastLine = 0;
    Parser();
    void run(const std::vector<oneOperation>& stmts);

private:

    void warn(int line, const std::string& msg);
    scope* beginScope(const std::string& kind, const std::string& name, int line);
    void ensureUnit(int line);
    void popScope(int line, const std::string& expected);
    void pushConstruct(const std::string& kind, const std::string& name, 
                       const std::string& label, const std::string& detail, int line);
    void singleConstruct(const std::string& kind, const std::string& detail, int line);
    void closeConstruct(const std::string& want, int line);
    void pushSelectNode(const std::string& detail, int line);
    void pushLoopNode(const std::string& kind, const std::string& detail, int line);
    bool closeLabeledDo(const std::string& label, int line);
    void parseHeaderTail(scope* sc, const std::string& low, const std::string& orig, size_t p);
    bool validPrefix(const std::string& prefix, std::vector<std::string>& attrs, std::string& typeText);
    bool tryTypeDef(const norm& n, std::string& name, std::vector<std::string>& attrs);
    void process(norm n, int line, std::string label, bool nested);
    void emit(ExprPtr st);
    std::string pendingLabel;
    std::set<std::string> collectArrays();

};



struct ExprParser {
    std::string src;
    size_t pos = 0;
    std::set<std::string> idx_names;
    explicit ExprParser(const std::string& s) : src(stripComment(s)) {}
        ExprPtr parseExpr() {
        auto e = parseBinary(0);
        skipWs();
        if (pos < src.size() && src[pos] != ')' && src[pos] != ']' && src[pos] != ',' && src[pos] != '\0') {
            std::cerr << "Warning: unexpected trailing token '" << src.substr(pos) << "'\n";
            pos = src.size(); 
        }
        return e;
    }
    bool atEnd(){skipWs(); return pos >=src.size();}



private:
    struct Op { std::string tok, name, notFollowedBy; };
    // от низшего приоритета к высшему
    inline static const std::vector<std::vector<Op>> levels = {
    {{ ".EQV.", "logical-eqv", "" }, { ".NEQV.", "logical-neqv", "" }},
    {{ ".OR.",  "logical-or",  "" }},
    {{ ".AND.", "logical-and", "" }},
    {{ "|", "bitwise-or", "" }},
    {{ "^", "bitwise-xor", "" }},
    {{ "&", "bitwise-and", "" }},
    {{ "==", "equals", "" }, { "/=", "not-equal", "" },
     { "<=", "less-or-equal", "" }, { ">=", "greater-or-equal", "" },
     { "<", "less", "" }, { ">", "greater", "" },
     { ".EQ.", "equals", "" }, { ".NE.", "not-equal", "" },
     { ".LE.", "less-or-equal", "" }, { ".GE.", "greater-or-equal", "" },
     { ".LT.", "less", "" }, { ".GT.", "greater", "" }},
    {{ "//", "string-concatenation", "" }},
    {{ "<<", "bitwise-shift-left", "" }, { ">>", "arithmetic-bitwise-shift-right", "" }},
    {{ "+", "sum", "" }, { "-", "difference", "" }},
    {{ "*", "product", "" }, { "/", "quotient", "/=" }},
    
};
    static constexpr int NOT_LEVEL = 3; 
    static constexpr int ADD_LEVEL = 9; 

    //комментарии 
    static std::string stripComment(const std::string& s) {
        char q = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            if (q) { if (s[i] == q) q = 0; }
            else if (s[i] == '\'' || s[i] == '"') q = s[i];
            else if (s[i] == '!') return s.substr(0, i);
        }
        return s;
    }

    void skipWs() { while (pos < src.size() && isspace((unsigned char)src[pos])) ++pos; }
    char cur() { skipWs(); return pos < src.size() ? src[pos] : '\0'; }
    bool matchTok(const std::string& tok, const std::string& notFollowedBy = "") {
        skipWs();
        if (pos + tok.size() > src.size()) return false;
        for (size_t i = 0; i < tok.size(); ++i)
            if (toupper((unsigned char)src[pos + i]) != tok[i]) return false;
        size_t next = pos + tok.size();
        if (!notFollowedBy.empty() && next < src.size() &&
            notFollowedBy.find(src[next]) != std::string::npos)
            return false;
        pos = next;
        return true;
    }
    bool matchChar(char c){
        skipWs();
        if (pos <src.size() && src[pos] == c){
            ++pos;
            return true;
        }
        return false;
    }

    // узлы
    static ExprPtr makeBin(const std::string& op, ExprPtr l, ExprPtr r) {
        if (op == "bitwise-shift-left" ||
            op == "arithmetic-bitwise-shift-right" ||
            op == "logic-bitwise-shift-right") {
            auto s = std::make_shared<shift_op>();
            s->op_type = op;
            s->argument = l;
            s->amount = r;
            return s;
        }
        if (op =="string-concatenation"){
            auto c = std::make_shared<string_concatenation>();
            c->left = l;
            c->right = r;
            return c;
        }
        auto b = std::make_shared<binary>();
        b->op_type = op; 

        static const std::set<std::string> boolOps = {
        "equals", "not-equal",
        "less", "less-or-equal",
        "greater", "greater-or-equal",
        "logical-and", "logical-or",
        "logical-eqv", "logical-neqv"
    };
    static const std::set<std::string> intOps = {
        "bitwise-and", "bitwise-or", "bitwise-xor"
    };
    if (boolOps.count(op))      b->result_type = "boolean";
    else if (intOps.count(op))  b->result_type = "int";
    else                        b->result_type = "";   



        b->left = std::move(l); 
        b->right = std::move(r);
        return b;
    }
       static ExprPtr makeUnary(const std::string& op, ExprPtr e) {
        auto u = std::make_shared<unary>();
        u->op_type = op;

        if      (op == "logical-not") u->result_type = "boolean";
        else if (op == "bitwise-not") u->result_type = "int";
        else                          u->result_type = "";   
        u->argument = std::move(e);
        return u;
    }
    static ExprPtr makeLogical(bool v) {
        auto lit = std::make_shared<literal_constant>();
        lit->const_type = "logical";
        lit->value = v ? "true" : "false";
        return lit;
    }

    // грамматика 
    ExprPtr operand(int lvl) {
        if (lvl == NOT_LEVEL) return parseNot();
        if (lvl == (int)levels.size()) return parsePower();
        return parseBinary(lvl);
    }

    ExprPtr parseBinary(int lvl) {
        ExprPtr l;
        char c = cur();
        if (lvl == ADD_LEVEL && (c == '-' || c == '+')) {
            ++pos;
            auto t = operand(lvl + 1);        
            l = (c == '-') ? makeUnary("negation", t) : t;
        } else {
            l = operand(lvl + 1);
        }
        for (bool found = true; found; ) {
            found = false;
            for (auto& op : levels[lvl]) {
                if (matchTok(op.tok, op.notFollowedBy)) {
                    l = makeBin(op.name, l, operand(lvl + 1));
                    found = true
;
                    break;
                }
            }
        }
        return l;
    }

    ExprPtr parseNot() {
        if (matchTok(".NOT.")) return makeUnary("logical-not", parseNot());
        return parseBinary(NOT_LEVEL);
    }

    // a ** b ** c = a ** (b ** c)
    ExprPtr parsePower() {
        auto l = parsePrimary();
        if (matchTok("**")) return makeBin("power", l, parsePowerOperand());
        return l;
    }
    ExprPtr parsePowerOperand() {                // допускаем a ** -b
        char c = cur();
        if (c == '-' || c == '+') {
            ++pos;
            auto e = parsePowerOperand();
            return c == '-' ? makeUnary("negation", e) : e;
        }
        return parsePower();
    }

    ExprPtr parsePrimary() {
        char c = cur();
        if (pos >= src.size()) return nullptr;

                if (c == '(') {
            ++pos;
            auto p = std::make_shared<parentheses>();
            p->argument = parseExpr();
            matchTok(")");
            if (p->argument) {
                auto inner = std::dynamic_pointer_cast<binary>(p->argument);
                if (inner) p->result_type = inner->result_type;
            }
            return p;
        }
        if (matchTok(".TRUE."))  return makeLogical(true);
        if (matchTok(".FALSE.")) return makeLogical(false);
        if (isdigit((unsigned char)c) ||
            (c == '.' && pos + 1 < src.size() && isdigit((unsigned char)src[pos + 1])))
            return parseNumber();
        if (c == '\'' || c == '"') return parseString();
        if (c == '~') { ++pos; return makeUnary("bitwise-not", parsePrimary()); }      
        if (isalpha((unsigned char)c) || c == '_') return parseNameOrCall();
        return nullptr;
    }

    static bool isExp(char c) { return c && strchr("eEdD", c); }
    void skipDigits() { while (pos < src.size() && isdigit((unsigned char)src[pos])) ++pos; }

    ExprPtr parseNumber() {
        size_t st = pos;
        bool isReal = false;
        skipDigits();
        bool dotIsOp = false;
        if (pos < src.size() && src[pos] == '.') {
            size_t j = pos + 1;
            while (j < src.size() && isalpha((unsigned char)src[j])) ++j;
            dotIsOp = j > pos + 1 && j < src.size() && src[j] == '.';
        }
        if (pos < src.size() && src[pos] == '.' && !dotIsOp) {
            ++pos; isReal = true; skipDigits();
        }
        if (pos < src.size() && isExp(src[pos])) {
            ++pos;
            if (pos < src.size() && (src[pos] == '+' || src[pos] == '-')) ++pos;
            skipDigits();
            isReal = true;
        }
        auto lit = std::make_shared<literal_constant >();
        lit->const_type = isReal ? "real" : "integer";
        lit->value = src.substr(st, pos - st);
        if (pos < src.size() && src[pos] == '_') {
            ++pos;
            while (pos < src.size() && (isalnum((unsigned char)src[pos]) || src[pos] == '_')) {
                ++pos;
            }
        }
        
        return lit;
    }

    ExprPtr parseString() {
        char q = src[pos++];
        std::string val;
        while (pos < src.size()) {
            if (src[pos] == q) {
                if (pos + 1 < src.size() && src[pos + 1] == q) { val += q; pos += 2; continue; }
                ++pos; break;
            }
            val += src[pos++];
        }
        auto lit = std::make_shared<literal_constant >();
        lit->const_type = "string";
        lit->value = val;
        return lit;
    }


    ExprPtr parseArg() {
        ExprPtr lo = nullptr;
        if (cur() != ':') lo = parseExpr();
        if (matchTok(":")) {
            ExprPtr hi = nullptr;
            char c = cur();
            if (c != ',' && c != ')' && c != '\0') hi = parseExpr();
            return makeBin("range", lo, hi);
        }
        return lo;
    }

    std::vector<ExprPtr> parseArgs() {           
        std::vector<ExprPtr> args;
        if (matchChar(')')) return args;
        do { args.push_back(parseArg()); } while (matchTok(","));
        matchChar(')');
        return args;
    }

    ExprPtr parseNameOrCallBase() {
        size_t st = pos;
        while (pos < src.size() && (isalnum((unsigned char)src[pos]) || src[pos] == '_')) ++pos;
        std::string name = src.substr(st, pos - st);

        if (cur() == '(') {
            ++pos;
            auto args = parseArgs();
            if (idx_names.count(name)) {
                auto ix = std::make_shared<index_node>();
                auto var = std::make_shared<variable_ref>();
                var->variable_name = name;
                var->usage = "rvalue";
                ix->array_expression = var;
                ix->indices = args;
                return ix;
            }
            if (name == "int" || name == "real" || name == "dble" ||
                name == "cmplx" || name == "logical" || name == "char") {
                auto tc = std::make_shared<type_cast>();
                tc->result_type = name;
                if (!args.empty()) tc->argument = args[0];
                return tc;
            }
            auto call = std::make_shared<function_call>();
            call->f_name = name;
            call->arguments = args;
            return call;
        }
        auto var = std::make_shared<variable_ref>();
        var->variable_name = name;
        var->usage = "rvalue";
        return var;
    }

    ExprPtr parseNameOrCall() {
        auto node = parseNameOrCallBase();
        while (true) {
            skipWs();
            if (pos < src.size() && src[pos] == '%') {
                ++pos;
                skipWs();
                size_t f_st = pos;
                while (pos < src.size() && (isalnum((unsigned char)src[pos]) || src[pos] == '_')) ++pos;
                std::string field = src.substr(f_st, pos - f_st);

                auto comp = std::make_shared<component_ref>();
                comp->object = node;
                comp->field = field;
                node = comp;
            } else {
                break;
            }
        }
        return node;
    }
};
