#include "OwnershipChecker.h"

namespace stobx::ownership {
static std::unordered_map<std::string, size_t> g_varScopeDepth;
static bool g_deferTempExpire = false;
static std::unordered_set<std::string> g_loopReinitVars;
static bool g_inDivergingBranch = false;
static std::unordered_set<std::string> g_mutRefVars;
static std::unordered_set<std::string> g_movedMutRefs;
static std::vector<StateSnapshot> g_loopBreakStates;
static uint32_t g_loopStartLine = 0;
static std::unordered_set<std::string> g_loopReadVars;
static std::unordered_map<std::string, std::vector<std::string>> g_holderOrigin;
static std::unordered_set<std::string> g_loopMutBorrowVars;

bool OwnershipChecker::analyze(ProgramASTNode* root,
                               const std::string& filePath,
                               const std::string& sourceText) {
    registry_.clear();
    diag_.reset(filePath, sourceText);
    tracker_.clear();
    borrowChecker_.clear();
    fnSigs_.clear();
    currentModulePrefix_.clear();
    currentInLoop_ = false;
 unsafeDepth_ = 0;
 currentInAsync_ = false;
 externFns_.clear();
 holderBorrowedFrom_.clear();
    varPointerDepth_.clear();
 traitMethods_.clear();
 traitImpls_.clear();
 fnParamTraitBounds_.clear();

    if (!root) return true;

    collectDeclarations(root);

    for (const auto& stmtPtr : root->statements) {
        if (!stmtPtr) continue;
        if (auto* mod = dynamic_cast<ModuleDeclASTNode*>(stmtPtr.get())) {
            (void)mod;
        } else if (auto* fn = dynamic_cast<FunctionASTNode*>(stmtPtr.get())) {
            if (!fn->isExtern) checkFunction(fn);
        } else if (auto* impl = dynamic_cast<ImplBlockASTNode*>(stmtPtr.get())) {
            for (const auto& m : impl->methods) {
                if (m && !m->isExtern) checkFunction(m.get());
            }
        }
    }

    return !diag_.hasErrors();
}

std::string OwnershipChecker::formatTypeSpecName(const TypeSpec& ts) const {
    if (ts.name == "List" && !ts.genericArgs.empty()) {
        return "List<" + formatTypeSpecName(ts.genericArgs[0]) + ">";
    }
    if (ts.elementType && ts.hasArraySize) {
        return "[" + formatTypeSpecName(*ts.elementType) + "]";
    }
    return ts.name;
}

OwnershipTrait OwnershipChecker::classifyTypeSpec(const TypeSpec& ts) const {
    const std::string elemName = ts.elementType ? ts.elementType->name : "";
    const bool isList = TypeOwnershipRegistry::isListTypeName(ts.name);
    const bool isArr = (ts.elementType != nullptr);
    return registry_.classifyType(ts.name, static_cast<int>(ts.pointerDepth), isArr, isList, elemName);
}

void OwnershipChecker::collectDeclarations(ProgramASTNode* root) {
    for (const auto& stmtPtr : root->statements) {
        if (!stmtPtr) continue;
        collectTypeDecl(stmtPtr.get());
        if (auto* tr = dynamic_cast<TraitDeclASTNode*>(stmtPtr.get())) {
            std::vector<std::string> req;
            for (const auto& m : tr->methods) if (m) req.push_back(m->name);
            traitMethods_[tr->name] = std::move(req);
        }
        if (auto* fn = dynamic_cast<FunctionASTNode*>(stmtPtr.get())) {
            collectFunctionSig(fn);
            for (const auto& b : fn->traitBounds) {
                for (size_t pi = 0; pi < fn->parameters.size(); ++pi) {
                    if (fn->parameters[pi] && fn->parameters[pi]->typeSpec.name == b.first) {
                        fnParamTraitBounds_[fn->name].emplace_back(pi, b.second);
                    }
                }
            }
        } else if (auto* impl = dynamic_cast<ImplBlockASTNode*>(stmtPtr.get())) {
            if (!impl->traitName.empty()) {
                auto tIt = traitMethods_.find(impl->traitName);
                if (tIt == traitMethods_.end()) {
                    diag_.emitUnknownTrait(impl->traitName, impl->span.start.line, impl->span.start.column,
                                           static_cast<uint32_t>(impl->traitName.size()));
                } else {
                    std::unordered_set<std::string> provided;
                    for (const auto& m : impl->methods) if (m) provided.insert(m->name);
                    for (const auto& reqM : tIt->second) {
                        if (provided.count(reqM) == 0) {
                            diag_.emitMissingTraitMethod(impl->traitName, impl->targetType, reqM,
                                                         impl->span.start.line, impl->span.start.column,
                                                         static_cast<uint32_t>(impl->traitName.size()));
                        }
                    }
                    traitImpls_[impl->traitName].insert(impl->targetType);
                }
            }
            for (const auto& m : impl->methods) {
                if (m) collectFunctionSig(m.get());
            }
        }
    }
}

void OwnershipChecker::collectTypeDecl(ASTNode* node) {
    if (auto* alias = dynamic_cast<TypeAliasASTNode*>(node)) {
        TypeAliasRecord rec;
        rec.name = alias->name;
        rec.targetTypeName = alias->targetType.name;
        rec.pointerDepth = static_cast<int>(alias->targetType.pointerDepth);
        rec.isArray = (alias->targetType.elementType != nullptr);
        rec.isList = TypeOwnershipRegistry::isListTypeName(alias->targetType.name);
        registry_.registerAlias(rec);
        return;
    }
    if (auto* en = dynamic_cast<EnumDeclASTNode*>(node)) {
        registry_.registerEnum(en->name);
        return;
    }
    if (auto* st = dynamic_cast<StructDeclASTNode*>(node)) {
        CompositeRecord comp;
        comp.name = st->name;
        comp.isUnion = false;
        for (const auto& f : st->fields) {
            FieldTypeRecord fr;
            fr.fieldName = f.name;
            fr.typeName = f.type.name;
            fr.pointerDepth = static_cast<int>(f.type.pointerDepth);
            fr.isArray = (f.type.elementType != nullptr);
            fr.isList = TypeOwnershipRegistry::isListTypeName(f.type.name);
            fr.elementTypeName = f.type.elementType ? f.type.elementType->name : "";
            comp.fields.push_back(std::move(fr));
        }
        registry_.registerComposite(comp);
        return;
    }
    if (auto* un = dynamic_cast<UnionDeclASTNode*>(node)) {
        CompositeRecord comp;
        comp.name = un->name;
        comp.isUnion = true;
        for (const auto& f : un->fields) {
            FieldTypeRecord fr;
            fr.fieldName = f.name;
            fr.typeName = f.type.name;
            fr.pointerDepth = static_cast<int>(f.type.pointerDepth);
            fr.isArray = (f.type.elementType != nullptr);
            fr.isList = TypeOwnershipRegistry::isListTypeName(f.type.name);
            fr.elementTypeName = f.type.elementType ? f.type.elementType->name : "";
            comp.fields.push_back(std::move(fr));
        }
        registry_.registerComposite(comp);
        return;
    }
}

void OwnershipChecker::collectFunctionSig(FunctionASTNode* fn) {
    FnSigInfo sig;
    sig.name = fn->name;
    for (const auto& p : fn->parameters) {
        if (!p) continue;
        FnParamInfo pi;
        pi.name = p->name;
        pi.typeName = formatTypeSpecName(p->typeSpec);
 pi.lifetime = p->typeSpec.lifetime;
        pi.isSelf = p->isSelf;
        pi.isPointer = (p->typeSpec.pointerDepth > 0);
        pi.trait = classifyTypeSpec(p->typeSpec);
        sig.params.push_back(std::move(pi));
    }
    sig.returnIsRef = (fn->returnTypeSpec.pointerDepth > 0);
    sig.returnLifetime = fn->returnTypeSpec.lifetime;
    if (fn->isExtern) externFns_[fn->name] = true;
 fnSigs_[fn->name] = std::move(sig);
}

bool OwnershipChecker::extractPlace(ASTNode* node, Place& outPlace) const {
    if (!node) return false;
    if (auto* un = dynamic_cast<UnaryASTNode*>(node)) {
        if (un->op == "*") return extractPlace(un->operand.get(), outPlace);
    }
    if (auto* v = dynamic_cast<VariableASTNode*>(node)) {
        outPlace = Place{};
        outPlace.root = v->name;
        return true;
    }
    if (auto* idx = dynamic_cast<IndexASTNode*>(node)) {
        if (!extractPlace(idx->target.get(), outPlace)) return false;
        outPlace.fields.push_back("[]");
        return true;
    }
    if (auto* f = dynamic_cast<FieldAccessASTNode*>(node)) {
        if (!extractPlace(f->object.get(), outPlace)) return false;
        outPlace.fields.push_back(f->field);
        return true;
    }
    return false;
}

std::string OwnershipChecker::inferTypeName(ASTNode* expr) const {
    if (!expr) return "";
        if (auto* sl = dynamic_cast<StructLiteralASTNode*>(expr)) {
        return sl->typeName;
    }

    if (auto* v = dynamic_cast<VariableASTNode*>(expr)) {
        if (const TrackedBinding* b = tracker_.lookup(v->name)) {
            return b->typeName;
        }
    }
    if (auto* call = dynamic_cast<FunctionCallASTNode*>(expr)) {
        if (auto* sc = dynamic_cast<ScopeResolutionASTNode*>(call->callee.get())) {
            if (sc->path.size() == 2 && sc->path[0] == "List" && sc->path[1] == "new") {
                return "List";
            }
        }
    }
    return "";
}

void OwnershipChecker::validatePlaceRead(const Place& place, const Span& span) {
    if (place.isWholeVar()) {
        auto hIt = holderBorrowedFrom_.find(place.root);
        if (hIt != holderBorrowedFrom_.end()) {
            const ReturnedBorrow& rb = hIt->second;
            if (!tracker_.lookup(rb.targetVar)) {
                diag_.emitLifetimeTooShort(rb.targetVar, place.root, rb.fnName,
                                           rb.borrowLine, span.start.line, span.start.column,
                                           static_cast<uint32_t>(place.root.empty() ? 1 : place.root.size()));
                return;
            }
        }
    }
    const TrackedBinding* b = tracker_.lookup(place.root);
    if (!b) return;

    const uint32_t line = span.start.line;
    const uint32_t col = span.start.column;
    const uint32_t len = static_cast<uint32_t>(place.root.empty() ? 1 : place.root.size());

    if (b->state == OwnershipState::Uninit) {
        diag_.emitUseOfUninitialized(b->name, line, col, len);
        return;
    }
    if (b->state == OwnershipState::Moved) {
        diag_.emitUseAfterMove(place, b->typeName, line, col, len, b->lastMove);
        return;
    }
    if (b->state == OwnershipState::ConditionallyMoved) {
        diag_.emitUseAfterConditionalMove(place, b->typeName, line, col, len, b->lastMove);
        return;
    }
    if (b->state == OwnershipState::PartiallyMoved) {
        if (place.isWholeVar()) {
            const auto& firstField = *b->movedFields.begin();
            diag_.emitUseAfterPartialMove(place, firstField.first, line, col, len, firstField.second);
            return;
        }
        std::string fk;
        for (size_t i = 0; i < place.fields.size(); ++i) {
            if (i > 0) fk += ".";
            fk += place.fields[i];
        }
        auto it = b->movedFields.find(fk);
        if (it != b->movedFields.end()) {
            diag_.emitUseAfterMove(place, b->typeName, line, col, len, it->second);
        }
    }
}

void OwnershipChecker::checkLoopMove(const Place& place, const TrackedBinding* binding, const Span& span) {
    if (!binding || !currentInLoop_) return;
    if (binding->trait == OwnershipTrait::Copy) return;
    std::string _pk = place.root;
    for (const auto& _pf : place.fields) _pk += "." + _pf;
    if (binding->loopDepthDeclared < tracker_.loopDepth() && !g_loopReinitVars.count(place.root) && !g_loopReinitVars.count(_pk) && !g_inDivergingBranch) {
        diag_.emitMoveInLoop(place, binding->typeName, span.start.line, span.start.column,
                             static_cast<uint32_t>(place.root.empty() ? 1 : place.root.size()));
    }
}

uint64_t OwnershipChecker::checkBorrowExpr(UnaryASTNode* unNode, const std::string& holderVar) {
    if (!unNode || !unNode->operand) return 0;
    Place place;
    if (!extractPlace(unNode->operand.get(), place)) {
        checkExprRead(unNode->operand.get());
        return 0;
    }

    const uint32_t line = unNode->span.start.line;
    const uint32_t col = unNode->span.start.column;
    const uint32_t len = static_cast<uint32_t>(place.root.empty() ? 1 : place.root.size());

    const TrackedBinding* b = tracker_.lookup(place.root);
    if (place.isWholeVar() && g_movedMutRefs.count(place.root)) {
        MoveOrigin _mo;
        _mo.line = line; _mo.column = col; _mo.length = len;
        _mo.reason = "moved to another variable";
        diag_.emitUseAfterMove(place, "&mut", line, col, len, _mo);
        return 0;
    }
    if (!b) return 0;

    if (b->state == OwnershipState::Moved || b->state == OwnershipState::ConditionallyMoved || b->isFreed) {
        diag_.emitBorrowOfMoved(place, b->lastMove, line, col, len);
        return 0;
    }
    if (b->state == OwnershipState::Uninit) {
        diag_.emitUseOfUninitialized(b->name, line, col, len);
        return 0;
    }

    if (b->isStatic && b->isMutable) {
        diag_.emitStaticMutBorrow(place, line, col, len);
        return 0;
    }
    const BorrowKind kind = (unNode->op == "&mut") ? BorrowKind::Mutable : BorrowKind::Shared;
    uint64_t _bid = borrowChecker_.createBorrow(place, kind, b->scopeDepth, holderVar, line, col, len, diag_);
    if (!holderVar.empty() && dynamic_cast<UnaryASTNode*>(unNode->operand.get())) {
        borrowChecker_.inheritLoansFromHolder(place.root, holderVar, line);
    }
    return _bid;
}

void OwnershipChecker::validateAndMarkFree(ASTNode* receiver, const Span& span) {
    Place place;
    if (!extractPlace(receiver, place)) return;
    TrackedBinding* b = tracker_.lookup(place.root);
    if (!b) return;

    const uint32_t line = span.start.line;
    const uint32_t col = span.start.column;
    const uint32_t len = static_cast<uint32_t>(place.root.empty() ? 1 : place.root.size());

    // Phase 2: prevent freeing a value that has an active borrow!
    borrowChecker_.checkFree(place, line, col, len, diag_);

    if (b->isFreed || b->state == OwnershipState::Moved) {
        diag_.emitDoubleFree(b->name, line, col, len, b->lastMove);
        return;
    }
    if (b->state == OwnershipState::ConditionallyMoved) {
        diag_.emitUseAfterConditionalMove(place, b->typeName, line, col, len, b->lastMove);
        return;
    }
    MoveOrigin origin;
    origin.line = line;
    origin.column = col;
    origin.length = len;
    origin.placeText = place.toString();
    origin.reason = "freed via .free()";
    origin.inLoop = currentInLoop_;
    tracker_.markFreed(place.root, origin);
}

void OwnershipChecker::collectLastUses(ASTNode* node) {
    if (!node) return;
    auto mark = [&](const std::string& name, const Span& sp) {
        if (name.empty()) return;
        const uint32_t ln = sp.start.line;
        auto it = lastUseLine_.find(name);
        if (it == lastUseLine_.end() || ln > it->second) {
            lastUseLine_[name] = ln;
        }
    };
    if (auto* v = dynamic_cast<VariableASTNode*>(node)) {
        mark(v->name, v->span);
        return;
    }
    if (auto* f = dynamic_cast<FieldAccessASTNode*>(node)) {
        collectLastUses(f->object.get());
        return;
    }
    if (auto* idx = dynamic_cast<IndexASTNode*>(node)) {
        collectLastUses(idx->target.get());
        collectLastUses(idx->index.get());
        return;
    }
    if (auto* aw = dynamic_cast<AwaitASTNode*>(node)) {
 collectLastUses(aw->operand.get());
 return;
 }

    if (auto* un = dynamic_cast<UnaryASTNode*>(node)) {
        collectLastUses(un->operand.get());
        return;
    }
    if (auto* pr = dynamic_cast<PrintASTNode*>(node)) {
        collectLastUses(pr->expression.get());
        return;
    }
    if (auto* call = dynamic_cast<FunctionCallASTNode*>(node)) {
        collectLastUses(call->callee.get());
        for (const auto& a : call->arguments) collectLastUses(a.get());
        return;
    }
    if (auto* decl = dynamic_cast<VariableDeclarationASTNode*>(node)) {
        collectLastUses(decl->value.get());
        return;
    }
    if (auto* asg = dynamic_cast<AssignmentASTNode*>(node)) {
        collectLastUses(asg->value.get());
        if (asg->op != "=" || dynamic_cast<UnaryASTNode*>(asg->target.get()) || dynamic_cast<FieldAccessASTNode*>(asg->target.get())) collectLastUses(asg->target.get());
        return;
    }
    if (auto* ret = dynamic_cast<ReturnASTNode*>(node)) {
        collectLastUses(ret->value.get());
        return;
    }
    if (auto* ifn = dynamic_cast<IfASTNode*>(node)) {
        collectLastUses(ifn->condition.get());
        for (const auto& s : ifn->statements) collectLastUses(s.get());
        for (const auto& s : ifn->elseStatements) collectLastUses(s.get());
        return;
    }
    if (auto* wh = dynamic_cast<WhileASTNode*>(node)) {
        collectLastUses(wh->condition.get());
        for (const auto& s : wh->statements) collectLastUses(s.get());
        return;
    }
    if (auto* fr = dynamic_cast<ForASTNode*>(node)) {
        collectLastUses(fr->initialization.get());
        collectLastUses(fr->condition.get());
        collectLastUses(fr->update.get());
        for (const auto& s : fr->statements) collectLastUses(s.get());
        return;
    }
    if (auto* lp = dynamic_cast<LoopASTNode*>(node)) {
        for (const auto& s : lp->statements) collectLastUses(s.get());
        return;
    }
}

void OwnershipChecker::expireNLL(const Span& span) {
 if (currentInLoop_ && g_loopStartLine > 0) {
        auto _lu = lastUseLine_;
        for (const auto& _l : borrowChecker_.activeLoans()) {
            if (_l.line < g_loopStartLine && !_l.holderVar.empty()) {
                _lu[_l.holderVar] = 9999999;
            }
        }
        borrowChecker_.expireBeforeLine(span.start.line, _lu);
        return;
    }
    borrowChecker_.expireBeforeLine(span.start.line, lastUseLine_);
}

void OwnershipChecker::checkFunction(FunctionASTNode* fn) {
    lastUseLine_.clear();
 g_varScopeDepth.clear();
 g_mutRefVars.clear();
 g_movedMutRefs.clear();
 g_holderOrigin.clear();
    for (const auto& s : fn->statements) {
        if (s) collectLastUses(s.get());
    }
        tracker_.pushScope();
    borrowChecker_.pushScope();
    for (const auto& p : fn->parameters) {
        if (!p) continue;
        const std::string tName = formatTypeSpecName(p->typeSpec);
        const OwnershipTrait tr = classifyTypeSpec(p->typeSpec);
        tracker_.declare(p->name, tName, tr, true, p->isMutable, false);
    }
    currentFnReturnLifetime_ = fn->returnTypeSpec.lifetime;
    currentParamLifetimes_.clear();
    holderBorrowedFrom_.clear();
    int refParamCount = 0;
    for (const auto& p : fn->parameters) {
        if (!p) continue;
        if (p->typeSpec.pointerDepth > 0) {
            ++refParamCount;
            if (!p->typeSpec.lifetime.empty()) {
                currentParamLifetimes_[p->name] = p->typeSpec.lifetime;
            }
        }
    }
    if (!fn->isExtern && fn->returnTypeSpec.pointerDepth > 0 &&
        fn->returnTypeSpec.lifetime.empty() && refParamCount >= 2) {
        diag_.emitMissingLifetime(fn->name, fn->span.start.line, fn->span.start.column,
                                  static_cast<uint32_t>(fn->name.empty() ? 1 : fn->name.size()));
    }
    const bool prevAsync = currentInAsync_;
 currentInAsync_ = fn->isAsync;
 if (fn->isUnsafe) ++unsafeDepth_;
 checkBlock(fn->statements, false);
 if (fn->isUnsafe) --unsafeDepth_;
 currentInAsync_ = prevAsync;
    borrowChecker_.popScope();
    tracker_.popScope();
}

void OwnershipChecker::checkBlock(const std::vector<std::unique_ptr<ASTNode>>& stmts, bool createScope) {
    if (createScope) {
        tracker_.pushScope();
        borrowChecker_.pushScope();
    }
    for (size_t _bi = 0; _bi < stmts.size(); ++_bi) {
        const auto& s = stmts[_bi];
        if (s) {
            if (_bi + 1 < stmts.size()) {
                for (size_t _bj = _bi + 1; _bj < stmts.size(); ++_bj) {
                    if (auto* _a1 = dynamic_cast<AssignmentASTNode*>(stmts[_bj].get())) {
                        if (_a1->op == "=") {
                            std::string _t1n = _a1->name;
                            if (dynamic_cast<FieldAccessASTNode*>(_a1->target.get()) || dynamic_cast<IndexASTNode*>(_a1->target.get())) _t1n.clear();
                            else if (auto* _t1 = dynamic_cast<VariableASTNode*>(_a1->target.get())) _t1n = _t1->name;
                            if (!_t1n.empty()) {
                                std::function<bool(ASTNode*)> _mentions = [&](ASTNode* n) -> bool {
                                    if (!n) return false;
                                    if (auto* v = dynamic_cast<VariableASTNode*>(n)) return v->name == _t1n;
                                    if (auto* u = dynamic_cast<UnaryASTNode*>(n)) return _mentions(u->operand.get());
                                    if (auto* b = dynamic_cast<BinaryASTNode*>(n)) return _mentions(b->left.get()) || _mentions(b->right.get());
                                    if (auto* p = dynamic_cast<PrintASTNode*>(n)) return _mentions(p->expression.get());
                                    if (auto* fl = dynamic_cast<FieldAccessASTNode*>(n)) return _mentions(fl->object.get());
                                    if (auto* vd = dynamic_cast<VariableDeclarationASTNode*>(n)) return _mentions(vd->value.get());
                                    if (auto* as = dynamic_cast<AssignmentASTNode*>(n)) return _mentions(as->target.get()) || _mentions(as->value.get());
                                    if (auto* fc = dynamic_cast<FunctionCallASTNode*>(n)) { for (const auto& a : fc->arguments) if (_mentions(a.get())) return true; return false; }
                                    if (auto* sl = dynamic_cast<StructLiteralASTNode*>(n)) { for (const auto& f : sl->fields) if (_mentions(f.value.get())) return true; return false; }
                                    if (auto* inf = dynamic_cast<IfASTNode*>(n)) { if (_mentions(inf->condition.get())) return true; for (const auto& z : inf->statements) if (_mentions(z.get())) return true; for (const auto& z : inf->elseStatements) if (_mentions(z.get())) return true; return false; }
                                    if (auto* wh = dynamic_cast<WhileASTNode*>(n)) { if (_mentions(wh->condition.get())) return true; for (const auto& z : wh->statements) if (_mentions(z.get())) return true; return false; }
                                    if (auto* ret = dynamic_cast<ReturnASTNode*>(n)) return _mentions(ret->value.get());
                                    return false;
                                };
                                bool _used = _mentions(_a1->value.get());
                                for (size_t _mk = _bi; !_used && _mk < _bj; ++_mk) {
                                    if (_mentions(stmts[_mk].get())) _used = true;
                                }
                                if (!_used) {
                                    auto _it = lastUseLine_.find(_t1n);
                                    if (_it == lastUseLine_.end() || _it->second >= _a1->span.start.line) {
                                        borrowChecker_.releaseHolder(_t1n);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            auto _prevBlkReinit = g_loopReinitVars;
        if (currentInLoop_) {
            for (size_t _rj = _bi + 1; _rj < stmts.size(); ++_rj) {
                if (auto* _ra = dynamic_cast<AssignmentASTNode*>(stmts[_rj].get())) {
                    if (_ra->op == "=") {
                        if (auto* _rv = dynamic_cast<VariableASTNode*>(_ra->target.get())) {
                            g_loopReinitVars.insert(_rv->name);
                        }
                    }
                }
            }
        }
        checkStatement(s.get());
        g_loopReinitVars = std::move(_prevBlkReinit);
            if (dynamic_cast<ReturnASTNode*>(s.get()) || dynamic_cast<BreakASTNode*>(s.get()) || dynamic_cast<ContinueASTNode*>(s.get())) break;
        }
    }
    if (createScope) {
        borrowChecker_.popScope();
        tracker_.popScope();
    }
}

void OwnershipChecker::checkStatement(ASTNode* node) {
    if (!node) return;
    expireNLL(node->span);

    if (auto* decl = dynamic_cast<VariableDeclarationASTNode*>(node)) {
 g_varScopeDepth[decl->name] = tracker_.scopeDepth();
        if (auto* du = dynamic_cast<UnaryASTNode*>(decl->value.get())) {
            if (du->op == "*") {
                if (auto* rv = dynamic_cast<VariableASTNode*>(du->operand.get())) {
                    for (const auto& l : borrowChecker_.activeLoans()) {
                        if (l.holderVar == rv->name) {
                            diag_.emitMoveWhileBorrowed(l.place, l.line, rv->name,
                                                        decl->span.start.line, decl->span.start.column,
                                                        static_cast<uint32_t>(rv->name.size()));
                            break;
                        }
                    }
                }
            }
        }
        std::string typeName = formatTypeSpecName(decl->typeSpec);
        OwnershipTrait trait = classifyTypeSpec(decl->typeSpec);

        if (decl->value) {
            if (auto* un = dynamic_cast<UnaryASTNode*>(decl->value.get())) {
                if (un->op == "&" || un->op == "&mut") {
                    checkBorrowExpr(un, decl->name);
                    if (un->op == "&mut") g_mutRefVars.insert(decl->name);
                    if (un->op == "&mut" && currentInLoop_) {
                        Place _lmp;
                        if (extractPlace(un->operand.get(), _lmp)) g_loopMutBorrowVars.insert(_lmp.root);
                    }
                    varPointerDepth_[decl->name] = 1;
                    tracker_.declare(decl->name, typeName, OwnershipTrait::Copy, true, decl->isMutable, decl->isConst);
                    return;
                }
            }
            if (typeName.empty()) {
                typeName = inferTypeName(decl->value.get());
                if (!typeName.empty()) {
                    trait = registry_.classifyType(typeName, 0, false, TypeOwnershipRegistry::isListTypeName(typeName), "");
                }
            }
            if (auto* callVal = dynamic_cast<FunctionCallASTNode*>(decl->value.get())) {
                auto sIt = fnSigs_.find(callVal->name);
                if (sIt != fnSigs_.end() && sIt->second.returnIsRef && !sIt->second.returnLifetime.empty()) {
                    const std::string& rLt = sIt->second.returnLifetime;
                    int deepestScope = -1;
                    std::string shortestVar;
                    for (size_t ai = 0; ai < callVal->arguments.size() && ai < sIt->second.params.size(); ++ai) {
                        if (sIt->second.params[ai].lifetime == rLt) {
                            if (auto* unA = dynamic_cast<UnaryASTNode*>(callVal->arguments[ai].get())) {
                                Place ap;
                                if (extractPlace(unA->operand.get(), ap)) {
                                    if (const TrackedBinding* ab = tracker_.lookup(ap.root)) {
                                        if (ab->scopeDepth > deepestScope) {
                                            deepestScope = ab->scopeDepth;
                                            shortestVar = ap.root;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (!shortestVar.empty()) {
                        holderBorrowedFrom_[decl->name] = ReturnedBorrow{shortestVar, deepestScope, decl->span.start.line, callVal->name};
                    }
                }
            }
            {
 bool _defer = false;
 if (dynamic_cast<StructLiteralASTNode*>(decl->value.get())) _defer = true;
                if (auto* _cv = dynamic_cast<FunctionCallASTNode*>(decl->value.get())) {
 auto _sit = fnSigs_.find(_cv->name);
 if (_sit != fnSigs_.end() && _sit->second.returnIsRef) _defer = true;
 }
 bool _prevD = g_deferTempExpire;
 if (_defer) g_deferTempExpire = true;
 if (auto* _mvv = dynamic_cast<VariableASTNode*>(decl->value.get())) {
                        if (g_mutRefVars.count(_mvv->name)) {
                            MoveOrigin _mo;
                            _mo.line = decl->span.start.line;
                            _mo.column = decl->span.start.column;
                            _mo.length = static_cast<uint32_t>(_mvv->name.size());
                            _mo.reason = "moved into '" + decl->name + "'";
                            if (!borrowChecker_.checkMove(Place{_mvv->name, {}}, decl->span.start.line, decl->span.start.column, static_cast<uint32_t>(_mvv->name.size()), diag_)) return;
                            tracker_.markWholeMoved(_mvv->name, _mo);
 borrowChecker_.inheritLoansFromHolder(_mvv->name, decl->name);
                            if (currentInLoop_) {
                                const TrackedBinding* _mlb = tracker_.lookup(_mvv->name);
                                if (_mlb && _mlb->loopDepthDeclared < tracker_.loopDepth()) {
                                    diag_.emitMoveInLoop(Place{_mvv->name, {}}, "&mut", decl->span.start.line, decl->span.start.column, static_cast<uint32_t>(_mvv->name.size()));
                                }
                            }
                            g_mutRefVars.insert(decl->name);
                        }
                    }
                    checkExprConsume(decl->value.get(), "moved into '" + decl->name + "'");
 if (auto* _mvv2 = dynamic_cast<VariableASTNode*>(decl->value.get())) {
 if (g_mutRefVars.count(_mvv2->name)) g_movedMutRefs.insert(_mvv2->name);
 borrowChecker_.inheritLoansFromHolder(_mvv2->name, decl->name);
 }
 if (_defer) {
                        borrowChecker_.bindTemporaryLoansTo(decl->name);
                        if (auto* _fc = dynamic_cast<FunctionCallASTNode*>(decl->value.get())) {
                            for (const auto& _ca : _fc->arguments) {
                                if (auto* _av = dynamic_cast<VariableASTNode*>(_ca.get())) {
                                    borrowChecker_.inheritLoansFromHolder(_av->name, decl->name);
 g_holderOrigin[decl->name].push_back(_av->name);
                                }
                            }
                        }
                        g_deferTempExpire = _prevD;
                    }
 }
        }

        int declPtrDepth = static_cast<int>(decl->typeSpec.pointerDepth);
        if (declPtrDepth == 0 && decl->value) {
            if (auto* uv = dynamic_cast<UnaryASTNode*>(decl->value.get())) {
                if (uv->op == "&" || uv->op == "&mut") declPtrDepth = 1;
            }
        }
        varPointerDepth_[decl->name] = declPtrDepth;
        tracker_.declare(decl->name, typeName, trait, decl->value != nullptr, decl->isMutable, decl->isConst, decl->isStatic);
        return;
    }

    if (auto* assign = dynamic_cast<AssignmentASTNode*>(node)) {
 std::string _tname = assign->name;
        if (auto* _tv = dynamic_cast<VariableASTNode*>(assign->target.get())) _tname = _tv->name;
        if (!_tname.empty()) {
            if (auto* vu = dynamic_cast<UnaryASTNode*>(assign->value.get())) {
                if (vu->op == "&" || vu->op == "&mut") {
                    if (auto* srcv = dynamic_cast<VariableASTNode*>(vu->operand.get())) {
                        auto tit = g_varScopeDepth.find(_tname);
                        auto sit = g_varScopeDepth.find(srcv->name);
                        auto _ulit1 = lastUseLine_.find(_tname);
                        if (tit != g_varScopeDepth.end() && sit != g_varScopeDepth.end() &&
                            sit->second > tit->second &&
                            ((_ulit1 != lastUseLine_.end() && _ulit1->second > assign->span.start.line) || (currentInLoop_ && g_loopReadVars.count(_tname)))) {
                            diag_.emitLifetimeTooShort(srcv->name, _tname, "scope",
                                                       assign->span.start.line, assign->span.start.line,
                                                       assign->span.start.column,
                                                       static_cast<uint32_t>(srcv->name.size()));
                        }
                    }
                    if (!_tname.empty() && !dynamic_cast<FieldAccessASTNode*>(assign->target.get())) borrowChecker_.releaseHolder(_tname);
                    checkBorrowExpr(vu, _tname);
                    borrowChecker_.promoteLoansForHolder(_tname, 0);
                }
            }
        }
        Place targetPlace;
        bool hasTargetPlace = false;
        if (assign->target && extractPlace(assign->target.get(), targetPlace)) {
            hasTargetPlace = true;
        } else if (!assign->name.empty()) {
            targetPlace.root = assign->name;
            hasTargetPlace = true;
        }

        if (hasTargetPlace && !targetPlace.isWholeVar()) {
            auto _pdIt = varPointerDepth_.find(targetPlace.root);
            if (_pdIt != varPointerDepth_.end() && _pdIt->second > 0 && !g_mutRefVars.count(targetPlace.root)) {
                diag_.emitMutateWhileBorrowed(targetPlace, "immutable", assign->span.start.line, targetPlace.root,
                    assign->span.start.line, assign->span.start.column, static_cast<uint32_t>(targetPlace.root.size()));
                return;
            }
        }
        if (hasTargetPlace) {
            // Releasing any old loan held by this variable if overwritten
            if (targetPlace.isWholeVar() && assign->op == "=" && !dynamic_cast<UnaryASTNode*>(assign->target.get())) {
                borrowChecker_.releaseHolder(targetPlace.root);
            }
            // Phase 2: cannot mutate a value while it is actively borrowed!
            if (targetPlace.isWholeVar() && g_movedMutRefs.count(targetPlace.root)) {
                MoveOrigin _mo;
                _mo.line = assign->span.start.line;
                _mo.column = assign->span.start.column;
                _mo.length = static_cast<uint32_t>(targetPlace.root.size());
                _mo.reason = "moved to another variable";
                diag_.emitUseAfterMove(targetPlace, "&mut", assign->span.start.line, assign->span.start.column, static_cast<uint32_t>(targetPlace.root.size()), _mo);
                return;
            }
            if (!targetPlace.isWholeVar()) {
                if (const TrackedBinding* _mb = tracker_.lookup(targetPlace.root)) {
                    if (_mb->state == OwnershipState::Moved || _mb->state == OwnershipState::ConditionallyMoved) {
                        diag_.emitUseAfterMove(targetPlace, _mb->typeName, assign->span.start.line, assign->span.start.column, static_cast<uint32_t>(targetPlace.root.size()), _mb->lastMove);
                        return;
                    }
                }
            }
            borrowChecker_.checkMutate(
                targetPlace,
                assign->span.start.line,
                assign->span.start.column,
                static_cast<uint32_t>(targetPlace.root.empty() ? 1 : targetPlace.root.size()),
                diag_
            );
        }

        if (assign->value) {
            if (auto* un = dynamic_cast<UnaryASTNode*>(assign->value.get())) {
                if (un->op == "&" || un->op == "&mut") {
                    if (hasTargetPlace && !targetPlace.isWholeVar() && currentInLoop_ && g_loopMutBorrowVars.count(targetPlace.root)) {
                        Place _sp;
                        if (extractPlace(un->operand.get(), _sp) && _sp.root == targetPlace.root) {
                            diag_.emitBorrowConflict(_sp, "mutable", "immutable", assign->span.start.line,
                                assign->span.start.line, assign->span.start.column, static_cast<uint32_t>(_sp.root.size()));
                            return;
                        }
                    }
                    checkBorrowExpr(un, hasTargetPlace ? targetPlace.root : "");
 if (hasTargetPlace && !targetPlace.root.empty()) borrowChecker_.promoteLoansForHolder(targetPlace.root, 0);
                    if (hasTargetPlace && targetPlace.isWholeVar()) {
                        tracker_.markWholeReinitialized(targetPlace.root);
                    }
                    return;
                }
            }
            if (auto* _sl = dynamic_cast<StructLiteralASTNode*>(assign->value.get())) {
                if (hasTargetPlace && targetPlace.isWholeVar()) {
                    size_t _tdepth = 0;
                    auto _tit = g_varScopeDepth.find(targetPlace.root);
                    if (_tit != g_varScopeDepth.end()) _tdepth = _tit->second;
                    for (const auto& _fl : _sl->fields) {
                        if (auto* _vu = dynamic_cast<UnaryASTNode*>(_fl.value.get())) {
                            if (_vu->op == "&" || _vu->op == "&mut") {
                                Place _vp;
                                if (extractPlace(_vu->operand.get(), _vp)) {
                                    if (const TrackedBinding* _vb = tracker_.lookup(_vp.root)) {
                                        auto _ulit2 = lastUseLine_.find(targetPlace.root);
                                        if (_vb->scopeDepth > _tdepth &&
                                            _ulit2 != lastUseLine_.end() && _ulit2->second > assign->span.start.line) {
                                            diag_.emitLifetimeTooShort(_vp.root, targetPlace.root, _sl->typeName,
                                                assign->span.start.line, assign->span.start.line, assign->span.start.column,
                                                static_cast<uint32_t>(_vp.root.size()));
                                            return;
                                        }
                                    }
                                }
                                checkBorrowExpr(_vu, targetPlace.root);
                                borrowChecker_.promoteLoansForHolder(targetPlace.root, 0);
                            }
                        } else if (_fl.value) {
                            checkExprConsume(_fl.value.get(), "moved into struct '" + _sl->typeName + "'");
                        }
                    }
                    tracker_.markWholeReinitialized(targetPlace.root);
                    return;
                }
            }
 const std::string targetName = assign->name.empty() ? "target" : assign->name;
            if (auto* callVal = dynamic_cast<FunctionCallASTNode*>(assign->value.get())) {
                auto sIt = fnSigs_.find(callVal->name);
                if (sIt != fnSigs_.end() && sIt->second.returnIsRef && !sIt->second.returnLifetime.empty()) {
                    const std::string& rLt = sIt->second.returnLifetime;
                    int deepestScope = -1;
                    std::string shortestVar;
                    for (size_t ai = 0; ai < callVal->arguments.size() && ai < sIt->second.params.size(); ++ai) {
                        if (sIt->second.params[ai].lifetime == rLt) {
                            if (auto* unA = dynamic_cast<UnaryASTNode*>(callVal->arguments[ai].get())) {
                                Place ap;
                                if (extractPlace(unA->operand.get(), ap)) {
                                    if (const TrackedBinding* ab = tracker_.lookup(ap.root)) {
                                        if (ab->scopeDepth > deepestScope) {
                                            deepestScope = ab->scopeDepth;
                                            shortestVar = ap.root;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (!shortestVar.empty() && hasTargetPlace && targetPlace.isWholeVar()) {
                        holderBorrowedFrom_[targetPlace.root] = ReturnedBorrow{shortestVar, deepestScope, assign->span.start.line, callVal->name};
                    }
                }
            }
            checkExprConsume(assign->value.get(), "moved into '" + targetName + "'");
        }

        if (hasTargetPlace) {
            if (assign->op == "=") {
                if (targetPlace.isWholeVar()) {
                    tracker_.markWholeReinitialized(targetPlace.root);
                } else {
                    tracker_.markFieldReinitialized(targetPlace);
                }
            } else {
                validatePlaceRead(targetPlace, assign->span);
            }
        }
        return;
    }

    if (auto* ret = dynamic_cast<ReturnASTNode*>(node)) {
        if (ret->value) {
            // Phase 2: reject returning &local directly!
            if (auto* un = dynamic_cast<UnaryASTNode*>(ret->value.get())) {
                if (un->op == "&" || un->op == "&mut") {
                    Place p;
                    if (extractPlace(un->operand.get(), p)) {
                        if (const TrackedBinding* b = tracker_.lookup(p.root)) {
                            if (b->scopeDepth >= 1 && currentParamLifetimes_.find(p.root) == currentParamLifetimes_.end()) {
                                diag_.emitDanglingReturn(
                                    p, ret->span.start.line,
                                    ret->span.start.line, ret->span.start.column,
                                    static_cast<uint32_t>(p.root.empty() ? 1 : p.root.size())
                                );
                                return;
                            }
                        }
                    }
                }
            }
            // Phase 2: reject returning a pointer variable holding &local!
            if (auto* v = dynamic_cast<VariableASTNode*>(ret->value.get())) {
                if (!currentFnReturnLifetime_.empty()) {
                    auto pIt = currentParamLifetimes_.find(v->name);
                    if (pIt != currentParamLifetimes_.end() && pIt->second != currentFnReturnLifetime_) {
                        diag_.emitLifetimeReturnMismatch(
                            v->name, pIt->second, currentFnReturnLifetime_,
                            ret->span.start.line, ret->span.start.column,
                            static_cast<uint32_t>(v->name.empty() ? 1 : v->name.size())
                        );
                    }
                }
                borrowChecker_.checkReturnHolder(
                    v->name, ret->span.start.line, ret->span.start.column,
                    static_cast<uint32_t>(v->name.empty() ? 1 : v->name.size()), diag_
                );
            }
            checkExprConsume(ret->value.get(), "returned from function");
        }
        return;
    }

    if (auto* ifNode = dynamic_cast<IfASTNode*>(node)) {
        if (ifNode->condition) checkExprRead(ifNode->condition.get());

        StateSnapshot beforeMove = tracker_.snapshot();
        BorrowSnapshot beforeBorrow = borrowChecker_.snapshot();

        tracker_.restore(beforeMove);
        borrowChecker_.restore(beforeBorrow);
        auto _divB = [](const std::vector<std::unique_ptr<ASTNode>>& stmts) {
            if (stmts.empty()) return false;
            ASTNode* last = stmts.back().get();
            return dynamic_cast<ReturnASTNode*>(last) || dynamic_cast<BreakASTNode*>(last);
        };
        auto _collectBranchUses = [&](const std::vector<std::unique_ptr<ASTNode>>& bst, std::unordered_set<std::string>& out) {
            std::function<void(ASTNode*)> walk = [&](ASTNode* n) {
                if (!n) return;
                if (auto* v = dynamic_cast<VariableASTNode*>(n)) { out.insert(v->name); return; }
                if (auto* u = dynamic_cast<UnaryASTNode*>(n)) { walk(u->operand.get()); return; }
                if (auto* b = dynamic_cast<BinaryASTNode*>(n)) { walk(b->left.get()); walk(b->right.get()); return; }
                if (auto* p = dynamic_cast<PrintASTNode*>(n)) { walk(p->expression.get()); return; }
                if (auto* fc = dynamic_cast<FunctionCallASTNode*>(n)) {
                    for (const auto& a : fc->arguments) walk(a.get());
                    return;
                }
                if (auto* fl = dynamic_cast<FieldAccessASTNode*>(n)) { walk(fl->object.get()); return; }
                if (auto* as = dynamic_cast<AssignmentASTNode*>(n)) { if (as->op != "=" || !dynamic_cast<VariableASTNode*>(as->target.get())) walk(as->target.get()); walk(as->value.get()); return; }
                if (auto* vd = dynamic_cast<VariableDeclarationASTNode*>(n)) { walk(vd->value.get()); return; }
                if (auto* sl = dynamic_cast<StructLiteralASTNode*>(n)) {
                    for (const auto& f : sl->fields) walk(f.value.get());
                    return;
                }
                if (auto* ix = dynamic_cast<IndexASTNode*>(n)) { walk(ix->target.get()); walk(ix->index.get()); return; }
                if (auto* ret = dynamic_cast<ReturnASTNode*>(n)) { walk(ret->value.get()); return; }
                if (auto* inf = dynamic_cast<IfASTNode*>(n)) {
                    walk(inf->condition.get());
                    for (const auto& st2 : inf->statements) walk(st2.get());
                    for (const auto& st2 : inf->elseStatements) walk(st2.get());
                    return;
                }
                if (auto* wh = dynamic_cast<WhileASTNode*>(n)) {
                    walk(wh->condition.get());
                    for (const auto& st2 : wh->statements) walk(st2.get());
                    return;
                }
            };
            for (const auto& st : bst) walk(st.get());
        };
        std::unordered_set<std::string> _thenUses, _elseUses;
        _collectBranchUses(ifNode->statements, _thenUses);
        _collectBranchUses(ifNode->elseStatements, _elseUses);
        uint32_t _ifEndLine = ifNode->span.end.line;
        if (!currentInLoop_) for (const auto& _h : _elseUses) {
            if (!_thenUses.count(_h)) {
                auto _lit = lastUseLine_.find(_h);
                if (_lit == lastUseLine_.end() || _lit->second <= _ifEndLine) {
                    borrowChecker_.releaseHolder(_h);
                }
            }
        }
        auto _savedLU_if = lastUseLine_;
        if (!currentInLoop_) for (const auto& _h : _elseUses) {
            if (!_thenUses.count(_h)) {
                auto _lit = lastUseLine_.find(_h);
                if (_lit != lastUseLine_.end() && _lit->second <= _ifEndLine) {
                    lastUseLine_.erase(_lit);
                }
            }
        }
        {
            std::unordered_map<std::string, uint32_t> _thenMax;
            std::function<void(ASTNode*)> _tmax = [&](ASTNode* n) {
                if (!n) return;
                if (auto* v = dynamic_cast<VariableASTNode*>(n)) {
                    auto& m = _thenMax[v->name];
                    if (v->span.start.line > m) m = v->span.start.line;
                    return;
                }
                if (auto* u = dynamic_cast<UnaryASTNode*>(n)) { _tmax(u->operand.get()); return; }
                if (auto* b = dynamic_cast<BinaryASTNode*>(n)) { _tmax(b->left.get()); _tmax(b->right.get()); return; }
                if (auto* p = dynamic_cast<PrintASTNode*>(n)) { _tmax(p->expression.get()); return; }
                if (auto* fc = dynamic_cast<FunctionCallASTNode*>(n)) { for (const auto& a : fc->arguments) _tmax(a.get()); return; }
                if (auto* fl = dynamic_cast<FieldAccessASTNode*>(n)) { _tmax(fl->object.get()); return; }
                if (auto* as = dynamic_cast<AssignmentASTNode*>(n)) { if (as->op != "=" || !dynamic_cast<VariableASTNode*>(as->target.get())) _tmax(as->target.get()); _tmax(as->value.get()); return; }
                if (auto* vd = dynamic_cast<VariableDeclarationASTNode*>(n)) { _tmax(vd->value.get()); return; }
                if (auto* sl = dynamic_cast<StructLiteralASTNode*>(n)) { for (const auto& f : sl->fields) _tmax(f.value.get()); return; }
                if (auto* ix = dynamic_cast<IndexASTNode*>(n)) { _tmax(ix->target.get()); _tmax(ix->index.get()); return; }
                if (auto* ret = dynamic_cast<ReturnASTNode*>(n)) { _tmax(ret->value.get()); return; }
                if (auto* inf = dynamic_cast<IfASTNode*>(n)) { _tmax(inf->condition.get()); for (const auto& z : inf->statements) _tmax(z.get()); for (const auto& z : inf->elseStatements) _tmax(z.get()); return; }
                if (auto* wh = dynamic_cast<WhileASTNode*>(n)) { _tmax(wh->condition.get()); for (const auto& z : wh->statements) _tmax(z.get()); return; }
            };
            for (const auto& _st : ifNode->statements) _tmax(_st.get());
            for (const auto& _kv : _thenMax) {
                auto _lit = lastUseLine_.find(_kv.first);
                if (_lit != lastUseLine_.end() && _lit->second <= _ifEndLine) {
                    _lit->second = _kv.second;
                }
            }
        }
        bool _prevDiv = g_inDivergingBranch;
        if (_divB(ifNode->statements)) g_inDivergingBranch = true;
        checkBlock(ifNode->statements, true);
        lastUseLine_ = std::move(_savedLU_if);
        g_inDivergingBranch = _prevDiv;
        StateSnapshot thenState = tracker_.snapshot();
        BorrowSnapshot thenBorrow = borrowChecker_.snapshot();

        tracker_.restore(beforeMove);
        borrowChecker_.restore(beforeBorrow);
        if (!ifNode->elseStatements.empty()) {
            if (!currentInLoop_) for (const auto& _h : _thenUses) {
                if (!_elseUses.count(_h)) {
                    auto _lit = lastUseLine_.find(_h);
                    if (_lit == lastUseLine_.end() || _lit->second <= _ifEndLine) {
                        borrowChecker_.releaseHolder(_h);
                    }
                }
            }
            checkBlock(ifNode->elseStatements, true);
        }
        StateSnapshot elseState = tracker_.snapshot();
        BorrowSnapshot elseBorrow = borrowChecker_.snapshot();

        auto _div = [](const std::vector<std::unique_ptr<ASTNode>>& stmts) {
            if (stmts.empty()) return false;
            ASTNode* last = stmts.back().get();
            return dynamic_cast<ReturnASTNode*>(last) || dynamic_cast<BreakASTNode*>(last) || dynamic_cast<ContinueASTNode*>(last);
        };
        std::vector<BorrowSnapshot> _bs; std::vector<StateSnapshot> _ss;
        if (!_div(ifNode->statements)) { _bs.push_back(thenBorrow); _ss.push_back(thenState); }
        else if (!ifNode->statements.empty() && dynamic_cast<BreakASTNode*>(ifNode->statements.back().get())) {
            g_loopBreakStates.push_back(thenState);
        }
        if (!_div(ifNode->elseStatements)) { _bs.push_back(elseBorrow); _ss.push_back(elseState); }
        if (!_bs.empty()) { borrowChecker_.mergeBranches(_bs); tracker_.mergeBranches(_ss); }
        return;
    }

    if (auto* whileNode = dynamic_cast<WhileASTNode*>(node)) {
        auto prevLoopReinit = g_loopReinitVars;
        g_loopReinitVars.clear();
        for (const auto& _st : whileNode->statements) {
            if (auto* _asg = dynamic_cast<AssignmentASTNode*>(_st.get())) {
                if (_asg->op == "=") {
                    if (auto* _tv = dynamic_cast<VariableASTNode*>(_asg->target.get())) {
                        g_loopReinitVars.insert(_tv->name);
                    }
                    else if (dynamic_cast<FieldAccessASTNode*>(_asg->target.get())) {
                        Place _rp;
                        if (extractPlace(_asg->target.get(), _rp)) {
                            std::string _fp = _rp.root;
                            for (const auto& _rf : _rp.fields) _fp += "." + _rf;
                            g_loopReinitVars.insert(_fp);
                        }
                    }
                }
            }
        }
        if (whileNode->condition) checkExprRead(whileNode->condition.get());
        const bool prevLoop = currentInLoop_;
 const uint32_t _prevLoopLine = g_loopStartLine;
 g_loopStartLine = whileNode->span.start.line;
        auto _prevLoopMuts = g_loopMutBorrowVars;
        g_loopMutBorrowVars.clear();
         auto _prevLoopReads = g_loopReadVars;
        g_loopReadVars.clear();
        {
            std::function<void(ASTNode*)> _wk = [&](ASTNode* n) {
                if (!n) return;
                if (auto* v = dynamic_cast<VariableASTNode*>(n)) { g_loopReadVars.insert(v->name); return; }
                if (auto* u = dynamic_cast<UnaryASTNode*>(n)) { _wk(u->operand.get()); return; }
                if (auto* b = dynamic_cast<BinaryASTNode*>(n)) { _wk(b->left.get()); _wk(b->right.get()); return; }
                if (auto* p = dynamic_cast<PrintASTNode*>(n)) { _wk(p->expression.get()); return; }
                if (auto* fc = dynamic_cast<FunctionCallASTNode*>(n)) {
                    for (const auto& a : fc->arguments) _wk(a.get());
                    return;
                }
                if (auto* fl = dynamic_cast<FieldAccessASTNode*>(n)) { _wk(fl->object.get()); return; }
                if (auto* as = dynamic_cast<AssignmentASTNode*>(n)) {
                    if (as->op != "=" || !dynamic_cast<VariableASTNode*>(as->target.get())) _wk(as->target.get());
                    _wk(as->value.get());
                    return;
                }
                if (auto* vd = dynamic_cast<VariableDeclarationASTNode*>(n)) { _wk(vd->value.get()); return; }
                if (auto* sl = dynamic_cast<StructLiteralASTNode*>(n)) {
                    for (const auto& f : sl->fields) _wk(f.value.get());
                    return;
                }
                if (auto* ix = dynamic_cast<IndexASTNode*>(n)) { _wk(ix->target.get()); _wk(ix->index.get()); return; }
                if (auto* ret = dynamic_cast<ReturnASTNode*>(n)) { _wk(ret->value.get()); return; }
                if (auto* inf = dynamic_cast<IfASTNode*>(n)) {
                    _wk(inf->condition.get());
                    for (const auto& st2 : inf->statements) _wk(st2.get());
                    for (const auto& st2 : inf->elseStatements) _wk(st2.get());
                    return;
                }
                if (auto* wh = dynamic_cast<WhileASTNode*>(n)) {
                    _wk(wh->condition.get());
                    for (const auto& st2 : wh->statements) _wk(st2.get());
                    return;
                }
            };
            for (const auto& _st : whileNode->statements) _wk(_st.get());
            for (const auto& _ho : g_holderOrigin) {
                auto _hl = lastUseLine_.find(_ho.first);
                if (_hl != lastUseLine_.end() && _hl->second > whileNode->span.start.line) {
                    for (const auto& _orig : _ho.second) g_loopReadVars.insert(_orig);
                }
            }
            for (const auto& _ln : borrowChecker_.activeLoans()) {
                auto _hl = lastUseLine_.find(_ln.holderVar);
                if (_hl != lastUseLine_.end() && _hl->second > whileNode->span.start.line) {
                    g_loopReadVars.insert(_ln.place.root);
                }
            }
        }
        currentInLoop_ = true;
        tracker_.enterLoop();
        BorrowSnapshot _wbBefore = borrowChecker_.snapshot();
        auto _prevBreaks = std::move(g_loopBreakStates);
 g_loopBreakStates.clear();
 StateSnapshot before = tracker_.snapshot();
         tracker_.pushScope();
        borrowChecker_.pushScope();
        if (whileNode->statements.size() >= 2) {
            if (auto* _w1 = dynamic_cast<AssignmentASTNode*>(whileNode->statements[1].get())) {
                if (_w1->op == "=") {
                    if (auto* _wt1 = dynamic_cast<VariableASTNode*>(_w1->target.get())) {
                        bool _readBefore = false;
                        if (auto* _w0 = dynamic_cast<AssignmentASTNode*>(whileNode->statements[0].get())) {
                            if (auto* _w0v = dynamic_cast<VariableASTNode*>(_w0->target.get())) {
                                if (_w0v->name == _wt1->name) _readBefore = true;
                            }
                            if (auto* _w0u = dynamic_cast<UnaryASTNode*>(_w0->value.get())) {
                                if (auto* _w0rv = dynamic_cast<VariableASTNode*>(_w0u->operand.get())) {
                                    if (_w0rv->name == _wt1->name) _readBefore = true;
                                }
                            }
                        } else { _readBefore = true; }
                        if (!_readBefore) borrowChecker_.releaseHolder(_wt1->name);
                    }
                }
            }
        }
 for (size_t _wi = 0; _wi < whileNode->statements.size(); ++_wi) {
            ASTNode* _ws = whileNode->statements[_wi].get();
            checkStatement(_ws);
 if (dynamic_cast<ReturnASTNode*>(_ws) || dynamic_cast<BreakASTNode*>(_ws) || dynamic_cast<ContinueASTNode*>(_ws)) break;
            if (auto* _wpr = dynamic_cast<PrintASTNode*>(_ws)) {
                if (auto* _wun = dynamic_cast<UnaryASTNode*>(_wpr->expression.get())) {
                    if (_wun->op == "*") {
                        if (auto* _wv = dynamic_cast<VariableASTNode*>(_wun->operand.get())) {
                            for (size_t _wj = _wi + 1; _wj < whileNode->statements.size(); ++_wj) {
                                if (auto* _was = dynamic_cast<AssignmentASTNode*>(whileNode->statements[_wj].get())) {
                                    if (_was->op == "=") {
                                        if (auto* _wtv = dynamic_cast<VariableASTNode*>(_was->target.get())) {
                                            if (_wtv->name == _wv->name) {
                                                borrowChecker_.releaseHolder(_wv->name);
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        borrowChecker_.popScope();
 borrowChecker_.mergeBranches({_wbBefore, borrowChecker_.snapshot()});
        tracker_.popScope();
        g_loopReinitVars = std::move(prevLoopReinit);
        StateSnapshot after = tracker_.snapshot();
        tracker_.exitLoop();
        currentInLoop_ = prevLoop;
 g_loopStartLine = _prevLoopLine;
 g_loopReadVars = std::move(_prevLoopReads);
 g_loopMutBorrowVars = std::move(_prevLoopMuts);
        std::vector<StateSnapshot> _wbs;
        _wbs.push_back(before);
        _wbs.push_back(after);
        for (const auto& _bs : g_loopBreakStates) _wbs.push_back(_bs);
        g_loopBreakStates = std::move(_prevBreaks);
        tracker_.mergeBranches(_wbs);
        return;
    }

    if (auto* forNode = dynamic_cast<ForASTNode*>(node)) {
        tracker_.pushScope();
        borrowChecker_.pushScope();
        if (forNode->initialization) checkStatement(forNode->initialization.get());
        if (forNode->condition) checkExprRead(forNode->condition.get());
        const bool prevLoop = currentInLoop_;
        currentInLoop_ = true;
        tracker_.enterLoop();
        StateSnapshot before = tracker_.snapshot();
        checkBlock(forNode->statements, true);
        if (forNode->update) checkStatement(forNode->update.get());
        StateSnapshot after = tracker_.snapshot();
        tracker_.exitLoop();
        currentInLoop_ = prevLoop;
        tracker_.mergeBranches({before, after});
        borrowChecker_.popScope();
        tracker_.popScope();
        return;
    }

    if (auto* unsafeNode = dynamic_cast<UnsafeBlockASTNode*>(node)) {
 ++unsafeDepth_;
 checkBlock(unsafeNode->statements, true);
 --unsafeDepth_;
 return;
 }

 if (auto* loopNode = dynamic_cast<LoopASTNode*>(node)) {
        const bool prevLoop = currentInLoop_;
        currentInLoop_ = true;
        tracker_.enterLoop();
        StateSnapshot before = tracker_.snapshot();
        checkBlock(loopNode->statements, true);
        StateSnapshot after = tracker_.snapshot();
        tracker_.exitLoop();
        currentInLoop_ = prevLoop;
        tracker_.mergeBranches({before, after});
        return;
    }

    checkExprRead(node);
}

void OwnershipChecker::checkExprRead(ASTNode* node) {
    if (!node) return;

    
 if (auto* aw = dynamic_cast<AwaitASTNode*>(node)) {
        if (!currentInAsync_) {
            diag_.emitAwaitOutsideAsync(aw->span.start.line, aw->span.start.column, 5);
        } else {
            expireNLL(aw->span);
            for (const auto& loan : borrowChecker_.activeLoans()) {
                if (!loan.holderVar.empty()) {
                    diag_.emitNonSendAcrossAwait(
                        loan.holderVar, loan.place.toString(),
                        loan.line, aw->span.start.line, aw->span.start.column, 5
                    );
                }
            }
        }
        checkExprRead(aw->operand.get());
        return;
    }
if (auto* v = dynamic_cast<VariableASTNode*>(node)) {
        if (g_movedMutRefs.count(v->name)) {
            MoveOrigin _mo;
            _mo.line = node->span.start.line;
            _mo.column = node->span.start.column;
            _mo.length = static_cast<uint32_t>(v->name.size());
            _mo.reason = "moved to another variable";
            diag_.emitUseAfterMove(Place{v->name, {}}, "&mut", node->span.start.line, node->span.start.column, static_cast<uint32_t>(v->name.size()), _mo);
            return;
        }
        for (const auto& l : borrowChecker_.activeLoans()) {
            if (l.kind == BorrowKind::Mutable && l.place.root == v->name &&
                l.place.fields.empty() && l.holderVar != v->name) {
                diag_.emitBorrowConflict(l.place, "immutable", "mutable", l.line,
                                         v->span.start.line, v->span.start.column,
                                         static_cast<uint32_t>(v->name.size()));
                break;
            }
        }
        Place p;
        p.root = v->name;
        validatePlaceRead(p, v->span);
        return;
    }

    if (auto* f = dynamic_cast<FieldAccessASTNode*>(node)) {
        Place p;
        if (extractPlace(f, p)) {
            validatePlaceRead(p, f->span);
            return;
        }
        checkExprRead(f->object.get());
        return;
    }

    if (auto* idx = dynamic_cast<IndexASTNode*>(node)) {
        checkExprRead(idx->target.get());
        checkExprRead(idx->index.get());
        return;
    }

    if (auto* un = dynamic_cast<UnaryASTNode*>(node)) {
        if (un->op == "&" || un->op == "&mut") {
            checkBorrowExpr(un, "");
            return;
        }
        checkExprRead(un->operand.get());
        return;
    }

    if (auto* call = dynamic_cast<FunctionCallASTNode*>(node)) {
        if (auto* fld = dynamic_cast<FieldAccessASTNode*>(call->callee.get())) {
            if (fld->field == "free" && call->arguments.empty()) {
                validateAndMarkFree(fld->object.get(), call->span);
                return;
            }
            if (fld->field == "push" || fld->field == "pop" || fld->field == "clear" ||
                fld->field == "insert" || fld->field == "remove" || fld->field == "append") {
                Place mp;
                if (extractPlace(fld->object.get(), mp)) {
                    for (const auto& l : borrowChecker_.activeLoans()) {
                        if (l.place.root == mp.root && (mp.isPrefixOf(l.place) || l.place.isPrefixOf(mp))) {
                            const auto* conflict = &l;
                            
                            if (fld->field == "push" && !conflict->holderVar.empty()) {
                                auto _lit = lastUseLine_.find(conflict->holderVar);
                                if (_lit != lastUseLine_.end() && _lit->second == call->span.start.line) continue;
                            }
                            diag_.emitMutateWhileBorrowed(
                                mp, (conflict->kind == BorrowKind::Mutable) ? "mutable" : "immutable",
                                conflict->line, conflict->holderVar,
                                call->span.start.line, call->span.start.column,
                                static_cast<uint32_t>(mp.root.empty() ? 1 : mp.root.size()));
                            break;
                        }
                    }
                }
            }
            checkExprRead(fld->object.get());
            for (const auto& arg : call->arguments) {
                if (arg) {
                    if (fld->field == "push" && dynamic_cast<IndexASTNode*>(arg.get())) checkExprRead(arg.get());
                    else checkExprConsume(arg.get(), "moved into method '" + fld->field + "'");
                }
            }
            return;
        }

        const std::string callName = call->name.empty() ? "function" : call->name;
        struct CallBorrowArg { Place place; bool isMut; Span span; };
        std::vector<CallBorrowArg> callBorrows;
        for (const auto& arg : call->arguments) {
            if (auto* unArg = dynamic_cast<UnaryASTNode*>(arg.get())) {
                if (unArg->op == "&" || unArg->op == "&mut") {
                    Place bp;
                    if (extractPlace(unArg->operand.get(), bp)) {
                        const bool isMut = (unArg->op == "&mut");
                        for (const auto& prev : callBorrows) {
                            if (bp.root == prev.place.root && (bp.isPrefixOf(prev.place) || prev.place.isPrefixOf(bp))) {
                                if (isMut || prev.isMut) {
                                    diag_.emitCallBorrowConflict(
                                        bp,
                                        isMut ? "mutable" : "immutable",
                                        prev.isMut ? "mutable" : "immutable",
                                        callName,
                                        unArg->span.start.line,
                                        unArg->span.start.column,
                                        static_cast<uint32_t>(bp.root.empty() ? 1 : bp.root.size())
                                    );
                                }
                            }
                        }
                        callBorrows.push_back(CallBorrowArg{bp, isMut, unArg->span});
                    }
                }
            }
        }
        bool isSpawnCall = (callName == "spawn");
        if (!isSpawnCall && call->callee) {
            if (auto* sc = dynamic_cast<ScopeResolutionASTNode*>(call->callee.get())) {
                if (!sc->path.empty() && sc->path.back() == "spawn") {
                    isSpawnCall = true;
                }
            }
        }
        auto tbIt = fnParamTraitBounds_.find(callName);
        if (tbIt != fnParamTraitBounds_.end()) {
            for (const auto& req : tbIt->second) {
                if (req.first >= call->arguments.size()) continue;
                const ASTNode* argN = call->arguments[req.first].get();
                std::string argTy = inferTypeName(const_cast<ASTNode*>(argN));
                if (argTy.empty()) {
                    if (dynamic_cast<const NumberASTNode*>(argN)) argTy = "i32";
                    else if (dynamic_cast<const StringASTNode*>(argN)) argTy = "string";
                    else if (dynamic_cast<const BoolLiteralASTNode*>(argN)) argTy = "bool";
                }
                if (!argTy.empty()) {
                    auto imIt = traitImpls_.find(req.second);
                    if (imIt == traitImpls_.end() || imIt->second.count(argTy) == 0) {
                        diag_.emitTraitBoundNotSatisfied(
                            callName, argTy, req.second,
                            argN->span.start.line, argN->span.start.column,
                            static_cast<uint32_t>(argTy.size())
                        );
                    }
                }
            }
        }
        if (isSpawnCall && unsafeDepth_ == 0) {
            for (const auto& arg : call->arguments) {
                if (!arg) continue;
                // Passing a borrow (&x or &mut x) across thread boundary requires Sync!
                if (auto* unArg = dynamic_cast<UnaryASTNode*>(arg.get())) {
                    if (unArg->op == "&" || unArg->op == "&mut") {
                        Place bp;
                        if (extractPlace(unArg->operand.get(), bp)) {
                            const TrackedBinding* bb = tracker_.lookup(bp.root);
                            const std::string tName = bb ? bb->typeName : "unknown";
                            diag_.emitNotSync(
                                unArg->op + " " + bp.toString(),
                                unArg->op + tName,
                                "sharing a reference to local variable '" + bp.root + "' across threads is unsafe (requires Sync)",
                                unArg->span.start.line, unArg->span.start.column,
                                static_cast<uint32_t>(bp.root.empty() ? 1 : bp.root.size())
                            );
                        }
                        continue;
                    }
                }
                // Passing a value across thread boundary requires Send!
                Place vp;
                if (extractPlace(arg.get(), vp)) {
                    const TrackedBinding* vb = tracker_.lookup(vp.root);
                    if (vb) {
                        const int pd = varPointerDepth_.count(vp.root) ? varPointerDepth_.at(vp.root) : 0;
                        std::string reason;
                        if (!registry_.isSend(vb->typeName, pd, false, TypeOwnershipRegistry::isListTypeName(vb->typeName), "", &reason)) {
                            const std::string dispTy = (pd > 0 ? "*" : "") + vb->typeName;
                            diag_.emitNotSend(
                                vp.toString(),
                                dispTy,
                                reason,
                                arg->span.start.line, arg->span.start.column,
                                static_cast<uint32_t>(vp.root.empty() ? 1 : vp.root.size())
                            );
                        }
                    }
                }
            }
        }
        if (unsafeDepth_ == 0 && !callName.empty() && externFns_.count(callName) != 0) {
 diag_.emitUnsafeExternCall(callName, call->span.start.line, call->span.start.column, static_cast<uint32_t>(callName.size()));
 }
 for (const auto& arg : call->arguments) {
 if (!arg) continue;
            checkExprConsume(arg.get(), "passed by value to '" + callName + "'");
        }
 if (!g_deferTempExpire) borrowChecker_.expireTemporaryLoans();
        return;
    }

    if (auto* sl = dynamic_cast<StructLiteralASTNode*>(node)) {
        for (const auto& fl : sl->fields) checkExprConsume(fl.value.get(), "moved into struct '" + sl->typeName + "'");
        return;
    }
 if (auto* bin = dynamic_cast<BinaryASTNode*>(node)) {
        checkExprRead(bin->left.get());
        checkExprRead(bin->right.get());
        return;
    }
    if (auto* bin = dynamic_cast<BinaryASTNode*>(node)) {
        checkExprRead(bin->left.get());
        checkExprRead(bin->right.get());
        return;
    }
    if (auto* pr = dynamic_cast<PrintASTNode*>(node)) {
        checkExprRead(pr->expression.get());
        return;
    }
}

void OwnershipChecker::checkExprConsume(ASTNode* node, const std::string& reason) {
    if (auto* _cidx = dynamic_cast<IndexASTNode*>(node)) {
        Place _cp;
        if (extractPlace(_cidx->target.get(), _cp)) {
            if (const TrackedBinding* _cb = tracker_.lookup(_cp.root)) {
                const std::string& _tn = _cb->typeName;
                size_t _lt = _tn.find('<'), _gt = _tn.rfind('>');
                if (_lt != std::string::npos && _gt != std::string::npos && _gt > _lt + 1) {
                    std::string _elem = _tn.substr(_lt + 1, _gt - _lt - 1);
                    if (registry_.classifyType(_elem, 0, false, false, "") == OwnershipTrait::Copy) {
                        checkExprRead(_cidx->target.get());
                        checkExprRead(_cidx->index.get());
                        return;
                    }
                }
            }
        }
    }
    if (!node) return;
    if (auto* aw = dynamic_cast<AwaitASTNode*>(node)) {
        checkExprRead(aw);
        return;
    }

    Place place;
    if (extractPlace(node, place)) {
        if (place.isWholeVar() && g_movedMutRefs.count(place.root)) {
            MoveOrigin _mo;
            _mo.line = node->span.start.line;
            _mo.column = node->span.start.column;
            _mo.length = static_cast<uint32_t>(place.root.size());
            _mo.reason = "moved to another variable";
            diag_.emitUseAfterMove(place, "&mut", node->span.start.line, node->span.start.column, static_cast<uint32_t>(place.root.size()), _mo);
            return;
        }
        validatePlaceRead(place, node->span);
        TrackedBinding* b = tracker_.lookup(place.root);
        if (!b || b->trait == OwnershipTrait::Copy) {
            return;
        }
        // Phase 2: cannot move a value while an active borrow references it!
        borrowChecker_.checkMove(
            place,
            node->span.start.line,
            node->span.start.column,
            static_cast<uint32_t>(place.root.empty() ? 1 : place.root.size()),
            diag_
        );
        checkLoopMove(place, b, node->span);

        MoveOrigin origin;
        origin.line = node->span.start.line;
        origin.column = node->span.start.column;
        origin.length = static_cast<uint32_t>(place.root.empty() ? 1 : place.root.size());
        origin.placeText = place.toString();
        origin.reason = reason;
        origin.inLoop = currentInLoop_;

        if (place.isWholeVar()) {
            tracker_.markWholeMoved(place.root, origin);
        } else {
            tracker_.markFieldMoved(place, origin);
        }
        return;
    }

    checkExprRead(node);
}

} // namespace stobx::ownership
