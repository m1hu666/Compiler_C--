#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "IRbuilder.h"
#include "Module.h"
#include "parser/parser.h"

class ConstantFloat;

class IRGenerator {
public:
    explicit IRGenerator(Module *module);

    void generate(TreeNode *root);
    bool has_errors() const;
    const std::vector<std::string> &get_errors() const;
    void dump_symbol_table_json(const std::string &out_path) const;

private:
    struct SymbolRecord {
        std::string name;
        std::string type;
        bool is_const = false;
        bool has_const_value = false;
        int const_value = 0;
        bool has_const_float_value = false;
        double const_float_value = 0.0;
        int scope_depth = 0;
    };

    struct VarInfo {
        Type *type = nullptr;
        Value *addr = nullptr;
        bool is_const = false;
        bool has_const_value = false;
        int const_value = 0;
        bool has_const_float_value = false;
        double const_float_value = 0.0;
    };

    Module *m_ = nullptr;
    IRBuilder *builder_ = nullptr;
    Function *cur_func_ = nullptr;
    BasicBlock *cur_bb_ = nullptr;

    std::vector<std::unordered_map<std::string, VarInfo>> scopes_;
    std::vector<SymbolRecord> symbols_;
    std::unordered_map<std::string, Function *> functions_;
    std::vector<std::string> errors_;

    void enter_scope();
    void exit_scope();
    bool add_symbol(const std::string &name, const VarInfo &info);
    VarInfo *find_symbol(const std::string &name);

    void add_error(TreeNode *node, const std::string &message);

    void gen_program(TreeNode *node);
    void gen_compUnit(TreeNode *node);
    void gen_compUnitItemList(TreeNode *node);
    void gen_compUnitItem(TreeNode *node);

    void collect_function_signatures(TreeNode *root);
    void collect_compUnitItemList_signatures(TreeNode *node);
    void collect_compUnitItem_signature(TreeNode *node);

    void gen_constDecl(TreeNode *node);
    void gen_varDecl(TreeNode *node);

    void gen_funcDef(TreeNode *ret_type_node, TreeNode *ident_node, TreeNode *params_opt, TreeNode *block_node);

    void gen_block(TreeNode *node);
    void gen_blockItemList(TreeNode *node);
    void gen_blockItem(TreeNode *node);
    void gen_stmt(TreeNode *node);

    Value *gen_exp(TreeNode *node, bool allow_void);
    Value *gen_lOrExp(TreeNode *node);
    Value *gen_lAndExp(TreeNode *node);
    Value *gen_eqExp(TreeNode *node);
    Value *gen_relExp(TreeNode *node);
    Value *gen_addExp(TreeNode *node);
    Value *gen_mulExp(TreeNode *node);
    Value *gen_unaryExp(TreeNode *node);
    Value *gen_primaryExp(TreeNode *node);
    Value *gen_number(TreeNode *node);

    Value *gen_lval_address(TreeNode *node);

    bool try_eval_const(TreeNode *node, int &out_value);

    Type *get_btype(TreeNode *node);
    Value *ensure_i32(Value *val);
    Value *ensure_i1(Value *val);
    Value *coerce_to_type(Value *val, Type *target, TreeNode *node);

    ConstantInt *make_int_const(int value);
    ConstantInt *make_bool_const(bool value);
    ConstantFloat *make_float_const(double value);
    bool try_eval_const_float(TreeNode *node, double &out_value);
};
