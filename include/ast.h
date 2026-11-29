#pragma once
#include <string>
#include <vector>
#include <memory>
#include "models_json.h"
#include <set>


struct ast_node;
using ExprPtr = std::shared_ptr<ast_node>;

struct ast_node {
    virtual ~ast_node() = default;
    virtual Json json() const = 0;
};

//литтералы и ссылки
struct literal_constant : ast_node {
    std::string const_type; 
    std::string value;
    Json json() const override {
        Json j = Json::O();                                  
        j.add_str("type", Json::S("literal-constant"));
        j.add_str("constant-type", Json::S(const_type));
        j.add_str("constant-value", Json::S(value));
        return j;
    }
};


struct variable_ref : ast_node {
    std::string variable_name;
    std::string variable_type;
    std::string usage;  
    Json json() const override {
        Json j = Json::O();                                   
        j.add_str("type", Json::S("variable-reference"));
        j.add_str("variable-name", Json::S(variable_name));
        j.add_str("variable-type", Json::S(variable_type));
        j.add_str("variable-usage", Json::S(usage));
        return j;
    }
};

//  Бин операции
struct binary : ast_node {
    std::string op_type;
    std::string result_type;
    std::shared_ptr<ast_node> left;
    std::shared_ptr<ast_node> right;
    Json json() const override {
        auto safe = [](const std::shared_ptr<ast_node>& n) {
            return n ? n->json() : Json::O();
        };
        Json j = Json::O();                                   
        j.add_str("type", Json::S(op_type));
        j.add_str("result-type", Json::S(result_type));
        j.add_str("left", safe(left));
        j.add_str("right", safe(right));
        return j;
    }
};

//присваивание
struct assignment : ast_node {
    std::string assignment_kind = "assignment";   
    std::string assignment_type;                  
    ExprPtr variable;
    ExprPtr expression;

    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S(assignment_kind));
        j.add_str("assignment-type", Json::S(assignment_type));
        j.add_str("variable",   variable   ? variable->json()   : Json::O());
        j.add_str("expression", expression ? expression->json() : Json::O());
        return j;
    }
};

//усл опреатор
struct conditional_statement : ast_node {
    std::shared_ptr<ast_node> condition;
    std::shared_ptr<ast_node> if_true;
    std::shared_ptr<ast_node> if_false;
    Json json() const override {
        Json j = Json::O();                                    
        j.add_str("type", Json::S("conditional-statement"));  
        j.add_str("condition", condition ? condition->json() : Json::O());
        j.add_str("if-true", if_true ? if_true->json() : Json::O());
        j.add_str("if-false", if_false ? if_false->json() : Json::O());
        return j;
    }
};



//функции
struct function_call : ast_node {
    std::string f_name;
    std::string result_type;
    std::vector<std::shared_ptr<ast_node>> arguments;

    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("function-call"));
        j.add_str("function-name", Json::S(f_name));   
        j.add_str("result-type", Json::S(result_type));
        Json args_arr = Json::A();
        for (const auto& arg : arguments) {
            args_arr.add_arr(arg ? arg->json() : Json::O());
        }
        j.add_str("arguments", args_arr);
        return j;
    }
};

//Операции 
struct unary : ast_node {
    std::string op_type;  // "logical-not", "negation"
    std::string result_type;
    ExprPtr argument;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S(op_type));
        j.add_str("result-type", Json::S(result_type));
        j.add_str("argument", argument ? argument->json() : Json::O());
        return j;
    }
};
//скобки
struct parentheses : ast_node {
    std::string result_type;
    ExprPtr argument;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("parentheses"));
        j.add_str("result-type", Json::S(result_type));
        j.add_str("argument", argument ? argument->json() : Json::O());
        return j;
    }
};

//индексация массива
struct index_node : ast_node {  // a(i,j)
    ExprPtr array_expression;
    std::string result_type;
    std::vector<ExprPtr> indices;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("index"));
        j.add_str("array-expression", array_expression ? array_expression->json() : Json::O());
        j.add_str("result-type", Json::S(result_type));
        Json idx = Json::A();
        for (const auto& i : indices) idx.add_arr(i->json());
        j.add_str("indices", idx);
        return j;
    }
};

//строки
struct string_concatenation : ast_node {
    std::string result_type = "string";
    ExprPtr left, right;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("string-concatenation"));
        j.add_str("result-type", Json::S(result_type));
        j.add_str("left", left ? left->json() : Json::O());
        j.add_str("right", right ? right->json() : Json::O());
        return j;
    }
};

//Оператор-выражение
struct expression_statement : ast_node {
    ExprPtr expression;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("expression-statement"));
        j.add_str("expression", expression ? expression->json() : Json::O());
        return j;
    }
};

//составной оператор
struct compound_statement : ast_node {
    std::vector<ExprPtr> statements;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("compound-statement"));
        Json stmts = Json::A();
        for (const auto& s : statements) {
        if (s) stmts.add_arr(s->json());
        }
        j.add_str("statements", stmts);
        return j;
    }
};

//DO
struct loop_statement : ast_node {
    ExprPtr begin_condition;
    ExprPtr end_condition;
    ExprPtr loop_index;
    ExprPtr loop_initialization;
    ExprPtr loop_pass_to_next_iteration;
    ExprPtr loop_body;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("loop-statement"));
        j.add_str("begin-condition", begin_condition ? begin_condition->json() : Json::O());
        j.add_str("end-condition", end_condition ? end_condition->json() : Json::O());
        j.add_str("loop-index", loop_index ? loop_index->json() : Json::O());
        j.add_str("loop-initialization", loop_initialization ? loop_initialization->json() : Json::O());
        j.add_str("loop-pass-to-next-iteration", loop_pass_to_next_iteration ? loop_pass_to_next_iteration->json() : Json::O());
        j.add_str("loop-body", loop_body ? loop_body->json() : Json::O());
        return j;
    }
};

//оптимизация
struct return_statement : ast_node {
    ExprPtr expression;
    bool the_last_statement = false;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("return-statement"));
        j.add_str("expression", expression ? expression->json() : Json::O());
        j.add_str("the-last-statement", Json::B(the_last_statement));
        return j;
    }
};


struct goto_statement : ast_node {
    std::string target_label;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("goto-statement"));
        j.add_str("target-label", Json::S(target_label));
        return j;
    }
};
struct break_statement : ast_node {
    std::string label;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("break-statement"));
        j.add_str("label", Json::S(label));
        return j;
    }
};

struct continue_statement : ast_node {
    std::string label;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("continue-statement"));
        j.add_str("label", Json::S(label));
        return j;
    }
};

struct choose_statement : ast_node {  // SELECT CASE
    bool pass_control = false;
    ExprPtr expression_to_analyze;
    std::vector<std::pair<std::string, ExprPtr>> variants;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("choose-statement"));
        j.add_str("pass-control", Json::B(pass_control));
        j.add_str("expression-to-analyze", expression_to_analyze ? expression_to_analyze->json() : Json::O());
        Json vars = Json::A();
        for (const auto& [lbl, body] : variants) {
            Json v = Json::O();
            v.add_str("type", Json::S("choose-variant"));
            v.add_str("condition-label", Json::S(lbl));
            v.add_str("variant-body", body ? body->json() : Json::O());
            vars.add_arr(v);
        }
        j.add_str("variants", vars);
        return j;
    }
};

// Декларации
struct declarator : ast_node {
    std::string variable_type;
    std::string variable_name;
    bool reference = false;
    std::string constructor_name;
    std::vector<ExprPtr> constructor_arguments;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("declarator"));
        j.add_str("variable-type", Json::S(variable_type));
        j.add_str("variable-name", Json::S(variable_name));
        j.add_str("reference", Json::B(reference));
        j.add_str("constructor-name", Json::S(constructor_name));
        Json args = Json::A();
        for (const auto& a : constructor_arguments)
            args.add_arr(a ? a->json() : Json::O());
        j.add_str("constructor-arguments", args);
        return j;
    }
};

struct variables_declaration : ast_node {
    bool global = false;
    bool is_static = false;
    bool is_const = false;
    std::vector<ExprPtr> declarators;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("variables-declaration"));
        j.add_str("global", Json::B(global));
        j.add_str("static", Json::B(is_static));
        j.add_str("const", Json::B(is_const));
        Json decls = Json::A();
        for (const auto& d : declarators)
            decls.add_arr(d ? d->json() : Json::O());
        j.add_str("declarators", decls);
        return j;
    }
};

//заголовки и секции тела
struct subroutine_declaration : ast_node {
    std::string subroutine_name;
    std::string result_type;
    std::vector<ExprPtr> arguments_declarators;
    Json constant_section   = Json::A();
    Json type_section       = Json::A();
    Json variables_section  = Json::A();
    Json subroutines_section = Json::A();
    ExprPtr subroutine_body;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("subroutine-declaration"));
        j.add_str("subroutine-name", Json::S(subroutine_name));
        j.add_str("result-type", Json::S(result_type));
        Json args = Json::A();
        for (const auto& a : arguments_declarators)
            args.add_arr(a ? a->json() : Json::O());
        j.add_str("arguments-declarators", args);
        j.add_str("constant-section",    constant_section);
        j.add_str("type-section",        type_section);
        j.add_str("variables-section",   variables_section);
        j.add_str("subroutines-section", subroutines_section);
        j.add_str("subroutine-body", subroutine_body ? subroutine_body->json() : Json::O());
        return j;
    }
};

//сдвиги
struct shift_op : ast_node {
    std::string op_type;
    std::string result_type = "int";
    ExprPtr amount;
    ExprPtr argument;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S(op_type));
        j.add_str("result-type", Json::S(result_type));
        j.add_str("amount", amount ? amount->json() : Json::O());
        j.add_str("argument", argument ? argument->json() : Json::O());
        return j;
    }
};

struct component_ref : ast_node {
    ExprPtr object;
    std::string field;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("component-reference"));
        j.add_str("object", object ? object->json() : Json::O());
        j.add_str("field", Json::S(field));
        return j;
    }
};

struct io_statement : ast_node {
    std::string io_type;  // "print" или "write"
    std::string detail;   // остальной текст (например, "*, x")
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("io-statement"));
        j.add_str("io-type", Json::S(io_type));
        j.add_str("detail", Json::S(detail));
        return j;
    }
};

struct type_cast : ast_node {
    std::string result_type;
    ExprPtr argument;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("type-cast"));
        j.add_str("result-type", Json::S(result_type));
        j.add_str("argument", argument ? argument->json() : Json::O());
        return j;
    }
};

struct label_node : ast_node {
    std::string label_name;
    ExprPtr statement;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("label"));
        j.add_str("label-name", Json::S(label_name));
        j.add_str("statement", statement ? statement->json() : Json::O());
        return j;
    }
};

struct struct_type : ast_node {
    std::string name;
    std::vector<ExprPtr> base_structs, fields, methods, friends;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("struct-type"));
        j.add_str("name", Json::S(name));
        auto arr = [](const std::vector<ExprPtr>& v) {
            Json a = Json::A();
            for (const auto& x : v) a.add_arr(x ? x->json() : Json::O());
            return a;
        };
        j.add_str("base-structs", arr(base_structs));
        j.add_str("fields", arr(fields));
        j.add_str("methods", arr(methods));
        j.add_str("friends", arr(friends));
        return j;
    }
};

struct dynamic_alloc : ast_node {
    bool array_flag = false;
    ExprPtr address_hint;
    std::string element_type;
    std::string variable_type;
    ExprPtr amount_of_elements;
    std::string constructor_name;
    std::vector<ExprPtr> constructor_arguments;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("dynamic-memory-allocation"));
        j.add_str("array-flag", Json::B(array_flag));
        j.add_str("address-hint", address_hint ? address_hint->json() : Json::O());
        if (array_flag) {
            j.add_str("element-type", Json::S(element_type));
            j.add_str("amount-of-elements", amount_of_elements ? amount_of_elements->json() : Json::O());
        } else {
            j.add_str("variable-type", Json::S(variable_type));
        }
        j.add_str("constructor-name", Json::S(constructor_name));
        Json args = Json::A();
        for (const auto& a : constructor_arguments) args.add_arr(a ? a->json() : Json::O());
        j.add_str("constructor-arguments", args);
        return j;
    }
};

struct dynamic_dealloc : ast_node {
    bool array_flag = false;
    std::string element_type;
    std::string variable_type;
    ExprPtr amount_of_elements;
    ExprPtr pointer;
    std::string destructor_name;
    std::vector<ExprPtr> destructor_arguments;
    Json json() const override {
        Json j = Json::O();
        j.add_str("type", Json::S("dynamic-memory-deallocation"));
        j.add_str("array-flag", Json::B(array_flag));
        if (array_flag) {
            j.add_str("element-type", Json::S(element_type));
            j.add_str("amount-of-elements", amount_of_elements ? amount_of_elements->json() : Json::O());
            j.add_str("pointer", pointer ? pointer->json() : Json::O());
        } else {
            j.add_str("variable-type", Json::S(variable_type));
        }
        j.add_str("destructor-name", Json::S(destructor_name));
        Json args = Json::A();
        for (const auto& a : destructor_arguments) args.add_arr(a ? a->json() : Json::O());
        j.add_str("destructor-arguments", args);
        return j;
    }
};