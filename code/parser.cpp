#include "parser.h"
#include "ast.h"
#include <regex>
#include <algorithm>
#include <set>
#include <iostream>
#include <memory>

//  Регулярные выражения
namespace rx {
    static const std::regex reEnd(
        R"(^end(?: ?(program|module|submodule|subroutine|function|procedure|block ?data|interface|type|enum|do|if|select|where|forall|associate|block|critical))?(?: ([a-z_][a-z_0-9]*))?$)");
    static const std::regex reProgram(R"(^program ([a-z_][a-z_0-9]*)$)");
    static const std::regex reModule(R"(^module ([a-z_][a-z_0-9]*)$)");
    static const std::regex reSubmodule(
        R"(^submodule ?\(([^)]*)\) ?([a-z_][a-z_0-9]*)$)");
    static const std::regex reBlockData(
        R"(^block ?data(?: ([a-z_][a-z_0-9]*))?$)");
    static const std::regex reSub(
        R"(^((?:(?:recursive|pure|elemental|impure|module) )*)subroutine ([a-z_][a-z_0-9]*)(.*)$)");
    static const std::regex reFunc(
        R"((^|[ )0-9])function ([a-z_][a-z_0-9]*)(.*)$)");
    static const std::regex reModProc(R"(^module procedure (.*)$)");
    static const std::regex reUse(
        R"(^use(?: ?, ?(intrinsic|non_intrinsic))? ?(?:::)? ?([a-z_][a-z_0-9]*)(?: ?, ?(.*))?$)");
    static const std::regex reIface(R"(^(abstract )?interface(?: (.+))?$)");
    static const std::regex reAttr(
        R"(^(intent|optional|allocatable|pointer|target|save|value|volatile|asynchronous|private|public|protected|dimension|external|intrinsic|parameter|contiguous)(?![a-z0-9_])(.*)$)");
    static const std::regex reSpec(
        R"(^(data|equivalence|namelist|entry|import|generic|final|format)(?![a-z0-9_])(.*)$)");
    static const std::regex reCall(R"(^call ([a-z_][a-z_0-9%]*))");
    static const std::regex reSelect(
        R"(^select ?(case|type|rank) ?\((.*)\)$)");
    static const std::regex reElseIf(R"(^else ?if ?\()");
    static const std::regex reName(R"(^([a-z_][a-z_0-9]*) ?:(?!:) ?)");
    static const std::regex reKw(
        R"(^(if|do|select|where|forall|associate|block|critical)(?![a-z0-9_]))");
    static const std::regex reRes(R"(result ?\(([a-z_][a-z_0-9]*)\))");
    static const std::regex reOnly(R"(^only ?:)");
    static const std::regex reInclude(R"(^include ['"_].*$)");
}

bool parserDecl(const norm& n, decl& d){
    const std::string& s =n.low;
    const std::string& o =n.orig;
    static const std::regex re(R"(^(double ?precision|double ?complex|integer|real|complex|logical|character|byte|type|class|procedure)(?![a-z0-9_]))");
    std::smatch m;
    if(!std::regex_search(s,m,re)) return false;
    std::string base = m[1];
    base.erase(std::remove(base.begin(),base.end(), ' '), base.end());
    if (base == "doubleprecision") base = "double precision";
    if (base == "doublecomplex") base = "double complex";
    size_t p =m.length(0);
    auto skip = [&](){while (p <s.size() && s[p] == ' ') p++;};
    skip();

    std::string type;
    if (p<s.size() && s[p] == '('){
        size_t q = closing_parentheses(s,p);
        if (q == std::string::npos) return false;
        type = trim(o.substr(p+1,q-p-1));
        p=q+1;
        skip();
    } else if(base == "type" || base == "class"){
        return false;
    } else if (p < s.size() && s[p] == '*') {
        p++; skip();
        if (p < s.size() && s[p] == '(') {
            size_t q = closing_parentheses(s, p);
            if (q == std::string::npos) return false;
            type = trim(o.substr(p + 1, q - p - 1)); 
            p = q + 1;
        }else {
            size_t st = p;
            while (p < s.size() && isdigit((unsigned char)s[p])) p++;
            if (p == st) return false;
            type = o.substr(st, p - st);
        }
        skip();

    }
     if (base == "character" && !type.empty() && type.find('=') == std::string::npos) 
        type = "len=" + type;   
    if (p < s.size() && s[p] == ',') {
         size_t idx = std::string::npos; int dep = 0;
         for (size_t i = p + 1; i + 1 < s.size(); ++i) {
             char c = s[i];
             if (c == '(') dep++;
             else if (c == ')') dep--;
             else if (dep == 0 && c == ':' && s[i + 1] == ':') { idx = i; break; }
         }
         if (idx == std::string::npos) return false;
         
         for (auto [b, e] : splitTop(s, p + 1, idx, ',')) {
             std::string a = trim(s.substr(b, e - b));
             if (!a.empty()) d.attrs.push_back(a);
         }
         p = idx + 2;
     } else if (s.compare(p, 2, "::") == 0) {
         p += 2;
     }
     
     skip();
     if (p >= s.size() || !isalpha((unsigned char)s[p])) return false;
     
     for (auto [b, e] : splitTop(s, p, s.size(), ',')) {
         inside en; 
         size_t i = b;
         auto sk2 = [&]() { while (i < e && s[i] == ' ') i++; };
         sk2();
         
         size_t st = i;
         while (i < e && (isalnum((unsigned char)s[i]) || s[i] == '_')) i++;
         en.name = s.substr(st, i - st);
         if (en.name.empty()) return false;
         
         sk2();
         if (i < e && s[i] == '(') {
             size_t q = closing_parentheses(s, i);
             if (q == std::string::npos || q >= e) return false;
             en.dims = trim(o.substr(i + 1, q - i - 1)); 
             i = q + 1; 
             sk2();
         }
         if (i < e && s[i] == '[') { while (i < e && s[i] != ']') i++; if (i < e) i++; sk2(); }
         
         if (i < e && s[i] == '*') {
             i++; size_t st2 = i;
             while (i < e && s[i] != '=') i++;
             en.len = trim(o.substr(st2, i - st2));
         }
sk2();
         if (i < e && s[i] == '=') {
             bool ptr = i + 1 < e && s[i + 1] == '>';
             i += ptr ? 2 : 1;
             en.init = trim(o.substr(i, e - i)); 
             en.ptrInit = ptr; 
             i = e;
         } else if (i < e && s[i] == '/') {
             en.init = trim(o.substr(i, e - i)); 
             i = e;
         }
         
         sk2();
         if (i < e) return false; 
         d.ents.push_back(en);
     }
     
     d.type = base; 
     d.kind = type;
     return true;
}

//  Конструктор и run
Parser::Parser() {
    root.kind = "file";
    cur = &root;
}

void Parser::run(const std::vector<oneOperation>& stmts) {
    for (const auto& r : stmts) {
        lastLine = r.endline;
        nStatements++;
        process(normalize(r.text), r.line, r.flag, false);
    }
    while (cur != &root) {
        warnings.push_back("строка " + std::to_string(cur->line) +
                          ": не закрыта программная единица '" +
                          cur->kind + " " + cur->name + "'");
        if (!cur->endLine) cur->endLine = lastLine;
        cur = cur->parent;
    }
}
// emit 
void Parser::emit(ExprPtr st){
    if (!st) return;
    if (!pendingLabel.empty()) {
        auto ln = std::make_shared<label_node>();
        ln->label_name = pendingLabel;
        ln->statement = st;
        pendingLabel.clear();
        st = ln;
    }
    if (cur->blocks.empty()) cur->blocks.push_back(cur->body);
    cur->blocks.back()->statements.push_back(std::move(st));
}
//  Вспомогательные методы
void Parser::warn(int line, const std::string& msg) {
    warnings.push_back("строка " + std::to_string(line) + ": " + msg);
}

scope* Parser::beginScope(const std::string& kind,
                          const std::string& name, int line) {
    auto sc = std::make_unique<scope>();
    sc->kind = kind;
    sc->name = name;
    sc->line = line;
    sc->parent = cur;

    if (cur->kind == "interface" &&
        (kind == "subroutine" || kind == "function")) {
        sc->interfaceBody = true;
    }

    if (kind == "subroutine" || kind == "function") {
        auto sd = std::make_shared<subroutine_declaration>();
        sd->subroutine_name = name;
        sd->subroutine_body = std::dynamic_pointer_cast<compound_statement>(sc->body);
        sc->declNode = sd;
        cur->body->statements.push_back(sd);
    }

    scope* p = sc.get();
    cur->children.push_back(std::move(sc));
    cur = p;
    return p;
}

void Parser::ensureUnit(int line) {
    if (cur == &root) {
        beginScope("program", "(main)", line)->implicitMain = true;
    }
}

void Parser::popScope(int line, const std::string& expected) {
    if (cur == &root) {
        warn(line, "лишний оператор end");
        return;
    }

    std::string k = cur->kind;
    if (!expected.empty() && expected != k &&
        !(expected == "procedure" && k == "procedure")) {
        warn(line, "end " + expected + " закрывает '" + k + " " + cur->name + "'");
    }

    if (!cur->cstack.empty()) {
        warn(line, "в '" + cur->name + "' не закрыты управляющие конструкции");
    }

    if (cur->declNode) {
        cur->declNode->subroutine_body = std::dynamic_pointer_cast<compound_statement>(cur->body);
    }

    if (cur->declNode) {
        for (const auto& a : cur->args) {
            for (const auto& d : cur->decls) {
                for (const auto& en : d.ents) {
                    if (en.name == a) {
                        auto dc = std::make_shared<declarator>();
                        dc->variable_type = d.type;
                        if (!d.kind.empty()) dc->variable_type += "(" + d.kind + ")";
                        if (!en.dims.empty()) dc->variable_type += " dimension(" + en.dims + ")";
                        dc->variable_name = en.name;
                        cur->declNode->arguments_declarators.push_back(dc);
                    }
                }
            }
        }
    }

    cur->endLine = line;
    cur = cur->parent;
}

void Parser::pushLoopNode(const std::string& kind, const std::string& detail, int line) {
    auto loop = std::make_shared<loop_statement>();
    if (kind == "do_while") {
        try {
            ExprParser ep(detail);
            ep.idx_names = collectArrays();
            loop->begin_condition = ep.parseExpr();
        } catch (...) {
            warn(line, "не удалось разобрать условие цикла: " + detail);
        }
    } else if (kind == "do") {
        if (!detail.empty()) {
            size_t eq = detail.find('=');
            if (eq != std::string::npos) {
                try {
                    ExprParser ep_idx(trim(detail.substr(0, eq)));

                    loop->loop_index = ep_idx.parseExpr();
                } catch (...) {}
                std::string rest = trim(detail.substr(eq + 1));
                auto parts = splitTop(rest, 0, rest.size(), ',');
                if (parts.size() >= 1) {
                    try {
                        ExprParser ep(trim(rest.substr(parts[0].first, parts[0].second - parts[0].first)));
                                    ep.idx_names = collectArrays();
                        loop->loop_initialization = ep.parseExpr();
                    } catch (...) {}
                }
                if (parts.size() >= 2) {
                    try {
                        ExprParser ep(trim(rest.substr(parts[1].first, parts[1].second - parts[1].first)));
                        ep.idx_names = collectArrays();
                        loop->end_condition = ep.parseExpr();
                    } catch (...) {}
                }
                if (parts.size() >= 3) {
                    try {
                        ExprParser ep(trim(rest.substr(parts[2].first, parts[2].second - parts[2].first)));
                        ep.idx_names = collectArrays();
                        loop->loop_pass_to_next_iteration = ep.parseExpr();
                    } catch (...) {}
                }
            }
        }
    }

    loop->loop_body = std::make_shared<compound_statement>();
    emit(loop);

    cur->bodyStack.push_back(loop);
    cur->blocks.push_back(std::dynamic_pointer_cast<compound_statement>(loop->loop_body));
}

void Parser::pushSelectNode(const std::string& detail, int line) {
    auto ch = std::make_shared<choose_statement>();
    try {
        ExprParser ep(detail);
        ep.idx_names = collectArrays();
        ch->expression_to_analyze = ep.parseExpr();
    } catch (...) {
        warn(line, "не удалось разобрать SELECT: " + detail);
    }
    ch->pass_control = false;
    emit(ch);
    cur->bodyStack.push_back(ch);
    cur->blocks.push_back(std::make_shared<compound_statement>());
}

void Parser::pushConstruct(const std::string& kind,
                           const std::string& name,
                           const std::string& label,
                           const std::string& detail, int line) {
    construct c;
    c.kind = kind;
    c.name = name;
    c.label = label;
    c.detail = detail;
    c.line = line;
    c.depth = (int)cur->cstack.size();

    cur->maxDepth = std::max(cur->maxDepth, c.depth + 1);
    cur->constructs.push_back(c);
    cur->cstack.push_back(cur->constructs.size() - 1);
    cur->ctrl[kind]++;

    if (kind == "if" || kind == "do" || kind == "do_while" ||
        kind == "do_concurrent" || kind == "where" || kind == "forall") {
        cur->decisions++;
    }


    if (kind == "if") {
        try {
            auto cs = std::make_shared<conditional_statement>();
            ExprParser ep(detail);
            ep.idx_names = collectArrays();
            cs->condition = ep.parseExpr();
            ep.idx_names = collectArrays();
            cs->if_true = std::make_shared<compound_statement>();
            cs->if_false = std::make_shared<compound_statement>();

            emit(cs);
            cur->blocks.push_back(std::dynamic_pointer_cast<compound_statement>(cs->if_true));
            cur->constructs.back().node=cs;
        } catch (...) {
            warn(line, "не удалось разобрать условие IF: " + detail);
        }
    }
}

void Parser::singleConstruct(const std::string& kind,
                             const std::string& detail, int line) {
    construct c;
    c.kind = kind;
    c.detail = detail;
    c.line = c.endLine = line;
    c.depth = (int)cur->cstack.size();

    cur->maxDepth = std::max(cur->maxDepth, c.depth + 1);
    cur->constructs.push_back(c);
    cur->ctrl[kind]++;
    cur->decisions++;
}

void Parser::closeConstruct(const std::string& want, int line) {
    if (cur->cstack.empty()) {
        warn(line, "end " + want + "без соответствующей конструкции");
        return;
    }

    size_t idx = cur->cstack.back();
    cur->cstack.pop_back();
    if (!cur->bodyStack.empty()) {
        cur->bodyStack.pop_back();
    }
    if (!cur->blocks.empty()){
        cur->blocks.pop_back();
    }
    construct& c = cur->constructs[idx];
    c.endLine = line;
    std::string base = c.kind;
    if (base.rfind("do", 0) == 0) base = "do";
    else if (base.rfind("select", 0) == 0) base = "select";
    if (!want.empty() && base != want) {
        warn(line, "end " + want + "закрывает конструкцию '" +
             c.kind + "' (строка " + std::to_string(c.line) + ")");
    }
}

bool Parser::closeLabeledDo(const std::string& label, int line) {
    bool closed = false;
    while (!cur->cstack.empty()) {
        construct& c = cur->constructs[cur->cstack.back()];
        if (c.kind.rfind("do", 0) == 0 && c.label == label) {
            c.endLine = line;
            cur->cstack.pop_back();
            if (!cur->blocks.empty())    cur->blocks.pop_back();
            if (!cur->bodyStack.empty()) cur->bodyStack.pop_back();
            closed = true;
        } else {
            break;
        }
    }
    return closed;
}

void Parser::parseHeaderTail(scope* sc, const std::string& low,
                             const std::string& orig, size_t p) {
    while (p < low.size() && low[p] == ' ') p++;
    if (p < low.size() && low[p] == '(') {
        size_t q = closing_parentheses(low, p);
        if (q != std::string::npos) {
            for (auto [b, e] : splitTop(low, p + 1, q, ',')) {
                std::string a = trim(low.substr(b, e - b));
                if (!a.empty()) sc->args.push_back(a);
            }
            p = q + 1;
        }
    }

    std::string rest = low.substr(std::min(p, low.size()));
    std::smatch m;
    if (std::regex_search(rest, m, rx::reRes)) {
        sc->result = m[1];
    }

    size_t bp = rest.find("bind");
    if (bp != std::string::npos) {
        size_t op = rest.find('(', bp);
        size_t cl = (op == std::string::npos) ? op : closing_parentheses(rest, op);
        if (cl != std::string::npos) {
            sc->bind = trim(rest.substr(bp, cl - bp + 1));
        }
    }
}

bool Parser::validPrefix(const std::string& prefix, std::vector<std::string>& attrs, std::string& typeText) {
    std::string np;
    int d = 0;
    for (char c : prefix) {
        if (c == '(') d++;
        else if (c == ')') {
            if (d == 0) return false;
            d--;
        } else if (d == 0) {
            np += c;
        }
    }
    if (d != 0) return false;
    static const std::set<std::string> attrW = {
        "recursive", "pure", "elemental", "impure", "module"};
    static const std::set<std::string> typeW = {
        "integer", "real", "complex", "logical", "character",
        "double", "precision", "doubleprecision", "type", "class", "byte"};

    std::string w;
    std::vector<std::string> words;
    for (char c : np + " ") {
        if (isalpha((unsigned char)c) || c == '_') {
            w += c;
        } else {
            if (!w.empty()) {
                words.push_back(w);
                w.clear();
            }
        }
    }

    for (auto& x : words) {
        if (!attrW.count(x) && !typeW.count(x)) return false;
    }

    for (auto& x : words) {
        if (attrW.count(x)) attrs.push_back(x);
    }

    typeText = prefix;
    for (auto& x : attrW) {
        typeText = std::regex_replace(
            typeText, std::regex("\\b" + x + "\\b"), "");
    }
    typeText = trim(std::regex_replace(typeText, std::regex(" +"), " "));

    return true;
}

bool Parser::tryTypeDef(const norm& n, std::string& name, std::vector<std::string>& attrs) {
    const std::string& s = n.low;
    if (s.rfind("type", 0) != 0 ||
        (s.size() > 4 && s[4] != ' ' && s[4] != ',' && s[4] != ':')) {
        return false;
    }

    size_t p = 4;
    while (p < s.size() && s[p] == ' ') p++;
    if (p < s.size() && s[p] == '(') return false;
    if (p < s.size() && s[p] == ',') {
        size_t idx = s.find("::", p);
        if (idx == std::string::npos) return false;

        for (auto [b, e] : splitTop(s, p + 1, idx, ',')) {
            std::string a = trim(s.substr(b, e - b));
            if (!a.empty()) attrs.push_back(a);
        }
        p = idx;
    }

    if (s.compare(p, 2, "::") == 0) p += 2;
    while (p < s.size() && s[p] == ' ') p++;
    size_t st = p;
    while (p < s.size() &&
           (isalnum((unsigned char)s[p]) || s[p] == '_')) p++;
    name = s.substr(st, p - st);

    return !name.empty() && name != "is" && name != "default";
}

std::set<std::string> Parser::collectArrays() {
    std::set<std::string> arrays;
    for (const auto& dd : cur->decls) {
        for (const auto& en : dd.ents) {
            if (!en.dims.empty()) {
                arrays.insert(en.name);
            }
        }
    }
    return arrays;
}

void Parser::process(norm n, int line, std::string label, bool nested) {
    label = trim(label);
    if (n.low.empty()) return;

    if (label.empty() && !nested &&
        isdigit((unsigned char)n.low[0])) {
        size_t p = 0;
        while (p < n.low.size() &&
               isdigit((unsigned char)n.low[p])) p++;
        if (p < n.low.size() && n.low[p] == ' ') {
            label = n.low.substr(0, p);
            n.low = n.low.substr(p + 1);
            n.orig = n.orig.substr(p + 1);
        }
    }

    if (n.low.empty()) return;

    if (!label.empty() && cur != &root) {
        bool closed = closeLabeledDo(label, line);
        if (!closed) {
            pendingLabel = label;
        }
    }
   

    std::string cname;
    {
        std::smatch m;
        if (std::regex_search(n.low, m, rx::reName)) {
            std::string rest = n.low.substr(m.length(0));
            std::smatch m2;
            if (std::regex_search(rest, m2, rx::reKw)) {
                cname = m[1];
                n.orig = n.orig.substr(m.length(0));
                n.low = rest;
            }
        }
    }

    const std::string& s = n.low;
    const std::string& o = n.orig;
    std::smatch m;

    if (std::regex_match(s, m, rx::reEnd)) {
        std::string k = m[1];
        k.erase(std::remove(k.begin(), k.end(), ' '), k.end());
        static const std::set<std::string> cons = {
            "do", "if", "select", "where", "forall",
            "associate", "block", "critical"};
        if (cons.count(k)) {
            closeConstruct(k, line);
        } else {
            popScope(line,
                     k == "blockdata" ? "block data" : k);
        }
        return;
    }

    if (std::regex_match(s, m, rx::reProgram)) {
        beginScope("program", m[1], line);
        return;
    }
    if (std::regex_match(s, m, rx::reSubmodule)) {
        beginScope("submodule", m[2], line)->parentModule = trim(m[1]);
        return;
    }
    if (std::regex_match(s, m, rx::reModule)) {
        beginScope("module", m[1], line);
        return;
    }
    if (std::regex_match(s, m, rx::reBlockData)) {
        beginScope("block_data", m[1], line);
        return;
    }
    if (std::regex_match(s, m, rx::reModProc)) {
        std::string lst = m[1];
        if (cur->kind == "interface") {
            for (auto [b, e] : splitTop(lst, 0, lst.size(), ',')) {
                cur->modProcs.push_back(
                    trim(lst.substr(b, e - b)));
            }
        } else {
            scope* sc = beginScope("procedure", trim(lst), line);
            sc->prefixAttrs.push_back("module");
        }
        return;
    }
    if (std::regex_match(s, m, rx::reSub)) {
        std::vector<std::string> attrs;
        std::string tt;
        if (validPrefix(m[1], attrs, tt)) {
            size_t pos = m.position(3);
            scope* sc = beginScope("subroutine", m[2], line);
            sc->prefixAttrs = attrs;
            parseHeaderTail(sc, s, o, pos);
            return;
        }
    }
    if (s.find("function ") != std::string::npos &&
        !isAassignment(s) &&
        std::regex_search(s, m, rx::reFunc)) {
        std::string prefix = s.substr(0, m.position(1) + m.length(1));
        std::vector<std::string> attrs;
        std::string tt;
        if (validPrefix(prefix, attrs, tt)) {
            size_t pos = m.position(3);
            scope* sc = beginScope("function", m[2], line);
            sc->prefixAttrs = attrs;
            sc->resultType = tt;
            parseHeaderTail(sc, s, o, pos);
            if (sc->declNode) sc->declNode->result_type = tt;
            return;
        }
    }

    if (std::regex_match(s, rx::reInclude)) {
        std::string t = trim(o.substr(7));
        if (t.size() >= 2) t = t.substr(1, t.size() - 2);
        includes.push_back(t);
        return;
    }

    ensureUnit(line);

    if (std::regex_match(s, m, rx::reUse)) {
        Json u = Json::O();
        u.add_str("module", Json::S(m[2]));
        if (m[1].matched) u.add_str("nature", Json::S(m[1]));
        u.add_str("line", Json::N(line));

        if (m[3].matched) {
            std::string rest = m[3];
            size_t off = m.position(3);
            bool only = false;
            size_t st = 0;
            std::smatch mo;

            if (std::regex_search(rest, mo, rx::reOnly)) {
                only = true;
                st = mo.length(0);
            }

            Json items = Json::A();
            for (auto [b, e] :
                 splitTop(rest, st, rest.size(), ',')) {
                std::string it =
                    trim(o.substr(off + b, e - b));
                if (!it.empty())
                    items.add_arr(Json::S(it));
            }
            u.add_str(only ? "only" : "renames", items);
        }
        cur->uses.add_arr(u);
        return;
    }


    if (s.rfind("implicit ", 0) == 0) {
        if (s == "implicit none" ||
            s.rfind("implicit none ", 0) == 0) {
            cur->implicitNone = true;
        } else {
            cur->implicitRules.push_back(
                trim(o.substr(9)));
        }
        return;
    }

    if (s == "contains") {
        cur->hasContains = true;
        return;
    }

    if (std::regex_match(s, m, rx::reIface) &&
        !(m[2].matched && m[2].str()[0] == '=')) {
        scope* sc = beginScope(
            "interface",
            m[2].matched
                ? trim(o.substr(m.position(2), m.length(2)))
                : "",
            line);
        sc->abstractIface = m[1].matched;
        return;
    }

    {
        std::string tn;
        std::vector<std::string> ta;
        bool inSelType =
            !cur->cstack.empty() &&
            cur->constructs[cur->cstack.back()].kind ==
                "select_type";

        if (!inSelType && tryTypeDef(n, tn, ta)) {
            scope* sc = beginScope("type", tn, line);
            sc->prefixAttrs = ta;
            auto st = std::make_shared<struct_type>();
            st->name = tn;
            if (cur->declNode) cur->declNode->type_section.add_arr(st->json());
            else emit(st);
            return;
        }
    }

    if (s == "enum" || s.rfind("enum,", 0) == 0 ||
        s.rfind("enum ", 0) == 0) {
        beginScope("enum", "", line);
        return;
    }

    if (!cur->cstack.empty()) {
        const std::string& top =
            cur->constructs[cur->cstack.back()].kind;
         if (top == "select_case" &&
            (s.rfind("case ", 0) == 0 ||
             s.rfind("case(", 0) == 0)) {
            cur->counts["case_branch"]++;
            cur->ctrl["case"]++;
            if (s.find("default") == std::string::npos)
                cur->decisions++;

            for (auto it = cur->bodyStack.rbegin(); it != cur->bodyStack.rend(); ++it) {
                if (auto ch = std::dynamic_pointer_cast<choose_statement>(*it)) {
                    auto body = std::make_shared<compound_statement>();
                    ch->variants.push_back({trim(o), body});
                    if (!cur->blocks.empty()) cur->blocks.pop_back();
                    cur->blocks.push_back(body);
                    break;
                }
            }
            return;
        }
        if (top == "select_type" &&
            (s.rfind("type is", 0) == 0 ||
             s.rfind("class is", 0) == 0 ||
             s.rfind("class default", 0) == 0)) {
            cur->ctrl["type_guard"]++;
            cur->decisions++;
            return;
        }
        if (top == "select_rank" &&
            s.rfind("rank", 0) == 0) {
            cur->ctrl["rank_guard"]++;
            cur->decisions++;
            return;
        }
    }

    if (std::regex_match(s, m, rx::reAttr) &&
        (s.find("::") != std::string::npos ||
         !isAassignment(s))) {
        std::string kw = m[1];
        size_t p = kw.size();
        auto sk = [&]() {
            while (p < s.size() && s[p] == ' ') p++;
        };
        sk();

        std::string spec;
        if ((kw == "intent" || kw == "parameter") &&
            p < s.size() && s[p] == '(') {
            size_t q = closing_parentheses(s, p);
            if (q != std::string::npos) {
                spec = trim(o.substr(p + 1, q - p - 1));
                p = q + 1;
            }
        }
        sk();

        if (s.compare(p, 2, "::") == 0) p += 2;
        sk();

        if (kw == "parameter") {
            for (auto [b, e] :
                 splitTop(spec, 0, spec.size(), ',')) {
                std::string it =
                    trim(spec.substr(b, e - b));
                size_t eq = it.find('=');
                if (eq == std::string::npos) continue;

                std::string nm = it.substr(0, eq);
                nm.erase(
                    std::remove_if(nm.begin(), nm.end(),
                                   [](unsigned char c) {
                                       return isspace(c);
                                   }),
                    nm.end());
                std::transform(nm.begin(), nm.end(),
                               nm.begin(), ::tolower);
                cur->extra[nm].push_back("parameter");
                cur->paramValues[nm] =
                    trim(it.substr(eq + 1));
            }
            return;
        }

        if (p >= s.size()) {
            if (kw == "save") cur->hasSave = true;
            else if (kw == "private" || kw == "public")
                cur->defaultAccess = kw;
            return;
        }

        for (auto [b, e] :
             splitTop(s, p, s.size(), ',')) {
            size_t i = b;
            while (i < e && s[i] == ' ') i++;
            if (i < e && s[i] == '/') continue;

            size_t st = i;
            while (i < e &&
                   (isalnum((unsigned char)s[i]) ||
                    s[i] == '_'))
                i++;
            std::string nm = s.substr(st, i - st);
            if (nm.empty()) continue;

            std::string dims;
            while (i < e && s[i] == ' ') i++;
            if (i < e && s[i] == '(') {
                size_t q = closing_parentheses(s, i);
                if (q != std::string::npos)
                    dims = trim(
                        o.substr(i + 1, q - i - 1));
            }

            if (kw == "external")
                cur->externals.push_back(nm);
            else if (kw == "intrinsic")
                cur->intrinsics.push_back(nm);
            else if (kw == "intent")
                cur->extra[nm].push_back(
                    "intent(" + spec + ")");
            else if (kw == "dimension")
                cur->extra[nm].push_back(
                    "dimension(" + dims + ")");
            else
                cur->extra[nm].push_back(kw);
        }
        return;
    }

    if (s.rfind("common", 0) == 0 && !isAassignment(s) &&
        (s.size() == 6 || s[6] == ' ' || s[6] == '/')) {
        std::string rest = trim(o.substr(6));
        std::vector<std::string> parts;
        {
            std::string c;
            for (char ch : rest) {
                if (ch == '/') {
                    parts.push_back(c);
                    c.clear();
                } else {
                    c += ch;
                }
            }
            parts.push_back(c);
        }

        auto vars = [&](const std::string& t) {
            Json a = Json::A();
            for (auto [b, e] :
                 splitTop(t, 0, t.size(), ',')) {
                std::string v =
                    trim(t.substr(b, e - b));
                if (!v.empty()) {
                    std::transform(v.begin(), v.end(),
                                   v.begin(), ::tolower);
                    a.add_arr(Json::S(v));
                }
            }
            return a;
        };

        if (!trim(parts[0]).empty()) {
            Json c = Json::O();
            c.add_str("block", Json::S(""));
            c.add_str("variables", vars(parts[0]));
            c.add_str("line", Json::N(line));
            cur->commons.add_arr(c);
        }
        for (size_t i = 1; i + 1 < parts.size(); i += 2) {
            Json c = Json::O();
            std::string blk = trim(parts[i]);
            std::transform(blk.begin(), blk.end(),
                           blk.begin(), ::tolower);
            c.add_str("block", Json::S(blk));
            c.add_str("variables", vars(parts[i + 1]));
            c.add_str("line", Json::N(line));
            cur->commons.add_arr(c);
        }
        return;
    }

    if (std::regex_match(s, m, rx::reSpec) &&
        !(m[1] != "format" && isAassignment(s) &&
          s.find("=>") == std::string::npos &&
          s.find("::") == std::string::npos)) {
        cur->specs.push_back({m[1], trim(o)});
        return;
    }

        {
        decl d;
        if (parserDecl(n, d)) {
            d.line = line;
            cur->decls.push_back(d);

            auto vd = std::make_shared<variables_declaration>();
            vd->global = (cur->kind != "subroutine" && cur->kind != "function" &&
                          cur->kind != "program");
            vd->is_static =
                std::find(d.attrs.begin(), d.attrs.end(), "save") != d.attrs.end();
            vd->is_const =
                std::find(d.attrs.begin(), d.attrs.end(), "parameter") != d.attrs.end();

            for (const auto& en : d.ents) {
                auto dc = std::make_shared<declarator>();
                dc->variable_type = d.type;
                if (!d.kind.empty()) dc->variable_type += "(" + d.kind + ")";
                if (!en.dims.empty()) dc->variable_type += " dimension(" + en.dims + ")";
                dc->variable_name = en.name;
                dc->reference = false;
                dc->constructor_name = "";
                if (!en.init.empty()) {
                    try {
                        ExprParser ep_init(en.init);
                        auto init_expr = ep_init.parseExpr();
                        if (init_expr) dc->constructor_arguments.push_back(init_expr);
                    } catch (...) { }
                }
                vd->declarators.push_back(dc);
            }
            if (cur->declNode) {
                Json entry = vd->json();
                if (vd->is_const) {
                    cur->declNode->constant_section.add_arr(entry);
                } else {
                    cur->declNode->variables_section.add_arr(entry);
                }
            } else {
                emit(vd);
            }
            return;
        }
    }

    if (cur->kind == "type" || cur->kind == "interface" ||
        cur->kind == "enum" ||
        cur->kind == "block_data") {
        return;
    }

   
    cur->executableSeen = true;
    cur->execText.push_back({line, s});

    if (s.rfind("if", 0) == 0 && (s.size() > 2) &&
        (s[2] == '(' || s[2] == ' ')) {
        size_t p = 2;
        while (p < s.size() && s[p] == ' ') p++;
        if (p < s.size() && s[p] == '(') {
            size_t q = closing_parentheses(s, p);
            if (q != std::string::npos) {
                std::string cond =
                    trim(o.substr(p + 1, q - p - 1));
                size_t off = q + 1;
                while (off < s.size() &&
                       s[off] == ' ')
                    off++;
                std::string rest = s.substr(off);
                if (rest == "then") {
                    pushConstruct("if", cname, "",
                                  cond, line);
                    return;
                }
                if (!rest.empty() &&
                    isdigit((unsigned char)rest[0])) {
                    singleConstruct("arithmetic_if",
                                    cond, line);
                    return;
                }
                if (!rest.empty()) {
                    singleConstruct("if_single", cond, line);
                    auto cs = std::make_shared<conditional_statement>();
                    try { 
                        ExprParser ep(cond); 
                        ep.idx_names = collectArrays();
                        cs->condition = ep.parseExpr(); 
                    } catch (...) {}
                    auto t = std::make_shared<compound_statement>();
                    cs->if_true = t;
                    cs->if_false = std::make_shared<compound_statement>();
                    emit(cs);
                    cur->blocks.push_back(t);
                    process(norm{o.substr(off), rest}, line, "", true);
                    cur->blocks.pop_back();
                    return;
                }
            }
        }
    }

    if (std::regex_search(s, rx::reElseIf)) {
        cur->ctrl["else_if"]++;
        cur->decisions++;
        if (!cur->cstack.empty()) {
            auto& c = cur->constructs[cur->cstack.back()];
            if (c.kind == "if" && c.node) {
                auto parent_if = std::dynamic_pointer_cast<conditional_statement>(c.node);
                if (parent_if) {
                    auto new_if = std::make_shared<conditional_statement>();
                    size_t p = s.find("if");
                    if (p != std::string::npos) {
                        size_t op = s.find('(', p);
                        size_t cl = (op != std::string::npos) ? closing_parentheses(s, op) : std::string::npos;
                        if (cl != std::string::npos) {
                            std::string cond = trim(o.substr(op + 1, cl - op - 1));
                            try { 
                                ExprParser ep(cond); 
                                ep.idx_names = collectArrays();
                                new_if->condition = ep.parseExpr(); 
                            } catch (...) {}
                        }
                    }
                    new_if->if_true = std::make_shared<compound_statement>();
                    new_if->if_false = std::make_shared<compound_statement>();
                    
                    parent_if->if_false = new_if;
                    
                    if (!cur->blocks.empty()) cur->blocks.pop_back();
                    cur->blocks.push_back(std::dynamic_pointer_cast<compound_statement>(new_if->if_true));
                    c.node = new_if;
                }
            }
        }
        return;
    }
    
 

    if (s == "else" || s.rfind("else ", 0) == 0) {
        cur->ctrl["else"]++;
        if (!cur->cstack.empty()){
            auto& c = cur->constructs[cur->cstack.back()];
            if (c.kind == "if" && c.node){
                auto cs = std::dynamic_pointer_cast<conditional_statement>(c.node);
                if (cs){
                cur->blocks.pop_back();
                cur->blocks.push_back(std::dynamic_pointer_cast<compound_statement>(cs->if_false));
                }
            }
        }
        return;
    }
    if (s.rfind("elsewhere", 0) == 0) {
        cur->ctrl["elsewhere"]++;
        return;
    }

    if (s == "do" || s.rfind("do ", 0) == 0) {
        size_t p = 2;
        while (p < s.size() && s[p] == ' ') p++;

        std::string lab;
        size_t st = p;
        while (p < s.size() &&
               isdigit((unsigned char)s[p]))
            p++;
        if (p > st) {
            lab = s.substr(st, p - st);
            while (p < s.size() &&
                   (s[p] == ' ' || s[p] == ','))
                p++;
        }

        std::string rest = s.substr(p);
        std::string orest = trim(o.substr(p));

        if (rest.rfind("while", 0) == 0 &&
            (rest.size() == 5 || rest[5] == ' ' ||
             rest[5] == '(')) {
            pushConstruct("do_while", cname, lab,
                          trim(orest.substr(5)), line);
            pushLoopNode("do_while", trim(orest.substr(5)), line);
            return;
        }
        if (rest.rfind("concurrent", 0) == 0) {
            pushConstruct("do_concurrent", cname, lab,
                          trim(orest.substr(10)), line);
            return;
        }
        if (rest.empty() || isAassignment(rest)) {
            pushConstruct("do", cname, lab, orest, line);
            pushLoopNode("do", orest, line);
            return;
        }
    }

    if (std::regex_match(s, m, rx::reSelect)) {
        std::string selKind = "select_" + m[1].str();
        std::string selDetail = trim(o.substr(m.position(2), m.length(2)));
        pushConstruct(selKind, cname, "", selDetail, line);
        if (selKind == "select_case") {
            pushSelectNode(selDetail, line);
        }
        return;
    }


    for (const char* kw : {"where", "forall"}) {
        size_t kl = std::string(kw).size();
        if (s.rfind(kw, 0) == 0 && s.size() > kl &&
            (s[kl] == '(' || s[kl] == ' ')) {
            size_t p = kl;
            while (p < s.size() && s[p] == ' ') p++;

            if (p < s.size() && s[p] == '(') {
                size_t q =
                    closing_parentheses(s, p);
                if (q == std::string::npos) break;

                std::string cond =
                    trim(o.substr(p + 1, q - p - 1)); 
                size_t off = q + 1;
                while (off < s.size() &&
                       s[off] == ' ')
                    off++;

                if (off >= s.size()) {
                    pushConstruct(kw, cname, "",
                                  cond, line);
                    return;
                }
                singleConstruct(
                    std::string(kw) + "_single",
                    cond, line);
                process(
                    norm{o.substr(off),
                         s.substr(off)},
                    line, "", true);
                return;
            }
        }
    }

    if (s.rfind("associate", 0) == 0 && s.size() > 9 &&
        (s[9] == '(' || s[9] == ' ')) {
        pushConstruct("associate", cname, "",
                      trim(o.substr(9)), line);
        return;
    }
    if (s == "block") {
        pushConstruct("block", cname, "", "", line);
        return;
    }
    if (s == "critical" ||
        s.rfind("critical ", 0) == 0) {
        pushConstruct("critical", cname, "", "", line);
        return;
    }

    // CALL с построением AST 
        if (std::regex_search(s, m, rx::reCall)) {
        cur->calls.push_back({m[1], line, false});
        cur->counts["call"]++;
        try {
            std::string callText = trim(o.substr(4));
            ExprParser ep(callText);
            ep.idx_names = collectArrays();
            auto node = ep.parseExpr();
            if (auto fc = std::dynamic_pointer_cast<function_call>(node)) {
                emit(fc);
            }
        } catch (...) {
            warn(line, "не удалось разобрать CALL: " + s);
        }
        return;
    }

    // Присваивание с построением AST 
       if (isAassignment(s)) {
        bool is_ptr = (s.find("=>") != std::string::npos);
        size_t eq_pos = std::string::npos;
        int d = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            char c = s[i];
            if (c == '(' || c == '[') d++;
            else if (c == ')' || c == ']') d--;
            else if (c == '=' && d == 0) {
                char p  = i ? s[i - 1] : 0;
                char nx = i + 1 < s.size() ? s[i + 1] : 0;
                if (nx == '=') { i++; continue; }
                if (p == '=')  { continue; }
                if (p == '<' && i >= 2 && s[i - 2] == '<') { eq_pos = i; break; }
                if (p == '>' && i >= 2 && s[i - 2] == '>') { eq_pos = i; break; }
                if (p == '<' || p == '>' || p == '/') continue;
                eq_pos = i;
                break;
            }
        }

        if (eq_pos != std::string::npos && eq_pos > 0) {
            std::string akind = "assignment";
            size_t lhs_end = eq_pos;

            if (!is_ptr) {
                if (eq_pos >= 2) {
                    std::string two = s.substr(eq_pos - 2, 2);
                    if (two == "**") { akind = "assignment-power"; lhs_end -= 2; }
                    else if (two == "<<") { akind = "assignment-bitwise-shift-left"; lhs_end -= 2; }
                    else if (two == ">>") { akind = "assignment-arithmetic-bitwise-shift-right"; lhs_end -= 2; }
                }
                if (akind == "assignment" && lhs_end == eq_pos && eq_pos >= 1) {
                    char p = s[eq_pos - 1];
                    if      (p == '+') { akind = "assignment-sum";         lhs_end -= 1; }
                    else if (p == '-') { akind = "assignment-difference";  lhs_end -= 1; }
                    else if (p == '*') { akind = "assignment-product";     lhs_end -= 1; }
                    else if (p == '/') { akind = "assignment-quotient";    lhs_end -= 1; }
                    else if (p == '%') { akind = "assignment-modulo";      lhs_end -= 1; }
                    else if (p == '&') { akind = "assignment-bitwise-and"; lhs_end -= 1; }
                    else if (p == '|') { akind = "assignment-bitwise-or";  lhs_end -= 1; }
                    else if (p == '^') { akind = "assignment-bitwise-xor"; lhs_end -= 1; }
                }
            }

            std::string lhs = trim(o.substr(0, lhs_end));
            size_t rhs_off  = (is_ptr ? eq_pos + 2 : eq_pos + 1);
            std::string rhs = trim(o.substr(rhs_off));

            try {
                auto ast = std::make_shared<assignment>();
                ast->assignment_kind = akind;
                ast->assignment_type = "";

                std::set<std::string> arrays = collectArrays();
                ExprParser ep_lhs(lhs);
                ep_lhs.idx_names = arrays;
                auto var_node = ep_lhs.parseExpr();

                if (auto vr = std::dynamic_pointer_cast<variable_ref>(var_node)) {
                    vr->usage = "lvalue";
                    ast->variable = vr;
                } else if (var_node) {
                    ast->variable = var_node;
                }
                ExprParser ep_rhs(rhs);
                ep_rhs.idx_names = arrays; 
                ast->expression = ep_rhs.parseExpr();

                emit(ast);
            } catch (...) {
                warn(line, "не удалось разобрать присваивание: " + s);
            }
        }

        if (is_ptr) cur->counts["pointer_assignment"]++;
        else        cur->counts["assignment"]++;
        return;
    }

    //Прочие операторы

    if (s == "return" || s.rfind("return ", 0) == 0 || s.rfind("return(", 0) == 0) {
        auto r = std::make_shared<return_statement>();
        std::string rest = trim(o.substr(6));
        if (!rest.empty()) {
            try {
                ExprParser ep(rest);
                ep.idx_names = collectArrays();
                r->expression = ep.parseExpr();
            } catch (...) {
                warn(line, "не удалось разобрать RETURN: " + s);
            }
        }
        r->the_last_statement = false;
        emit(r);
        cur->counts["jump"]++;
        return;
    }

    if (s.rfind("go to ", 0) == 0) {
        auto g = std::make_shared<goto_statement>();
        g->target_label = trim(o.substr(6));
        emit(g);
        cur->counts["jump"]++;
        cur->counts["goto"]++;
        return;
    }

    if (s.rfind("goto", 0) == 0 && (s.size() == 4 || s[4] == ' ')) {
        auto g = std::make_shared<goto_statement>();
        g->target_label = trim(o.substr(4));
        emit(g);
        cur->counts["jump"]++;
        cur->counts["goto"]++;
        return;
    }

    if (s.rfind("exit", 0) == 0 && (s.size() == 4 || s[4] == ' ')) {
        auto b = std::make_shared<break_statement>();
        b->label = trim(o.substr(4));
        emit(b);
        cur->counts["jump"]++;
        return;
    }

    if (s.rfind("cycle", 0) == 0 && (s.size() == 5 || s[5] == ' ')) {
        auto c = std::make_shared<continue_statement>();
        c->label = trim(o.substr(5));
        emit(c);
        cur->counts["jump"]++;
        return;
    }

    static const std::set<std::string> ioW = {
        "read", "write", "print", "open", "close",
        "inquire", "rewind", "backspace", "endfile",
        "flush", "wait"};
    static const std::set<std::string> memW = {
        "allocate", "deallocate", "nullify"};
    static const std::set<std::string> jumpW = {
        "stop", "continue", "pause", "error"};

    size_t wl = 0;
    while (wl < s.size() &&
           (isalpha((unsigned char)s[wl]) ||
            s[wl] == '_'))
        wl++;
    std::string w = s.substr(0, wl);

     if (ioW.count(w)) {
        auto io = std::make_shared<io_statement>();
        io->io_type = w;
        io->detail = trim(o); 
        emit(io);
        cur->counts["io"]++;
    } else if (s.rfind("allocate", 0) == 0 && (s.size() == 8 || s[8] == ' ' || s[8] == '(')) {
        auto da = std::make_shared<dynamic_alloc>();
        da->array_flag = (s.find('(') != std::string::npos);
        emit(da); cur->counts["memory"]++;
    } else if (s.rfind("deallocate", 0) == 0 && (s.size() == 10 || s[10] == ' ' || s[10] == '(')) {
        auto dd = std::make_shared<dynamic_dealloc>();
        emit(dd); cur->counts["memory"]++;

    } else if (memW.count(w)) {
        cur->counts["memory"]++;
    } else if (jumpW.count(w)) {
        cur->counts["jump"]++;
    } else {
        try {
            ExprParser ep(o);
            ep.idx_names = collectArrays();
            auto node = ep.parseExpr();
            if (node) {
                auto es = std::make_shared<expression_statement>();
                es->expression = node;
                emit(es);
                cur->counts["expression_statement"]++;
            } else {
                cur->counts["other"]++;
            }
        } catch (...) {
            cur->counts["other"]++;
        }
    }
}