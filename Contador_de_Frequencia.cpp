#include <iostream>
#include <fstream>
#include <map>
#include <string>
#include <iomanip> 
#include <vector>
#include <set>
#include <algorithm>
#include <cctype>

using namespace std;

map<unsigned char, int> char_freq;
map<string, int> token_freq;

set<string> cpp_keywords = {
    "alignas", "alignof", "and", "and_eq", "asm", "atomic_cancel", "atomic_commit", 
    "atomic_noexcept", "auto", "bitand", "bitor", "bool", "break", "case", "catch", 
    "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const", 
    "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", 
    "co_return", "co_yield", "decltype", "default", "delete", "do", "double", 
    "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", 
    "float", "for", "friend", "goto", "if", "inline", "int", "long", "mutable", 
    "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", 
    "or_eq", "private", "protected", "public", "reflexpr", "register", 
    "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", 
    "static", "static_assert", "static_cast", "struct", "switch", "synchronized", 
    "template", "this", "thread_local", "throw", "true", "try", "typedef", 
    "typeid", "typename", "union", "unsigned", "using", "virtual", "void", 
    "volatile", "wchar_t", "while", "xor", "xor_eq"
};

set<string> cpp_operators = {
    "++", "--", "==", "!=", "<=", ">=", "&&", "||", "<<", ">>", 
    "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=",
    "::", "->", ".*", "->*", "?:", "...", "<=>", ":="
}; 

bool is_identifier_char(char c) {
    return isalnum(c) || c == '_';
}

void tokenize_line(const string& line) {
    for (size_t i = 0; i < line.length(); ) {
        char c = line[i];
        
        if (isspace(c)) {
            char_freq[(unsigned char)c]++;
            i++;
            continue;
        }
        
        if (i + 2 < line.length()) {
            string three_char = line.substr(i, 3);
            if (cpp_operators.count(three_char)) {
                token_freq[three_char]++;
                i += 3;
                continue;
            }
        }
        
        if (i + 1 < line.length()) {
            string two_char = line.substr(i, 2);
            if (cpp_operators.count(two_char)) {
                token_freq[two_char]++;
                i += 2;
                continue;
            }
        }
        
        if (isalpha(c) || c == '_') {
            size_t start = i;
            while (i < line.length() && is_identifier_char(line[i])) {
                i++;
            }
            string word = line.substr(start, i - start);
            
            if (cpp_keywords.count(word)) {
                token_freq[word]++;
            } else {
                for (char ch : word) {
                    char_freq[(unsigned char)ch]++;
                }
            }
        }
        else if (isdigit(c)) {
            while (i < line.length() && (isdigit(line[i]) || line[i] == '.' || line[i] == 'e' || line[i] == 'E' || line[i] == '+' || line[i] == '-')) {
                char_freq[(unsigned char)line[i]]++;
                i++;
            }
        }
        else {
            char_freq[(unsigned char)c]++;
            i++;
        }
    }
}

void count_frequencies(const std::string& filename) {
    std::ifstream input_file(filename);
    
    if (!input_file.is_open()) {
        cerr << "Erro: Não foi possível abrir o arquivo: " << filename << endl;
        return;
    }

    string line;
    while (getline(input_file, line)) {
        tokenize_line(line);
        char_freq['\n']++;
    }
    
    input_file.close();
}

void save_frequency_table(const string& output_filename) {
    ofstream output_file(output_filename);
    
    if (!output_file.is_open()) {
        cerr << "Erro: Não foi possível criar o arquivo: " << output_filename << endl;
        return;
    }
    
    output_file << "# TIPO:SIMBOLO:FREQUENCIA" << endl;
    
    for (const auto& pair : token_freq) {
        output_file << "TOKEN:" << pair.first << ":" << pair.second << endl;
    }
    
    for (const auto& pair : char_freq) {
        output_file << "CHAR:";
        
        if (pair.first == '\n') {
            output_file << "\\n";
        } else if (pair.first == '\t') {
            output_file << "\\t";
        } else if (pair.first == '\r') {
            output_file << "\\r";
        } else if (pair.first == ' ') {
            output_file << "SPACE";
        } else if (isprint(pair.first)) {
            output_file << (char)pair.first;
        } else {
            output_file << "[" << (int)pair.first << "]";
        }
        
        output_file << ":" << pair.second << endl;
    }
    
    output_file.close();
}

void print_frequencies() {
    cout << "\n=== TABELA DE FREQUÊNCIAS ===" << endl;
    
    if (!token_freq.empty()) {
        cout << "\n--- TOKENS ---" << endl;
        cout << left << setw(15) << "Token" << "Frequência" << endl;
        cout << "--------------------------------" << endl;
        
        vector<pair<string, int>> sorted_tokens(token_freq.begin(), token_freq.end());
        sort(sorted_tokens.begin(), sorted_tokens.end(), 
             [](const pair<string, int>& a, const pair<string, int>& b) {
                 return a.second > b.second; 
             });
        
        for (const auto& pair : sorted_tokens) {
            cout << left << setw(15) << pair.first << pair.second << endl;
        }
    }
    
    cout << "\n--- CARACTERES ---" << endl;
    cout << left << setw(15) << "Símbolo" << "Frequência" << endl;
    cout << "--------------------------------" << endl;
    
    vector<pair<unsigned char, int>> sorted_chars(char_freq.begin(), char_freq.end());
    sort(sorted_chars.begin(), sorted_chars.end(), 
         [](const pair<unsigned char, int>& a, const pair<unsigned char, int>& b) {
             return a.second > b.second; 
         });

    for (const auto& pair : sorted_chars) {
        string symbol;
        if (isprint(pair.first)) {
            symbol = string(1, (char)pair.first);
        } else {
            switch (pair.first) {
                case '\n': symbol = "\\n"; break;
                case '\t': symbol = "\\t"; break;
                case '\r': symbol = "\\r"; break;
                case ' ':  symbol = "ESPAÇO"; break;
                default:   symbol = "[" + to_string((int)pair.first) + "]"; break;
            }
        }
        cout << left << setw(15) << symbol << pair.second << endl;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        cerr << "Uso: " << argv[0] << " <arquivo_entrada> [arquivo_saida]" << endl;
        return 1;
    }

    string input_file = argv[1];
    string output_file = (argc == 3) ? argv[2] : input_file + "_freq.txt";
    
    cout << "Analisando: " << input_file << endl;
    
    count_frequencies(input_file);
    
    save_frequency_table(output_file);
    
    cout << "Tabela salva em: " << output_file << endl;

    // print_frequencies(); // Descomente para ver a tabela completa no console

    return 0;
}