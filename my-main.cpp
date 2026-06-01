#include "irgen/IRGen.h"

#include <filesystem>

static void print_ir_prelude(ostream &out, const string &input_path) {
    out << "; ModuleID = 'sysy_module'" << endl;
    out << "source_filename = \"" << input_path << "\"" << endl;
}

static string token_class(int number) {
    if (number >= 1 && number <= 8) return "KW";
    if ((number >= 9 && number <= 22) || number == 32) return "OP";
    if (number >= 23 && number <= 28) return "SE";
    if (number == 29) return "IDN";
    if (number == 30) return "FLOAT";
    if (number == 31) return "INT";
    return "ERROR";
}

static void dump_lexer_output(ostream &out, queue<Token> tokens) {
    while (!tokens.empty()) {
        Token tok = tokens.front();
        tokens.pop();
        string cls = token_class(tok.number);
        out << tok.lexeme << "\t<" << cls << ",";
        if (cls == "IDN" || cls == "INT" || cls == "FLOAT") {
            out << tok.lexeme;
        } else if (cls == "ERROR") {
            out << tok.line << "," << tok.col;
        } else {
            out << tok.number;
        }
        out << ">" << endl;
    }
}

int main(int argc, char **argv) {
    try {
        string in_file_name;
        string out_dir_name;

        if (argc >= 3) {
            in_file_name = argv[1];
            out_dir_name = argv[2];
        } else {
            cin >> in_file_name >> out_dir_name;
        }

        if (in_file_name.empty() || out_dir_name.empty()) {
            cerr << "[Error] Missing input or output directory path." << endl;
            return 1;
        }

        filesystem::path out_dir(out_dir_name);
        if (filesystem::exists(out_dir) && !filesystem::is_directory(out_dir)) {
            cerr << "[Error] Output path is not a directory: " << out_dir_name << endl;
            return 1;
        }
        filesystem::path input_path(in_file_name);
        string base_name = input_path.stem().string();
        filesystem::path case_dir = out_dir / base_name;
        filesystem::create_directories(case_dir);

        filesystem::path run_log_path = case_dir / (base_name + ".run.log");
        ofstream run_log(run_log_path);
        auto log_step = [&](const string &msg) {
            if (run_log.is_open()) {
                run_log << msg << endl;
                run_log.flush();
            }
            cerr << msg << endl;
        };

        log_step("[Run] start");

        filesystem::path lex_path = case_dir / "18 lex.tsv";
        filesystem::path parse_path = case_dir / "18 gra.tsv";
        filesystem::path ir_path = case_dir / "18 ir.tsv";
        filesystem::path ui_case_dir = filesystem::path("ui") / "result" / base_name;
        filesystem::create_directories(ui_case_dir);
        filesystem::path ui_ast_path = ui_case_dir / (base_name + ".ast.json");

        ofstream lex_out(lex_path);
        ofstream parse_out(parse_path);
        ofstream ir_out(ir_path);
        if (!lex_out.is_open()) {
            log_step("[Error] Cannot open lexer output file: " + lex_path.string());
            return 1;
        }
        if (!parse_out.is_open()) {
            log_step("[Error] Cannot open parser output file: " + parse_path.string());
            return 1;
        }
        if (!ir_out.is_open()) {
            log_step("[Error] Cannot open IR output file: " + ir_path.string());
            return 1;
        }

        init_lexer();
        log_step("[Run] lexer init");
        queue<Token> tokens = lexical_analyze(in_file_name);
        log_step("[Run] lexical analyze complete");
        queue<Token> tokens_copy = tokens;
        dump_lexer_output(lex_out, tokens_copy);
        log_step("[Run] lexer output written");

        Parser parser;
        init_parser(parser);
        log_step("[Run] parser init");
        streambuf *old_cout = cout.rdbuf(parse_out.rdbuf());
        auto [parse_has_error, root] = parse(parser, tokens);
        cout.rdbuf(old_cout);
        log_step("[Run] parse complete");
        if (parse_has_error || root == nullptr) {
            log_step("[Error] Parse failed.");
            return 1;
        }
        dump_tree_json(root, ui_ast_path.string());
        log_step("[Run] AST written");

        Module *module = new Module("sysy_module");
        IRGenerator gen(module);
        log_step("[Run] IR generator created");
        gen.generate(root);
        log_step("[Run] IR generation complete");

        if (gen.has_errors()) {
            for (const auto &err : gen.get_errors()) {
                log_step(err);
            }
            return 1;
        }


        print_ir_prelude(ir_out, in_file_name);
        ir_out << module->print();
        log_step("[Run] IR output written");
        return 0;
    } catch (const std::exception &ex) {
        cerr << "[Error] Unhandled exception: " << ex.what() << endl;
        return 1;
    } catch (...) {
        cerr << "[Error] Unhandled unknown exception." << endl;
        return 1;
    }
}
