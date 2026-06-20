/*
 * Removal of Direct Left Recursion (single non-terminal, interactive)
 * ---------------------------------------------------------------------
 * Transformation applied:
 *
 *   A -> A*alpha1 | A*alpha2 | ... | beta1 | beta2 | ...
 *
 *   becomes
 *
 *   A  -> beta1*A' | beta2*A' | ...
 *   A' -> alpha1*A' | alpha2*A' | ... | eps
 *
 * This is a C++ port of a reference C program, with two small fixes:
 *   1. If a beta production is epsilon (entered as "e"), the output is
 *      just A' instead of the literal "eA'".
 *   2. Input is read safely into std::string (no fixed-size buffer risk).
 */

#include <iostream>
#include <string>
#include <vector>
using namespace std;

const string EPS = "e"; // user types "e" to mean epsilon

int main() {
    char A;
    int n;

    cout << "Enter non-terminal (e.g., A): ";
    cin >> A;

    cout << "Enter number of productions: ";
    cin >> n;

    vector<string> prod(n);
    vector<string> alpha, beta;
    bool hasLeftRecursion = false;

    cout << "Enter productions (e.g., Aa or b, use 'e' for epsilon):\n";
    for (int i = 0; i < n; i++) {
        cin >> prod[i];

        // Check left recursion: does this production start with A itself?
        if (prod[i][0] == A) {
            hasLeftRecursion = true;
            alpha.push_back(prod[i].substr(1)); // remove the leading A
        } else {
            beta.push_back(prod[i]);
        }
    }

    // Case 1: no left recursion -- grammar is unchanged
    if (!hasLeftRecursion) {
        cout << "\nNo left recursion found.\n";
        cout << A << " -> ";
        for (int i = 0; i < n; i++) {
            cout << prod[i];
            if (i < n - 1) cout << " | ";
        }
        cout << "\n";
        return 0;
    }

    // Case 2: eliminate the left recursion
    cout << "\nAfter removing left recursion:\n";

    // A -> beta1 A' | beta2 A' | ...
    cout << A << " -> ";
    for (size_t i = 0; i < beta.size(); i++) {
        if (beta[i] != EPS) cout << beta[i];
        cout << A << "'";
        if (i < beta.size() - 1) cout << " | ";
    }
    cout << "\n";

    // A' -> alpha1 A' | alpha2 A' | ... | eps
    cout << A << "' -> ";
    for (size_t i = 0; i < alpha.size(); i++) {
        cout << alpha[i] << A << "' | ";
    }
    cout << "e\n"; // epsilon

    return 0;
}