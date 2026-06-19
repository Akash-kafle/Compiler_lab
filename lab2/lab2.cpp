#include <iostream>
#include <string>
#include <vector>
#include <set>
#include <queue>
#include <stdexcept>
#include <cctype>

using namespace std;

// Transition class
class Transition {
public:
    int from_state;
    char symbol;          // '\0' represents epsilon (null)
    int to_state;

    Transition(int from, char sym, int to) 
        : from_state(from), symbol(sym), to_state(to) {}
};

// NFA class
class NFA {
public:
    int start;
    int accept;
    vector<Transition> transitions;
    int state_count;

    NFA() : start(0), accept(0), state_count(0) {}
};

// NFA builder using Thompson's construction
class NFABuilder {
private:
    int next_state;
    string pattern;
    size_t pos;

    int new_state() {
        return next_state++;
    }

    NFA make_char(char c) {
        NFA n;
        n.start = new_state();
        n.accept = new_state();
        n.transitions.emplace_back(n.start, c, n.accept);
        return n;
    }

    NFA make_concat(NFA& a, NFA& b) {
        // Merge b's transitions into a
        a.transitions.insert(a.transitions.end(), b.transitions.begin(), b.transitions.end());
        // Add epsilon from a.accept to b.start
        a.transitions.emplace_back(a.accept, '\0', b.start);
        a.accept = b.accept;
        return move(a);
    }

    NFA make_union(NFA& a, NFA& b) {
        NFA n;
        n.start = new_state();
        n.accept = new_state();

        // Copy transitions
        n.transitions.insert(n.transitions.end(), a.transitions.begin(), a.transitions.end());
        n.transitions.insert(n.transitions.end(), b.transitions.begin(), b.transitions.end());

        // Add epsilons from new start to a.start and b.start
        n.transitions.emplace_back(n.start, '\0', a.start);
        n.transitions.emplace_back(n.start, '\0', b.start);
        // From a.accept and b.accept to new accept
        n.transitions.emplace_back(a.accept, '\0', n.accept);
        n.transitions.emplace_back(b.accept, '\0', n.accept);

        return n;
    }

    NFA make_star(NFA& a) {
        NFA n;
        n.start = new_state();
        n.accept = new_state();

        n.transitions.insert(n.transitions.end(), a.transitions.begin(), a.transitions.end());

        n.transitions.emplace_back(n.start, '\0', a.start);
        n.transitions.emplace_back(n.start, '\0', n.accept);
        n.transitions.emplace_back(a.accept, '\0', a.start);
        n.transitions.emplace_back(a.accept, '\0', n.accept);

        return n;
    }

    NFA make_plus(NFA& a) {
        // a+ = a a*
        NFA star = make_star(a);
        // Concatenate a with star
        NFA result;
        result.start = a.start;
        result.accept = star.accept;
        result.transitions = a.transitions;
        result.transitions.insert(result.transitions.end(), star.transitions.begin(), star.transitions.end());
        result.transitions.emplace_back(a.accept, '\0', star.start);
        return result;
    }

    NFA make_question(NFA& a) {
        // a? = ε|a
        NFA n;
        n.start = new_state();
        n.accept = new_state();

        n.transitions.insert(n.transitions.end(), a.transitions.begin(), a.transitions.end());

        n.transitions.emplace_back(n.start, '\0', a.start);
        n.transitions.emplace_back(n.start, '\0', n.accept);
        n.transitions.emplace_back(a.accept, '\0', n.accept);

        return n;
    }

    NFA parse_atom() {
        if (pos >= pattern.size())
            throw runtime_error("Unexpected end of pattern");

        if (pattern[pos] == '(') {
            pos++;
            NFA n = parse_expr();
            if (pos >= pattern.size() || pattern[pos] != ')')
                throw runtime_error("Missing )");
            pos++;
            return n;
        }

        // Escape sequence: \c
        if (pattern[pos] == '\\' && pos + 1 < pattern.size()) {
            pos++;
            char c = pattern[pos];
            pos++;
            return make_char(c);
        }

        // Normal character
        char c = pattern[pos];
        pos++;
        return make_char(c);
    }

    NFA parse_factor() {
        NFA atom = parse_atom();

        if (pos < pattern.size()) {
            if (pattern[pos] == '*') {
                pos++;
                return make_star(atom);
            }
            if (pattern[pos] == '+') {
                pos++;
                return make_plus(atom);
            }
            if (pattern[pos] == '?') {
                pos++;
                return make_question(atom);
            }
        }
        return atom;
    }

    NFA parse_term() {
        NFA result = parse_factor();

        while (pos < pattern.size() && pattern[pos] != '|' && pattern[pos] != ')') {
            NFA next = parse_factor();
            result = make_concat(result, next);
        }
        return result;
    }

    NFA parse_expr() {
        NFA result = parse_term();

        while (pos < pattern.size() && pattern[pos] == '|') {
            pos++;
            NFA next = parse_term();
            result = make_union(result, next);
        }
        return result;
    }

public:
    NFABuilder() : next_state(0), pos(0) {}

    NFA build(const string& regex) {
        pattern = regex;
        pos = 0;
        next_state = 0;

        NFA nfa = parse_expr();
        nfa.state_count = next_state;
        return nfa;
    }
};

// Regex engine that uses the NFA for matching
class RegexEngine {
private:
    bool compiled;
    NFA nfa;

    set<int> epsilon_closure(const set<int>& states) {
        set<int> closure = states;
        queue<int> q;

        for (int s : states)
            q.push(s);

        while (!q.empty()) {
            int current = q.front();
            q.pop();

            for (const Transition& t : nfa.transitions) {
                if (t.from_state == current && t.symbol == '\0') {
                    if (closure.find(t.to_state) == closure.end()) {
                        closure.insert(t.to_state);
                        q.push(t.to_state);
                    }
                }
            }
        }
        return closure;
    }

    set<int> move(const set<int>& states, char ch) {
        set<int> result;
        for (const Transition& t : nfa.transitions) {
            if (states.find(t.from_state) != states.end() && t.symbol == ch) {
                result.insert(t.to_state);
            }
        }
        return result;
    }

public:
    RegexEngine() : compiled(false) {}

    bool compile(const string& pattern) {
        try {
            NFABuilder builder;
            nfa = builder.build(pattern);
            compiled = true;
            return true;
        } catch (...) {
            compiled = false;
            return false;
        }
    }

    bool match(const string& text) {
        if (!compiled)
            return false;

        set<int> current = epsilon_closure({nfa.start});

        for (char c : text) {
            current = epsilon_closure(move(current, c));
            if (current.empty())
                return false;
        }

        return current.find(nfa.accept) != current.end();
    }
};

// Main function with interactive testing
int main() {
    RegexEngine engine;

    cout << "=== Regular Expression Validator (No Library) ===" << endl;
    cout << endl;
    cout << "Supported operators: | * + ? ()" << endl;
    cout << endl;

    string pattern;
    cout << "Enter regex pattern: ";
    getline(cin, pattern);

    if (!engine.compile(pattern)) {
        cout << "Invalid pattern!" << endl;
        return 1;
    }

    while (true) {
        string text;
        cout << "Enter input string to validate: ";
        getline(cin, text);

        if (engine.match(text)) {
            cout << "VALID (\"" << text << "\" matches \"" << pattern << "\")" << endl;
        } else {
            cout << "INVALID (\"" << text << "\" does not match \"" << pattern << "\")" << endl;
        }

        cout << "Test another string? (y/n): ";
        string again;
        getline(cin, again);
        if (again != "y" && again != "Y")
            break;
    }

    return 0;
}