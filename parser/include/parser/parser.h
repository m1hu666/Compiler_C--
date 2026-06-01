#pragma once
#include <bits/stdc++.h>
#include "lexer/lexer.h"
using namespace std;

const string EPSILON_SYMBOL = "EPSILON";
const string EOF_SYMBOL = "EOF";
const string AUGMENTED_START = "Program'";

// Grammar production: left -> right.
struct Production {
    string left;
    vector<string> right;
};

// LR(0) item. dot_pos means the dot is before right[dot_pos].
struct LR0Item {
    int production_index;
    int dot_pos;
    bool operator <(const LR0Item &I) const {
        return (production_index < I.production_index) ||
            (production_index == I.production_index && dot_pos < I.dot_pos);
    }
};

// One cell in ACTION table.
struct Action {
    string type;          // "shift", "reduce", "accept", "error"
    int next_state;       // used by shift
    int production_index; // used by reduce
};

// Syntax tree node.
struct TreeNode {
    string name;
    string text;
    int line;
    int col;
    vector<TreeNode*> children;
};

class SLRGrammar{
public:
    vector<Production> productions;
    set<string> non_terminals;
    set<string> terminals;
    map<string, set<string>> first_sets;
    map<string, set<string>> follow_sets;
    vector<set<LR0Item>> item_sets;
    map<set<LR0Item>,int> to_item_sets_id;
    map<pair<int, string>, int> transitions;
};

class Parser{
public:
    SLRGrammar grammar;
    map<pair<int, string>, Action> action_table;
    map<pair<int, string>, int> goto_table;
    stack<int> state;
    stack<string> symbol;
    queue<Token> tokens;
};

void add_production(SLRGrammar &grammar, const string &left, const vector<string> &right);
bool is_non_terminal(const SLRGrammar &grammar, const string &symbol);
bool is_terminal(const SLRGrammar &grammar, const string &symbol);
void build_symbols(SLRGrammar &grammar);
void build_grammar(SLRGrammar &grammar);
void compute_first_sets(SLRGrammar &grammar);
void compute_follow_sets(SLRGrammar &grammar);
void build_lr0_item_sets(SLRGrammar &grammar);
void build_slr_table(Parser &parser);
void init_parser(Parser &parser);
string token_to_symbol(const Token &token);
TreeNode* new_leaf(const string &name, const Token &token);
TreeNode* new_node(const string &name, const vector<TreeNode*> &children);
void print_tree(TreeNode *node, int depth = 0);
pair<bool, TreeNode*> parse(Parser &parser, queue<Token> &tokens);
void dump_slr_json(const Parser &parser, const string &out_path);
void dump_tree_json(TreeNode *node, const string &out_path);
