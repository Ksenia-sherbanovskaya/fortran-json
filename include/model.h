#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>
#include "models_json.h"
#include "string_utils.h"
#include "ast.h"
struct inside { 
    std::string name, dims, len, init; 
    bool ptrInit = false; 
};


struct decl { 
    int line = 0; 
    std::string type, kind; 
    std::vector<std::string> attrs; 
    std::vector<inside> ents; 
};

struct construct { 
    std::string kind, name , label, detail; 
    int line = 0, endLine = 0, depth = 0; 
    ExprPtr node;
};

struct call_func { 
    std::string name; 
    int line; 
    bool isFunction; 
};

struct scope {
    std::string kind, name;
    int line = 0, endLine =0;
    scope* parent = nullptr;
    
    bool implicitMain = false, interfaceBody = false, abstractIface = false;
    std::vector<std::string> args;
    std::string result, resultType, parentModule, bind;
    std::vector<std::string> prefixAttrs;
    
    Json uses = Json::A();

    bool implicitNone = false;

    std::vector<std::string> implicitRules;
    
    std::vector<decl> decls;
    std::map<std::string, std::vector<std::string>> extra;
    std::map<std::string, std::string> paramValues;
    std::vector<std::pair<std::string, std::string>> specs;

    Json commons = Json::A();
    
    std::vector<std::string> externals, intrinsics, modProcs;
    std::string defaultAccess;

    bool hasContains = false, hasSave = false, executableSeen = false;
    
    std::vector<construct> constructs;
    std::vector<size_t> cstack;
    std::vector<ExprPtr> bodyStack;
    int maxDepth = 0, decisions = 0;
    std::map<std::string, int> ctrl, counts;
    
    std::vector<call_func> calls;
    std::vector<std::pair<int, std::string>>  execText;
    std::shared_ptr<compound_statement> body = std::make_shared<compound_statement>();
    std::shared_ptr<subroutine_declaration> declNode;
    std::vector<std::shared_ptr<compound_statement>> blocks;
    std::vector<std::unique_ptr<scope>>  children;

};