#include <iostream>
#include <vector>
#include <set>
#include <map>
#include <queue>
#include <string>
#include <algorithm>

using namespace std;

struct aut {
    set<string> states;
    set<char> alphabet;
    map<pair<string, char>, set<string>> transitions;
    string startState;
    set<string> finalStates;
};

aut input() {
    aut a;
    int n;
    cout << "Сколько состояний: ";
    cin >> n;
    cout << "Введите состояния через пробел: ";
    for (int i = 0; i < n; i++) {
        string s;
        cin >> s;
        a.states.insert(s);
    }
    string alpha;
    cout << "Алфавит (строка без пробелов): ";
    cin >> alpha;
    for (char c : alpha) {
        a.alphabet.insert(c);
    }
    cout << "Начальное состояние: ";
    cin >> a.startState;
    int k;
    cout << "Количество финальных состояний: ";
    cin >> k;
    cout << "Финальные состояния через пробел: ";
    for (int i = 0; i < k; i++) {
        string s;
        cin >> s;
        a.finalStates.insert(s);
    }
    cout << "Переходы:\n";
    cout << "Для завершения введите 'end'\n";
    string from, to;
    char s;
    while (cin >> from) {
        if (from == "end") break;
        cin >> s >> to;
        a.transitions[make_pair(from, s)].insert(to);
    }
    return a;
}

void print(const aut& a, string title) {
    cout << "\n=== " << title << " ===\n";
    cout << "Состояния: ";
    for (const string& s : a.states)
        cout << s << " ";
    cout << "\nАлфавит: ";
    for (char c : a.alphabet)
        cout << c << " ";
    cout << "\nНачальное: " << a.startState;
    cout << "\nФинальные: ";
    for (const string& s : a.finalStates)
        cout << s << " ";
    cout << "\nПереходы:\n";
    for (const auto& trans : a.transitions) {
        for (const string& to : trans.second) {
            cout << "  " << trans.first.first << " --" << trans.first.second
                 << "--> " << to << "\n";
        }
    }
    cout << endl;
}

aut removeUnreachable(const aut& a) {
    set<string> reachable;
    queue<string> q;
    reachable.insert(a.startState);
    q.push(a.startState);
    while (!q.empty()) {
        string current = q.front();
        q.pop();
        for (char c : a.alphabet) {
            auto key = make_pair(current, c);
            if (a.transitions.find(key) != a.transitions.end()) {
                for (const string& next : a.transitions.at(key)) {
                    if (reachable.find(next) == reachable.end()) {
                        reachable.insert(next);
                        q.push(next);
                    }
                }
            }
        }
    }
    aut result;
    result.startState = a.startState;
    result.alphabet = a.alphabet;
    for (const string& s : reachable) {
        result.states.insert(s);
        if (a.finalStates.find(s) != a.finalStates.end()) {
            result.finalStates.insert(s);
        }
    }
    for (const auto& trans : a.transitions) {
        if (reachable.find(trans.first.first) != reachable.end()) {
            result.transitions[trans.first] = trans.second;
        }
    }
    cout << "Удалены недостижимые состояния. Достижимые: ";
    for (const string& s : reachable) cout << s << " ";
    cout << endl;
    return result;
}

aut determinize(const aut& nfa) {
    aut dfa;
    dfa.alphabet = nfa.alphabet;
    set<string> startSet;
    startSet.insert(nfa.startState);
    queue<set<string>> q;
    map<set<string>, string> stateName;
    vector<set<string>> statesList;
    string startName = "D0";
    stateName[startSet] = startName;
    statesList.push_back(startSet);
    dfa.states.insert(startName);
    dfa.startState = startName;
    auto isFinal = [&](const set<string>& sset) {
        for (const string& s : sset) {
            if (nfa.finalStates.count(s)) return true;
        }
        return false;
    };
    if (isFinal(startSet)) {
        dfa.finalStates.insert(startName);
    }
    q.push(startSet);
    int nextIndex = 1;
    while (!q.empty()) {
        set<string> curSet = q.front();
        q.pop();
        string curName = stateName[curSet];
        for (char c : nfa.alphabet) {
            set<string> nextSet;
            for (const string& state : curSet) {
                auto key = make_pair(state, c);
                if (nfa.transitions.count(key)) {
                    for (const string& next : nfa.transitions.at(key)) {
                        nextSet.insert(next);
                    }
                }
            }
            if (nextSet.empty()) continue;
            if (!stateName.count(nextSet)) {
                string newName = "D" + to_string(nextIndex++);
                stateName[nextSet] = newName;
                statesList.push_back(nextSet);
                dfa.states.insert(newName);
                if (isFinal(nextSet)) {
                    dfa.finalStates.insert(newName);
                }
                q.push(nextSet);
            }
            dfa.transitions[make_pair(curName, c)].insert(stateName[nextSet]);
        }
    }
    cout << "Детерминизация завершена. Состояний в ДКА: " << dfa.states.size() << endl;
    return dfa;
}

aut minimize(const aut& a) {
    for (const auto& trans : a.transitions) {
        if (trans.second.size() != 1) {
            cout << "Ошибка: минимизация применима только к ДКА!\n";
            return a;
        }
    }
    aut aut = removeUnreachable(a);
    map<pair<string, char>, string> dfaTrans;
    for (const auto& trans : aut.transitions) {
        dfaTrans[trans.first] = *(trans.second.begin());
    }
    vector<set<string>> parts;
    set<string> nonFinal;
    for (const string& s : aut.states) {
        if (aut.finalStates.find(s) == aut.finalStates.end()) {
            nonFinal.insert(s);
        }
    }
    if (!nonFinal.empty()) parts.push_back(nonFinal);
    if (!aut.finalStates.empty()) parts.push_back(aut.finalStates);
    bool changed = true;
    while (changed) {
        changed = false;
        vector<set<string>> newParts;
        for (const set<string>& group : parts) {
            map<string, set<string>> subgroups;
            for (const string& state : group) {
                string signature = "";
                for (char c : aut.alphabet) {
                    auto key = make_pair(state, c);
                    if (dfaTrans.find(key) != dfaTrans.end()) {
                        string next = dfaTrans.at(key);
                        for (int i = 0; i < parts.size(); i++) {
                            if (parts[i].find(next) != parts[i].end()) {
                                signature += to_string(i) + ",";
                                break;
                            }
                        }
                    } else {
                        signature += "-,";
                    }
                }
                subgroups[signature].insert(state);
            }
            if (subgroups.size() > 1) {
                changed = true;
                for (const auto& subgroup : subgroups) {
                    newParts.push_back(subgroup.second);
                }
            } else {
                newParts.push_back(group);
            }
        }
        parts = newParts;
    }
    struct aut minAut;
    minAut.alphabet = aut.alphabet;
    map<string, string> stateMap;
    for (int i = 0; i < parts.size(); i++) {
        string newState = "Q" + to_string(i);
        for (const string& s : parts[i]) {
            stateMap[s] = newState;
        }
    }
    minAut.startState = stateMap[aut.startState];
    for (int i = 0; i < parts.size(); i++) {
        string newState = "Q" + to_string(i);
        minAut.states.insert(newState);
        for (const string& s : parts[i]) {
            if (aut.finalStates.find(s) != aut.finalStates.end()) {
                minAut.finalStates.insert(newState);
                break;
            }
        }
    }
    for (const auto& trans : aut.transitions) {
        string from = trans.first.first;
        char sym = trans.first.second;
        string to = *(trans.second.begin());
        string newFrom = stateMap[from];
        string newTo = stateMap[to];
        minAut.transitions[make_pair(newFrom, sym)].insert(newTo);
    }
    cout << "Минимизация завершена. Состояний: " << minAut.states.size() << endl;
    return minAut;
}

int main() {
    aut currentAut;
    int choice;
    while (true) {
        cout << "\n=== Конечный автомат ===\n";
        cout << "1. Ввести автомат\n";
        cout << "2. Показать автомат\n";
        cout << "3. Удалить недостижимые состояния\n";
        cout << "4. Детерминизировать автомат\n";
        cout << "5. Минимизировать автомат\n";
        cout << "0. Выход\n";
        cout << "Выбор: ";
        cin >> choice;
        switch (choice) {
            case 1:
                currentAut = input();
                print(currentAut, "Введенный автомат");
                break;
            case 2:
                print(currentAut, "Текущий автомат");
                break;
            case 3:
                currentAut = removeUnreachable(currentAut);
                print(currentAut, "После удаления недостижимых");
                break;
            case 4:
                currentAut = determinize(currentAut);
                print(currentAut, "Детерминированный автомат");
                break;
            case 5:
                currentAut = minimize(currentAut);
                print(currentAut, "Минимальный автомат");
                break;
            case 0:
                return 0;
            default:
                cout << "Неверный выбор!\n";
        }
        cout << "\nНажмите Enter для продолжения...";
        cin.ignore();
        cin.get();
    }
    return 0;
}
