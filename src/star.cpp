#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>
#include <cctype>
#include <chrono>
#include "tokenizer.cpp"
#include "starfuncs.cpp"
using namespace std;

// ==========================================
// Main Entry Point
// ==========================================
int main(int argc, char* argv[]) {
    auto start = std::chrono::high_resolution_clock::now();
    if (argc < 2) {
        cerr << "Usage: star <filename.star> OR star --cppout <filename.star>\n";
        return 1;
    }

    string filename = "";
    bool cppout = false;

    if (string(argv[1]) == "--cppout") {
        cppout = true;
        if (argc < 3) {
            cerr << "Usage: star --cppout <filename.star>\n";
            return 1;
        }
        filename = argv[2];
    } else {
        filename = argv[1];
    }

    try {
        // Reset parser global state
        token_index = 0;
        vars.clear();
        emitted_code = "";
        has_error = false;
        error_messages.clear();

        vector<string> source_lines;
        unordered_set<string> visited;
        starimports(filename, source_lines, visited);

        string combined_source = "";
        for (const auto& line : source_lines) {
            combined_source += line + "\n";
        }

<<<<<<< HEAD
        vector<Token> tokens = tokenize(combined_source);

        string header_code = "#include <iostream>\n#include <cmath>\n#include <memory>\n#include <string>\n#include <variant>\n#include <vector>\n#include <initializer_list>\nstruct StarArrayNode;\nusing StarArrayPtr = std::shared_ptr<StarArrayNode>;\nusing StarValue = std::variant<int, double, std::string, StarArrayPtr>;\nstruct StarArrayNode { std::vector<StarValue> elements; };\ninline StarArrayPtr make_star_array(std::initializer_list<StarValue> items) { auto node = std::make_shared<StarArrayNode>(); node->elements.assign(items); return node; }\n";
        string body_code = "";

        while (token_index < tokens.size() && current(tokens).type != TokenType::EOF_TOKEN) {
            parse_statement(tokens, body_code, header_code, "    ");
        }

        // Assembly of valid C++ source structure
        emitted_code = header_code + "int main() {\n" + body_code + "    return 0;\n}\n";
=======
        emitted_code = transpile_source(combined_source);
>>>>>>> main

        if (has_error) {
            for (const auto& err : error_messages) {
                cerr << "Error: " << err << endl;
            }
            return 1;
        }

        // Just print the code
        cout << emitted_code;
    } catch (const exception& e) {
        cerr << "Unexpected error: " << e.what() << endl;
        return 1;
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = end - start;

    std::cout << "\nStar completed transpiling in " << duration.count() << " Seconds!\n";

    // Now, if NOT --cppout, we do the compile-and-run automatically.
    // If --cppout, we just save the file and finish.
    string cpp_filename = "temp_output.cpp";
    ofstream out_file(cpp_filename);
    if (!out_file.is_open()) {
        cerr << "Error: Could not write temporary output file" << endl;
        return 1;
    }
    out_file << emitted_code;
    out_file.close();

    if (cppout) {
        string final_name;
        size_t last_dot = filename.find_last_of('.');
        final_name = (last_dot != string::npos) ? filename.substr(0, last_dot) + ".cpp" : filename + ".cpp";
        rename(cpp_filename.c_str(), final_name.c_str());
        cout << "Generated C++ code saved to " << final_name << endl;
    } else {
        // Compile and run immediately
        string bin_name = "temp_bin";
        string compile_cmd = "g++ " + cpp_filename + " -o " + bin_name;
        if (system(compile_cmd.c_str()) == 0) {
            system(("./" + bin_name).c_str());
            system(("rm " + bin_name).c_str());
        } else {
            cerr << "Compilation failed!" << endl;
        }
        system(("rm " + cpp_filename).c_str());
    }


    return 0;
}
