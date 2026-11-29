#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include "string_utils.h"
#include "parser.h"
#include "models_json.h"
#include "ast.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: " << argv[0] << " <file.f90>\n";
        return 1;
    }

    std::ifstream in(argv[1]);
    if (!in) {
        std::cerr << "cannot open " << argv[1] << "\n";
        return 1;
    }

    std::vector<std::string> lines;
    std::string ln;
    while (std::getline(in, ln)) lines.push_back(ln);

    stats st;
    std::vector<oneOperation> ops = readFree(lines, st);

    Parser p;
    p.run(ops);

    Json root = Json::O();
    root.add_str("source", Json::S(argv[1]));
    root.add_str("lines", Json::N((long long)lines.size()));
    root.add_str("statements", Json::N((long long)p.nStatements));

    Json units = Json::A();
    for (const auto& ch : p.root.children) {
        Json u = Json::O();
        u.add_str("kind", Json::S(ch->kind));
        u.add_str("name", Json::S(ch->name));
        u.add_str("line", Json::N((long long)ch->line));
        u.add_str("end-line", Json::N((long long)ch->endLine));
        if (ch->declNode) {
            u.add_str("declaration", ch->declNode->json());
        } else {
            u.add_str("body", ch->body->json());
        }
        units.add_arr(u);
    }
    root.add_str("units", units);

    if (!p.includes.empty()) {
        Json inc = Json::A();
        for (const auto& s : p.includes) inc.add_arr(Json::S(s));
        root.add_str("includes", inc);
    }
    if (!p.warnings.empty()) {
        Json w = Json::A();
        for (const auto& s : p.warnings) w.add_arr(Json::S(s));
        root.add_str("warnings", w);
    }

    root.dump(std::cout);
    std::cout << "\n";
    return 0;
}