#include "auto_resolver.hpp"
#include "analysis/function_resolver/function_resolver.hpp"
#include "analysis/type_rules.hpp"
#include <algorithm>
#include <deque>
#include <queue>
#include <unordered_set>

namespace {
using namespace type_rules;

struct Declaration {
    Token& type;
    const Token& name;
};

struct Node;
struct Call {
    const Token& name;
    Node* target = nullptr;
};

struct Node {
    using Source = std::variant<Kind, Declaration, const ast::Unary*, const ast::Binary*, Call>;
    Source source;
    std::vector<Node*> inputs;
    std::vector<Node*> dependents;
    std::size_t pending = 0;
    Kind type = AUTO;

    explicit Node(Source source) : source(source) {}

    // Grana ide od izvora tipa ka čvoru kome je taj tip potreban.
    void dependsOn(Node& input) {
        inputs.push_back(&input);
        if (input.type == AUTO) {
            input.dependents.push_back(this);
            ++pending;
        }
    }
};

class Graph {
public:
    explicit Graph(NameResolver::Variables& variables) : variables(variables) {}

    void build(ast::Program& program) {
        for (auto& function : program.functions) {
            const bool inferReturn = function.returnType.kind == AUTO;
            if (inferReturn && function.name.lexeme == "main") {
                throw error(function.name, "main mora imati potpis int main()");
            }
            Node& result = inferReturn
                ? nodes.emplace_back(Declaration{function.returnType, function.name})
                : nodes.emplace_back(function.returnType.kind);
            functions.emplace(FunctionResolver::signature(function), &result);
            block(function.body, inferReturn ? &result : nullptr);
            if (inferReturn && result.inputs.empty()) {
                throw error(function.name, "auto funkcija nema return izraz");
            }
        }
    }

    void resolve(std::ostream* report) {
        // Kahnov algoritam. Čvor je spreman kada su poznati svi ulazni tipovi.
        std::queue<Node*> ready;
        for (auto& node : nodes) {
            if (node.pending == 0) ready.push(&node);
        }
        std::vector<Node*> order;
        while (!ready.empty()) {
            Node& node = *ready.front();
            ready.pop();
            node.type = infer(node);
            if (node.pending != 0) continue; // Poziv čeka izabranu funkciju.
            order.push_back(&node);
            for (Node* next : node.dependents) {
                if (--next->pending == 0) ready.push(next);
            }
        }
        if (order.size() != nodes.size()) reportCycle();

        // Tek posle uspešnog sortiranja menjamo AST i tabelu promenljivih.
        for (const Node* node : order) {
            if (auto* decl = std::get_if<Declaration>(&node->source)) {
                decl->type.kind = node->type;
                decl->type.lexeme = typeName(node->type);
                if (report) {
                    *report << "  " << decl->name.lexeme << " @" << position(decl->name)
                            << ": auto -> " << decl->type.lexeme << '\n';
                }
            }
        }
        for (auto& [token, variable] : variables) {
            if (variable.type == AUTO) variable.type = locals.at(variable.name)->type;
        }
    }

private:
    NameResolver::Variables& variables;
    std::deque<Node> nodes; // Dodavanje čvorova ne menja adrese postojećih.
    std::map<Token, Node*> locals;
    std::map<std::string, Node*> functions;

    void block(ast::Block& body, Node* result) {
        for (auto& stmt : body.statements) statement(stmt, result);
    }

    void statement(ast::Stmt& stmt, Node* result) {
        if (auto* nested = std::get_if<ast::Block>(&stmt.node)) {
            block(*nested, result);
        } else if (auto* decl = std::get_if<ast::VarDeclaration>(&stmt.node)) {
            if (decl->type.kind != AUTO) return;
            Node& local = nodes.emplace_back(Declaration{decl->type, decl->name});
            local.dependsOn(expression(decl->initializer));
            locals.emplace(decl->name, &local);
        } else if (auto* returned = std::get_if<ast::Return>(&stmt.node)) {
            if (result) result->dependsOn(expression(returned->value));
        } else if (auto* branch = std::get_if<ast::If>(&stmt.node)) {
            statement(*branch->thenBranch, result);
            if (branch->elseBranch) statement(*branch->elseBranch, result);
        } else if (auto* loop = std::get_if<ast::While>(&stmt.node)) {
            block(loop->body, result);
        }
    }

    Node& expression(const ast::Expr& expr) {
        if (std::holds_alternative<ast::IntLiteral>(expr.node)) return nodes.emplace_back(INT);
        if (std::holds_alternative<ast::FloatLiteral>(expr.node)) return nodes.emplace_back(FLOAT);
        if (std::holds_alternative<ast::BoolLiteral>(expr.node)) return nodes.emplace_back(BOOL);
        if (std::holds_alternative<ast::StringLiteral>(expr.node)) return nodes.emplace_back(STRING);
        if (auto* ref = std::get_if<ast::VarReference>(&expr.node)) {
            const auto& variable = variables.at(ref->token);
            if (variable.type == AUTO) return *locals.at(variable.name);
            return nodes.emplace_back(variable.type);
        }
        if (auto* call = std::get_if<ast::FunctionCall>(&expr.node)) {
            Node& node = nodes.emplace_back(Call{call->name});
            for (const auto& arg : call->arguments) node.dependsOn(expression(arg));
            return node;
        }
        if (auto* unary = std::get_if<ast::Unary>(&expr.node)) {
            Node& node = nodes.emplace_back(unary);
            node.dependsOn(expression(*unary->right));
            return node;
        }
        const auto& binary = std::get<ast::Binary>(expr.node);
        Node& node = nodes.emplace_back(&binary);
        node.dependsOn(expression(*binary.left));
        node.dependsOn(expression(*binary.right));
        return node;
    }

    Kind infer(Node& node) {
        const auto& inputs = node.inputs;
        if (auto* known = std::get_if<Kind>(&node.source)) return *known;
        if (auto* decl = std::get_if<Declaration>(&node.source)) {
            Kind type = inputs.front()->type;
            for (const Node* input : inputs) {
                requireType(input->type, type, decl->name, "razliciti tipovi return izraza");
            }
            return type;
        }
        if (auto* unary = std::get_if<const ast::Unary*>(&node.source)) {
            return unaryType((*unary)->op, inputs[0]->type);
        }
        if (auto* binary = std::get_if<const ast::Binary*>(&node.source)) {
            return binaryType((*binary)->op, inputs[0]->type, inputs[1]->type);
        }

        // Tek sa tipovima argumenata znamo koji potpis treba povezati sa pozivom.
        auto& call = std::get<Call>(node.source);
        if (!call.target) {
            std::vector<Kind> types;
            for (const Node* arg : inputs) types.push_back(arg->type);
            auto signature = FunctionResolver::signature(call.name.lexeme, types);
            auto it = functions.find(signature);
            if (it == functions.end()) throw error(call.name, "ne postoji potpis " + signature);
            call.target = it->second;
            node.dependsOn(*call.target);
        }
        return call.target->type;
    }

    [[noreturn]] void reportCycle() const {
        // Pratimo nerešene ulaze do deklaracije u samom ciklusu.
        auto unresolved = [](const Node& node) { return node.type == AUTO; };
        const Node* node = &*std::find_if(nodes.begin(), nodes.end(), unresolved);
        std::unordered_set<const Node*> seen;
        while (true) {
            if (auto* decl = std::get_if<Declaration>(&node->source)) {
                if (!seen.insert(node).second) {
                    throw error(decl->name, "ciklicna zavisnost pri zakljucivanju tipa auto");
                }
            }
            node = *std::find_if(node->inputs.begin(), node->inputs.end(),
                                 [&](const Node* input) { return unresolved(*input); });
        }
    }
};
}

void AutoResolver::analyze(ast::Program& program, NameResolver::Variables& variables) const {
    Graph graph(variables);
    graph.build(program);
    graph.resolve(report);
}
