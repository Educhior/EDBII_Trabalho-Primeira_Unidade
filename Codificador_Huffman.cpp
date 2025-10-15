#include <iostream>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <queue>
#include <sstream>
#include <algorithm>
#include <memory> 
#include <cctype>
#include <cstdint>

using namespace std;

struct HuffmanNode {
    string symbol;
    int frequency;
    
    unique_ptr<HuffmanNode> left;
    unique_ptr<HuffmanNode> right;
    bool is_token;
    
    HuffmanNode(const string& sym, int freq, bool token) 
        : symbol(sym), frequency(freq), left(nullptr), right(nullptr), is_token(token) {}
    
    HuffmanNode(int freq) 
        : symbol(""), frequency(freq), left(nullptr), right(nullptr), is_token(false) {}
};

struct CompareNode {
    bool operator()(const unique_ptr<HuffmanNode>& a, const unique_ptr<HuffmanNode>& b) const {
        if (a->frequency != b->frequency) {
            return a->frequency > b->frequency; 
        }
        return a->symbol > b->symbol; 
    }
};

map<string, int> token_frequencies;
map<unsigned char, int> char_frequencies;
map<string, string> token_codes;
map<unsigned char, string> char_codes;


bool load_frequency_table(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) { cerr << "Erro: Nao foi possivel abrir o arquivo de frequencias: " << filename << endl; return false; }
    
    string line;
    while (getline(file, line)) {
    if (line.empty() || line[0] == '#') continue;
        
        size_t first_colon = line.find(':');
        size_t last_colon = line.find_last_of(':');
        if (first_colon == string::npos || last_colon == string::npos || first_colon == last_colon) continue;
        
        string type = line.substr(0, first_colon);
        string symbol = line.substr(first_colon + 1, last_colon - first_colon - 1);
        string freq_str = line.substr(last_colon + 1);
        
    freq_str.erase(remove_if(freq_str.begin(), freq_str.end(), ::isspace), freq_str.end());
    if (freq_str.empty()) continue;
        
        int frequency;
        try {
            frequency = stoi(freq_str);
        } catch (...) {
            cerr << "Erro ao converter frequencia na linha: " << line << endl;
            continue;
        }
        
        if (type == "TOKEN") {
            token_frequencies[symbol] = frequency;
        } else if (type == "CHAR") {
            if (symbol.length() == 1) {
                 char_frequencies[(unsigned char)symbol[0]] = frequency;
            } else if (symbol[0] == '[' && symbol.back() == ']') {
                try {
                    int ascii_val = stoi(symbol.substr(1, symbol.length() - 2));
                    char_frequencies[(unsigned char)ascii_val] = frequency;
                } catch (...) {}
            } else if (symbol == "\\n") { char_frequencies['\n'] = frequency; }
            else if (symbol == "\\t") { char_frequencies['\t'] = frequency; }
            else if (symbol == "\\r") { char_frequencies['\r'] = frequency; }
            else if (symbol == "SPACE") { char_frequencies[' '] = frequency; }
        }
    }
    
    file.close();
    return true;
}

HuffmanNode* build_huffman_tree() {
    priority_queue<unique_ptr<HuffmanNode>, vector<unique_ptr<HuffmanNode>>, CompareNode> pq;
    
    for (const auto& pair : token_frequencies) {
        pq.push(make_unique<HuffmanNode>(pair.first, pair.second, true));
    }
    for (const auto& pair : char_frequencies) {
        string symbol(1, (char)pair.first);
        pq.push(make_unique<HuffmanNode>(symbol, pair.second, false));
    }
    
    if (pq.empty()) return nullptr;
    
    if (pq.size() == 1) {
        unique_ptr<HuffmanNode> single_node = move(const_cast<unique_ptr<HuffmanNode>&>(pq.top())); 
        pq.pop();
        HuffmanNode* root = new HuffmanNode(single_node->frequency);
        root->left = move(single_node);
        return root;
    }
    
    while (pq.size() > 1) {
        unique_ptr<HuffmanNode> right = move(const_cast<unique_ptr<HuffmanNode>&>(pq.top())); 
        pq.pop();
        unique_ptr<HuffmanNode> left = move(const_cast<unique_ptr<HuffmanNode>&>(pq.top())); 
        pq.pop();
        
        HuffmanNode* merged = new HuffmanNode(left->frequency + right->frequency);
        
        merged->left = move(left);
        merged->right = move(right);
        
        pq.push(unique_ptr<HuffmanNode>(merged));
    }
    
    return const_cast<unique_ptr<HuffmanNode>&>(pq.top()).release(); 
}

void generate_codes(HuffmanNode* root, const string& code = "") {
    if (!root) return;
    
    if (!root->left && !root->right) {
        string final_code = code.empty() ? "0" : code;
        if (root->is_token) {
            token_codes[root->symbol] = final_code;
        } else {
            char_codes[(unsigned char)root->symbol[0]] = final_code;
        }
        return;
    }
    
    generate_codes(root->left.get(), code + "0");
    generate_codes(root->right.get(), code + "1");
}

vector<pair<string, bool>> tokenize_for_compression(const string& line) {
    vector<pair<string, bool>> tokens; 
    
    for (size_t i = 0; i < line.length(); ) {
        char c = line[i];
        
        if (isalpha(c) || c == '_') {
            size_t start = i;
            while (i < line.length() && (isalnum(line[i]) || line[i] == '_')) {
                i++;
            }
            string word = line.substr(start, i - start);
            
            if (token_codes.count(word)) {
                tokens.push_back({word, true});
            } else {
                for (char ch : word) {
                    tokens.push_back({string(1, ch), false});
                }
            }
        } 
        else if (i + 2 < line.length() && token_codes.count(line.substr(i, 3))) {
            tokens.push_back({line.substr(i, 3), true});
            i += 3;
        }
        else if (i + 1 < line.length() && token_codes.count(line.substr(i, 2))) {
            tokens.push_back({line.substr(i, 2), true});
            i += 2;
        }
        else {
            tokens.push_back({string(1, c), false});
            i++;
        }
    }
    
    return tokens;
}

// FUNCOES PRINCIPAIS
bool compress_file(const string& input_file, const string& output_file) {
    cout << "COMPRIMINDO..." << endl;
    
    ifstream input(input_file);
    if (!input.is_open()) { cerr << "Erro: abrir entrada: " << input_file << endl; return false; }
    
    ofstream output(output_file, ios::binary);
    if (!output.is_open()) { cerr << "Erro: criar saida: " << output_file << endl; input.close(); return false; }
    
    uint64_t total_symbols = 0;
    string line_count;
    while (getline(input, line_count)) {
        total_symbols += tokenize_for_compression(line_count).size();
        total_symbols++;
    }
    input.clear();
    input.seekg(0);
    
    output.write(reinterpret_cast<const char*>(&total_symbols), sizeof(total_symbols));
    
    string line;
    string bit_buffer = "";
    
    while (getline(input, line)) {
        vector<pair<string, bool>> tokens = tokenize_for_compression(line);
        
        for (const auto& token : tokens) {
            string code;
            if (token.second) { 
                if (token_codes.count(token.first)) code = token_codes[token.first]; 
            } else { 
                unsigned char c = (unsigned char)token.first[0];
                if (char_codes.count(c)) code = char_codes[c]; 
            }
            if (!code.empty()) {
                bit_buffer += code;
            }
            
            while (bit_buffer.length() >= 8) {
                unsigned char byte = 0;
                for (int i = 0; i < 8; i++) { if (bit_buffer[i] == '1') byte |= (1 << (7 - i)); }
                output.write(reinterpret_cast<const char*>(&byte), 1);
                bit_buffer = bit_buffer.substr(8);
            }
        }
        
        if (!input.eof() && char_codes.count('\n')) {
            bit_buffer += char_codes['\n'];
            
            while (bit_buffer.length() >= 8) {
                unsigned char byte = 0;
                for (int i = 0; i < 8; i++) { if (bit_buffer[i] == '1') byte |= (1 << (7 - i)); }
                output.write(reinterpret_cast<const char*>(&byte), 1);
                bit_buffer = bit_buffer.substr(8);
            }
        }
    }
    
    if (!bit_buffer.empty()) {
        unsigned char byte = 0;
        for (int i = 0; i < bit_buffer.length() && i < 8; i++) { if (bit_buffer[i] == '1') byte |= (1 << (7 - i)); }
        output.write(reinterpret_cast<const char*>(&byte), 1);
    }
    
    input.close();
    output.close();
    
    cout << "Compressao OK!" << endl;
    return true;
}

bool decompress_file(const string& input_file, const string& output_file, HuffmanNode* root) {
    cout << "DESCOMPRIMINDO..." << endl;
    
    if (!root) { cerr << "Erro: Arvore vazia." << endl; return false; }
    
    ifstream input(input_file, ios::binary);
    if (!input.is_open()) { cerr << "Erro: abrir comprimido: " << input_file << endl; return false; }
    
    ofstream output(output_file);
    if (!output.is_open()) { cerr << "Erro: criar saida: " << output_file << endl; input.close(); return false; }
    
    uint64_t total_symbols;
    if (!input.read(reinterpret_cast<char*>(&total_symbols), sizeof(total_symbols))) {
        cerr << "Erro: ler cabecalho." << endl; input.close(); output.close(); return false;
    }
    
    HuffmanNode* current = root;
    unsigned char byte;
    uint64_t decoded_symbols = 0;
    
    while (decoded_symbols < total_symbols && input.read(reinterpret_cast<char*>(&byte), 1)) {
        for (int i = 7; i >= 0 && decoded_symbols < total_symbols; i--) {
            bool bit = (byte >> i) & 1;
            
            if (bit == 0) {
                current = current->left.get();
            } else {
                current = current->right.get();
            }
            
            if (!current->left && !current->right) {
                if (current->is_token) {
                    output << current->symbol;
                } else {
                    output << current->symbol[0];
                }
                current = root; 
                decoded_symbols++;
                
                if (decoded_symbols >= total_symbols) break;
            }
        }
    }
    
    input.close();
    output.close();
    
    cout << "Descompressao OK!" << endl;
    cout << "Simbolos decodificados: " << decoded_symbols << "/" << total_symbols << endl;
    
    return true;
}

int main(int argc, char* argv[]) {
    unique_ptr<HuffmanNode> root_manager;
    
    if (argc < 4) {
        cerr << "Uso: " << argv[0] << " <operacao> <tabela_freq> <arquivo_entrada> [arquivo_saida]" << endl;
        cerr << "Operacoes: -c (Comprimir) / -d (Descomprimir)" << endl;
        return 1;
    }
    
    string operation = argv[1];
    string freq_table = argv[2];
    string input_file = argv[3];
    string output_file = (argc == 5) ? argv[4] : (operation == "-c" ? (input_file + ".huf") : (input_file + "_decomp.txt"));
    
    cout << "Operacao: " << (operation == "-c" ? "COMPRESSAO" : "DESCOMPRESSAO") << endl;
    cout << "Tabela: " << freq_table << " | Entrada: " << input_file << " | Saida: " << output_file << endl;

    if (!load_frequency_table(freq_table)) return 1;
    
    HuffmanNode* raw_root = build_huffman_tree();
    root_manager.reset(raw_root); 
    
    if (!root_manager) { cerr << "Erro: arvore nula." << endl; return 1; }
    
    generate_codes(root_manager.get());

    cout << "Codigos gerados para " << token_codes.size() + char_codes.size() << " simbolos." << endl;

    char choice;
    cout << "Executar? (s/n): ";
    if (!(cin >> choice) || (choice != 's' && choice != 'S')) return 0;
    
    bool success = false;
    if (operation == "-c") {
        success = compress_file(input_file, output_file);
    } else if (operation == "-d") {
        success = decompress_file(input_file, output_file, root_manager.get()); 
    } else {
        cerr << "Erro: Operacao invalida." << endl; return 1;
    }
    
    return success ? 0 : 1;
}