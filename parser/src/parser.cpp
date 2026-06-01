#include "parser/parser.h"

#include <iomanip>
#include <sstream>

void add_production(SLRGrammar &grammar, const string &left, const vector<string> &right) {
    grammar.productions.push_back({left, right});
}

bool is_non_terminal(const SLRGrammar &grammar, const string &symbol) {
    return grammar.non_terminals.count(symbol) > 0;
}

bool is_terminal(const SLRGrammar &grammar, const string &symbol) {
    return symbol != EPSILON_SYMBOL && grammar.terminals.count(symbol) > 0;
}

void build_symbols(SLRGrammar &grammar) {
    grammar.non_terminals.clear();
    grammar.terminals.clear();

    for (const Production &production : grammar.productions) {
        grammar.non_terminals.insert(production.left);
    }

    for (const Production &production : grammar.productions) {
        for (const string &symbol : production.right) {
            if (symbol != EPSILON_SYMBOL && !grammar.non_terminals.count(symbol)) {
                grammar.terminals.insert(symbol);
            }
        }
    }
}

void build_grammar(SLRGrammar &grammar) {
    grammar.productions.clear();
    grammar.non_terminals.clear();
    grammar.terminals.clear();
    grammar.first_sets.clear();
    grammar.follow_sets.clear();
    grammar.item_sets.clear();
    grammar.to_item_sets_id.clear();
    grammar.transitions.clear();

    // Augmented grammar, kept as production 0 for accept.
    add_production(grammar, AUGMENTED_START, {"Program"});

    // 1. Program -> compUnit
    add_production(grammar, "Program", {"compUnit"});

    // 2. compUnit -> (decl | funcDef)* EOF
    add_production(grammar, "compUnit", {"compUnitItemList"});
    add_production(grammar, "compUnitItemList", {"compUnitItemList", "compUnitItem"});
    add_production(grammar, "compUnitItemList", {EPSILON_SYMBOL});
    add_production(grammar, "compUnitItem", {"constDecl"});
    add_production(grammar, "compUnitItem", {"bType", "Ident", "itemRest"});
    add_production(grammar, "compUnitItem", {"void", "Ident", "(", "funcFParamsOptional", ")", "block"});
    add_production(grammar, "itemRest", {"(", "funcFParamsOptional", ")", "block"});
    add_production(grammar, "itemRest", {"varDeclRest"});
    add_production(grammar, "varDeclRest", {"varInit", "varDefList", ";"});
    add_production(grammar, "varInit", {"=", "initVal"});
    add_production(grammar, "varInit", {EPSILON_SYMBOL});

    // 3. decl -> constDecl | varDecl
    add_production(grammar, "decl", {"constDecl"});
    add_production(grammar, "decl", {"varDecl"});

    // 4. constDecl -> 'const' bType constDef (',' constDef)* ';'
    add_production(grammar, "constDecl", {"const", "bType", "constDef", "constDefList", ";"});
    add_production(grammar, "constDefList", {",", "constDef", "constDefList"});
    add_production(grammar, "constDefList", {EPSILON_SYMBOL});

    // 5. bType -> 'int' | 'float'
    add_production(grammar, "bType", {"int"});
    add_production(grammar, "bType", {"float"});

    // 6. constDef -> Ident '=' constInitVal
    add_production(grammar, "constDef", {"Ident", "=", "constInitVal"});

    // 7. constInitVal -> constExp
    add_production(grammar, "constInitVal", {"constExp"});

    // 8. varDecl -> bType varDef (',' varDef)* ';'
    add_production(grammar, "varDecl", {"bType", "varDef", "varDefList", ";"});
    add_production(grammar, "varDefList", {",", "varDef", "varDefList"});
    add_production(grammar, "varDefList", {EPSILON_SYMBOL});

    // 9. varDef -> Ident | Ident '=' initVal
    add_production(grammar, "varDef", {"Ident"});
    add_production(grammar, "varDef", {"Ident", "=", "initVal"});

    // 10. initVal -> exp
    add_production(grammar, "initVal", {"exp"});

    // 11. funcDef -> funcType Ident '(' (funcFParams)? ')' block
    add_production(grammar, "funcFParamsOptional", {"funcFParams"});
    add_production(grammar, "funcFParamsOptional", {EPSILON_SYMBOL});

    // 13. funcFParams -> funcFParam (',' funcFParam)*
    add_production(grammar, "funcFParams", {"funcFParam", "funcFParamList"});
    add_production(grammar, "funcFParamList", {",", "funcFParam", "funcFParamList"});
    add_production(grammar, "funcFParamList", {EPSILON_SYMBOL});

    // 14. funcFParam -> bType Ident
    add_production(grammar, "funcFParam", {"bType", "Ident"});

    // 15. block -> '{' (blockItem)* '}'
    add_production(grammar, "block", {"{", "blockItemList", "}"});
    add_production(grammar, "blockItemList", {"blockItem", "blockItemList"});
    add_production(grammar, "blockItemList", {EPSILON_SYMBOL});

    // 16. blockItem -> decl | stmt
    add_production(grammar, "blockItem", {"decl"});
    add_production(grammar, "blockItem", {"stmt"});

    // 17. stmt -> lVal '=' exp ';' | (exp)? ';' | block | 'if' '(' cond ')' stmt ('else' stmt)? | 'return' (exp)? ';'
    add_production(grammar, "stmt", {"lVal", "=", "exp", ";"});
    add_production(grammar, "stmt", {"expOptional", ";"});
    add_production(grammar, "stmt", {"block"});
    add_production(grammar, "stmt", {"if", "(", "cond", ")", "stmt", "elseOptional"});
    add_production(grammar, "stmt", {"return", "expOptional", ";"});
    add_production(grammar, "expOptional", {"exp"});
    add_production(grammar, "expOptional", {EPSILON_SYMBOL});
    add_production(grammar, "elseOptional", {"else", "stmt"});
    add_production(grammar, "elseOptional", {EPSILON_SYMBOL});

    // 18. exp -> addExp
    add_production(grammar, "exp", {"lOrExp"});

    // 19. cond -> lOrExp
    add_production(grammar, "cond", {"lOrExp"});

    // 20. lVal -> Ident
    add_production(grammar, "lVal", {"Ident"});

    // 21. primaryExp -> '(' exp ')' | lVal | number
    add_production(grammar, "primaryExp", {"(", "exp", ")"});
    add_production(grammar, "primaryExp", {"lVal"});
    add_production(grammar, "primaryExp", {"number"});

    // 22. number -> IntConst | floatConst
    add_production(grammar, "number", {"IntConst"});
    add_production(grammar, "number", {"floatConst"});

    // 23. unaryExp -> primaryExp | Ident '(' (funcRParams)? ')' | unaryOp unaryExp
    add_production(grammar, "unaryExp", {"primaryExp"});
    add_production(grammar, "unaryExp", {"Ident", "(", "funcRParamsOptional", ")"});
    add_production(grammar, "unaryExp", {"unaryOp", "unaryExp"});
    add_production(grammar, "funcRParamsOptional", {"funcRParams"});
    add_production(grammar, "funcRParamsOptional", {EPSILON_SYMBOL});

    // 24. unaryOp -> '+' | '-' | '!'
    add_production(grammar, "unaryOp", {"+"});
    add_production(grammar, "unaryOp", {"-"});
    add_production(grammar, "unaryOp", {"!"});

    // 25. funcRParams -> funcRParam (',' funcRParam)*
    add_production(grammar, "funcRParams", {"funcRParam", "funcRParamList"});
    add_production(grammar, "funcRParamList", {",", "funcRParam", "funcRParamList"});
    add_production(grammar, "funcRParamList", {EPSILON_SYMBOL});

    // 26. funcRParam -> exp
    add_production(grammar, "funcRParam", {"exp"});

    // 27. mulExp -> unaryExp | mulExp ('*' | '/' | '%') unaryExp
    add_production(grammar, "mulExp", {"unaryExp"});
    add_production(grammar, "mulExp", {"mulExp", "*", "unaryExp"});
    add_production(grammar, "mulExp", {"mulExp", "/", "unaryExp"});
    add_production(grammar, "mulExp", {"mulExp", "%", "unaryExp"});

    // 28. addExp -> mulExp | addExp ('+' | '-') mulExp
    add_production(grammar, "addExp", {"mulExp"});
    add_production(grammar, "addExp", {"addExp", "+", "mulExp"});
    add_production(grammar, "addExp", {"addExp", "-", "mulExp"});

    // 29. relExp -> addExp | relExp ('<' | '>' | '<=' | '>=') addExp
    add_production(grammar, "relExp", {"addExp"});
    add_production(grammar, "relExp", {"relExp", "<", "addExp"});
    add_production(grammar, "relExp", {"relExp", ">", "addExp"});
    add_production(grammar, "relExp", {"relExp", "<=", "addExp"});
    add_production(grammar, "relExp", {"relExp", ">=", "addExp"});

    // 30. eqExp -> relExp | eqExp ('==' | '!=') relExp
    add_production(grammar, "eqExp", {"relExp"});
    add_production(grammar, "eqExp", {"eqExp", "==", "relExp"});
    add_production(grammar, "eqExp", {"eqExp", "!=", "relExp"});

    // 31. lAndExp -> eqExp | lAndExp '&&' eqExp
    add_production(grammar, "lAndExp", {"eqExp"});
    add_production(grammar, "lAndExp", {"lAndExp", "&&", "eqExp"});

    // 32. lOrExp -> lAndExp | lOrExp '||' lAndExp
    add_production(grammar, "lOrExp", {"lAndExp"});
    add_production(grammar, "lOrExp", {"lOrExp", "||", "lAndExp"});

    // 33. constExp -> addExp
    add_production(grammar, "constExp", {"addExp"});

    build_symbols(grammar);
}

set<string> first_of_sequence(const SLRGrammar &grammar, const vector<string> &symbols) {
    set<string> result;
    if (symbols.empty()) {
        result.insert(EPSILON_SYMBOL);
        return result;
    }

    for (const string &symbol : symbols) {
        auto it = grammar.first_sets.find(symbol);
        if (it == grammar.first_sets.end()) {
            throw runtime_error("first_of_sequence: unknown symbol " + symbol);
        }
        for (const string &item : it->second) {
            if (item != EPSILON_SYMBOL) result.insert(item);
        }
        if (!it->second.count(EPSILON_SYMBOL)) {
            return result;
        }
    }

    result.insert(EPSILON_SYMBOL);
    return result;
}

void compute_first_sets(SLRGrammar &grammar) {
    grammar.first_sets.clear();
    grammar.first_sets[EPSILON_SYMBOL].insert(EPSILON_SYMBOL);
    for (const string &terminal : grammar.terminals)
        grammar.first_sets[terminal].insert(terminal);

    for (const string &non_terminal : grammar.non_terminals)
        grammar.first_sets[non_terminal];

    bool changed = true;
    while (changed) {
        changed = false;
        for (const Production &production : grammar.productions) {
            set<string> seq_first = first_of_sequence(grammar, production.right);
            for (const string &symbol : seq_first) {
                if (!grammar.first_sets[production.left].count(symbol)) {
                    grammar.first_sets[production.left].insert(symbol);
                    changed = true;
                }
            }
        }
    }
}

void compute_follow_sets(SLRGrammar &grammar) {
    grammar.follow_sets.clear();
    for (const string &non_terminal : grammar.non_terminals)
        grammar.follow_sets[non_terminal];
    grammar.follow_sets["Program'"].insert(EOF_SYMBOL);

    bool changed = true;
    while (changed) {
        changed = false;
        for (const Production &production : grammar.productions) {
            const vector<string> &right = production.right;
            for (int i = 0; i < right.size(); i++) {
                const string &symbol = right[i];
                if (!is_non_terminal(grammar, symbol)) continue;

                vector<string> beta(right.begin() + i + 1, right.end());
                set<string> beta_first = first_of_sequence(grammar, beta);
                for (const string &item : beta_first) {
                    if (item != EPSILON_SYMBOL && !grammar.follow_sets[symbol].count(item)) {
                        grammar.follow_sets[symbol].insert(item);
                        changed = true;
                    }
                }
                if (beta.empty() || beta_first.count(EPSILON_SYMBOL)) {
                    for (const string &item : grammar.follow_sets[production.left]) {
                        if (!grammar.follow_sets[symbol].count(item)) {
                            grammar.follow_sets[symbol].insert(item);
                            changed = true;
                        }
                    }
                }
            }
        }
    }
}

bool is_reduce_item (const SLRGrammar &grammar, const LR0Item &item) {
    Production now = grammar.productions[item.production_index];
    if (now.right.size() == 1 && now.right[0] == EPSILON_SYMBOL) return true;
    return item.dot_pos == now.right.size();
}

string symbol_after_dot (const SLRGrammar &grammar, const LR0Item &item) {
    if (is_reduce_item(grammar, item)) {
        throw runtime_error("symbol_after_dot error");
    }
    return grammar.productions[item.production_index].right[item.dot_pos];
}

LR0Item move_dot_right (const SLRGrammar &grammar, const LR0Item &item) {
    if (is_reduce_item(grammar, item)) {
        throw runtime_error("move_dot_right");
    }
    LR0Item res = item;
    res.dot_pos++;
    return res;
}

LR0Item make_new_LR0Item(int idx) {
    LR0Item res;
    res.production_index = idx;
    res.dot_pos = 0;
    return res;
}

set<LR0Item> closure(const SLRGrammar &grammar, set<LR0Item> items) {
    set<LR0Item> new_items;
    while (true) {
        for (auto item : items) {
            if (is_reduce_item(grammar, item)) continue;
            string symbol = symbol_after_dot(grammar, item);
            if (!is_non_terminal(grammar, symbol)) continue;
            for (int i = 0; i < grammar.productions.size(); i++) {
                Production production = grammar.productions[i];
                if (symbol == production.left) {
                    LR0Item new_item = make_new_LR0Item(i);
                    if (!items.count(new_item)) new_items.insert(new_item);
                }
            }
        }
        if (new_items.empty()) return items;
        for (auto new_item : new_items) items.insert(new_item);
        new_items.clear();
    }
}

set<LR0Item> goto_items(const SLRGrammar &grammar, const set<LR0Item> &items, const string &symbol) {
    set<LR0Item> res;
    for (auto item : items) {
        if (is_reduce_item(grammar, item)) continue;
        if (symbol_after_dot(grammar, item) == symbol) res.insert(move_dot_right(grammar, item));
    }
    return closure(grammar, res);
}

void build_lr0_item_sets(SLRGrammar &grammar) {
    grammar.item_sets.clear();
    grammar.to_item_sets_id.clear();
    grammar.transitions.clear();

    set<LR0Item> begin;
    begin.insert(make_new_LR0Item(0));
    begin = closure(grammar, begin);
    grammar.item_sets.push_back(begin);
    grammar.to_item_sets_id[begin] = 0;
    for (int i = 0; i < grammar.item_sets.size(); i++) {
        set<string> next_string;
        for (auto item : grammar.item_sets[i]) {
            if (is_reduce_item(grammar, item)) continue;
            next_string.insert(symbol_after_dot(grammar, item));
        }
        for (auto s : next_string) {
            set<LR0Item> new_item_set = goto_items(grammar, grammar.item_sets[i], s);
            if (new_item_set.empty()) continue;
            if (!grammar.to_item_sets_id.count(new_item_set)) {
                grammar.to_item_sets_id[new_item_set] = grammar.item_sets.size();
                grammar.item_sets.push_back(new_item_set);
            }
            grammar.transitions[{i, s}] = grammar.to_item_sets_id[new_item_set];
        }
    }
}

Action error_Action() {
    Action res;
    res.type = "error";
    res.next_state = -1;
    res.production_index = -1;
    return res;
}

Action shift_Action(int next_state) {
    Action res;
    res.type = "shift";
    res.next_state = next_state;
    res.production_index = -1;
    return res;
}

Action reduce_Action(int production_index) {
    Action res;
    res.type = "reduce";
    res.next_state = -1;
    res.production_index = production_index;
    return res;
}

Action accept_Action() {
    Action res;
    res.type = "accept";
    res.next_state = -1;
    res.production_index = 0;
    return res;
}

bool can_fill_action(const Action &action) {
    return action.type.empty() || action.type == "error";
}

bool is_dangling_else_conflict(const SLRGrammar &grammar, const string &symbol,
                               const Action &old_action, const Action &new_action) {
    if (symbol != "else") return false;
    if (old_action.type != "shift") return false;
    if (new_action.type != "reduce") return false;

    const Production &production = grammar.productions[new_action.production_index];
    return production.left == "elseOptional" &&
        production.right.size() == 1 &&
        production.right[0] == EPSILON_SYMBOL;
}

////--------------------------------------
//void debug_print_production(const SLRGrammar &grammar, int production_index) {
//    const Production &production = grammar.productions[production_index];
//    cout << production_index << ": " << production.left << " -> ";
//    if (production.right.size() == 1 && production.right[0] == EPSILON_SYMBOL) {
//        cout << EPSILON_SYMBOL;
//    } else {
//        for (const string &symbol : production.right) {
//            cout << symbol << " ";
//        }
//    }
//    cout << endl;
//}
//
//void debug_print_item(const SLRGrammar &grammar, const LR0Item &item) {
//    const Production &production = grammar.productions[item.production_index];
//    cout << item.production_index << ": " << production.left << " -> ";
//
//    if (production.right.size() == 1 && production.right[0] == EPSILON_SYMBOL) {
//        cout << ".";
//    } else {
//        for (int i = 0; i <= production.right.size(); i++) {
//            if (i == item.dot_pos) cout << ". ";
//            if (i < production.right.size()) cout << production.right[i] << " ";
//        }
//    }
//    cout << endl;
//}
//
//void debug_print_action(const Action &action) {
//    cout << action.type;
//    if (action.type == "shift") cout << " " << action.next_state;
//    if (action.type == "reduce") cout << " " << action.production_index;
//    if (action.type == "accept") cout << " 0";
//}
//
//void debug_print_item_set(const SLRGrammar &grammar, int state_id) {
//    cout << "state " << state_id << " items:" << endl;
//    for (const LR0Item &item : grammar.item_sets[state_id]) {
//        debug_print_item(grammar, item);
//    }
//}
//
//void debug_slr_conflict(const SLRGrammar &grammar, int state_id, const string &symbol,
//                        const Action &old_action, const Action &new_action) {
//    cout << "//--------------------------------------" << endl;
//    cout << "SLR conflict" << endl;
//    cout << "state = " << state_id << endl;
//    cout << "symbol = " << symbol << endl;
//
//    cout << "old action = ";
//    debug_print_action(old_action);
//    cout << endl;
//
//    cout << "new action = ";
//    debug_print_action(new_action);
//    cout << endl;
//
//    if (new_action.type == "reduce") {
//        cout << "reduce production:" << endl;
//        debug_print_production(grammar, new_action.production_index);
//        const string &left = grammar.productions[new_action.production_index].left;
//        cout << "FOLLOW(" << left << ") = ";
//        for (const string &item : grammar.follow_sets.at(left)) {
//            cout << item << " ";
//        }
//        cout << endl;
//    }
//
//    debug_print_item_set(grammar, state_id);
//    cout << "//--------------------------------------" << endl;
//}
////--------------------------------------

void build_slr_table(Parser &parser) {
    parser.action_table.clear();
    parser.goto_table.clear();

    SLRGrammar &grammar = parser.grammar;
    build_lr0_item_sets(grammar);

    for (int i = 0; i < grammar.item_sets.size(); i++) {
        for (auto s : grammar.terminals) {
            parser.action_table[{i, s}] = error_Action();
        }
        for (auto s : grammar.non_terminals) {
            parser.goto_table[{i, s}] = -1;
        }
        for (auto s : grammar.terminals) {
            if (!grammar.transitions.count({i, s})) continue;
            Action old_action = parser.action_table[{i, s}];
            Action new_action = shift_Action(grammar.transitions[{i, s}]);
            if (!can_fill_action(old_action)) {
//                //--------------------------------------
//                debug_slr_conflict(grammar, i, s, old_action, new_action);
//                //--------------------------------------
                throw runtime_error("SLR conflict at state " + to_string(i) + ", symbol " + s);
            }
            parser.action_table[{i, s}] = new_action;
        }
        for (auto s : grammar.non_terminals) {
            if (!grammar.transitions.count({i, s})) continue;
            parser.goto_table[{i, s}] = grammar.transitions[{i, s}];
        }

        for (auto item : grammar.item_sets[i]) {
            if (!is_reduce_item(grammar, item)) continue;

            if (item.production_index == 0) {
                Action old_action = parser.action_table[{i, EOF_SYMBOL}];
                Action new_action = accept_Action();
                if (!can_fill_action(old_action)) {
//                    //--------------------------------------
//                    debug_slr_conflict(grammar, i, EOF_SYMBOL, old_action, new_action);
//                    //--------------------------------------
                    throw runtime_error("SLR conflict at state " + to_string(i) + ", symbol " + EOF_SYMBOL);
                }
                parser.action_table[{i, EOF_SYMBOL}] = new_action;
                continue;
            }

            const Production &production = grammar.productions[item.production_index];
            for (const string &s : grammar.follow_sets[production.left]) {
                Action old_action = parser.action_table[{i, s}];
                Action new_action = reduce_Action(item.production_index);
                if (!can_fill_action(old_action)) {
                    if (is_dangling_else_conflict(grammar, s, old_action, new_action)) {
                        continue;
                    }
//                    //--------------------------------------
//                    debug_slr_conflict(grammar, i, s, old_action, new_action);
//                    //--------------------------------------
                    throw runtime_error("SLR conflict at state " + to_string(i) + ", symbol " + s);
                }
                parser.action_table[{i, s}] = new_action;
            }
        }
    }
}

void init_parser(Parser &parser) {
    build_grammar(parser.grammar);
    compute_first_sets(parser.grammar);
    compute_follow_sets(parser.grammar);
    build_slr_table(parser);
}

string token_to_symbol(const Token &token) {
    if (token.number == 0 || token.lexeme == EOF_SYMBOL) {
        return EOF_SYMBOL;
    }

    if (token.number == 29 || token.number == 5) return "Ident";
    if (token.number == 30) return "floatConst";
    if (token.number == 31) return "IntConst";

    string symbol = token.lexeme;
    if (token.number >= 1 && token.number <= 8) {
        for (char &c : symbol) c = tolower(c);
    }
    return symbol;
}

TreeNode* new_leaf(const string &name, const Token &token) {
    TreeNode *node = new TreeNode;
    node->name = name;
    node->text = token.lexeme;
    node->line = token.line;
    node->col = token.col;
    return node;
}

TreeNode* new_node(const string &name, const vector<TreeNode*> &children) {
    TreeNode *node = new TreeNode;
    node->name = name;
    node->text = "";
    node->children = children;
    if (!children.empty()) {
        node->line = children[0]->line;
        node->col = children[0]->col;
    } else {
        node->line = -1;
        node->col = -1;
    }
    return node;
}

void print_tree(TreeNode *node, int depth) {
    if (node == nullptr) return;
    for (int i = 0; i < depth; i++) cout << "  ";
    cout << node->name;
    if (!node->text.empty()) cout << "#" << node->text;
    cout << endl;
    for (TreeNode *child : node->children) {
        print_tree(child, depth + 1);
    }
}

pair<bool, TreeNode*> parse(Parser &parser, queue<Token> &tokens) {
    while (!parser.symbol.empty()) parser.symbol.pop();
    while (!parser.state.empty()) parser.state.pop();

    bool error_exist = false;

    tokens.push(Token(EOF_SYMBOL, 0, 0, 0));
    parser.state.push(0);
    parser.symbol.push(EOF_SYMBOL);
    stack<TreeNode*> node_stack;
    TreeNode *root = nullptr;

    int step = 1;
    vector<string> lexical_errors;
    while (!tokens.empty()) {
        Token now_token = tokens.front();
        string symbol = token_to_symbol(now_token);
        string top_symbol = parser.symbol.empty() ? EOF_SYMBOL : parser.symbol.top();
        int now_state = parser.state.top();

        if (now_token.number == -1) {
            ostringstream oss;
            oss << now_token.lexeme << '\t' << "<ERROR," << now_token.line << "," << now_token.col << ">";
            lexical_errors.push_back(oss.str());
            tokens.pop();
            error_exist = true;
            continue;
        }

        Action action = error_Action();
        if (parser.action_table.count({now_state, symbol})) {
            action = parser.action_table[{now_state, symbol}];
        }
        if (action.type == "error") {
            error_exist = true;
            cout << step++ << '\t' << top_symbol << "#" << symbol << "\terror" << endl;
            if (symbol == EOF_SYMBOL) break;
            tokens.pop();
            continue;
            // Error action: skip current input token.
        }
        if (action.type == "accept") {
            if (error_exist) {
                cout << step++ << '\t' << top_symbol << "#" << symbol << "\taccept with errors" << endl;
            } else cout << step++ << '\t' << top_symbol << "#" << symbol << "\taccept" << endl;
            if (!node_stack.empty()) root = node_stack.top();
            break;
            // Accept.
        }
        if (action.type == "reduce") {
            cout << step++ << '\t' << top_symbol << "#" << symbol << "\treduction" << endl;
            // Reduce by one production.
            int siz = parser.grammar.productions[action.production_index].right.size();
            if (siz == 1 && parser.grammar.productions[action.production_index].right[0] == EPSILON_SYMBOL) siz = 0;
            string left = parser.grammar.productions[action.production_index].left;
            vector<TreeNode*> children;
            for (int i = 1; i <= siz; i++) {
                parser.state.pop(); parser.symbol.pop();
                if (!node_stack.empty()) {
                    children.push_back(node_stack.top());
                    node_stack.pop();
                }
            }
            reverse(children.begin(), children.end());
            TreeNode *parent = new_node(left, children);
            int new_state = parser.goto_table[{parser.state.top(), left}];
            if (new_state == -1) {
                cout << step++ << '\t' << parser.symbol.top() << "#" << symbol << "\terror" << endl;
                break;
            }
            parser.state.push(new_state);
            parser.symbol.push(left);
            node_stack.push(parent);
            continue;
        }
        if (action.type == "shift") {
            cout << step++ << '\t' << top_symbol << "#" << symbol << "\tmove" << endl;
            // Shift one input token.
            parser.state.push(action.next_state);
            parser.symbol.push(symbol);
            node_stack.push(new_leaf(symbol, now_token));
            tokens.pop();
            continue;
        }
    }
    if (!lexical_errors.empty())
        cout << endl << "errors:" << endl;
    for (const string &error : lexical_errors) {
        cout << error << endl;
    }
    return {error_exist, root};
}


static string json_escape(const string &s) {
    string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    ostringstream oss;
                    oss << "\\u" << hex << setw(4) << setfill('0')
                        << static_cast<int>(static_cast<unsigned char>(c));
                    out += oss.str();
                } else {
                    out += c;
                }
        }
    }
    return out;
}

static void dump_tree_json_inner(TreeNode *node, ostream &out) {
    if (!node) {
        out << "null";
        return;
    }
    out << "{\"name\":\"" << json_escape(node->name) << "\"";
    out << ",\"text\":\"" << json_escape(node->text) << "\"";
    out << ",\"line\": " << node->line;
    out << ",\"col\": " << node->col;
    out << ",\"children\": [";
    for (size_t i = 0; i < node->children.size(); i++) {
        if (i > 0) out << ",";
        dump_tree_json_inner(node->children[i], out);
    }
    out << "]}";
}

void dump_tree_json(TreeNode *node, const string &out_path) {
    ofstream out(out_path);
    if (!out.is_open()) return;
    dump_tree_json_inner(node, out);
    out << "\n";
}

void dump_slr_json(const Parser &parser, const string &out_path) {
    ofstream out(out_path);
    if (!out.is_open()) return;

    const SLRGrammar &grammar = parser.grammar;
    out << "{\n";

    out << "  \"productions\": [\n";
    for (size_t i = 0; i < grammar.productions.size(); i++) {
        const Production &p = grammar.productions[i];
        out << "    {\"left\":\"" << json_escape(p.left) << "\",\"right\":[";
        for (size_t j = 0; j < p.right.size(); j++) {
            if (j > 0) out << ",";
            out << "\"" << json_escape(p.right[j]) << "\"";
        }
        out << "]}";
        if (i + 1 != grammar.productions.size()) out << ",";
        out << "\n";
    }
    out << "  ],\n";

    out << "  \"terminals\": [";
    bool first = true;
    for (const auto &t : grammar.terminals) {
        if (!first) out << ",";
        first = false;
        out << "\"" << json_escape(t) << "\"";
    }
    out << "],\n";

    out << "  \"nonTerminals\": [";
    first = true;
    for (const auto &nt : grammar.non_terminals) {
        if (!first) out << ",";
        first = false;
        out << "\"" << json_escape(nt) << "\"";
    }
    out << "],\n";

    out << "  \"first\": {";
    first = true;
    for (const auto &kv : grammar.first_sets) {
        if (!first) out << ",";
        first = false;
        out << "\"" << json_escape(kv.first) << "\":[";
        bool inner_first = true;
        for (const auto &item : kv.second) {
            if (!inner_first) out << ",";
            inner_first = false;
            out << "\"" << json_escape(item) << "\"";
        }
        out << "]";
    }
    out << "},\n";

    out << "  \"follow\": {";
    first = true;
    for (const auto &kv : grammar.follow_sets) {
        if (!first) out << ",";
        first = false;
        out << "\"" << json_escape(kv.first) << "\":[";
        bool inner_first = true;
        for (const auto &item : kv.second) {
            if (!inner_first) out << ",";
            inner_first = false;
            out << "\"" << json_escape(item) << "\"";
        }
        out << "]";
    }
    out << "},\n";

    out << "  \"states\": [\n";
    for (size_t i = 0; i < grammar.item_sets.size(); i++) {
        out << "    {\"id\": " << i << ", \"items\": [";
        bool item_first = true;
        for (const auto &item : grammar.item_sets[i]) {
            if (!item_first) out << ",";
            item_first = false;
            out << "{\"prod\": " << item.production_index
                << ", \"dot\": " << item.dot_pos << "}";
        }
        out << "]}";
        if (i + 1 != grammar.item_sets.size()) out << ",";
        out << "\n";
    }
    out << "  ],\n";

    out << "  \"transitions\": [";
    first = true;
    for (const auto &kv : grammar.transitions) {
        if (!first) out << ",";
        first = false;
        out << "{\"from\": " << kv.first.first
            << ", \"symbol\": \"" << json_escape(kv.first.second) << "\""
            << ", \"to\": " << kv.second << "}";
    }
    out << "],\n";

    out << "  \"action\": [";
    first = true;
    for (const auto &kv : parser.action_table) {
        if (!first) out << ",";
        first = false;
        const Action &act = kv.second;
        out << "{\"state\": " << kv.first.first
            << ", \"symbol\": \"" << json_escape(kv.first.second) << "\""
            << ", \"type\": \"" << json_escape(act.type) << "\""
            << ", \"next\": " << act.next_state
            << ", \"prod\": " << act.production_index << "}";
    }
    out << "],\n";

    out << "  \"goto\": [";
    first = true;
    for (const auto &kv : parser.goto_table) {
        if (!first) out << ",";
        first = false;
        out << "{\"state\": " << kv.first.first
            << ", \"symbol\": \"" << json_escape(kv.first.second) << "\""
            << ", \"next\": " << kv.second << "}";
    }
    out << "]\n";

    out << "}\n";
}
