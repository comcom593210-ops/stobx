#include "OwnershipSynthesizer.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_set>

namespace stobx::ownership {

static bool isPrimitiveName(const std::string& t) {
    return t == "i8" || t == "i16" || t == "i32" || t == "i64" || t == "isize" ||
           t == "u8" || t == "u16" || t == "u32" || t == "u64" || t == "usize" ||
           t == "f32" || t == "f64" || t == "bool" || t == "char" || t == "void" ||
           t == "string" || t == "str";
}

static void rewriteAutoRefCalls(
    ASTNode* node,
    const std::unordered_map<std::string, std::vector<int>>& autoRefFns,
    const std::unordered_map<std::string, bool>& currentPtrParams) {
    if (!node) return;
    if (auto* call = dynamic_cast<FunctionCallASTNode*>(node)) {
        auto it = autoRefFns.find(call->name);
        for (size_t i = 0; i < call->arguments.size(); ++i) {
            if (it != autoRefFns.end() && i < it->second.size() && it->second[i]) {
                if (auto* v = dynamic_cast<VariableASTNode*>(call->arguments[i].get())) {
                    if (!currentPtrParams.count(v->name)) {
                        Span sp = v->span;
                        const char* refOp = (it->second[i] == 2) ? "&mut" : "&";
 auto wrapped = std::make_unique<UnaryASTNode>(refOp, std::move(call->arguments[i]));
                        wrapped->span = sp;
                        call->arguments[i] = std::move(wrapped);
                        continue;
                    }
                }
            }
            rewriteAutoRefCalls(call->arguments[i].get(), autoRefFns, currentPtrParams);
        }
        return;
    }
    if (auto* pr = dynamic_cast<PrintASTNode*>(node)) { rewriteAutoRefCalls(pr->expression.get(), autoRefFns, currentPtrParams); return; }
 if (auto* vd = dynamic_cast<VariableDeclarationASTNode*>(node)) { rewriteAutoRefCalls(vd->value.get(), autoRefFns, currentPtrParams); return; }
    if (auto* as = dynamic_cast<AssignmentASTNode*>(node)) { rewriteAutoRefCalls(as->value.get(), autoRefFns, currentPtrParams); return; }
    if (auto* ret = dynamic_cast<ReturnASTNode*>(node)) { rewriteAutoRefCalls(ret->value.get(), autoRefFns, currentPtrParams); return; }
    if (auto* un = dynamic_cast<UnaryASTNode*>(node)) { rewriteAutoRefCalls(un->operand.get(), autoRefFns, currentPtrParams); return; }
    if (auto* bin = dynamic_cast<BinaryASTNode*>(node)) { rewriteAutoRefCalls(bin->left.get(), autoRefFns, currentPtrParams); rewriteAutoRefCalls(bin->right.get(), autoRefFns, currentPtrParams); return; }
    if (auto* iff = dynamic_cast<IfASTNode*>(node)) {
        rewriteAutoRefCalls(iff->condition.get(), autoRefFns, currentPtrParams);
        for (const auto& st : iff->statements) rewriteAutoRefCalls(st.get(), autoRefFns, currentPtrParams);
        for (const auto& st : iff->elseStatements) rewriteAutoRefCalls(st.get(), autoRefFns, currentPtrParams);
        return;
    }
    if (auto* wh = dynamic_cast<WhileASTNode*>(node)) {
        rewriteAutoRefCalls(wh->condition.get(), autoRefFns, currentPtrParams);
        for (const auto& st : wh->statements) rewriteAutoRefCalls(st.get(), autoRefFns, currentPtrParams);
        return;
    }
    if (auto* fr = dynamic_cast<ForASTNode*>(node)) { for (const auto& st : fr->statements) rewriteAutoRefCalls(st.get(), autoRefFns, currentPtrParams); return; }
    if (auto* lp = dynamic_cast<LoopASTNode*>(node)) { for (const auto& st : lp->statements) rewriteAutoRefCalls(st.get(), autoRefFns, currentPtrParams); return; }
    if (auto* us = dynamic_cast<UnsafeBlockASTNode*>(node)) { for (const auto& st : us->statements) rewriteAutoRefCalls(st.get(), autoRefFns, currentPtrParams); return; }
}


OwnershipSynthesizer::OwnershipSynthesizer(SynthesizerOptions opts) : opts_(opts) {}

void OwnershipSynthesizer::emitIntentError(
    const std::string& code, const std::string& msg,
    uint32_t line, uint32_t col,
    const std::string& before, const std::string& after,
    const std::string& note) {
    hasErrors_ = true;
    std::cerr << filePath_ << ":" << line << ":" << col << ": error[" << code << "]: " << msg << "\n";
    if (!before.empty() || !after.empty()) {
        std::cerr << " = preview:\n";
        if (!before.empty()) std::cerr << " - before: " << before << "\n";
        if (!after.empty()) std::cerr << " + after : " << after << "\n";
    }
    if (!note.empty()) std::cerr << " = note: " << note << "\n";
 if (opts_.autoFix && (code == "I001" || code == "I002" || code == "I005" || code == "I006") && !before.empty() && !after.empty()) pendingFixes_.push_back({before, after});
}

std::vector<FunctionASTNode*> OwnershipSynthesizer::topologicalOrder(
    const std::vector<FunctionASTNode*>& fns) const {
    std::unordered_map<std::string, int> state; // 0=unvisited,1=visiting,2=done
    std::vector<FunctionASTNode*> order;
    auto dfs = [&](auto&& self, FunctionASTNode* fn) -> void {
        if (!fn || state[fn->name] != 0) return;
        state[fn->name] = 1;
        std::vector<std::string> calls;
        for (const auto& st : fn->statements) collectCalls(st.get(), calls);
        for (const auto& cname : calls) {
            auto it = fnMap_.find(cname);
            if (it != fnMap_.end()) self(self, it->second);
        }
        state[fn->name] = 2;
        order.push_back(fn);
    };
    for (auto* fn : fns) dfs(dfs, fn);
    return order;
}

void OwnershipSynthesizer::synthesize(ProgramASTNode* program,
                                      const std::string& filePath,
                                      const std::string& sourceCode) {
    filePath_ = filePath;
    sourceCode_ = sourceCode;
    hasErrors_ = false;
    contracts_.clear();
    pendingFixes_.clear();
    fnMap_.clear();
    if (!program) return;

    std::vector<FunctionASTNode*> fns;
    for (const auto& st : program->statements) {
        if (auto* fn = dynamic_cast<FunctionASTNode*>(st.get())) {
            if (!fn->isExtern) {
                fns.push_back(fn);
                fnMap_[fn->name] = fn;
            }
        }
    }

    auto order = topologicalOrder(fns);
    for (auto* fn : order) analyzeFunction(fn);

    // Call-Site Auto-Ref pass across all functions
    std::unordered_map<std::string, std::vector<int>> autoRefFns;
    for (auto* fn : order) {
        if (fn->intentFlags == 0) continue;
        std::vector<int> flags;
        bool any = false;
        auto cit = contracts_.find(fn->name);
        if (cit == contracts_.end()) continue;
        for (size_t i = 0; i < fn->parameters.size() && i < cit->second.params.size(); ++i) {
            int kind = 0;
            if (!isPrimitiveName(cit->second.params[i].typeName) &&
                fn->parameters[i] && fn->parameters[i]->typeSpec.pointerDepth == 1) {
                if (cit->second.params[i].mode == ParamMode::Edit) kind = 2;
                else if (cit->second.params[i].mode == ParamMode::Read) kind = 1;
            }
            flags.push_back(kind);
            if (kind != 0) any = true;
        }
        if (any) autoRefFns[fn->name] = std::move(flags);
    }
    if (!autoRefFns.empty()) {
        for (auto* fn : fns) {
            std::unordered_map<std::string, bool> curPtr;
            for (const auto& p : fn->parameters) {
                if (p && p->typeSpec.pointerDepth > 0) curPtr[p->name] = true;
            }
            for (const auto& st : fn->statements) rewriteAutoRefCalls(st.get(), autoRefFns, curPtr);
        }
    }
    if (opts_.explain) printExplainReport();
    if (opts_.autoFix && !pendingFixes_.empty()) applyAutoFixes();
}

void OwnershipSynthesizer::printExplainReport() const {
    if (contracts_.empty()) return;
    std::cout << "=== Stobx Intent Ownership Report ===\n";
    for (const auto& [name, fc] : contracts_) {
        if (fc.intentFlags == 0) continue;
        std::cout << "do " << name << "(";
        for (size_t i = 0; i < fc.params.size(); ++i) {
            const auto& p = fc.params[i];
            if (i > 0) std::cout << ", ";
            std::string m = (p.mode == ParamMode::Edit) ? "&mut " :
                            (p.mode == ParamMode::Own) ? "own " : "&";
            std::cout << p.name << ": " << m << p.typeName;
        }
        std::cout << ")";
        if (fc.returnsOwnedLocal) std::cout << " -> owned(Move)";
        else if (fc.returnsParamRef) std::cout << " -> &'a(from " << fc.returnLifetimeSource << ")";
        std::cout << "\n";
    }
    std::cout << "=====================================\n";
}

void OwnershipSynthesizer::collectCalls(ASTNode* node, std::vector<std::string>& out) const {
    if (!node) return;
    if (auto* call = dynamic_cast<FunctionCallASTNode*>(node)) {
 if (!call->name.empty()) out.push_back(call->name);
        collectCalls(call->callee.get(), out);
        for (const auto& a : call->arguments) collectCalls(a.get(), out);
        return;
    }
    if (auto* vd = dynamic_cast<VariableDeclarationASTNode*>(node)) { collectCalls(vd->value.get(), out); return; }
    if (auto* as = dynamic_cast<AssignmentASTNode*>(node)) { collectCalls(as->target.get(), out); collectCalls(as->value.get(), out); return; }
    if (auto* ret = dynamic_cast<ReturnASTNode*>(node)) { collectCalls(ret->value.get(), out); return; }
    if (auto* un = dynamic_cast<UnaryASTNode*>(node)) { collectCalls(un->operand.get(), out); return; }
    if (auto* aw = dynamic_cast<AwaitASTNode*>(node)) { collectCalls(aw->operand.get(), out); return; }
    if (auto* bin = dynamic_cast<BinaryASTNode*>(node)) { collectCalls(bin->left.get(), out); collectCalls(bin->right.get(), out); return; }
 if (auto* fa = dynamic_cast<FieldAccessASTNode*>(node)) { collectCalls(fa->object.get(), out); return; }
 if (auto* idx = dynamic_cast<IndexASTNode*>(node)) { collectCalls(idx->target.get(), out); collectCalls(idx->index.get(), out); return; }
    if (auto* iff = dynamic_cast<IfASTNode*>(node)) {
        collectCalls(iff->condition.get(), out);
        for (const auto& s : iff->statements) collectCalls(s.get(), out);
        for (const auto& s : iff->elseStatements) collectCalls(s.get(), out);
        return;
    }
    if (auto* wh = dynamic_cast<WhileASTNode*>(node)) { collectCalls(wh->condition.get(), out); for (const auto& s : wh->statements) collectCalls(s.get(), out); return; }
    if (auto* fr = dynamic_cast<ForASTNode*>(node)) { for (const auto& s : fr->statements) collectCalls(s.get(), out); return; }
    if (auto* lp = dynamic_cast<LoopASTNode*>(node)) { for (const auto& s : lp->statements) collectCalls(s.get(), out); return; }
    if (auto* us = dynamic_cast<UnsafeBlockASTNode*>(node)) { for (const auto& s : us->statements) collectCalls(s.get(), out); return; }
}

void OwnershipSynthesizer::analyzeExpr(ASTNode* node, FunctionContract& fc,
                                       std::unordered_map<std::string, ParamContract*>& pm,
                                       bool isWrite) {
    if (!node) return;
    if (auto* var = dynamic_cast<VariableASTNode*>(node)) {
        if (isWrite) {
            auto it = pm.find(var->name);
            if (it != pm.end()) {
                it->second->mutated = true;
                if (it->second->firstMutLine == 0) it->second->firstMutLine = var->span.start.line;
            }
        }
        return;
    }
    if (auto* fa = dynamic_cast<FieldAccessASTNode*>(node)) {
        analyzeExpr(fa->object.get(), fc, pm, isWrite);
        return;
    }
    if (auto* idx = dynamic_cast<IndexASTNode*>(node)) {
        analyzeExpr(idx->target.get(), fc, pm, isWrite);
        analyzeExpr(idx->index.get(), fc, pm, false);
        return;
    }
    if (auto* un = dynamic_cast<UnaryASTNode*>(node)) {
        analyzeExpr(un->operand.get(), fc, pm, isWrite);
        return;
    }
    if (auto* aw = dynamic_cast<AwaitASTNode*>(node)) {
        fc.hasAwait = true;
        analyzeExpr(aw->operand.get(), fc, pm, false);
        return;
    }
    if (auto* bin = dynamic_cast<BinaryASTNode*>(node)) {
        analyzeExpr(bin->left.get(), fc, pm, false);
        analyzeExpr(bin->right.get(), fc, pm, false);
        return;
    }
    if (auto* call = dynamic_cast<FunctionCallASTNode*>(node)) {
        if (auto* fa = dynamic_cast<FieldAccessASTNode*>(call->callee.get())) {
            const std::string& m = fa->field;
            if (m == "push" || m == "pop" || m == "clear" || m == "free" ||
                m == "insert" || m == "remove" || m == "append" || m == "set") {
                analyzeExpr(fa->object.get(), fc, pm, true);
            }
        }
        auto cit = contracts_.find(call->name);
        for (size_t i = 0; i < call->arguments.size(); ++i) {
            if (cit != contracts_.end() && i < cit->second.params.size()) {
                const auto& cparam = cit->second.params[i];
                if (auto* argVar = dynamic_cast<VariableASTNode*>(call->arguments[i].get())) {
                    auto pit = pm.find(argVar->name);
                    if (pit != pm.end()) {
                        if (cparam.mode == ParamMode::Edit) {
                            pit->second->mutated = true;
                            if (pit->second->firstMutLine == 0) pit->second->firstMutLine = argVar->span.start.line;
                        } else if (cparam.mode == ParamMode::Own) {
                            pit->second->moved = true;
                            if (pit->second->firstMoveLine == 0) pit->second->firstMoveLine = argVar->span.start.line;
                        }
                    }
                }
            }
            analyzeExpr(call->arguments[i].get(), fc, pm, false);
        }
        return;
    }
}

void OwnershipSynthesizer::analyzeStmt(ASTNode* node, FunctionContract& fc,
                                       std::unordered_map<std::string, ParamContract*>& pm,
                                       const std::unordered_map<std::string, bool>& locals) {
    if (!node) return;
    if (auto* as = dynamic_cast<AssignmentASTNode*>(node)) {
        if (!as->name.empty()) {
            auto it = pm.find(as->name);
            if (it != pm.end()) {
                it->second->mutated = true;
                if (it->second->firstMutLine == 0) it->second->firstMutLine = as->span.start.line;
            }
        }
        analyzeExpr(as->target.get(), fc, pm, true);
        analyzeExpr(as->value.get(), fc, pm, false);
        return;
    }
    if (auto* vd = dynamic_cast<VariableDeclarationASTNode*>(node)) {
        analyzeExpr(vd->value.get(), fc, pm, false);
        return;
    }
    if (auto* ret = dynamic_cast<ReturnASTNode*>(node)) {
        if (auto* ru = dynamic_cast<UnaryASTNode*>(ret->value.get())) {
            if (ru->op == "&" || ru->op == "&mut") {
                if (auto* lv = dynamic_cast<VariableASTNode*>(ru->operand.get())) {
                    if (locals.count(lv->name) && !pm.count(lv->name)) {
                        emitIntentError("I003", "function '" + fc.name + "' returns a reference to local '" + lv->name + "'",
                                        ret->span.start.line, ret->span.start.column,
                                        "return &" + lv->name, "return " + lv->name,
                                        "return the owned value (own do) instead of a reference to a local that drops on return");
                    }
                }
            }
        }
        if (auto* rv = dynamic_cast<VariableASTNode*>(ret->value.get())) {
            auto pit = pm.find(rv->name);
            if (pit != pm.end()) {
                pit->second->returned = true;
                fc.returnsParamRef = true;
                fc.returnLifetimeSource = rv->name;
            } else if (locals.count(rv->name)) {
                fc.returnsOwnedLocal = true;
            }
        }
        analyzeExpr(ret->value.get(), fc, pm, false);
        return;
    }
    if (auto* iff = dynamic_cast<IfASTNode*>(node)) {
        analyzeExpr(iff->condition.get(), fc, pm, false);
        for (const auto& s : iff->statements) analyzeStmt(s.get(), fc, pm, locals);
        for (const auto& s : iff->elseStatements) analyzeStmt(s.get(), fc, pm, locals);
        return;
    }
    if (auto* wh = dynamic_cast<WhileASTNode*>(node)) {
        analyzeExpr(wh->condition.get(), fc, pm, false);
        for (const auto& s : wh->statements) analyzeStmt(s.get(), fc, pm, locals);
        return;
    }
    if (auto* fr = dynamic_cast<ForASTNode*>(node)) { for (const auto& s : fr->statements) analyzeStmt(s.get(), fc, pm, locals); return; }
    if (auto* lp = dynamic_cast<LoopASTNode*>(node)) { for (const auto& s : lp->statements) analyzeStmt(s.get(), fc, pm, locals); return; }
    if (auto* us = dynamic_cast<UnsafeBlockASTNode*>(node)) {
        fc.hasExternOrRaw = true;
        for (const auto& s : us->statements) analyzeStmt(s.get(), fc, pm, locals);
        return;
    }
    analyzeExpr(node, fc, pm, false);
}

void OwnershipSynthesizer::analyzeFunction(FunctionASTNode* fn) {
    FunctionContract fc;
    fc.name = fn->name;
    fc.intentFlags = fn->intentFlags;
    fc.hasExternOrRaw = fn->isUnsafe && !(fn->intentFlags & INTENT_RAW);
    fc.hasAwait = fn->isAsync;

    std::unordered_map<std::string, ParamContract*> pm;
    for (const auto& p : fn->parameters) {
        if (!p) continue;
        ParamContract pc;
        pc.name = p->name;
        pc.typeName = p->typeSpec.name;
        fc.params.push_back(std::move(pc));
    }
    for (auto& pc : fc.params) pm[pc.name] = &pc;

    std::unordered_map<std::string, bool> locals;
    for (const auto& st : fn->statements) {
        if (auto* vd = dynamic_cast<VariableDeclarationASTNode*>(st.get())) {
            if (!vd->name.empty()) locals[vd->name] = true;
        }
        analyzeStmt(st.get(), fc, pm, locals);
    }

    // Synthesize effective ParamMode
    for (auto& pc : fc.params) {
        if (pc.moved) pc.mode = ParamMode::Own;
        else if (pc.mutated) pc.mode = ParamMode::Edit;
        else if ((fn->intentFlags & INTENT_OWN) && !isPrimitiveName(pc.typeName)) pc.mode = ParamMode::Own;
        else pc.mode = ParamMode::Read;
    }

    // Validate declared IntentFlags
    const uint8_t f = fn->intentFlags;
    if (opts_.strictIntent && (f & INTENT_AUTO)) {
        emitIntentError("I004", "strict-intent mode forbids 'auto' on function '" + fn->name + "'",
                        fn->span.start.line, fn->span.start.column,
                        "auto do " + fn->name, "read/edit/own do " + fn->name,
                        "declare an explicit ownership intent contract");
    }
    if ((f & INTENT_READ) && !(f & INTENT_EDIT) && !(f & INTENT_OWN)) {
        for (const auto& pc : fc.params) {
            if (pc.mutated) {
                emitIntentError("I001", "function '" + fn->name + "' is marked 'read', but modifies '" + pc.name + "'",
                                pc.firstMutLine ? pc.firstMutLine : fn->span.start.line, 1,
                                "read do " + fn->name, "edit do " + fn->name,
                                "use 'edit do' to allow mutable borrowing (&mut)");
            } else if (pc.moved) {
                emitIntentError("I001", "function '" + fn->name + "' is marked 'read', but moves '" + pc.name + "'",
                                pc.firstMoveLine ? pc.firstMoveLine : fn->span.start.line, 1,
                                "read do " + fn->name, "own do " + fn->name,
                                "use 'own do' to transfer ownership");
            }
        }
    } else if ((f & INTENT_EDIT) && !(f & INTENT_OWN)) {
        for (const auto& pc : fc.params) {
            if (pc.moved) {
                emitIntentError("I002", "function '" + fn->name + "' is marked 'edit', but moves '" + pc.name + "'",
                                pc.firstMoveLine ? pc.firstMoveLine : fn->span.start.line, 1,
                                "edit do " + fn->name, "own do " + fn->name,
                                "use 'own do' when a function consumes or transfers ownership");
            }
        }
    }

    if ((f & INTENT_TASK) && fc.hasExternOrRaw && !(f & INTENT_RAW)) {
        emitIntentError("I005", "function '" + fn->name + "' is marked 'task', but uses unsafe/raw operations",
                        fn->span.start.line, fn->span.start.column,
                        "task do " + fn->name, "task raw do " + fn->name,
                        "task functions must remain Send/Sync-safe; add 'raw' only if explicitly audited");
    }
    if ((f & INTENT_RAW) && !fc.hasExternOrRaw) {
        emitIntentError("I006", "function '" + fn->name + "' is marked 'raw', but performs no unsafe/raw operations",
                        fn->span.start.line, fn->span.start.column,
                        "raw do " + fn->name, "auto do " + fn->name,
                        "remove 'raw' when safe ownership rules are enough");
    }
    // Direct AST injection (mutability & synthesized lifetimes)
    if (fn->intentFlags != 0) {
        for (size_t i = 0; i < fn->parameters.size() && i < fc.params.size(); ++i) {
            auto* p = fn->parameters[i].get();
            if (!p) continue;
            const auto& pc = fc.params[i];
            if (pc.mode == ParamMode::Edit) {
                p->isMutable = true;
                p->typeSpec.isMutable = true;
                if (p->typeSpec.pointerDepth == 0 && !isPrimitiveName(p->typeSpec.name)) {
                    p->typeSpec.pointerDepth = 1;
                }
            } else if (pc.mode == ParamMode::Read) {
                p->isMutable = false;
                p->typeSpec.isMutable = false;
                if (p->typeSpec.pointerDepth == 0 && !isPrimitiveName(p->typeSpec.name)) {
                    p->typeSpec.pointerDepth = 1;
                }
            }
            if (fc.returnsParamRef && fc.returnLifetimeSource == pc.name &&
                fn->returnTypeSpec.pointerDepth > 0 && p->typeSpec.pointerDepth > 0 &&
                p->typeSpec.lifetime.empty()) {
                p->typeSpec.lifetime = "a";
                if (fn->returnTypeSpec.lifetime.empty()) fn->returnTypeSpec.lifetime = "a";
            }
        }
    }
    contracts_[fn->name] = std::move(fc);
}


void OwnershipSynthesizer::saveContracts(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return;
    for (const auto& [name, fc] : contracts_) {
        if (fc.intentFlags == 0) continue;
        out << name << "|" << static_cast<int>(fc.intentFlags) << "|";
        for (size_t i = 0; i < fc.params.size(); ++i) {
            const auto& p = fc.params[i];
            if (i > 0) out << ",";
            const char* m = (p.mode == ParamMode::Edit) ? "edit" :
                            (p.mode == ParamMode::Own)  ? "own"  : "read";
            out << p.name << ":" << m << ":" << p.typeName;
        }
        out << "|" << (fc.returnsOwnedLocal ? "owned" : (fc.returnsParamRef ? ("ref:" + fc.returnLifetimeSource) : "none")) << "\n";
    }
}

void OwnershipSynthesizer::applyAutoFixes() {
    std::ifstream in(filePath_);
    if (!in) return;
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    int applied = 0;
    for (const auto& fx : pendingFixes_) {
        size_t pos = content.find(fx.before);
        if (pos != std::string::npos) {
            content.replace(pos, fx.before.size(), fx.after);
            std::cout << "[FIXED] " << fx.before << " -> " << fx.after << "\n";
            ++applied;
        }
    }
    if (applied > 0) {
        std::ofstream out(filePath_);
        out << content;
        std::cout << "Applied " << applied << " safe intent fix(es) to " << filePath_ << "\n";
    }
}
} // namespace stobx::ownership
