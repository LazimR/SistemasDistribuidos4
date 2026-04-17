#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

#include "../common/httplib.h"
#include "../common/json.hpp"

using json = nlohmann::json;

static std::vector<std::string> split_lines(const std::string &text) {
    std::vector<std::string> words;
    std::istringstream iss(text);
    std::string line;

    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty()) {
            words.push_back(line);
        }
    }
    return words;
}

int main() {
    httplib::Server server;

    server.Get("/health", [](const httplib::Request &, httplib::Response &res) {
        res.set_content(json({{"status", "ok"}, {"service", "slave_palavras"}}).dump(2), "application/json");
    });

    server.Post("/palavras", [](const httplib::Request &req, httplib::Response &res) {
        try {
            auto body = json::parse(req.body);
            if (!body.contains("text") || !body["text"].is_string()) {
                res.status = 400;
                res.set_content(json({{"error", "Campo 'text' é obrigatório."}}).dump(2), "application/json");
                return;
            }

            std::string text = body["text"].get<std::string>();
            auto words = split_lines(text);
            std::unordered_set<std::string> unique_words(words.begin(), words.end());

            json response = {
                {"total_palavras", words.size()},
                {"palavras_unicas", unique_words.size()}
            };

            res.set_content(response.dump(2), "application/json");
        } catch (const std::exception &e) {
            res.status = 400;
            res.set_content(json({{"error", std::string("JSON inválido: ") + e.what()}}).dump(2), "application/json");
        }
    });

    std::cout << "Slave palavras rodando na porta 8081..." << std::endl;
    server.listen("0.0.0.0", 8081);
    return 0;
}
