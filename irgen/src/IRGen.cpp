#include "irgen/IRGen.h"

#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <string>

#include "BasicBlock.h"
#include "Constant.h"
#include "Function.h"
#include "Instruction.h"

IRGenerator::IRGenerator(Module *module) : m_(module) {
    builder_ = new IRBuilder(nullptr, m_);
    std::vector<Type *> empty_params;
    
    // declare i32 @getint()
    FunctionType *getint_ty = FunctionType::get(m_->get_int32_type(), empty_params);
    functions_["getint"] = Function::create(getint_ty, "getint", m_);

    // declare i32 @getch()
    FunctionType *getch_ty = FunctionType::get(m_->get_int32_type(), empty_params);
    functions_["getch"] = Function::create(getch_ty, "getch", m_);

    // declare void @putint(i32)
    std::vector<Type *> putint_params = { m_->get_int32_type() };
    FunctionType *putint_ty = FunctionType::get(m_->get_void_type(), putint_params);
    functions_["putint"] = Function::create(putint_ty, "putint", m_);

    // declare void @putch(i32)
    FunctionType *putch_ty = FunctionType::get(m_->get_void_type(), putint_params);
    functions_["putch"] = Function::create(putch_ty, "putch", m_);

    // declare void @starttime()
    FunctionType *starttime_ty = FunctionType::get(m_->get_void_type(), empty_params);
    functions_["starttime"] = Function::create(starttime_ty, "starttime", m_);

    // declare void @stoptime()
    FunctionType *stoptime_ty = FunctionType::get(m_->get_void_type(), empty_params);
    functions_["stoptime"] = Function::create(stoptime_ty, "stoptime", m_);
}

bool IRGenerator::has_errors() const {
    return !errors_.empty();
}

const std::vector<std::string> &IRGenerator::get_errors() const {
    return errors_;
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

void IRGenerator::dump_symbol_table_json(const std::string &out_path) const {
    ofstream out(out_path);
    if (!out.is_open()) return;

    out << "{\n";
    out << "  \"variables\": [\n";
    for (size_t i = 0; i < symbols_.size(); i++) {
        const SymbolRecord &rec = symbols_[i];
        out << "    {\"name\":\"" << json_escape(rec.name) << "\"";
        out << ", \"type\":\"" << json_escape(rec.type) << "\"";
        out << ", \"scope\": " << rec.scope_depth;
        out << ", \"const\": " << (rec.is_const ? "true" : "false");
        if (rec.has_const_value) {
            out << ", \"constValue\": " << rec.const_value;
        }
        if (rec.has_const_float_value) {
            ostringstream oss;
            oss << setprecision(8) << rec.const_float_value;
            out << ", \"constFloatValue\": " << oss.str();
        }
        out << "}";
        if (i + 1 != symbols_.size()) out << ",";
        out << "\n";
    }
    out << "  ],\n";

    static const set<string> builtin = {
        "getint", "getch", "putint", "putch", "starttime", "stoptime"
    };
    out << "  \"functions\": [\n";
    size_t index = 0;
    for (const auto &kv : functions_) {
        const Function *func = kv.second;
        string type_str = func && func->get_function_type()
            ? func->get_function_type()->print()
            : "unknown";
        out << "    {\"name\":\"" << json_escape(kv.first) << "\"";
        out << ", \"type\":\"" << json_escape(type_str) << "\"";
        out << ", \"builtin\": " << (builtin.count(kv.first) ? "true" : "false") << "}";
        if (index + 1 != functions_.size()) out << ",";
        out << "\n";
        index++;
    }
    out << "  ]\n";
    out << "}\n";
}

void IRGenerator::enter_scope() {
    scopes_.push_back({});
}

void IRGenerator::exit_scope() {
    if (!scopes_.empty()) {
        scopes_.pop_back();
    }
} 

bool IRGenerator::add_symbol(const std::string &name, const VarInfo &info) {
    if (scopes_.empty()) {
        enter_scope();
    }
    auto &top = scopes_.back();
    if (top.count(name)) {
        return false;
    }
    top[name] = info;
    SymbolRecord record;
    record.name = name;
    record.type = info.type ? info.type->print() : "unknown";
    record.is_const = info.is_const;
    record.has_const_value = info.has_const_value;
    record.const_value = info.const_value;
    record.has_const_float_value = info.has_const_float_value;
    record.const_float_value = info.const_float_value;
    record.scope_depth = static_cast<int>(scopes_.size()) - 1;
    symbols_.push_back(record);
    return true;
}

IRGenerator::VarInfo *IRGenerator::find_symbol(const std::string &name) {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
        auto it = scopes_[i].find(name);
        if (it != scopes_[i].end()) {
            return &it->second;
        }
    }
    return nullptr;
}

void IRGenerator::add_error(TreeNode *node, const std::string &message) {
    std::ostringstream oss;
    if (node && node->line >= 0) {
        oss << "[SemanticError] " << node->line << ":" << node->col << " " << message;
    } else {
        oss << "[SemanticError] " << message;
    }
    errors_.push_back(oss.str());
}

ConstantInt *IRGenerator::make_int_const(int value) {
    return ConstantInt::get(value, m_);
}

ConstantInt *IRGenerator::make_bool_const(bool value) {
    return ConstantInt::get(value, m_);
}

ConstantFloat *IRGenerator::make_float_const(double value) {
    return ConstantFloat::get(value, m_);
}

Type *IRGenerator::get_btype(TreeNode *node) {
    if (!node || node->children.empty()) {
        add_error(node, "missing bType");
        return m_->get_int32_type();
    }
    const std::string &kw = node->children[0]->name;
    if (kw == "int") {
        return m_->get_int32_type();
    }
    if (kw == "float") {
        return m_->get_float_type();
    }
    add_error(node, "unknown bType");
    return m_->get_int32_type();
}

Value *IRGenerator::ensure_i32(Value *val) {
    if (!val) return val;
    if (val->get_type()->is_int32_type()) return val;
    if (val->get_type()->is_int1_type()) {
        return builder_->create_zext(val, m_->get_int32_type());
    }
    add_error(nullptr, "expected integer value");
    return val;
}

Value *IRGenerator::ensure_i1(Value *val) {
    if (!val) return val;
    if (val->get_type()->is_int1_type()) return val;
    if (val->get_type()->is_int32_type()) {
        return builder_->create_icmp_ne(val, make_int_const(0));
    }
    if (val->get_type()->is_float_type()) {
        return CmpInst::create_cmp(CmpInst::NE, val, make_float_const(0.0),
                                   builder_->get_insert_block(), m_);
    }
    add_error(nullptr, "expected condition value");
    return val;
}

Value *IRGenerator::coerce_to_type(Value *val, Type *target, TreeNode *node) {
    if (!val || !target) return val;
    if (Type::is_eq_type(val->get_type(), target)) return val;
    if (target->is_int32_type() && val->get_type()->is_int1_type()) {
        return builder_->create_zext(val, target);
    }
    add_error(node, "type mismatch in assignment or argument");
    return val;
}

void IRGenerator::generate(TreeNode *root) {
    collect_function_signatures(root);
    enter_scope();
    if (root && root->name == "Program'" && !root->children.empty()) {
        root = root->children[0];
    }
    gen_program(root);
    exit_scope();
}

void IRGenerator::gen_program(TreeNode *node) {
    if (!node) return;
    if (node->name == "Program" && !node->children.empty()) {
        gen_compUnit(node->children[0]);
        return;
    }
    gen_compUnit(node);
}

void IRGenerator::gen_compUnit(TreeNode *node) {
    if (!node || node->children.empty()) return;
    gen_compUnitItemList(node->children[0]);
}

void IRGenerator::gen_compUnitItemList(TreeNode *node) {
    if (!node || node->children.empty()) return;
    //这一步有点冗余
    if (node->children.size() == 1) {
        gen_compUnitItem(node->children[0]);
        return;
    }
    if (node->children.size() == 2) {
        gen_compUnitItemList(node->children[0]);
        gen_compUnitItem(node->children[1]);
    }
}

void IRGenerator::gen_compUnitItem(TreeNode *node) {
    if (!node || node->children.empty()) return;
    TreeNode *first = node->children[0];
    
    if (first->name == "constDecl") {
        gen_constDecl(first);
        return;
    }
    
    if (first->name == "void") {
        // void 函数：void Ident ( funcFParamsOptional ) block
        gen_funcDef(first, node->children[1], node->children[3], node->children[5]);
    } else if (first->name == "bType") {
        TreeNode *ident_node = node->children[1];
        TreeNode *item_rest = node->children[2];
        if (!item_rest->children.empty() && item_rest->children[0]->name == "(") {
            // bType 函数：bType Ident -> ( funcFParamsOptional ) block
            gen_funcDef(first, ident_node, item_rest->children[1], item_rest->children[3]);
        } else {
            gen_varDecl(node);
        }
    }
}

void IRGenerator::collect_function_signatures(TreeNode *root) {
    if (!root) return;
    if (root->name == "Program'" && !root->children.empty()) {
        root = root->children[0];
    }
    if (root->name == "Program" && !root->children.empty()) {
        root = root->children[0];
    }
    collect_compUnitItemList_signatures(root->children.empty() ? nullptr : root->children[0]);
}

void IRGenerator::collect_compUnitItemList_signatures(TreeNode *node) {
    if (!node || node->children.empty()) return;
    if (node->children.size() == 1) {
        collect_compUnitItem_signature(node->children[0]);
        return;
    }
    if (node->children.size() == 2) {
        collect_compUnitItemList_signatures(node->children[0]);
        collect_compUnitItem_signature(node->children[1]);
    }
}

void IRGenerator::collect_compUnitItem_signature(TreeNode *node) {
    if (!node || node->children.empty()) return;
    TreeNode *first = node->children[0];

    Type *ret_ty = nullptr;
    std::string func_name;
    TreeNode *params_opt = nullptr;

    if (first->name == "void") {
        ret_ty = m_->get_void_type();
        func_name = node->children[1]->text;
        params_opt = node->children[3];
    } else if (first->name == "bType") {
        TreeNode *item_rest = node->children[2];
        if (item_rest->children.empty() || item_rest->children[0]->name != "(") {
            return; // 这是一个变量声明
        }
        ret_ty = get_btype(first);
        func_name = node->children[1]->text;
        params_opt = item_rest->children[1];
    } else {
        return;
    }

    if (functions_.count(func_name)) return;

    std::vector<Type *> param_types;
    if (params_opt && !params_opt->children.empty()) {
        TreeNode *params = params_opt->children[0];
        TreeNode *first_param = params->children[0];
        param_types.push_back(get_btype(first_param->children[0]));
        TreeNode *param_list = params->children[1];
        while (param_list && !param_list->children.empty()) {
            TreeNode *p = param_list->children[1];
            param_types.push_back(get_btype(p->children[0]));
            param_list = param_list->children[2];
        }
    }

    FunctionType *func_ty = FunctionType::get(ret_ty, param_types);
    Function *func = Function::create(func_ty, func_name, m_);
    functions_[func_name] = func;
}

void IRGenerator::gen_constDecl(TreeNode *node) {
    if (!node || node->children.size() < 4) return;
    Type *ty = get_btype(node->children[1]);

    auto handle_const_def = [&](TreeNode *def_node) {
        if (!def_node || def_node->children.size() < 3) return;
        std::string name = def_node->children[0]->text;
        TreeNode *init_node = def_node->children[2];
        if (ty->is_float_type()) {
            double init_val = 0.0;
            if (!try_eval_const_float(init_node, init_val)) {
                add_error(def_node, "const initializer is not a constant expression");
                init_val = 0.0;
            }

            if (cur_func_ == nullptr) {
                GlobalVariable *gv = GlobalVariable::create(name, m_, ty, true, make_float_const(init_val));
                VarInfo info;
                info.type = ty;
                info.addr = gv;
                info.is_const = true;
                info.has_const_float_value = true;
                info.const_float_value = init_val;
                if (!add_symbol(name, info)) {
                    add_error(def_node, "redefinition of symbol " + name);
                }
            } else {
                Value *alloca = builder_->create_alloca(ty);
                builder_->create_store(make_float_const(init_val), alloca);
                VarInfo info;
                info.type = ty;
                info.addr = alloca;
                info.is_const = true;
                info.has_const_float_value = true;
                info.const_float_value = init_val;
                if (!add_symbol(name, info)) {
                    add_error(def_node, "redefinition of symbol " + name);
                }
            }
        } else {
            int init_val = 0;
            if (!try_eval_const(init_node, init_val)) {
                add_error(def_node, "const initializer is not a constant expression");
                init_val = 0;
            }

            if (cur_func_ == nullptr) {
                GlobalVariable *gv = GlobalVariable::create(name, m_, ty, true, make_int_const(init_val));
                VarInfo info;
                info.type = ty;
                info.addr = gv;
                info.is_const = true;
                info.has_const_value = true;
                info.const_value = init_val;
                if (!add_symbol(name, info)) {
                    add_error(def_node, "redefinition of symbol " + name);
                }
            } else {
                Value *alloca = builder_->create_alloca(ty);
                builder_->create_store(make_int_const(init_val), alloca);
                VarInfo info;
                info.type = ty;
                info.addr = alloca;
                info.is_const = true;
                info.has_const_value = true;
                info.const_value = init_val;
                if (!add_symbol(name, info)) {
                    add_error(def_node, "redefinition of symbol " + name);
                }
            }
        }
    };

    handle_const_def(node->children[2]);

    TreeNode *list = node->children[3];
    while (list && !list->children.empty()) {
        handle_const_def(list->children[1]);
        list = list->children[2];
    }
}

void IRGenerator::gen_varDecl(TreeNode *node) {
    if (!node || node->children.empty()) return;

    if (node->children[0]->name == "bType" && node->children.size() == 4) {
        Type *ty = get_btype(node->children[0]);
        TreeNode *var_def = node->children[1];
        TreeNode *var_def_list = node->children[2];

        auto handle_var_def = [&](TreeNode *def_node) {
            if (!def_node || def_node->children.empty()) return;
            std::string name = def_node->children[0]->text;
            Value *init_val = nullptr;
            bool has_init = false;
            if (def_node->children.size() == 3) {
                has_init = true;
                if (cur_func_ != nullptr) {
                    init_val = gen_exp(def_node->children[2], false);
                }
            }

            if (cur_func_ == nullptr) {
                if (ty->is_float_type()) {
                    double const_val = 0.0;
                    if (has_init) {
                        if (!try_eval_const_float(def_node->children[2], const_val)) {
                            add_error(def_node, "global initializer must be constant");
                            const_val = 0.0;
                        }
                    }
                    GlobalVariable *gv = GlobalVariable::create(name, m_, ty, false, make_float_const(const_val));
                    VarInfo info;
                    info.type = ty;
                    info.addr = gv;
                    if (!add_symbol(name, info)) {
                        add_error(def_node, "redefinition of symbol " + name);
                    }
                } else {
                    int const_val = 0;
                    if (has_init) {
                        if (!try_eval_const(def_node->children[2], const_val)) {
                            add_error(def_node, "global initializer must be constant");
                            const_val = 0;
                        }
                    }
                    GlobalVariable *gv = GlobalVariable::create(name, m_, ty, false, make_int_const(const_val));
                    VarInfo info;
                    info.type = ty;
                    info.addr = gv;
                    if (!add_symbol(name, info)) {
                        add_error(def_node, "redefinition of symbol " + name);
                    }
                }
            } else {
                Value *alloca = builder_->create_alloca(ty);
                if (has_init) {
                    builder_->create_store(coerce_to_type(init_val, ty, def_node), alloca);
                } else {
                    if (ty->is_float_type()) {
                        builder_->create_store(make_float_const(0.0), alloca);
                    } else {
                        builder_->create_store(make_int_const(0), alloca);
                    }
                }
                VarInfo info;
                info.type = ty;
                info.addr = alloca;
                if (!add_symbol(name, info)) {
                    add_error(def_node, "redefinition of symbol " + name);
                }
            }
        };

        handle_var_def(var_def);
        while (var_def_list && !var_def_list->children.empty()) {
            handle_var_def(var_def_list->children[1]);
            var_def_list = var_def_list->children[2];
        }
        return;
    }

    TreeNode *btype_node = node->children[0];
    TreeNode *ident_node = node->children[1];
    TreeNode *item_rest = node->children[2];

    Type *ty = get_btype(btype_node);
    std::string name = ident_node->text;

    TreeNode *var_init = nullptr;
    TreeNode *var_def_list = nullptr;
    if (!item_rest->children.empty() && item_rest->children[0]->name == "varDeclRest") {
        TreeNode *var_decl_rest = item_rest->children[0];
        if (var_decl_rest->children.size() >= 2) {
            var_init = var_decl_rest->children[0];
            var_def_list = var_decl_rest->children[1];
        }
    } else if (item_rest->children.size() >= 2) {
        var_init = item_rest->children[0];
        var_def_list = item_rest->children[1];
    }
    if (!var_init || !var_def_list) {
        add_error(node, "malformed variable declaration");
        return;
    }

    auto handle_first_var = [&]() {
        Value *init_val = nullptr;
        bool has_init = false;
        if (!var_init->children.empty()) {
            has_init = true;
            if (cur_func_ != nullptr) {
                init_val = gen_exp(var_init->children[1], false);
            }
        }
        if (cur_func_ == nullptr) {
            if (ty->is_float_type()) {
                double const_val = 0.0;
                if (has_init) {
                    if (!try_eval_const_float(var_init->children[1], const_val)) {
                        add_error(var_init, "global initializer must be constant");
                        const_val = 0.0;
                    }
                }
                GlobalVariable *gv = GlobalVariable::create(name, m_, ty, false, make_float_const(const_val));
                VarInfo info;
                info.type = ty;
                info.addr = gv;
                if (!add_symbol(name, info)) {
                    add_error(ident_node, "redefinition of symbol " + name);
                }
            } else {
                int const_val = 0;
                if (has_init) {
                    if (!try_eval_const(var_init->children[1], const_val)) {
                        add_error(var_init, "global initializer must be constant");
                        const_val = 0;
                    }
                }
                GlobalVariable *gv = GlobalVariable::create(name, m_, ty, false, make_int_const(const_val));
                VarInfo info;
                info.type = ty;
                info.addr = gv;
                if (!add_symbol(name, info)) {
                    add_error(ident_node, "redefinition of symbol " + name);
                }
            }
        } else {
            Value *alloca = builder_->create_alloca(ty);
            if (has_init) {
                builder_->create_store(coerce_to_type(init_val, ty, var_init), alloca);
            } else {
                if (ty->is_float_type()) {
                    builder_->create_store(make_float_const(0.0), alloca);
                } else {
                    builder_->create_store(make_int_const(0), alloca);
                }
            }
            VarInfo info;
            info.type = ty;
            info.addr = alloca;
            if (!add_symbol(name, info)) {
                add_error(ident_node, "redefinition of symbol " + name);
            }
        }
    };

    handle_first_var();

    auto handle_var_def = [&](TreeNode *def_node) {
        if (!def_node || def_node->children.empty()) return;
        std::string vname = def_node->children[0]->text;
        Value *init_val = nullptr;
        bool has_init = false;
        if (def_node->children.size() == 3) {
            has_init = true;
            if (cur_func_ != nullptr) {
                init_val = gen_exp(def_node->children[2], false);
            }
        }
        if (cur_func_ == nullptr) {
            if (ty->is_float_type()) {
                double const_val = 0.0;
                if (has_init) {
                    if (!try_eval_const_float(def_node->children[2], const_val)) {
                        add_error(def_node, "global initializer must be constant");
                        const_val = 0.0;
                    }
                }
                GlobalVariable *gv = GlobalVariable::create(vname, m_, ty, false, make_float_const(const_val));
                VarInfo info;
                info.type = ty;
                info.addr = gv;
                if (!add_symbol(vname, info)) {
                    add_error(def_node, "redefinition of symbol " + vname);
                }
            } else {
                int const_val = 0;
                if (has_init) {
                    if (!try_eval_const(def_node->children[2], const_val)) {
                        add_error(def_node, "global initializer must be constant");
                        const_val = 0;
                    }
                }
                GlobalVariable *gv = GlobalVariable::create(vname, m_, ty, false, make_int_const(const_val));
                VarInfo info;
                info.type = ty;
                info.addr = gv;
                if (!add_symbol(vname, info)) {
                    add_error(def_node, "redefinition of symbol " + vname);
                }
            }
        } else {
            Value *alloca = builder_->create_alloca(ty);
            if (has_init) {
                builder_->create_store(coerce_to_type(init_val, ty, def_node), alloca);
            } else {
                if (ty->is_float_type()) {
                    builder_->create_store(make_float_const(0.0), alloca);
                } else {
                    builder_->create_store(make_int_const(0), alloca);
                }
            }
            VarInfo info;
            info.type = ty;
            info.addr = alloca;
            if (!add_symbol(vname, info)) {
                add_error(def_node, "redefinition of symbol " + vname);
            }
        }
    };

    while (var_def_list && !var_def_list->children.empty()) {
        handle_var_def(var_def_list->children[1]);
        var_def_list = var_def_list->children[2];
    }
}

void IRGenerator::gen_funcDef(TreeNode *ret_type_node, TreeNode *ident_node, TreeNode *params_opt, TreeNode *block_node) {
    if (!ret_type_node || !ident_node || !block_node) return;

    Type *ret_ty = nullptr;
    if (ret_type_node->name == "void") {
        ret_ty = m_->get_void_type();
    } else {
        ret_ty = get_btype(ret_type_node);
    }

    std::string func_name = ident_node->text;  
    std::vector<Type *> param_types;
    std::vector<std::string> param_names;

    if (params_opt && !params_opt->children.empty()) {
        TreeNode *params = params_opt->children[0];
        TreeNode *first_param = params->children[0];
        Type *pty = get_btype(first_param->children[0]);
        std::string pname = first_param->children[1]->text;
        param_types.push_back(pty);
        param_names.push_back(pname);

        TreeNode *param_list = params->children[1];
        while (param_list && !param_list->children.empty()) {
            TreeNode *p = param_list->children[1];
            Type *p_ty = get_btype(p->children[0]);
            std::string p_name = p->children[1]->text;
            param_types.push_back(p_ty);
            param_names.push_back(p_name);
            param_list = param_list->children[2];
        }
    }

    Function *func = nullptr;
    auto it = functions_.find(func_name);
    if (it != functions_.end()) {
        func = it->second;
        if (!func->get_basic_blocks().empty()) {
            add_error(ident_node, "redefinition of function " + func_name);
            return;
        }
    } else {
        FunctionType *func_ty = FunctionType::get(ret_ty, param_types);
        func = Function::create(func_ty, func_name, m_);
        functions_[func_name] = func;
    }

    cur_func_ = func;
    BasicBlock *entry = BasicBlock::create(m_, "entry", func);
    cur_bb_ = entry;
    builder_->set_insert_point(entry);

    enter_scope();

    auto arg_it = func->arg_begin();
    for (size_t i = 0; i < param_names.size(); ++i, ++arg_it) {
        Argument *arg = static_cast<Argument *>(*arg_it);
        arg->set_name(param_names[i]);
        Value *alloca = builder_->create_alloca(param_types[i]);
        builder_->create_store(arg, alloca);
        VarInfo info;
        info.type = param_types[i];
        info.addr = alloca;
        
        if (!add_symbol(param_names[i], info)) {
            add_error(ident_node, "redefinition of parameter " + param_names[i]);
        }
    }

    gen_block(block_node);

    exit_scope();

    cur_func_ = nullptr;
    cur_bb_ = nullptr;
}

void IRGenerator::gen_block(TreeNode *node) {
    if (!node || node->children.size() < 3) return;
    enter_scope();
    gen_blockItemList(node->children[1]);
    exit_scope();
}

void IRGenerator::gen_blockItemList(TreeNode *node) {
    if (!node || node->children.empty()) return;
    gen_blockItem(node->children[0]);
    if (node->children.size() == 2) {
        gen_blockItemList(node->children[1]);
    }
}

void IRGenerator::gen_blockItem(TreeNode *node) {
    if (!node || node->children.empty()) return;
    TreeNode *first = node->children[0];
    if (first->name == "decl") {
        TreeNode *decl = first->children[0];
        if (decl->name == "constDecl") {
            gen_constDecl(decl);
        } else if (decl->name == "varDecl") {
            gen_varDecl(decl);
        }
        return;
    }
    if (first->name == "stmt") {
        gen_stmt(first);
    }
}

void IRGenerator::gen_stmt(TreeNode *node) {
    if (!node || node->children.empty()) return;

    if (node->children[0]->name == "lVal") {
        Value *addr = gen_lval_address(node->children[0]);
        Value *rhs = gen_exp(node->children[2], false);
        if (!addr) return;
        VarInfo *info = find_symbol(node->children[0]->children[0]->text);
        if (info && info->is_const) {
            add_error(node, "assignment to const variable");
            return;
        }
        if (info) {
            builder_->create_store(coerce_to_type(rhs, info->type, node), addr);
        } else {
            builder_->create_store(rhs, addr);
        }
        return;
    }

    if (node->children[0]->name == "expOptional") {
        TreeNode *exp_opt = node->children[0];
        if (!exp_opt->children.empty()) {
            gen_exp(exp_opt->children[0], true);
        }
        return;
    }

    if (node->children[0]->name == "block") {
        gen_block(node->children[0]);
        return;
    }

    if (node->children[0]->name == "if") {
        TreeNode *cond_node = node->children[2];
        TreeNode *then_node = node->children[4];
        TreeNode *else_opt = node->children[5];

        Value *cond_val = ensure_i1(gen_exp(cond_node, false));
        BasicBlock *then_bb = BasicBlock::create(m_, "then", cur_func_);
        BasicBlock *merge_bb = nullptr;
        BasicBlock *else_bb = nullptr;

        if (!else_opt->children.empty()) {
            else_bb = BasicBlock::create(m_, "else", cur_func_);
            builder_->create_cond_br(cond_val, then_bb, else_bb);
        } else {
            merge_bb = BasicBlock::create(m_, "merge", cur_func_);
            builder_->create_cond_br(cond_val, then_bb, merge_bb);
        }

        builder_->set_insert_point(then_bb);
        gen_stmt(then_node);
        if (!builder_->get_insert_block()->get_terminator()) {
            if (!merge_bb) {
                merge_bb = BasicBlock::create(m_, "merge", cur_func_);
            }
            builder_->create_br(merge_bb);
        }

        if (else_bb) {
            builder_->set_insert_point(else_bb);
            gen_stmt(else_opt->children[1]);
            if (!builder_->get_insert_block()->get_terminator()) {
                if (!merge_bb) {
                    merge_bb = BasicBlock::create(m_, "merge", cur_func_);
                }
                builder_->create_br(merge_bb);
            }
        }

        if (merge_bb) {
            builder_->set_insert_point(merge_bb);
        } else {
            BasicBlock *fake_bb = BasicBlock::create(m_, "after_if", cur_func_, true);
            builder_->set_insert_point(fake_bb);
        }
        return;
    }

    if (node->children[0]->name == "return") {
        TreeNode *exp_opt = node->children[1];
        if (exp_opt->children.empty()) {
            if (cur_func_ && !cur_func_->get_return_type()->is_void_type()) {
                add_error(node, "non-void function requires a return value");
                builder_->create_ret(make_int_const(0));
                return;
            }
            builder_->create_void_ret();
        } else {
            if (cur_func_ && cur_func_->get_return_type()->is_void_type()) {
                add_error(node, "void function should not return a value");
                builder_->create_void_ret();
                return;
            }
            Value *val = gen_exp(exp_opt->children[0], false);
            Type *ret_ty = cur_func_ ? cur_func_->get_return_type() : nullptr;
            builder_->create_ret(coerce_to_type(val, ret_ty, node));
        }
        return;
    }
}

Value *IRGenerator::gen_exp(TreeNode *node, bool allow_void) {
    if (!node) return nullptr;
    if (node->name == "lOrExp") {
        Value *val = gen_lOrExp(node);
        if (!allow_void && val && val->get_type()->is_void_type()) {
            add_error(node, "void value used in expression");
        }
        return val;
    }
    if (node->children.size() == 1 && node->name != "exp") {
        return gen_exp(node->children[0], allow_void);
    }
    if (node->name != "exp" || node->children.empty()) {
        return nullptr;
    }
    Value *val = gen_lOrExp(node->children[0]);
    if (!allow_void && val && val->get_type()->is_void_type()) {
        add_error(node, "void value used in expression");
    }
    return val;
}

Value *IRGenerator::gen_lOrExp(TreeNode *node) {
    if (!node) return nullptr;
    if (node->children.size() == 1) {
        return gen_lAndExp(node->children[0]);
    }

    Value *lhs = ensure_i1(gen_lOrExp(node->children[0]));
    BasicBlock *lhs_bb = builder_->get_insert_block();
    BasicBlock *rhs_bb = BasicBlock::create(m_, "lor.rhs", cur_func_);
    BasicBlock *merge_bb = BasicBlock::create(m_, "lor.merge", cur_func_);

    builder_->create_cond_br(lhs, merge_bb, rhs_bb);

    builder_->set_insert_point(rhs_bb);
    Value *rhs = ensure_i1(gen_lAndExp(node->children[2]));
    builder_->create_br(merge_bb);

    builder_->set_insert_point(merge_bb);
    PhiInst *phi = PhiInst::create_phi(m_->get_int1_type(), merge_bb);

    merge_bb->add_instr_begin(phi);

    phi->add_phi_pair_operand(make_bool_const(true), lhs_bb);
    phi->add_phi_pair_operand(rhs, rhs_bb);
    return phi;
}

Value *IRGenerator::gen_lAndExp(TreeNode *node) {
    if (!node) return nullptr;
    if (node->children.size() == 1) {
        return gen_eqExp(node->children[0]);
    }

    Value *lhs = ensure_i1(gen_lAndExp(node->children[0]));
    BasicBlock *lhs_bb = builder_->get_insert_block();
    BasicBlock *rhs_bb = BasicBlock::create(m_, "land.rhs", cur_func_);
    BasicBlock *merge_bb = BasicBlock::create(m_, "land.merge", cur_func_);

    builder_->create_cond_br(lhs, rhs_bb, merge_bb);

    builder_->set_insert_point(rhs_bb);
    Value *rhs = ensure_i1(gen_eqExp(node->children[2]));
    builder_->create_br(merge_bb);

    builder_->set_insert_point(merge_bb);
    PhiInst *phi = PhiInst::create_phi(m_->get_int1_type(), merge_bb);

    merge_bb->add_instr_begin(phi);
    
    phi->add_phi_pair_operand(make_bool_const(false), lhs_bb);
    phi->add_phi_pair_operand(rhs, rhs_bb);
    return phi;
}

Value *IRGenerator::gen_eqExp(TreeNode *node) {
    if (!node) return nullptr;
    if (node->children.size() == 1) {
        return gen_relExp(node->children[0]);
    }

    Value *lhs = gen_eqExp(node->children[0]);
    Value *rhs = gen_relExp(node->children[2]);
    if (!lhs || !rhs) return lhs ? lhs : rhs;
    bool is_float = lhs->get_type()->is_float_type() || rhs->get_type()->is_float_type();
    if (is_float) {
        if (!lhs->get_type()->is_float_type() || !rhs->get_type()->is_float_type()) {
            add_error(node, "mixed float and int in equality expression");
        }
    } else {
        lhs = ensure_i32(lhs);
        rhs = ensure_i32(rhs);
    }
    const std::string &op = node->children[1]->name;
    if (op == "==") return builder_->create_icmp_eq(lhs, rhs);
    if (op == "!=") return builder_->create_icmp_ne(lhs, rhs);
    add_error(node, "unknown eq operator");
    return builder_->create_icmp_eq(lhs, rhs);
}

Value *IRGenerator::gen_relExp(TreeNode *node) {
    if (!node) return nullptr;
    if (node->children.size() == 1) {
        return gen_addExp(node->children[0]);
    }

    Value *lhs = gen_relExp(node->children[0]);
    Value *rhs = gen_addExp(node->children[2]);
    if (!lhs || !rhs) return lhs ? lhs : rhs;
    bool is_float = lhs->get_type()->is_float_type() || rhs->get_type()->is_float_type();
    if (is_float) {
        if (!lhs->get_type()->is_float_type() || !rhs->get_type()->is_float_type()) {
            add_error(node, "mixed float and int in relational expression");
        }
    } else {
        lhs = ensure_i32(lhs);
        rhs = ensure_i32(rhs);
    }
    const std::string &op = node->children[1]->name;
    if (op == "<") return builder_->create_icmp_lt(lhs, rhs);
    if (op == ">") return builder_->create_icmp_gt(lhs, rhs);
    if (op == "<=") return builder_->create_icmp_le(lhs, rhs);
    if (op == ">=") return builder_->create_icmp_ge(lhs, rhs);
    add_error(node, "unknown rel operator");
    return builder_->create_icmp_lt(lhs, rhs);
}

Value *IRGenerator::gen_addExp(TreeNode *node) {
    if (!node) return nullptr;
    if (node->children.size() == 1) {
        return gen_mulExp(node->children[0]);
    }

    Value *lhs = gen_addExp(node->children[0]);
    Value *rhs = gen_mulExp(node->children[2]);
    if (!lhs || !rhs) return lhs ? lhs : rhs;
    const std::string &op = node->children[1]->name;
    bool is_float = lhs->get_type()->is_float_type() || rhs->get_type()->is_float_type();
    if (is_float) {
        if (!lhs->get_type()->is_float_type() || !rhs->get_type()->is_float_type()) {
            add_error(node, "mixed float and int in add expression");
        }
        if (op == "+") return BinaryInst::create_fadd(lhs, rhs, builder_->get_insert_block(), m_);
        if (op == "-") return BinaryInst::create_fsub(lhs, rhs, builder_->get_insert_block(), m_);
    } else {
        lhs = ensure_i32(lhs);
        rhs = ensure_i32(rhs);
        if (op == "+") return builder_->create_iadd(lhs, rhs);
        if (op == "-") return builder_->create_isub(lhs, rhs);
    }
    add_error(node, "unknown add operator");
    return lhs;
}

Value *IRGenerator::gen_mulExp(TreeNode *node) {
    if (!node) return nullptr;
    if (node->children.size() == 1) {
        return gen_unaryExp(node->children[0]);
    }

    Value *lhs = gen_mulExp(node->children[0]);
    Value *rhs = gen_unaryExp(node->children[2]);
    if (!lhs || !rhs) return lhs ? lhs : rhs;
    const std::string &op = node->children[1]->name;
    bool is_float = lhs->get_type()->is_float_type() || rhs->get_type()->is_float_type();
    if (is_float) {
        if (!lhs->get_type()->is_float_type() || !rhs->get_type()->is_float_type()) {
            add_error(node, "mixed float and int in mul expression");
        }
        if (op == "*") return BinaryInst::create_fmul(lhs, rhs, builder_->get_insert_block(), m_);
        if (op == "/") return BinaryInst::create_fdiv(lhs, rhs, builder_->get_insert_block(), m_);
        if (op == "%") {
            add_error(node, "mod operator is not supported for float");
            return lhs;
        }
    } else {
        lhs = ensure_i32(lhs);
        rhs = ensure_i32(rhs);
        if (op == "*") return builder_->create_imul(lhs, rhs);
        if (op == "/") return builder_->create_isdiv(lhs, rhs);
        if (op == "%") return builder_->create_irem(lhs, rhs);
    }
    add_error(node, "unknown mul operator");
    return lhs;
}

Value *IRGenerator::gen_unaryExp(TreeNode *node) {
    if (!node) return nullptr;
    if (node->children.size() == 1) {
        return gen_primaryExp(node->children[0]);
    }

    if (node->children[0]->name == "Ident") {
        std::string name = node->children[0]->text;
        auto it = functions_.find(name);
        if (it == functions_.end()) {
            add_error(node, "unknown function " + name);
            return make_int_const(0);
        }
        Function *callee = it->second;
        FunctionType *fty = callee->get_function_type();
        std::vector<Value *> args;
        TreeNode *params_opt = node->children[2];
        if (!params_opt->children.empty()) {
            TreeNode *params = params_opt->children[0];
            Value *first_arg = gen_exp(params->children[0], false);
            if (fty && fty->get_num_of_args() > 0) {
                first_arg = coerce_to_type(first_arg, fty->get_param_type(0), node);
            }
            args.push_back(first_arg);
            TreeNode *param_list = params->children[1];
            unsigned arg_index = 1;
            while (param_list && !param_list->children.empty()) {
                Value *arg_val = gen_exp(param_list->children[1], false);
                if (fty && arg_index < fty->get_num_of_args()) {
                    arg_val = coerce_to_type(arg_val, fty->get_param_type(arg_index), node);
                }
                args.push_back(arg_val);
                param_list = param_list->children[2];
                ++arg_index;
            }
        }
        if (callee->get_num_of_args() != args.size()) {
            add_error(node, "argument count mismatch for function " + name);
            if (fty && fty->get_return_type()->is_float_type()) {
                return make_float_const(0.0);
            } else {
                return make_int_const(0);
            }
        }
        return builder_->create_call(callee, args);
    }

    TreeNode *op_node = node->children[0];
    Value *rhs = gen_unaryExp(node->children[1]);
    const std::string &op = op_node->children[0]->name;
    if (op == "+") return rhs;
    if (op == "-") {
        if (rhs && rhs->get_type()->is_float_type()) {
            Value *zero = make_float_const(0.0);
            return BinaryInst::create_fsub(zero, rhs, builder_->get_insert_block(), m_);
        }
        Value *zero = make_int_const(0);
        return builder_->create_isub(zero, ensure_i32(rhs));
    }
    if (op == "!") {
        Value *cond = ensure_i1(rhs);
        return builder_->create_icmp_eq(cond, make_bool_const(false));
    }
    add_error(node, "unknown unary operator");
    return rhs;
}

Value *IRGenerator::gen_primaryExp(TreeNode *node) {
    if (!node) return nullptr;
    if (node->children[0]->name == "(") {
        return gen_exp(node->children[1], false);
    }
    if (node->children[0]->name == "lVal") {
        Value *addr = gen_lval_address(node->children[0]);
        if (!addr) return make_int_const(0);
        return builder_->create_load(addr);
    }
    if (node->children[0]->name == "number") {
        return gen_number(node->children[0]);
    }
    return nullptr;
}

Value *IRGenerator::gen_number(TreeNode *node) {
    if (!node || node->children.empty()) return make_int_const(0);
    TreeNode *leaf = node->children[0];
    if (leaf->name == "IntConst") {
        int val = std::stoi(leaf->text);
        return make_int_const(val);
    }
    if (leaf->name == "floatConst") {
        double val = std::stod(leaf->text);
        return make_float_const(val);
    }
    return make_int_const(0);
}

Value *IRGenerator::gen_lval_address(TreeNode *node) {
    if (!node || node->children.empty()) return nullptr;
    std::string name = node->children[0]->text;
    VarInfo *info = find_symbol(name);
    if (!info) {
        add_error(node, "undefined symbol " + name);
        return nullptr;
    }
    return info->addr;
}

bool IRGenerator::try_eval_const(TreeNode *node, int &out_value) {
    if (!node) return false;

    if (node->name == "constInitVal" || node->name == "initVal" || node->name == "constExp" || node->name == "exp" || node->name == "lOrExp" || node->name == "lAndExp" || node->name == "eqExp" || node->name == "relExp" || node->name == "addExp" || node->name == "mulExp" || node->name == "unaryExp" || node->name == "primaryExp" || node->name == "number" || node->name == "lVal") {
        if (node->name == "number") {
            TreeNode *leaf = node->children[0];
            if (leaf->name == "IntConst") {
                out_value = std::stoi(leaf->text);
                return true;
            }
            return false;
        }

        if (node->name == "lVal") {
            std::string name = node->children[0]->text;
            VarInfo *info = find_symbol(name);
            if (!info || !info->is_const || !info->has_const_value) return false;
            out_value = info->const_value;
            return true;
        }

        if (node->children.size() == 1) {
            return try_eval_const(node->children[0], out_value);
        }

        if (node->name == "unaryExp" && node->children.size() == 2) {
            int rhs = 0;
            if (!try_eval_const(node->children[1], rhs)) return false;
            const std::string &op = node->children[0]->children[0]->name;
            if (op == "+") {
                out_value = rhs;
                return true;
            }
            if (op == "-") {
                out_value = -rhs;
                return true;
            }
            if (op == "!") {
                out_value = (rhs == 0) ? 1 : 0;
                return true;
            }
            return false;
        }

        if (node->children.size() == 3) {
            int lhs = 0;
            int rhs = 0;
            if (!try_eval_const(node->children[0], lhs)) return false;
            if (!try_eval_const(node->children[2], rhs)) return false;
            const std::string &op = node->children[1]->name;
            if (op == "+") {
                out_value = lhs + rhs; return true;
            }
            if (op == "-") {
                out_value = lhs - rhs; return true;
            }
            if (op == "*") {
                out_value = lhs * rhs; return true;
            }
            if (op == "/") {
                out_value = (rhs == 0) ? 0 : lhs / rhs; return true;
            }
            if (op == "%") {
                out_value = (rhs == 0) ? 0 : lhs % rhs; return true;
            }
            if (op == "<") {
                out_value = lhs < rhs; return true;
            }
            if (op == ">") {
                out_value = lhs > rhs; return true;
            }
            if (op == "<=") {
                out_value = lhs <= rhs; return true;
            }
            if (op == ">=") {
                out_value = lhs >= rhs; return true;
            }
            if (op == "==") {
                out_value = lhs == rhs; return true;
            }
            if (op == "!=") {
                out_value = lhs != rhs; return true;
            }
        }
    }

    return false;
}

bool IRGenerator::try_eval_const_float(TreeNode *node, double &out_value) {
    if (!node) return false;

    if (node->name == "constInitVal" || node->name == "initVal" || node->name == "constExp" ||
        node->name == "exp" || node->name == "lOrExp" ||
        node->name == "lAndExp" || node->name == "eqExp" ||
        node->name == "relExp" || node->name == "addExp" ||
        node->name == "mulExp" || node->name == "unaryExp" ||
        node->name == "primaryExp" || node->name == "number" ||
        node->name == "lVal") {
        if (node->name == "number") {
            TreeNode *leaf = node->children[0];
            if (leaf->name == "IntConst") {
                out_value = static_cast<double>(std::stoi(leaf->text));
                return true;
            }
            if (leaf->name == "floatConst") {
                out_value = std::stod(leaf->text);
                return true;
            }
            return false;
        }

        if (node->name == "lVal") {
            std::string name = node->children[0]->text;
            VarInfo *info = find_symbol(name);
            if (!info || !info->is_const || !info->has_const_float_value) return false;
            out_value = info->const_float_value;
            return true;
        }

        if (node->children.size() == 1) {
            return try_eval_const_float(node->children[0], out_value);
        }

        if (node->name == "unaryExp" && node->children.size() == 2) {
            double rhs = 0.0;
            if (!try_eval_const_float(node->children[1], rhs)) return false;
            const std::string &op = node->children[0]->children[0]->name;
            if (op == "+") {
                out_value = rhs;
                return true;
            }
            if (op == "-") {
                out_value = -rhs;
                return true;
            }
            return false;
        }

        if (node->children.size() == 3) {
            double lhs = 0.0;
            double rhs = 0.0;
            if (!try_eval_const_float(node->children[0], lhs)) return false;
            if (!try_eval_const_float(node->children[2], rhs)) return false;
            const std::string &op = node->children[1]->name;
            if (op == "+") {
                out_value = lhs + rhs; return true;
            }
            if (op == "-") {
                out_value = lhs - rhs; return true;
            }
            if (op == "*") {
                out_value = lhs * rhs; return true;
            }
            if (op == "/") {
                out_value = (rhs == 0.0) ? 0.0 : lhs / rhs; return true;
            }
        }
    }

    return false;
}
